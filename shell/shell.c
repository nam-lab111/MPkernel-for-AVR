#include "shell.h"

#include <avr/pgmspace.h>
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "hal_avr.h"
#include "basicipc.h"
#include "dmesg.h"
#include "mem.h"
#include "posix_compat.h"
#include "ramdisk.h"
#include "sched.h"
#include "vfs.h"

#define SHELL_LINE_BYTES  48U
#define SHELL_MAX_PROCS   12U

static void shell_put_ram_string(const char *text) {
    while (*text != '\0') {
        hal_uart_putc(*text++);
    }
}

static void shell_put_hex16(uint16_t value) {
    static const char hex_digits[] PROGMEM = "0123456789ABCDEF";
    hal_uart_putc('0');
    hal_uart_putc('x');
    for (int8_t shift = 12; shift >= 0; shift -= 4) {
        hal_uart_putc(pgm_read_byte(&hex_digits[(value >> shift) & 0x0FU]));
    }
}

static void shell_read_line(char *line, uint8_t capacity) {
    static bool skip_lf = false;
    uint8_t length = 0;

    for (;;) {
        char c = hal_uart_getc();
        if (skip_lf && c == '\n') {
            skip_lf = false;
            continue;
        }
        skip_lf = (c == '\r');

        if (c == '\r' || c == '\n') {
            hal_uart_putc('\n');
            line[length] = '\0';
            return;
        }
        if (c == '\b' || c == 0x7F) {
            if (length > 0) {
                length--;
                hal_uart_putc('\b');
                hal_uart_putc(' ');
                hal_uart_putc('\b');
            }
            continue;
        }
        if ((uint8_t)c >= 0x20U && (uint8_t)c <= 0x7EU) {
            if (length + 1U < capacity) {
                line[length++] = c;
                hal_uart_putc(c);
            } else {
                hal_uart_putc('\a');
            }
        }
    }
}

static char *shell_next_token(char **cursor) {
    while (**cursor == ' ' || **cursor == '\t') {
        (*cursor)++;
    }
    if (**cursor == '\0') {
        return NULL;
    }

    char *token = *cursor;
    while (**cursor != '\0' && **cursor != ' ' && **cursor != '\t') {
        (*cursor)++;
    }
    if (**cursor != '\0') {
        *(*cursor)++ = '\0';
    }
    return token;
}

static bool shell_parse_service_id(const char *text, uint16_t *service_id) {
    if (text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) {
        text += 2;
    }
    if (*text == '\0') {
        return false;
    }

    uint32_t value = 0;
    while (*text != '\0') {
        uint8_t digit;
        if (*text >= '0' && *text <= '9') {
            digit = (uint8_t)(*text - '0');
        } else if (*text >= 'a' && *text <= 'f') {
            digit = (uint8_t)(*text - 'a' + 10);
        } else if (*text >= 'A' && *text <= 'F') {
            digit = (uint8_t)(*text - 'A' + 10);
        } else {
            return false;
        }
        if (value > (UINT16_MAX >> 4)) {
            return false;
        }
        value = (value << 4) | digit;
        text++;
    }

    *service_id = (uint16_t)value;
    return true;
}

static bool shell_parse_pid(const char *text, uint8_t *pid) {
    if (text == NULL || *text == '\0') {
        return false;
    }

    uint16_t value = 0;
    uint8_t base = 10;

    if (text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) {
        text += 2;
        base = 16;
    }
    if (*text == '\0') {
        return false;
    }

    while (*text != '\0') {
        uint8_t digit;
        if (*text >= '0' && *text <= '9') {
            digit = (uint8_t)(*text - '0');
        } else if (base == 16 && *text >= 'a' && *text <= 'f') {
            digit = (uint8_t)(*text - 'a' + 10);
        } else if (base == 16 && *text >= 'A' && *text <= 'F') {
            digit = (uint8_t)(*text - 'A' + 10);
        } else {
            return false;
        }
        if (digit >= base || value > (UINT16_MAX - digit) / base) {
            return false;
        }
        value = (uint16_t)(value * base + digit);
        text++;
    }

    if (value > UINT8_MAX) {
        return false;
    }
    *pid = (uint8_t)value;
    return true;
}

