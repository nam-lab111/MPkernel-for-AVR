/*
 * File:   sem.c
 * Author: lknam
 *
 * Created on Ng�y 10 th�ng 12 n?m 2026, 20:21
 */


#include "hal_avr.h"
#include "sem.h"
#include "sched.h"
#include <stddef.h>

void k_sem_init(k_sem_t *sem, int8_t initial_count) {
    if (sem == NULL) return;
    uint8_t sreg = hal_irq_save();
    sem->count     = initial_count;
    sem->owner_pid = 0;
    sem->wait_mask = 0;
    hal_irq_restore(sreg);
}

bool k_sem_trywait(k_sem_t *sem) {
    if (sem == NULL) return false;
    uint8_t sreg = hal_irq_save();

    if (sem->count > 0) {
        sem->count--;
        if (sem->count == 0 && current_proc != NULL) {
            sem->owner_pid = current_proc->pid;
        }
        hal_irq_restore(sreg);
        return true;
    }

    hal_irq_restore(sreg);
    return false;
}

void k_sem_wait(k_sem_t *sem) {
    if (sem == NULL || current_proc == NULL) return;

    uint8_t sreg = hal_irq_save();

    if (sem->count > 0) {
        sem->count--;
        if (sem->count == 0) {
            sem->owner_pid = current_proc->pid;
        }
        hal_irq_restore(sreg);
        return;
    }
    
    uint8_t my_pid = current_proc->pid;
    if (my_pid < 16U) {
        sem->wait_mask |= (1U << my_pid);
    }
    current_proc->state = PROC_BLOCKED;

    hal_irq_restore(sreg);
    k_yield();
}

void k_sem_post(k_sem_t *sem) {
    if (sem == NULL) return;
    uint8_t sreg = hal_irq_save();
    if (sem->wait_mask != 0 && current_proc != NULL) {
        PCB_t *iter = current_proc->next;
        while (iter != current_proc) {
            uint8_t pid = iter->pid;
            if (pid < 16U && (sem->wait_mask & (1U << pid))) {
                sem->wait_mask &= ~(1U << pid);
                iter->state    = PROC_READY;
                sem->owner_pid = pid;
                hal_irq_restore(sreg);
                return;
            }
            iter = iter->next;
        }
    }
    sem->count++;
    sem->owner_pid = 0;

    hal_irq_restore(sreg);
}
