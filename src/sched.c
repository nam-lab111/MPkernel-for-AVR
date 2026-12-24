/*
 * File:   sched.c
 * Author: lknam
 *
 * Created on Ng�y 09 th�ng 12 n?m 2026, 21:15
 */


#include "sched.h"
#include <stddef.h>
#include "hal_avr.h"
#include "basicipc.h"
#include "vfs.h"

PCB_t * volatile current_proc = NULL;

static uint8_t next_pid_counter = 1;
static volatile uint8_t quantum_counter = TIME_SLICE_TICKS;
static volatile uint32_t system_ticks = 0;
#define KERNEL_SCHED_STACK_BYTES 128U
static uint8_t kernel_sched_stack[KERNEL_SCHED_STACK_BYTES] __attribute__((used));

static void unix_idle_process(void) {
    while (1) {
        asm("nop");
    }
}
static void process_exit_trampoline(void) {
    k_exit();
}
static void push_avr_return_address(uint8_t **stack_top, void (*entry)(void)) {
    uint32_t addr = (uint32_t)(uintptr_t)entry;

    for (uint8_t i = 0; i < HAL_PC_BYTES; i++) {
        *(*stack_top)-- = (uint8_t)(addr >> (8U * i));
    }
}

static uint8_t *init_avr_stack(uint8_t *stack_top, void (*entry)(void)) {
    push_avr_return_address(&stack_top, process_exit_trampoline);
    push_avr_return_address(&stack_top, entry);
    *stack_top-- = 0x00; 
    *stack_top-- = 0x80; 
    *stack_top-- = 0x00; 
    for (uint8_t r = 2; r <= 31; r++) {
        *stack_top-- = 0x00;
    }

    return stack_top; 
}

uint8_t k_fork(void (*entry)(void), uint16_t stack_bytes) {
    uint16_t req_stack_blks = BYTES_TO_BLOCKS(stack_bytes);
    if (req_stack_blks < MIN_STACK_BLOCKS) {
        req_stack_blks = MIN_STACK_BLOCKS;
    }
    uint8_t sreg = hal_irq_save();
    uint16_t pcb_blk = k_alloc_blocks(PCB_BLOCKS);
    if (pcb_blk == 0) {
        hal_irq_restore(sreg);
        return 0; 
    }
    uint16_t stk_blk = k_alloc_blocks(req_stack_blks);
    if (stk_blk == 0) {
        k_free_blocks(pcb_blk, PCB_BLOCKS);
        hal_irq_restore(sreg);
        return 0;
    }
    PCB_t *new_proc = (PCB_t *)BLOCK_TO_ADDR(pcb_blk);
    new_proc->pcb_block       = pcb_blk;
    new_proc->stack_start_blk = stk_blk;
    new_proc->stack_blocks    = req_stack_blks;
    new_proc->state           = PROC_READY;
    new_proc->sleep_ticks     = 0;
    uint16_t stack_top_addr = BLOCK_TO_ADDR(stk_blk + req_stack_blks) - 1U;
    new_proc->sp = init_avr_stack((uint8_t *)stack_top_addr, entry);
    if (current_proc == NULL) {
        new_proc->pid  = 0; 
        new_proc->next = new_proc;
        current_proc   = new_proc;
    } else {
        new_proc->pid      = next_pid_counter++;
        if (next_pid_counter == 0) next_pid_counter = 1; 
        new_proc->next     = current_proc->next;
        current_proc->next = new_proc;
    }

    uint8_t assigned_pid = new_proc->pid;
    hal_irq_restore(sreg);
    return assigned_pid;
}

