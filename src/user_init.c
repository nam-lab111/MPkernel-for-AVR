/*
 * File:   user_init.c
 * Author: lknam
 *
 * Created on Ng�y 09 th�ng 12 n?m 2026, 23:23
 */

#include <stdint.h>
#include <stdbool.h>
#include <avr/pgmspace.h>
#include "hal_avr.h"
#include "mem.h"
#include "sched.h"
#include "basicipc.h"
#include "vfs.h"
#include "posix_compat.h"
#include "dmesg.h"
#include "ramdisk.h"
#include "tmpfsvm.h"

static void gpio_driver_handle(const ipc_msg_t *msg,
                               volatile uint8_t *ddr,
                               volatile uint8_t *port,
                               volatile uint8_t *pin,
                               uint8_t safe_mask,
                               uint8_t default_pin) {
    uint8_t command = VFS_GPIO_COMMAND(msg->type);
    uint8_t mask = (msg->arg1 == 0) ? default_pin : (uint8_t)(msg->arg1 & safe_mask);
    if (mask == 0) {
        if (command == (VFS_CMD_READ & 0x0FU)) {
            k_ipc_send(msg->sender_pid, VFS_CMD_REPLY, 0, 0);
        }
        return;
    }

    if (command == (VFS_CMD_IOCTL & 0x0FU)) {
        *ddr |= mask;
        *port ^= mask;
    } else if (command == (VFS_CMD_WRITE & 0x0FU)) {
        *ddr |= mask;
        if (msg->arg2) *port |= mask;
        else           *port &= (uint8_t)~mask;
    } else if (command == (VFS_CMD_READ & 0x0FU)) {
        *ddr &= (uint8_t)~mask;
        *port |= mask;
        k_ipc_send(msg->sender_pid, VFS_CMD_REPLY, (*pin) & mask, 0);
    }
}

static bool gpio_bind_handle(uint16_t handle) {
    if (!vfs_bind(handle, 0)) {
        k_puts_P(PSTR("[E] GPIO VFS bind failed\n"));
        return false;
    }
    return true;
}

static void srv_gpio_manager(void) {
#ifdef HAL_GPIO_PORTA_DDR
    if (!gpio_bind_handle(HEX_DEV_PORTA)) k_exit();
#endif
#ifdef HAL_GPIO_PORTB_DDR
    if (!gpio_bind_handle(HEX_DEV_PORTB)) k_exit();
#endif
#ifdef HAL_GPIO_PORTC_DDR
    if (!gpio_bind_handle(HEX_DEV_PORTC)) k_exit();
#endif
#ifdef HAL_GPIO_PORTD_DDR
    if (!gpio_bind_handle(HEX_DEV_PORTD)) k_exit();
#endif
#ifdef HAL_GPIO_PORTE_DDR
    if (!gpio_bind_handle(HEX_DEV_PORTE)) k_exit();
#endif
#ifdef HAL_GPIO_PORTF_DDR
    if (!gpio_bind_handle(HEX_DEV_PORTF)) k_exit();
#endif
#ifdef HAL_GPIO_PORTG_DDR
    if (!gpio_bind_handle(HEX_DEV_PORTG)) k_exit();
#endif
#ifdef HAL_GPIO_PORTH_DDR
    if (!gpio_bind_handle(HEX_DEV_PORTH)) k_exit();
#endif
#ifdef HAL_GPIO_PORTJ_DDR
    if (!gpio_bind_handle(HEX_DEV_PORTJ)) k_exit();
#endif
#ifdef HAL_GPIO_PORTK_DDR
    if (!gpio_bind_handle(HEX_DEV_PORTK)) k_exit();
#endif
#ifdef HAL_GPIO_PORTL_DDR
    if (!gpio_bind_handle(HEX_DEV_PORTL)) k_exit();
#endif

    ipc_msg_t msg;
    while (1) {
        k_ipc_recv(&msg);
        if (!VFS_GPIO_IS_ROUTED(msg.type)) continue;

        switch (VFS_GPIO_HANDLE(msg.type)) {
#ifdef HAL_GPIO_PORTA_DDR
            case HEX_DEV_PORTA:
                gpio_driver_handle(&msg, &HAL_GPIO_PORTA_DDR, &HAL_GPIO_PORTA_PORT,
                                   &HAL_GPIO_PORTA_PIN, HAL_GPIO_PORTA_SAFE_MASK,
                                   HAL_GPIO_PORTA_DEFAULT_PIN);
                break;
#endif
#ifdef HAL_GPIO_PORTB_DDR
            case HEX_DEV_PORTB:
                gpio_driver_handle(&msg, &HAL_GPIO_PORTB_DDR, &HAL_GPIO_PORTB_PORT,
                                   &HAL_GPIO_PORTB_PIN, HAL_GPIO_PORTB_SAFE_MASK,
                                   HAL_GPIO_PORTB_DEFAULT_PIN);
                break;
#endif
#ifdef HAL_GPIO_PORTC_DDR
            case HEX_DEV_PORTC:
                gpio_driver_handle(&msg, &HAL_GPIO_PORTC_DDR, &HAL_GPIO_PORTC_PORT,
                                   &HAL_GPIO_PORTC_PIN, HAL_GPIO_PORTC_SAFE_MASK,
                                   HAL_GPIO_PORTC_DEFAULT_PIN);
                break;
#endif
#ifdef HAL_GPIO_PORTD_DDR
            case HEX_DEV_PORTD:
                gpio_driver_handle(&msg, &HAL_GPIO_PORTD_DDR, &HAL_GPIO_PORTD_PORT,
                                   &HAL_GPIO_PORTD_PIN, HAL_GPIO_PORTD_SAFE_MASK,
                                   HAL_GPIO_PORTD_DEFAULT_PIN);
                break;
#endif
#ifdef HAL_GPIO_PORTE_DDR
            case HEX_DEV_PORTE:
                gpio_driver_handle(&msg, &HAL_GPIO_PORTE_DDR, &HAL_GPIO_PORTE_PORT,
                                   &HAL_GPIO_PORTE_PIN, HAL_GPIO_PORTE_SAFE_MASK,
                                   HAL_GPIO_PORTE_DEFAULT_PIN);
                break;
#endif
#ifdef HAL_GPIO_PORTF_DDR
            case HEX_DEV_PORTF:
                gpio_driver_handle(&msg, &HAL_GPIO_PORTF_DDR, &HAL_GPIO_PORTF_PORT,
                                   &HAL_GPIO_PORTF_PIN, HAL_GPIO_PORTF_SAFE_MASK,
                                   HAL_GPIO_PORTF_DEFAULT_PIN);
                break;
#endif
#ifdef HAL_GPIO_PORTG_DDR
            case HEX_DEV_PORTG:
                gpio_driver_handle(&msg, &HAL_GPIO_PORTG_DDR, &HAL_GPIO_PORTG_PORT,
                                   &HAL_GPIO_PORTG_PIN, HAL_GPIO_PORTG_SAFE_MASK,
                                   HAL_GPIO_PORTG_DEFAULT_PIN);
                break;
#endif
#ifdef HAL_GPIO_PORTH_DDR
            case HEX_DEV_PORTH:
                gpio_driver_handle(&msg, &HAL_GPIO_PORTH_DDR, &HAL_GPIO_PORTH_PORT,
                                   &HAL_GPIO_PORTH_PIN, HAL_GPIO_PORTH_SAFE_MASK,
                                   HAL_GPIO_PORTH_DEFAULT_PIN);
                break;
#endif
#ifdef HAL_GPIO_PORTJ_DDR
            case HEX_DEV_PORTJ:
                gpio_driver_handle(&msg, &HAL_GPIO_PORTJ_DDR, &HAL_GPIO_PORTJ_PORT,
                                   &HAL_GPIO_PORTJ_PIN, HAL_GPIO_PORTJ_SAFE_MASK,
                                   HAL_GPIO_PORTJ_DEFAULT_PIN);
                break;
#endif
#ifdef HAL_GPIO_PORTK_DDR
            case HEX_DEV_PORTK:
                gpio_driver_handle(&msg, &HAL_GPIO_PORTK_DDR, &HAL_GPIO_PORTK_PORT,
                                   &HAL_GPIO_PORTK_PIN, HAL_GPIO_PORTK_SAFE_MASK,
                                   HAL_GPIO_PORTK_DEFAULT_PIN);
                break;
#endif
#ifdef HAL_GPIO_PORTL_DDR
            case HEX_DEV_PORTL:
                gpio_driver_handle(&msg, &HAL_GPIO_PORTL_DDR, &HAL_GPIO_PORTL_PORT,
                                   &HAL_GPIO_PORTL_PIN, HAL_GPIO_PORTL_SAFE_MASK,
                                   HAL_GPIO_PORTL_DEFAULT_PIN);
                break;
#endif
            default:
                break;
        }
    }
}