static void shell_print_state(uint8_t state) {
    switch (state) {
        case PROC_RUNNING:  k_puts_P(PSTR("RUN")); break;
        case PROC_READY:    k_puts_P(PSTR("RDY")); break;
        case PROC_SLEEPING: k_puts_P(PSTR("SLP")); break;
        case PROC_BLOCKED:  k_puts_P(PSTR("BLK")); break;
        default:            k_puts_P(PSTR("ZMB")); break;
    }
}

static void shell_print_processes(proc_info_t *processes) {
    uint8_t count = k_proc_snapshot(processes, SHELL_MAX_PROCS);
    k_puts_P(PSTR("PID STATE START_BLK CELLS(2B) BYTES\n"));
    for (uint8_t i = 0; i < count; i++) {
        k_put_num(processes[i].pid);
        hal_uart_putc(' ');
        shell_print_state(processes[i].state);
        hal_uart_putc(' ');
        k_put_num(processes[i].start_block);
        hal_uart_putc(' ');
        k_put_num(processes[i].total_blocks);
        hal_uart_putc(' ');
        k_put_num(processes[i].total_blocks * 2U);
        k_puts_P(PSTR("B\n"));
    }
}

static void shell_print_memory(void) {
    uint16_t total_blocks = TOTAL_MEM_BLOCKS;
    uint16_t reserved_blocks = k_mem.kernel_end_block + 1U;
    uint16_t user_blocks = total_blocks - reserved_blocks;
    uint16_t allocatable_blocks = user_blocks - k_mem.bad_blocks;
    uint16_t used_blocks = allocatable_blocks - k_mem.free_blocks;

    k_puts_P(PSTR("Internal SRAM: "));
    k_put_num((uint16_t)HAL_SRAM_SIZE_BYTES);
    k_puts_P(PSTR(" B ("));
    k_put_num(total_blocks);
    k_puts_P(PSTR(" cells x 2 B)\n"));
    k_puts_P(PSTR("  Kernel/config reserved: "));
    k_put_num((uint16_t)(reserved_blocks * BLOCK_SIZE_BYTES));
    k_puts_P(PSTR(" B ("));
    k_put_num(reserved_blocks);
    k_puts_P(PSTR(" cells)\n"));
    k_puts_P(PSTR("  User region: "));
    k_put_num((uint16_t)(user_blocks * BLOCK_SIZE_BYTES));
    k_puts_P(PSTR(" B ("));
    k_put_num(user_blocks);
    k_puts_P(PSTR(" cells)\n"));
    k_puts_P(PSTR("  Allocated: "));
    k_put_num((uint16_t)(used_blocks * BLOCK_SIZE_BYTES));
    k_puts_P(PSTR(" B ("));
    k_put_num(used_blocks);
    k_puts_P(PSTR(" cells, "));
    k_put_num((uint16_t)(((uint32_t)used_blocks * 100UL) /
                         (allocatable_blocks == 0 ? 1U : allocatable_blocks)));
    k_puts_P(PSTR("% of usable)\n"));
    k_puts_P(PSTR("  Free: "));
    k_put_num((uint16_t)(k_mem.free_blocks * BLOCK_SIZE_BYTES));
    k_puts_P(PSTR(" B ("));
    k_put_num(k_mem.free_blocks);
    k_puts_P(PSTR(" cells)\n"));
    k_puts_P(PSTR("  Bad: "));
    k_put_num((uint16_t)(k_mem.bad_blocks * BLOCK_SIZE_BYTES));
    k_puts_P(PSTR(" B ("));
    k_put_num(k_mem.bad_blocks);
    k_puts_P(PSTR(" cells)\n"));
}