static void __attribute__((noinline, used)) unix_schedule_next(void) {
    if (current_proc == NULL) return;
    uint16_t curr_sp_addr  = (uint16_t)current_proc->sp;
    uint16_t min_safe_addr = BLOCK_TO_ADDR(current_proc->stack_start_blk);
    if (curr_sp_addr < min_safe_addr) {
        current_proc->state = PROC_ZOMBIE;
    }

    PCB_t *prev = current_proc;
    PCB_t *curr = current_proc->next;
    while (curr != current_proc) {
        if (curr->state == PROC_ZOMBIE && curr->pid != 0) {
            PCB_t *dead = curr;
            prev->next = dead->next; 
            curr = dead->next;
            k_ipc_purge_pid(dead->pid);
            vfs_unbind_pid(dead->pid);
            k_free_blocks(dead->stack_start_blk, dead->stack_blocks);
            k_free_blocks(dead->pcb_block, PCB_BLOCKS);
        } else {
            prev = curr;
            curr = curr->next;
        }
    }

    if (current_proc->state == PROC_RUNNING) {
        current_proc->state = PROC_READY;
    }

    PCB_t *candidate = current_proc->next;
    PCB_t *chosen = NULL;
    PCB_t *scan = candidate;
    do {
        if (scan->pid != 0 && scan->state == PROC_READY) {
            chosen = scan;
            break;
        }
        scan = scan->next;
    } while (scan != candidate);

    if (chosen == NULL) {
        scan = candidate;
        do {
            if (scan->state == PROC_READY) {
                chosen = scan;
                break;
            }
            scan = scan->next;
        } while (scan != candidate);
    }

    if (chosen != NULL) {
        current_proc = chosen;
    }
    current_proc->state = PROC_RUNNING;
    quantum_counter = TIME_SLICE_TICKS;
}

#define SAVE_CONTEXT() \
    asm volatile ( \
        "push r0 \n\t" \
        "in r0, __SREG__ \n\t" \
        "cli \n\t" \
        "push r0 \n\t" \
        "push r1 \n\t" \
        "clr r1 \n\t" \
        "push r2 \n\t" "push r3 \n\t" "push r4 \n\t" "push r5 \n\t" \
        "push r6 \n\t" "push r7 \n\t" "push r8 \n\t" "push r9 \n\t" \
        "push r10 \n\t" "push r11 \n\t" "push r12 \n\t" "push r13 \n\t" \
        "push r14 \n\t" "push r15 \n\t" "push r16 \n\t" "push r17 \n\t" \
        "push r18 \n\t" "push r19 \n\t" "push r20 \n\t" "push r21 \n\t" \
        "push r22 \n\t" "push r23 \n\t" "push r24 \n\t" "push r25 \n\t" \
        "push r26 \n\t" "push r27 \n\t" "push r28 \n\t" "push r29 \n\t" \
        "push r30 \n\t" "push r31 \n\t" \
        "lds r26, current_proc \n\t" \
        "lds r27, current_proc+1 \n\t" \
        "in r0, __SP_L__ \n\t" \
        "st X+, r0 \n\t" \
        "in r0, __SP_H__ \n\t" \
        "st X, r0 \n\t" \
    )

#define RESTORE_CONTEXT() \
    asm volatile ( \
        "lds r26, current_proc \n\t" \
        "lds r27, current_proc+1 \n\t" \
        "ld r0, X+ \n\t" \
        "out __SP_L__, r0 \n\t" \
        "ld r0, X \n\t" \
        "out __SP_H__, r0 \n\t" \
        "pop r31 \n\t" "pop r30 \n\t" "pop r29 \n\t" "pop r28 \n\t" \
        "pop r27 \n\t" "pop r26 \n\t" "pop r25 \n\t" "pop r24 \n\t" \
        "pop r23 \n\t" "pop r22 \n\t" "pop r21 \n\t" "pop r20 \n\t" \
        "pop r19 \n\t" "pop r18 \n\t" "pop r17 \n\t" "pop r16 \n\t" \
        "pop r15 \n\t" "pop r14 \n\t" "pop r13 \n\t" "pop r12 \n\t" \
        "pop r11 \n\t" "pop r10 \n\t" "pop r9 \n\t" "pop r8 \n\t" \
        "pop r7 \n\t" "pop r6 \n\t" "pop r5 \n\t" "pop r4 \n\t" \
        "pop r3 \n\t" "pop r2 \n\t" \
        "pop r1 \n\t" \
        "pop r0 \n\t" \
        "out __SREG__, r0 \n\t" \
        "pop r0 \n\t" \
        "reti \n\t" \
    )


