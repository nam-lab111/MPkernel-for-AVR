/*
 * File:   tmpfsvm.c
 * Author: lknam
 *
 * Created on Ng�y 09 th�ng 12 n?m 2026, 23:22
 */
#include "tmpfsvm.h"
#include <avr/pgmspace.h>
#include "mem.h"
#include "sched.h"
#include "basicipc.h"
#include "vfs.h"

static void spi_hw_init(void) {
    hal_spi_init();
}

static uint8_t spi_transfer(uint8_t data) {
    return hal_spi_transfer(data);
}

static uint16_t ext_ram_read_block(uint16_t block_idx) {
    uint16_t byte_addr = (uint16_t)(block_idx << 1);
    hal_spi_select();
    spi_transfer(SPI_RAM_CMD_READ);
    spi_transfer((uint8_t)(byte_addr >> 8));
    spi_transfer((uint8_t)(byte_addr & 0xFF));
    uint8_t lo = spi_transfer(0x00);
    uint8_t hi = spi_transfer(0x00);
    hal_spi_deselect();
    return ((uint16_t)hi << 8) | lo;
}

static void ext_ram_write_block(uint16_t block_idx, uint16_t val) {
    uint16_t byte_addr = (uint16_t)(block_idx << 1);
    hal_spi_select();
    spi_transfer(SPI_RAM_CMD_WRITE);
    spi_transfer((uint8_t)(byte_addr >> 8));
    spi_transfer((uint8_t)(byte_addr & 0xFF));
    spi_transfer((uint8_t)(val & 0xFF));
    spi_transfer((uint8_t)(val >> 8));
    hal_spi_deselect();
}


static uint16_t probe_external_spi_ram_blocks(void) {
    ext_ram_write_block(0, 0x55AAU);
    if (ext_ram_read_block(0) != 0x55AAU) {
        return 0; 
    }
    uint16_t test_boundaries[] = { 2048U, 4096U, 8192U, 16384U }; 
    uint16_t detected_blocks = 32768U; 
    for (uint8_t i = 0; i < 4; i++) {
        uint16_t boundary_blk = test_boundaries[i];
        ext_ram_write_block(boundary_blk, 0x33CCU);
        if (ext_ram_read_block(0) == 0x33CCU) {
            detected_blocks = boundary_blk;
            break;
        }
    }

    return detected_blocks;
}

static void run_vm_from_tmpfs(uint16_t code_start_blk, uint16_t instr_count) {
    uint16_t vm_pc = 0;
    while (vm_pc < instr_count) {
        uint16_t word = ext_ram_read_block(code_start_blk + vm_pc);
        uint8_t opcode = (uint8_t)(word & 0xFF);
        uint8_t arg    = (uint8_t)(word >> 8);

        switch (opcode) {
            case VM_OP_NOP:
                vm_pc++;
                break;
            case VM_OP_VFS_IOCTL:
                vfs_request((uint16_t)arg, VFS_CMD_IOCTL, 0xFF, 0);
                vm_pc++;
                break;
            case VM_OP_SLEEP:
                k_sleep((uint16_t)arg * 10U);
                vm_pc++;
                break;
            case VM_OP_JMP:
                vm_pc = arg;
                break;
            case VM_OP_EXIT:
            default:
                return;
        }
    }
}

void srv_tmpfs_ramdisk(void) {
    if (!vfs_bind(HEX_DEV_TMPFS_RAM, 0)) {
        k_exit();
    }
    spi_hw_init();
    uint16_t total_blocks = probe_external_spi_ram_blocks();
    if (total_blocks == 0) {
        k_puts_P(PSTR("[C] No external SPI SRAM detected. Unloading server...\n"));
        k_exit(); 
    }

    uint16_t bitmap_blocks = total_blocks >> 4; 
    ext_ram_write_block(0, ((uint16_t)(total_blocks >> 8) << 8) | TMPFS_MAGIC_BYTE); 
    for (uint16_t b = 1; b <= bitmap_blocks; b++) {
        ext_ram_write_block(b, 0x0000U);
    }

    uint16_t data_start_blk = bitmap_blocks + 1U;
    uint16_t free_ext_blocks = total_blocks - data_start_blk;

    k_puts_P(PSTR("[C] Mounted SPI SRAM: "));
    k_put_num((uint32_t)total_blocks * 2U / 1024U);
    k_puts_P(PSTR("KB ("));
    k_put_num(total_blocks);
    k_puts_P(PSTR(" blocks x 2B) | Free Data Blks: "));
    k_put_num(free_ext_blocks);
    k_puts_P(PSTR("\n"));
    ipc_msg_t msg;
    while (1) {
        k_ipc_recv(&msg);
        uint16_t target_blk = data_start_blk + msg.arg1;
        if (target_blk >= total_blocks) continue;

        if (msg.type == VFS_CMD_WRITE) {
            ext_ram_write_block(target_blk, msg.arg2);
        } else if (msg.type == VFS_CMD_READ) {
            uint16_t val = ext_ram_read_block(target_blk);
            k_ipc_send(msg.sender_pid, VFS_CMD_REPLY, val, 0);
        } else if (msg.type == VFS_CMD_IOCTL) {
            k_ipc_send(msg.sender_pid, VFS_CMD_REPLY, free_ext_blocks, total_blocks);
        }
    }
}