static void srv_sys_monitor(void) {
    k_sleep(100);
    while (1) {
        uint32_t ticks = k_get_ticks();
        uint8_t tmpfs_pid = vfs_lookup(HEX_DEV_TMPFS_RAM);
        uint16_t free_blocks = k_mem.free_blocks;
#if defined(__AVR_ATmega16__)
        k_dmesg_echo(true);
#else
        k_dmesg_echo(k_posix_startup_enabled(ARCHIVE_ID_SHELL) <= 0);
#endif
        k_dmesg_log_P(PSTR("[MON] Uptime="));
        k_dmesg_log_num((uint16_t)(ticks / 1000U));
        k_dmesg_log_P(PSTR("s | 0x002F(tmpfs)=PID "));
        k_dmesg_log_num(tmpfs_pid);
        k_dmesg_log_P(PSTR(" | Internal Free="));
        k_dmesg_log_num(free_blocks);
        k_dmesg_log_P(PSTR(" blks\n"));
        k_dmesg_echo(false);
        k_sleep(1500);
    }
}

static void sbin_init_main(void) {
    k_puts_P(PSTR("[INIT PID 1] Auto-starting registered services...\n"));

    for (const archive_entry_t *curr = __start_apps; curr < __stop_apps; curr++) {
        uint16_t id = pgm_read_word(&curr->service_id);
        if (id == ARCHIVE_ID_INIT) continue;
        int enabled = k_posix_startup_enabled(id);
        if (enabled < 0) {
            k_puts_P(PSTR("[INIT] Invalid startup service entry; skipped\n"));
            continue;
        }
        if (enabled == 0) continue;

        void (*fn)(void) = vostok_read_entry_point(curr);
        uint16_t stk     = pgm_read_word(&curr->stack_bytes);
        k_fork(fn, stk);
    }

    while (1) {
        k_sleep(2500);
    }
}

AUTO_REGISTER_APP(ARCHIVE_ID_INIT,      sbin_init_main,    64);  // PID 1: /sbin/init
AUTO_REGISTER_APP(ARCHIVE_ID_GPIO_DRV,  srv_gpio_manager, 112); // GPIO VFS service
AUTO_REGISTER_APP(ARCHIVE_ID_TMPFS_SRV, srv_tmpfs_ramdisk, 112); // Ramdisk SPI + VM
AUTO_REGISTER_APP(ARCHIVE_ID_MONITOR,   srv_sys_monitor,   80);  // Giám sát hệ thống