void __attribute__((signal, naked, used)) HAL_SYSTICK_VECTOR(void) {
    SAVE_CONTEXT();
    asm volatile (
        "ldi r26, lo8(kernel_sched_stack + %0 - 1) \n\t"
        "ldi r27, hi8(kernel_sched_stack + %0 - 1) \n\t"
        "out __SP_H__, r27 \n\t"
        "out __SP_L__, r26 \n\t"
        :
        : "n" (KERNEL_SCHED_STACK_BYTES)
        : "r26", "r27", "memory"
    );
    system_ticks++;
    if (current_proc != NULL) {
        PCB_t *iter = current_proc;
        do {
            if (iter->state == PROC_SLEEPING && iter->sleep_ticks > 0) {
                iter->sleep_ticks--;
                if (iter->sleep_ticks == 0) {
                    iter->state = PROC_READY;
                }
            }
            iter = iter->next;
        } while (iter != current_proc);
    }

    if (quantum_counter > 0) {
        quantum_counter--;
    }

    if (quantum_counter == 0 || current_proc->pid == 0 || current_proc->state != PROC_RUNNING) {
        unix_schedule_next();
    }

    RESTORE_CONTEXT();
}

void k_yield(void) {
    hal_irq_disable();
    quantum_counter = 0;
    HAL_SYSTICK_COUNTER = 0xFF;
    hal_irq_enable();
    while (quantum_counter == 0); 
}

void k_sleep(uint16_t ticks) {
    if (ticks == 0) {
        k_yield();
        return;
    }
    hal_irq_disable();
    current_proc->sleep_ticks = ticks;
    current_proc->state = PROC_SLEEPING;
    hal_irq_enable();
    k_yield();
}

void k_exit(void) {
    hal_irq_disable();
    current_proc->state = PROC_ZOMBIE;
    hal_irq_enable();
    k_yield();
    while (1); 
}

uint8_t k_getpid(void) {
    return (current_proc != NULL) ? current_proc->pid : 0;
}

void k_sched_init(void) {
    k_fork(unix_idle_process, 64);
    HAL_SYSTICK_COUNTER = 0;
    hal_systick_init();
}

bool k_kill(uint8_t target_pid) {
    if (target_pid <= 1 || current_proc == NULL) {
        return false;
    }
    if (target_pid == current_proc->pid) {
        k_exit();
    }

    uint8_t sreg = hal_irq_save();

    PCB_t *iter = current_proc->next;
    while (iter != current_proc) {
        if (iter->pid == target_pid && iter->state != PROC_ZOMBIE) {
            iter->state = PROC_ZOMBIE;
            hal_irq_restore(sreg);
            return true;
        }
        iter = iter->next;
    }

    hal_irq_restore(sreg);
    return false; // Kh�ng t�m th?y PID
}

uint32_t k_get_ticks(void) {
    uint8_t sreg = hal_irq_save();
    uint32_t ticks = system_ticks;
    hal_irq_restore(sreg);
    return ticks;
}

uint8_t k_proc_snapshot(proc_info_t *out_buf, uint8_t max_entries) {
    if (out_buf == NULL || max_entries == 0 || current_proc == NULL) {
        return 0;
    }

    uint8_t sreg = hal_irq_save();

    uint8_t count = 0;
    PCB_t *iter = current_proc;
    do {
        if (iter->state != PROC_ZOMBIE && count < max_entries) {
            out_buf[count].pid          = iter->pid;
            out_buf[count].state        = iter->state;
            out_buf[count].start_block  = iter->pcb_block;
            out_buf[count].total_blocks = PCB_BLOCKS + iter->stack_blocks;
            count++;
        }
        iter = iter->next;
    } while (iter != current_proc && count < max_entries);

    hal_irq_restore(sreg);
    return count;
}


void __attribute__((noreturn)) k_sched_start(void) {
    unix_schedule_next();
    RESTORE_CONTEXT();
    while (1);
}


