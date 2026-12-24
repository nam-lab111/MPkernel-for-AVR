/*
 * File:   eepromdrv.c
 * Author: lknam
 *
 * Created on Ng�y 10 th�ng 12 n?m 2026, 20:55
 */


#include <stdint.h>
#include <stdbool.h>
#include <avr/pgmspace.h>
#include "hal_avr.h"
#include "sched.h"
#include "basicipc.h"
#include "vfs.h"
#include "ramdisk.h"
#include "blkdev.h"

#define I2C_BASE_SLA        0xA0U
#define MAX_I2C_BLOCKS      262144UL 

static uint32_t detected_total_blocks = 0;

static void i2c_hw_init(void) {
    hal_i2c_init(100000UL);
}

static bool i2c_start(uint8_t sla) {
    HAL_TWI_CONTROL = (1 << HAL_TWI_INTERRUPT_BIT) | (1 << HAL_TWI_START_BIT) | (1 << HAL_TWI_ENABLE_BIT);
    uint16_t timeout = 2000;
    while (!(HAL_TWI_CONTROL & (1 << HAL_TWI_INTERRUPT_BIT))) {
        if (--timeout == 0) return false;
    }
    HAL_TWI_DATA = sla;
    HAL_TWI_CONTROL = (1 << HAL_TWI_INTERRUPT_BIT) | (1 << HAL_TWI_ENABLE_BIT);
    timeout = 2000;
    while (!(HAL_TWI_CONTROL & (1 << HAL_TWI_INTERRUPT_BIT))) {
        if (--timeout == 0) return false;
    }
    uint8_t status = HAL_TWI_STATUS & HAL_TWI_STATUS_MASK;
    return (status == 0x18 || status == 0x40);
}

static void i2c_stop(void) {
    HAL_TWI_CONTROL = (1 << HAL_TWI_INTERRUPT_BIT) | (1 << HAL_TWI_STOP_BIT) | (1 << HAL_TWI_ENABLE_BIT);
}

static bool i2c_write_byte(uint8_t data) {
    HAL_TWI_DATA = data;
    HAL_TWI_CONTROL = (1 << HAL_TWI_INTERRUPT_BIT) | (1 << HAL_TWI_ENABLE_BIT);
    uint16_t timeout = 2000;
    while (!(HAL_TWI_CONTROL & (1 << HAL_TWI_INTERRUPT_BIT))) {
        if (--timeout == 0) return false;
    }
    return ((HAL_TWI_STATUS & HAL_TWI_STATUS_MASK) == 0x28);
}

static uint8_t i2c_read_byte(bool ack) {
    HAL_TWI_CONTROL = (1 << HAL_TWI_INTERRUPT_BIT) | (1 << HAL_TWI_ENABLE_BIT) |
                      (ack ? (1 << HAL_TWI_ACK_BIT) : 0);
    uint16_t timeout = 2000;
    while (!(HAL_TWI_CONTROL & (1 << HAL_TWI_INTERRUPT_BIT))) {
        if (--timeout == 0) return 0xFF;
    }
    return HAL_TWI_DATA;
}

static bool eeprom_i2c_read_block(uint32_t block_idx, uint16_t *out_val) {
    uint32_t byte_addr = block_idx << 1;
    uint8_t bank_bits = (uint8_t)((byte_addr >> 15) & 0x0EU);
    uint8_t sla_w     = I2C_BASE_SLA | bank_bits;
    uint8_t sla_r     = sla_w | 0x01U;

    if (!i2c_start(sla_w)) { i2c_stop(); return false; }
    if (!i2c_write_byte((uint8_t)((byte_addr >> 8) & 0xFFU))) { i2c_stop(); return false; }
    if (!i2c_write_byte((uint8_t)(byte_addr & 0xFFU)))        { i2c_stop(); return false; }

    if (!i2c_start(sla_r)) { i2c_stop(); return false; }
    uint8_t lo = i2c_read_byte(true);
    uint8_t hi = i2c_read_byte(false);
    i2c_stop();

    *out_val = ((uint16_t)hi << 8) | lo;
    return true;
}

