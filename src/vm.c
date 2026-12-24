/*
 * File:   vm.c
 * Author: lknam
 *
 * Created on Ng�y 10 th�ng 12 n?m 2026, 21:26
 */


#include "vm.h"
#include <avr/pgmspace.h>
#include "mem.h"
#include "sched.h"
#include "basicipc.h"
#include "vfs.h"
#include "ramdisk.h"
#include "sem.h"
#include "avrfs.h"

static k_sem_t vm_lock;
static bool vm_fetch_word_from_afs(uint8_t file_id, uint16_t word_off, uint16_t *out_word) {
    k_sem_wait(&vm_lock);
    bool ok = false;
    uint16_t packed_arg = ((uint16_t)file_id << 8) | (uint8_t)(word_off & 0xFFU);
    if (vfs_request(HEX_DEV_EEPROM, AFS_READ, packed_arg, 0)) {
        ipc_msg_t rep;
        k_ipc_recv(&rep);
        if (rep.arg1 == 1) {
            *out_word = rep.arg2;
            ok = true;
        }
    }
    k_sem_post(&vm_lock);
    return ok;
}

static void vm_execute_program(uint8_t file_id, uint16_t word_count) {
    if (word_count == 0) return;
    uint16_t ram_start_blk = k_alloc_blocks(word_count);
    uint16_t *ram_code     = NULL;

    if (ram_start_blk > 0) {
        ram_code = (uint16_t *)BLOCK_TO_ADDR(ram_start_blk);
        for (uint16_t i = 0; i < word_count; i++) {
            if (!vm_fetch_word_from_afs(file_id, i, &ram_code[i])) {
                k_free_blocks(ram_start_blk, word_count);
                return;
            }
        }
        k_puts_P(PSTR("[VM] Loaded File #")); k_put_num(file_id);
        k_puts_P(PSTR(" into Internal SRAM (")); k_put_num(word_count);
        k_puts_P(PSTR(" blks)\n"));
    } else {
        k_puts_P(PSTR("[VM] Low SRAM -> Streaming File #")); k_put_num(file_id);
        k_puts_P(PSTR(" directly from AvrFS\n"));
    }
    uint8_t  r0 = 0;
    uint8_t  r1 = 0;
    uint16_t pc = 0;

    while (pc < word_count) {
        uint16_t ins = 0;
        if (ram_code != NULL) {
            ins = ram_code[pc];
        } else {
            if (!vm_fetch_word_from_afs(file_id, pc, &ins)) break;
        }

        uint8_t op   = (uint8_t)(ins & 0xFFU);
        uint8_t imm8 = (uint8_t)(ins >> 8);
        pc++;

        switch (op) {
            case VM_OP_HALT:
                pc = word_count; 
                break;

            case VM_OP_LOAD_R0:
                r0 = imm8;
                break;

            case VM_OP_LOAD_R1:
                r1 = imm8;
                break;

            case VM_OP_ADD_R0:
                r0 = (uint8_t)(r0 + imm8);
                break;

            case VM_OP_SUB_R0:
                r0 = (uint8_t)(r0 - imm8);
                break;

            case VM_OP_SHL_R0:
                r0 = (uint8_t)(r0 << 1);
                if (r0 == 0) r0 = 1;
                break;

            case VM_OP_XOR_R0:
                r0 ^= imm8;
                break;

            case VM_OP_VFS_IOCTL:
                vfs_request((uint16_t)imm8, VFS_CMD_IOCTL, r0, r1);
                break;

            case VM_OP_VFS_WRITE:
                vfs_request((uint16_t)imm8, VFS_CMD_WRITE, r0, r1);
                break;

            case VM_OP_SLEEP:
                k_sleep((uint16_t)imm8 * 10U);
                break;

            case VM_OP_JMP:
                pc = imm8;
                break;

            case VM_OP_JNZ:
                if (r0 != 0) pc = imm8;
                break;

            case VM_OP_JZ:
                if (r0 == 0) pc = imm8;
                break;

            case VM_OP_PRINT_R0:
                k_puts_P(PSTR("[VM-OUT] R0="));
                k_put_num(r0);
                k_puts_P(PSTR("\n"));
                break;

            default:
                pc = word_count; 
                break;
        }
    }
    if (ram_start_blk > 0) {
        k_free_blocks(ram_start_blk, word_count);
    }
}

static void srv_vm_executor(void) {
    if (!vfs_bind(HEX_DEV_VM, 0)) {
        k_exit();
    }

    k_sem_init(&vm_lock, 1);

    ipc_msg_t req;
    while (1) {
        k_ipc_recv(&req);

        if (req.type == VM_CMD_EXEC_FILE) {
            uint8_t  fid   = (uint8_t)(req.arg1 & 0xFFU);
            uint16_t words = req.arg2;
            k_ipc_send(req.sender_pid, VFS_CMD_REPLY, 1, 0);
            vm_execute_program(fid, words);
        } else {
            k_ipc_send(req.sender_pid, VFS_CMD_REPLY, 0, 0);
        }
    }
}

AUTO_REGISTER_APP(ARCHIVE_ID_VM_SRV, srv_vm_executor, 136);
