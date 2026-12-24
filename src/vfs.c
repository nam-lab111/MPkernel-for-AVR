/*
 * File:   vfs.c
 * Author: lknam
 *
 * Created on Ng�y 09 th�ng 12 n?m 2026, 21:49
 */

#include "vfs.h"
#include "sched.h"
#include "basicipc.h"
#include "hal_avr.h"

static vfs_node_t * volatile vfs_head = NULL;

static bool is_gpio_handle(uint16_t handle) {
    switch (handle) {
        case HEX_DEV_PORTA:
        case HEX_DEV_PORTB:
        case HEX_DEV_PORTC:
        case HEX_DEV_PORTD:
        case HEX_DEV_PORTE:
        case HEX_DEV_PORTF:
        case HEX_DEV_PORTG:
        case HEX_DEV_PORTH:
        case HEX_DEV_PORTJ:
        case HEX_DEV_PORTK:
        case HEX_DEV_PORTL:
            return true;
        default:
            return false;
    }
}

static bool is_reg_hex_allowed(uint16_t reg_hex) {
    if (reg_hex < VFS_HANDLE_MIN || reg_hex > VFS_HANDLE_MAX) {
        return false;
    }
    switch (reg_hex) {
        case 0x0041U:
        case 0x0052U:
        case 0x0053U:
        case 0x0054U:
        case 0x0058U:
        case 0x0059U:
        case 0x005DU:
        case 0x005EU:
        case 0x005FU:
            return false;
        default:
            return true;
    }
}

bool vfs_bind(uint16_t reg_hex, uint8_t flags) {
    uint8_t caller_pid = k_getpid();
    if (caller_pid == 0 || !is_reg_hex_allowed(reg_hex)) {
        return false;
    }

    uint8_t sreg = hal_irq_save();
    vfs_node_t *iter = vfs_head;
    while (iter != NULL) {
        if (iter->reg_hex == reg_hex) {
            hal_irq_restore(sreg);
            return false; 
        }
        iter = iter->next;
    }
    uint16_t node_blk = k_alloc_blocks(VFS_NODE_BLOCKS);
    if (node_blk == 0) {
        hal_irq_restore(sreg);
        return false; 
    }

    vfs_node_t *new_vnode = (vfs_node_t *)BLOCK_TO_ADDR(node_blk);
    new_vnode->reg_hex   = reg_hex;
    new_vnode->owner_pid = caller_pid;
    new_vnode->flags     = flags;
    new_vnode->next = vfs_head;
    vfs_head        = new_vnode;

    hal_irq_restore(sreg);
    return true;
}

bool vfs_unbind(uint16_t reg_hex) {
    uint8_t caller_pid = k_getpid();
    uint8_t sreg = hal_irq_save();

    vfs_node_t *prev = NULL;
    vfs_node_t *curr = vfs_head;

    while (curr != NULL) {
        if (curr->reg_hex == reg_hex) {
            if (curr->owner_pid != caller_pid) {
                hal_irq_restore(sreg);
                return false; 
            }

            if (prev == NULL) {
                vfs_head = curr->next;
            } else {
                prev->next = curr->next;
            }
            k_free_blocks(ADDR_TO_BLOCK((uint16_t)curr), VFS_NODE_BLOCKS);
            hal_irq_restore(sreg);
            return true;
        }
        prev = curr;
        curr = curr->next;
    }

    hal_irq_restore(sreg);
    return false;
}

uint8_t vfs_lookup(uint16_t reg_hex) {
    uint8_t sreg = hal_irq_save();

    vfs_node_t *iter = vfs_head;
    while (iter != NULL) {
        if (iter->reg_hex == reg_hex) {
            uint8_t pid = iter->owner_pid;
            hal_irq_restore(sreg);
            return pid;
        }
        iter = iter->next;
    }

    hal_irq_restore(sreg);
    return 0; 
}

bool vfs_request(uint16_t reg_hex, uint16_t cmd, uint16_t arg1, uint16_t arg2) {
    uint8_t driver_pid = vfs_lookup(reg_hex);
    if (driver_pid == 0) {
        return false; 
    }

    uint16_t request_type = cmd;
    if (is_gpio_handle(reg_hex)) {
        if (cmd != VFS_CMD_READ && cmd != VFS_CMD_WRITE && cmd != VFS_CMD_IOCTL) {
            return false;
        }
        request_type = VFS_GPIO_ENCODE(reg_hex, cmd);
    }
    return k_ipc_send(driver_pid, request_type, arg1, arg2);
}

void vfs_unbind_pid(uint8_t pid) {
    uint8_t sreg = hal_irq_save();

    vfs_node_t *prev = NULL;
    vfs_node_t *curr = vfs_head;

    while (curr != NULL) {
        if (curr->owner_pid == pid) {
            vfs_node_t *dead = curr;
            if (prev == NULL) {
                vfs_head = dead->next;
                curr = vfs_head;
            } else {
                prev->next = dead->next;
                curr = dead->next;
            }
            k_free_blocks(ADDR_TO_BLOCK((uint16_t)dead), VFS_NODE_BLOCKS);
        } else {
            prev = curr;
            curr = curr->next;
        }
    }

    hal_irq_restore(sreg);
}

uint8_t vfs_snapshot(vfs_info_t *out_buf, uint8_t max_entries) {
    if (out_buf == NULL || max_entries == 0) {
        return 0;
    }
    uint8_t sreg = hal_irq_save();

    uint8_t count = 0;
    vfs_node_t *iter = vfs_head;
    while (iter != NULL && count < max_entries) {
        out_buf[count].reg_hex   = iter->reg_hex;
        out_buf[count].owner_pid = iter->owner_pid;
        out_buf[count].flags     = iter->flags;
        count++;
        iter = iter->next;
    }

    hal_irq_restore(sreg);
    return count;
}
