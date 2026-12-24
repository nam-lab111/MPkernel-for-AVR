/*
 * File:   microkernelipc.c
 * Author: lknam
 *
 * Created on Ng�y 09 th�ng 12 n?m 2026, 21:29
 */


#include "basicipc.h"
#include "sched.h"
#include "hal_avr.h"

static ipc_node_t * volatile ipc_queue_head = NULL;

static PCB_t *find_pcb_by_pid(uint8_t pid) {
    if (current_proc == NULL) return NULL;
    PCB_t *iter = current_proc;
    do {
        if (iter->pid == pid && iter->state != PROC_ZOMBIE) {
            return iter;
        }
        iter = iter->next;
    } while (iter != current_proc);
    return NULL;
}

bool k_ipc_send(uint8_t target_pid, uint16_t type, uint16_t arg1, uint16_t arg2) {
    uint8_t sreg = hal_irq_save();
    PCB_t *target_pcb = find_pcb_by_pid(target_pid);
    if (target_pcb == NULL) {
        hal_irq_restore(sreg);
        return false; 
    }
    uint16_t node_blk = k_alloc_blocks(IPC_NODE_BLOCKS);
    if (node_blk == 0) {
        hal_irq_restore(sreg);
        return false; 
    }

    ipc_node_t *new_node = (ipc_node_t *)BLOCK_TO_ADDR(node_blk);
    new_node->next           = NULL;
    new_node->msg.sender_pid = k_getpid(); 
    new_node->msg.target_pid = target_pid;
    new_node->msg.type       = type;
    new_node->msg.arg1       = arg1;
    new_node->msg.arg2       = arg2;
    if (ipc_queue_head == NULL) {
        ipc_queue_head = new_node;
    } else {
        ipc_node_t *tail = ipc_queue_head;
        while (tail->next != NULL) {
            tail = tail->next;
        }
        tail->next = new_node;
    }

    if (target_pcb->state == PROC_BLOCKED) {
        target_pcb->state = PROC_READY;
    }

    hal_irq_restore(sreg);
    return true;
}

bool k_ipc_poll(ipc_msg_t *out_msg) {
    if (out_msg == NULL || current_proc == NULL) return false;

    uint8_t my_pid = current_proc->pid;
    uint8_t sreg = hal_irq_save();

    ipc_node_t *prev = NULL;
    ipc_node_t *curr = ipc_queue_head;

    while (curr != NULL) {
        if (curr->msg.target_pid == my_pid) {
            *out_msg = curr->msg;
            if (prev == NULL) {
                ipc_queue_head = curr->next;
            } else {
                prev->next = curr->next;
            }
            uint16_t freed_blk = ADDR_TO_BLOCK((uint16_t)curr);
            k_free_blocks(freed_blk, IPC_NODE_BLOCKS);

            hal_irq_restore(sreg);
            return true;
        }
        prev = curr;
        curr = curr->next;
    }

    hal_irq_restore(sreg);
    return false;
}

static bool ipc_poll_match(uint8_t sender_pid, uint16_t type, ipc_msg_t *out_msg) {
    if (out_msg == NULL || current_proc == NULL) return false;

    uint8_t my_pid = current_proc->pid;
    uint8_t sreg = hal_irq_save();
    ipc_node_t *prev = NULL;
    ipc_node_t *curr = ipc_queue_head;

    while (curr != NULL) {
        if (curr->msg.target_pid == my_pid &&
            curr->msg.sender_pid == sender_pid &&
            curr->msg.type == type) {
            *out_msg = curr->msg;
            if (prev == NULL) {
                ipc_queue_head = curr->next;
            } else {
                prev->next = curr->next;
            }
            k_free_blocks(ADDR_TO_BLOCK((uint16_t)curr), IPC_NODE_BLOCKS);
            hal_irq_restore(sreg);
            return true;
        }
        prev = curr;
        curr = curr->next;
    }

    hal_irq_restore(sreg);
    return false;
}

bool k_ipc_recv_from(uint8_t sender_pid, uint16_t type, ipc_msg_t *out_msg) {
    if (out_msg == NULL || current_proc == NULL) return false;

    while (!ipc_poll_match(sender_pid, type, out_msg)) {
        hal_irq_disable();
        if (!ipc_poll_match(sender_pid, type, out_msg)) {
            current_proc->state = PROC_BLOCKED;
            hal_irq_enable();
            k_yield();
        } else {
            hal_irq_enable();
            return true;
        }
    }
    return true;
}

void k_ipc_recv(ipc_msg_t *out_msg) {
    while (!k_ipc_poll(out_msg)) {
        hal_irq_disable();
        // Ki?m tra l?i m?t l?n n?a trong v�ng c?m ng?t ?? tr�nh Race Condition
        if (!k_ipc_poll(out_msg)) {
            current_proc->state = PROC_BLOCKED; // Chuy?n sang ng? ch? IPC
            hal_irq_enable();
            k_yield(); // Nh??ng CPU ngay l?p t?c cho ti?n tr�nh kh�c ch?y
        } else {
            hal_irq_enable();
            return;
        }
    }
}

void k_ipc_purge_pid(uint8_t pid) {
    uint8_t sreg = hal_irq_save();

    ipc_node_t *prev = NULL;
    ipc_node_t *curr = ipc_queue_head;

    while (curr != NULL) {
        if (curr->msg.target_pid == pid) {
            ipc_node_t *dead = curr;
            if (prev == NULL) {
                ipc_queue_head = dead->next;
                curr = ipc_queue_head;
            } else {
                prev->next = dead->next;
                curr = dead->next;
            }
            k_free_blocks(ADDR_TO_BLOCK((uint16_t)dead), IPC_NODE_BLOCKS);
        } else {
            prev = curr;
            curr = curr->next;
        }
    }

    hal_irq_restore(sreg);
}