static void shell_print_spi_memory(void) {
    uint8_t server_pid = vfs_lookup(HEX_DEV_TMPFS_RAM);
    if (server_pid == 0) {
        k_puts_P(PSTR("SPI SRAM: not mounted\n"));
        return;
    }
    if (!vfs_request(HEX_DEV_TMPFS_RAM, VFS_CMD_IOCTL, 0, 0)) {
        k_puts_P(PSTR("SPI SRAM: status request failed\n"));
        return;
    }

    ipc_msg_t reply;
    if (!k_ipc_recv_from(server_pid, VFS_CMD_REPLY, &reply)) {
        k_puts_P(PSTR("SPI SRAM: status reply unavailable\n"));
        return;
    }
    uint16_t total_blocks = reply.arg2;
    uint16_t metadata_blocks = (total_blocks >> 4) + 1U;
    if (total_blocks < metadata_blocks || reply.arg1 > total_blocks - metadata_blocks) {
        k_puts_P(PSTR("SPI SRAM: invalid status reply\n"));
        return;
    }

    uint16_t data_blocks = total_blocks - metadata_blocks;
    k_puts_P(PSTR("SPI SRAM: "));
    k_put_num((uint16_t)(total_blocks / 512U));
    k_puts_P(PSTR(" KB ("));
    k_put_num(total_blocks);
    k_puts_P(PSTR(" cells)\n"));
    k_puts_P(PSTR("  Metadata: "));
    k_put_num(metadata_blocks);
    k_puts_P(PSTR(" cells; data area: "));
    k_put_num((uint16_t)(data_blocks * BLOCK_SIZE_BYTES));
    k_puts_P(PSTR(" B ("));
    k_put_num(data_blocks);
    k_puts_P(PSTR(" cells)\n"));
    k_puts_P(PSTR("  Free data (server reported): "));
    k_put_num((uint16_t)(reply.arg1 * BLOCK_SIZE_BYTES));
    k_puts_P(PSTR(" B ("));
    k_put_num(reply.arg1);
    k_puts_P(PSTR(" cells)\n"));
}

static void shell_print_memstat(void) {
    shell_print_memory();
    shell_print_spi_memory();
}

static void shell_print_apps(void) {
    k_puts_P(PSTR("SERVICE STARTUP\n"));
    for (const archive_entry_t *entry = __start_apps; entry < __stop_apps; entry++) {
        uint16_t service_id = pgm_read_word(&entry->service_id);
        int enabled = k_posix_startup_enabled(service_id);
        shell_put_hex16(service_id);
        hal_uart_putc(' ');
        if (enabled < 0) {
            k_puts_P(PSTR("ERROR\n"));
        } else if (enabled) {
            k_puts_P(PSTR("enabled\n"));
        } else {
            k_puts_P(PSTR("disabled\n"));
        }
    }
}

static void shell_set_app_enabled(const char *name, char *argument, bool enabled) {
    uint16_t service_id;
    if (argument == NULL || !shell_parse_service_id(argument, &service_id)) {
        k_puts_P(PSTR("usage: "));
        shell_put_ram_string(name);
        k_puts_P(PSTR(" <service-id-hex>\n"));
        return;
    }

    if (k_posix_startup_set_enabled(service_id, enabled) != 0) {
        k_puts_P(PSTR("error errno="));
        k_put_num((uint16_t)errno);
        hal_uart_putc('\n');
        return;
    }

    k_puts_P(PSTR("saved "));
    shell_put_hex16(service_id);
    k_puts_P(enabled
        ? PSTR(" enabled for next boot\n")
        : PSTR(" disabled for next boot\n"));
}

static void shell_print_debug(proc_info_t *processes) {
    k_puts_P(PSTR("DEBUG: uptime "));
    k_put_num((uint16_t)k_posix_clock_ticks());
    k_puts_P(PSTR(" ticks\n"));
    shell_print_memory();
    if (processes == NULL) {
        k_puts_P(PSTR("ps: not enough SRAM for process table\n"));
    } else {
        shell_print_processes(processes);
    }
    k_puts_P(PSTR("DMESG:\n"));
    k_dmesg_dump();
}

static void shell_set_debug(char *argument, proc_info_t *processes, char *cursor) {
    if (argument != NULL && strcmp(argument, "on") == 0) {
        if (shell_next_token(&cursor) != NULL) {
            k_puts_P(PSTR("usage: dgb [on|off]\n"));
            return;
        }
        k_dmesg_echo(true);
        k_puts_P(PSTR("debug echo on\n"));
    } else if (argument != NULL && strcmp(argument, "off") == 0) {
        if (shell_next_token(&cursor) != NULL) {
            k_puts_P(PSTR("usage: dgb [on|off]\n"));
            return;
        }
        k_dmesg_echo(false);
        k_puts_P(PSTR("debug echo off\n"));
    } else if (argument == NULL) {
        shell_print_debug(processes);
    } else {
        k_puts_P(PSTR("usage: dgb [on|off]\n"));
    }
}

