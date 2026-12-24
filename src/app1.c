/*
 * File:   app1.c
 * Author: lknam
 *
 * Created on Ng�y 10 th�ng 12 n?m 2026, 00:32
 */


#include <stdint.h>
#include "hal_avr.h"
#include "sched.h"
#include "vfs.h"
#include "ramdisk.h"

static void app_blink_pb0(void) {
    k_sleep(20);

    while (1) {
        vfs_request(HEX_DEV_PORTB, VFS_CMD_IOCTL, 0, HAL_LED_PIN_MASK);
        k_sleep(250);
    }
}

static void led_1(void) {
    k_sleep(20);
    while (1) {
        vfs_request(HEX_DEV_PORTD, VFS_CMD_WRITE, HAL_GPIO_PORTD_LED1_MASK, 1);
        k_sleep(200);
        vfs_request(HEX_DEV_PORTD, VFS_CMD_WRITE, HAL_GPIO_PORTD_LED1_MASK, 0);
        k_sleep(200);
    }
}

static void led_2(void) {
    k_sleep(20);
    while (1) {
        vfs_request(HEX_DEV_PORTD, VFS_CMD_WRITE, HAL_GPIO_PORTD_LED2_MASK, 1);
        k_sleep(300);
        vfs_request(HEX_DEV_PORTD, VFS_CMD_WRITE, HAL_GPIO_PORTD_LED2_MASK, 0);
        k_sleep(300);
    }
}

AUTO_REGISTER_APP(0x0201U, app_blink_pb0, 80);
AUTO_REGISTER_APP(0x0202U, led_1, 80);
AUTO_REGISTER_APP(0x0203U, led_2, 80);