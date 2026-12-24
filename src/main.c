#include <stdint.h>
#include <stdbool.h>
#include <avr/pgmspace.h>
#include <avr/boot.h>
#include "hal_avr.h"
#include "mem.h"
#include "sched.h"
#include "ramdisk.h"

static void early_uart_init(void) {
    hal_uart_init(38400UL);
}

void k_puts_P(const char *s) {
    uint8_t sreg = hal_irq_save();
    char c;
    while ((c = pgm_read_byte(s++))) {
        hal_uart_putc(c);
    }
    hal_irq_restore(sreg);
}

void k_put_num(uint16_t num) {
    uint8_t sreg = hal_irq_save();
    if (num == 0) {
        hal_uart_putc('0');
        hal_irq_restore(sreg);
        return;
    }
    char buf[6];
    int8_t i = 0;
    while (num > 0) {
        buf[i++] = '0' + (num % 10);
        num /= 10;
    }
    while (--i >= 0) {
        hal_uart_putc(buf[i]);
    }
    hal_irq_restore(sreg);
}

static void k_put_hex8_raw(uint8_t val) {
    static const char hex_chars[] PROGMEM = "0123456789ABCDEF";
    hal_uart_putc(pgm_read_byte(&hex_chars[(val >> 4) & 0x0F]));
    hal_uart_putc(pgm_read_byte(&hex_chars[val & 0x0F]));
}

static void k_put_hex8(uint8_t val) {
    k_puts_P(PSTR("0x"));
    k_put_hex8_raw(val);
}

static void k_put_hex16(uint16_t val) {
    k_puts_P(PSTR("0x"));
    k_put_hex8_raw((uint8_t)(val >> 8));
    k_put_hex8_raw((uint8_t)(val & 0xFF));
}

static void __attribute__((noreturn)) kernel_panic(const char *msg_P) {
    hal_irq_disable();
    k_puts_P(PSTR("\n[PANIC] Kernel panic - not syncing: "));
    k_puts_P(msg_P);
    k_puts_P(PSTR("\n---[ end Kernel panic - system halted ]---\n"));
    while (1);
}

static uint16_t compute_kernel_flash_crc16(uint16_t end_addr) {
    uint16_t crc = 0xFFFFU;
    for (uint16_t addr = 0x0000; addr < end_addr; addr++) {
        crc ^= pgm_read_byte(addr);
        for (uint8_t i = 0; i < 8; i++) {
            if (crc & 1U) crc = (crc >> 1) ^ 0xA001U;
            else          crc >>= 1;
        }
    }
    return crc;
}