static void shell_print_help(void) {
    k_puts_P(PSTR(
        "help                 show commands\n"
        "ps                   list processes\n"
        "memstat / mem        show internal and SPI SRAM status\n"
        "uptime               show low 16-bit tick count\n"
        "dmesg                show recent kernel log\n"
        "debug/dgb [on|off]   dump debug data or toggle dmesg echo\n"
        "kill <pid>           terminate a process\n"
        "reboot               restart the system\n"
        "apps                 list startup services\n"
        "enable <hex-id>      enable service on next boot\n"
        "disable <hex-id>     disable service on next boot\n"
        "clear                clear terminal\n"
        "exit                 stop this shell\n"));
}

static bool shell_execute(char *line, proc_info_t *processes) {
    char *cursor = line;
    char *command = shell_next_token(&cursor);
    char *argument = shell_next_token(&cursor);
    if (command == NULL) {
        return true;
    }

    if (strcmp(command, "help") == 0) {
        shell_print_help();
    } else if (strcmp(command, "ps") == 0) {
        if (processes == NULL) {
            k_puts_P(PSTR("ps: not enough SRAM for process table\n"));
        } else {
            shell_print_processes(processes);
        }
    } else if (strcmp(command, "mem") == 0) {
        shell_print_memstat();
    } else if (strcmp(command, "memstat") == 0) {
        shell_print_memstat();
    } else if (strcmp(command, "uptime") == 0) {
        k_put_num((uint16_t)k_posix_clock_ticks());
        k_puts_P(PSTR(" ticks\n"));
    } else if (strcmp(command, "dmesg") == 0) {
        k_dmesg_dump();
    } else if (strcmp(command, "dgb") == 0 || strcmp(command, "debug") == 0) {
        shell_set_debug(argument, processes, cursor);
    } else if (strcmp(command, "kill") == 0) {
        uint8_t pid;
        if (argument == NULL || !shell_parse_pid(argument, &pid)
                || shell_next_token(&cursor) != NULL) {
            k_puts_P(PSTR("usage: kill <pid>\n"));
        } else if (k_posix_kill(pid, K_POSIX_SIGKILL) != 0) {
            k_puts_P(PSTR("kill: error errno="));
            k_put_num((uint16_t)errno);
            hal_uart_putc('\n');
        } else {
            k_puts_P(PSTR("killed PID "));
            k_put_num(pid);
            hal_uart_putc('\n');
        }
    } else if (strcmp(command, "apps") == 0) {
        shell_print_apps();
    } else if (strcmp(command, "enable") == 0) {
        if (shell_next_token(&cursor) != NULL) {
            k_puts_P(PSTR("usage: enable <service-id-hex>\n"));
        } else {
            shell_set_app_enabled("enable", argument, true);
        }
    } else if (strcmp(command, "disable") == 0) {
        if (shell_next_token(&cursor) != NULL) {
            k_puts_P(PSTR("usage: disable <service-id-hex>\n"));
        } else {
            shell_set_app_enabled("disable", argument, false);
        }
    } else if (strcmp(command, "reboot") == 0) {
        if (argument != NULL) {
            k_puts_P(PSTR("usage: reboot\n"));
        } else {
            k_puts_P(PSTR("Rebooting...\n"));
            hal_watchdog_reset();
        }
    } else if (strcmp(command, "clear") == 0) {
        k_puts_P(PSTR("\033[2J\033[H"));
    } else if (strcmp(command, "exit") == 0) {
        return false;
    } else {
        k_puts_P(PSTR("unknown command; type help\n"));
    }
    return true;
}

void shell_main(void) {
    char line[SHELL_LINE_BYTES];
    proc_info_t *processes = k_posix_malloc(sizeof(proc_info_t) * SHELL_MAX_PROCS);

    k_puts_P(PSTR("\nVostok shell. Type 'help'.\n"));
    for (;;) {
        k_puts_P(PSTR("vsh> "));
        shell_read_line(line, sizeof(line));
        if (!shell_execute(line, processes)) {
            k_posix_free(processes);
            k_posix_exit();
        }
    }
}