static bool eeprom_i2c_write_block(uint32_t block_idx, uint16_t val) {
    uint16_t cur = 0;
    if (eeprom_i2c_read_block(block_idx, &cur) && cur == val) {
        return true;
    }

    uint32_t byte_addr = block_idx << 1;
    uint8_t bank_bits  = (uint8_t)((byte_addr >> 15) & 0x0EU);
    uint8_t sla_w      = I2C_BASE_SLA | bank_bits;

    if (!i2c_start(sla_w)) { i2c_stop(); return false; }
    if (!i2c_write_byte((uint8_t)((byte_addr >> 8) & 0xFFU))) { i2c_stop(); return false; }
    if (!i2c_write_byte((uint8_t)(byte_addr & 0xFFU)))        { i2c_stop(); return false; }
    if (!i2c_write_byte((uint8_t)(val & 0xFFU)))              { i2c_stop(); return false; }
    if (!i2c_write_byte((uint8_t)(val >> 8)))                 { i2c_stop(); return false; }
    i2c_stop();
    for (uint8_t wait = 0; wait < 15; wait++) {
        k_sleep(1);
        if (i2c_start(sla_w)) {
            i2c_stop();
            return true;
        }
        i2c_stop();
    }

    return false;
}

static bool is_aliased_to_block0(uint32_t test_blk, uint16_t orig0) {
    uint16_t orig_t = 0;
    if (!eeprom_i2c_read_block(test_blk, &orig_t)) return true;
    if (orig_t != orig0) return false; 

    uint16_t pattern = orig0 ^ 0x5A5AU;
    eeprom_i2c_write_block(test_blk, pattern);

    uint16_t check0 = 0;
    eeprom_i2c_read_block(0, &check0);

    eeprom_i2c_write_block(test_blk, orig0); 
    return (check0 == pattern);
}

static uint32_t probe_i2c_eeprom_4kb_to_512kb(void) {
    uint16_t orig0 = 0;
    if (!eeprom_i2c_read_block(0, &orig0)) {
        return 0; 
    }

    const uint16_t sub64k_blks[] = { 2048U, 4096U, 8192U, 16384U };
    for (uint8_t i = 0; i < 4; i++) {
        if (is_aliased_to_block0(sub64k_blks[i], orig0)) {
            return (uint32_t)sub64k_blks[i];
        }
    }

    uint32_t total_blks = 32768UL; 
    for (uint8_t bank = 1; bank < 8; bank++) {
        uint32_t bank_start_blk = (uint32_t)bank * 32768UL;
        uint16_t dummy = 0;
        if (!eeprom_i2c_read_block(bank_start_blk, &dummy)) {
            break;
        }
        if (is_aliased_to_block0(bank_start_blk, orig0)) {
            break; 
        }
        total_blks += 32768UL;
    }

    return total_blks;
}

static void drv_i2c_eeprom_main(void) {
    if (!vfs_bind(HEX_BLK_I2C_EEPROM, 0)) {
        k_exit();
    }

    i2c_hw_init();
    detected_total_blocks = probe_i2c_eeprom_4kb_to_512kb();

    if (detected_total_blocks == 0) {
        k_puts_P(PSTR("[W] No EEPROM detected (4KB-512KB). Unloading...\n"));
        k_exit();
    }

    uint16_t total_kb = (uint16_t)(detected_total_blocks / 512UL);
    k_puts_P(PSTR("[D] Mounted EEPROM: "));
    k_put_num(total_kb);
    k_puts_P(PSTR("KB ("));
    k_put_num(detected_total_blocks);
    k_puts_P(PSTR(" blocks x 2B)\n"));

    ipc_msg_t req;
    while (1) {
        k_ipc_recv(&req);

        if (req.type == BLK_CMD_PROBE) {
            // Tr? v?: arg1 = T?ng s? KB (4..512), arg2 = 512 (s? � 2B tr�n m?i KB)
            k_ipc_send(req.sender_pid, VFS_CMD_REPLY, total_kb, 512U);
        }
        else if (req.type == BLK_CMD_READ_BLK) {
            uint32_t blk_idx = ((uint32_t)req.arg2 << 16) | req.arg1;
            uint16_t val     = 0;
            bool ok          = (blk_idx < detected_total_blocks) && eeprom_i2c_read_block(blk_idx, &val);
            k_ipc_send(req.sender_pid, VFS_CMD_REPLY, ok ? 1 : 0, val);
        }
        else if ((req.type & 0xFF00U) == BLK_CMD_WRITE_BASE) {
            uint8_t bank     = (uint8_t)(req.type & 0xFFU);
            uint32_t blk_idx = ((uint32_t)bank << 16) | req.arg1;
            bool ok          = (blk_idx < detected_total_blocks) && eeprom_i2c_write_block(blk_idx, req.arg2);
            k_ipc_send(req.sender_pid, VFS_CMD_REPLY, ok ? 1 : 0, 0);
        }
        else {
            k_ipc_send(req.sender_pid, VFS_CMD_REPLY, 0, 0);
        }
    }
}

AUTO_REGISTER_APP(HEX_BLK_I2C_EEPROM, drv_i2c_eeprom_main, 160);