static void print_real_hardware_dmesg(uint8_t mcucsr_val, uint16_t boot_sp, uint8_t boot_sreg) {
    uint8_t lfuse = boot_lock_fuse_bits_get(GET_LOW_FUSE_BITS);
    uint8_t hfuse = boot_lock_fuse_bits_get(GET_HIGH_FUSE_BITS);
    uint8_t lockb = boot_lock_fuse_bits_get(GET_LOCK_BITS);
    uint16_t apps_start = (uint16_t)__start_apps;
    uint16_t apps_stop  = (uint16_t)__stop_apps;
    uint16_t flash_crc  = compute_kernel_flash_crc16(apps_stop);
    k_puts_P(PSTR("\nMPKernel 0.25beta (avr-gcc " __VERSION__ ") #1 PREEMPT " __DATE__ " " __TIME__ "\n"));
    k_puts_P(PSTR("CPU: " HAL_BOARD_NAME " | ActiveOSCCAL=")); k_put_hex8(HAL_OSCCAL_REG);
    k_puts_P(PSTR(" | AVR_ARCH=")); k_put_num(__AVR_ARCH__);
    k_puts_P(PSTR("\n"));
    k_puts_P(PSTR("Boot Regs: SP=")); k_put_hex16(boot_sp);
    k_puts_P(PSTR(" SREG=")); k_put_hex8(boot_sreg);
    k_puts_P(PSTR(" ResetCause=")); k_put_hex8(mcucsr_val);
    k_puts_P(PSTR(" ["));
    if (mcucsr_val & (1 << HAL_RESET_POR_BIT))       k_puts_P(PSTR("POR "));
    if (mcucsr_val & (1 << HAL_RESET_EXTERNAL_BIT))  k_puts_P(PSTR("EXT "));
    if (mcucsr_val & (1 << HAL_RESET_BROWNOUT_BIT))  k_puts_P(PSTR("BOR "));
    if (mcucsr_val & (1 << HAL_RESET_WATCHDOG_BIT))  k_puts_P(PSTR("WDT "));
    k_puts_P(PSTR("]\n"));
    k_puts_P(PSTR("Sys Regs: TIMSK0=")); k_put_hex8(HAL_TIMSK0);
    k_puts_P(PSTR(" UBRR=")); k_put_hex16(((uint16_t)HAL_UBRRH << 8) | HAL_UBRRL);
    k_puts_P(PSTR("\n"));
    k_puts_P(PSTR("Fuses: LFUSE=")); k_put_hex8(lfuse);
    k_puts_P(PSTR(" (CKSEL=")); k_put_hex8(lfuse & 0x0F);
    k_puts_P(PSTR(") HFUSE=")); k_put_hex8(hfuse);
    k_puts_P(PSTR(" (JTAG=")); k_puts_P((hfuse & (1 << 6)) ? PSTR("OFF") : PSTR("ON"));
    k_puts_P(PSTR(" EESAVE=")); k_puts_P((hfuse & (1 << 3)) ? PSTR("OFF") : PSTR("ON"));
    k_puts_P(PSTR(") LOCK=")); k_put_hex8(lockb);
    k_puts_P(PSTR("\n"));
    k_puts_P(PSTR("Flash Image: 0x0000..")); k_put_hex16(apps_stop);
    k_puts_P(PSTR(" (")); k_put_num(apps_stop);
    k_puts_P(PSTR("B) | CRC16=")); k_put_hex16(flash_crc);
    k_puts_P(PSTR("\n"));
    uint16_t k_end_addr = BLOCK_TO_ADDR(k_mem.kernel_end_block + 1U) - 1U;
    uint16_t sram_end_addr = SRAM_BASE_ADDR + HAL_SRAM_SIZE_BYTES - 1U;
    k_puts_P(PSTR("SRAM Map (")); k_put_num(HAL_SRAM_SIZE_BYTES);
    k_puts_P(PSTR("B = ")); k_put_num(TOTAL_MEM_BLOCKS);
    k_puts_P(PSTR(" x 2B blocks):\n"));
    k_puts_P(PSTR("  [")); k_put_hex16(SRAM_BASE_ADDR);
    k_puts_P(PSTR(" - ")); k_put_hex16(k_end_addr);
    k_puts_P(PSTR("] Kernel Locked (Block 0..")); k_put_num(k_mem.kernel_end_block);
    k_puts_P(PSTR(")\n"));
    k_puts_P(PSTR("  [")); k_put_hex16(k_end_addr + 1U);
    k_puts_P(PSTR(" - ")); k_put_hex16(sram_end_addr);
    k_puts_P(PSTR("] User Free Pool: ")); k_put_num(k_mem.free_blocks);
    k_puts_P(PSTR(" blks (")); k_put_num(k_mem.free_blocks * 2U);
    k_puts_P(PSTR("B) | EEPROM BadBlks: ")); k_put_num(k_mem.bad_blocks);
    k_puts_P(PSTR("\n"));
    uint16_t app_cnt = (uint16_t)(__stop_apps - __start_apps);
    k_puts_P(PSTR("Initrd : ")); k_put_hex16(apps_start);
    k_puts_P(PSTR("..")); k_put_hex16(apps_stop);
    k_puts_P(PSTR(" (")); k_put_num(app_cnt);
    k_puts_P(PSTR(" modules: "));
    for (const archive_entry_t *c = __start_apps; c < __stop_apps; c++) {
        k_put_hex16(pgm_read_word(&c->service_id));
        k_puts_P(PSTR(" "));
    }
    k_puts_P(PSTR(")\n"));
}

int main(void) {
    uint16_t initial_sp   = hal_get_sp();
    uint8_t  initial_sreg = hal_get_sreg();
    uint8_t  reset_cause  = HAL_RESET_CAUSE_REG;

    HAL_RESET_CAUSE_REG = 0x00;
    hal_watchdog_disable();
    k_mem_boot_init();
    early_uart_init();
    print_real_hardware_dmesg(reset_cause, initial_sp, initial_sreg);
    if (__start_apps >= __stop_apps) {
        kernel_panic(PSTR("No user services linked in .vostok_apps!"));
    }
    void (*init_fn)(void) = NULL;
    uint16_t init_stack = 96;

    for (const archive_entry_t *curr = __start_apps; curr < __stop_apps; curr++) {
        if (pgm_read_word(&curr->service_id) == ARCHIVE_ID_INIT) {
            init_fn    = vostok_read_entry_point(curr);
            init_stack = pgm_read_word(&curr->stack_bytes);
            break;
        }
    }

    if (init_fn == NULL) {
        kernel_panic(PSTR("No init (0x0001) found in ramdisk"));
    }
    k_sched_init();
    if (k_fork(init_fn, init_stack) != 1) {
        kernel_panic(PSTR("Failed to fork PID 1 (init)!"));
    }

    k_puts_P(PSTR("Sched: Started | VFS: HAL-backed devices\n"));
    k_puts_P(PSTR("Exec: Handing over CPU to PID 1 (init)...\n\n"));
    k_sched_start();
}
