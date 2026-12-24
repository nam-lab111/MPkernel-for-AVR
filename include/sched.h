/* Microchip Technology Inc. and its subsidiaries.  You may use this software 
 * and any derivatives exclusively with Microchip products. 
 * 
 * THIS SOFTWARE IS SUPPLIED BY MICROCHIP "AS IS".  NO WARRANTIES, WHETHER 
 * EXPRESS, IMPLIED OR STATUTORY, APPLY TO THIS SOFTWARE, INCLUDING ANY IMPLIED 
 * WARRANTIES OF NON-INFRINGEMENT, MERCHANTABILITY, AND FITNESS FOR A 
 * PARTICULAR PURPOSE, OR ITS INTERACTION WITH MICROCHIP PRODUCTS, COMBINATION 
 * WITH ANY OTHER PRODUCTS, OR USE IN ANY APPLICATION. 
 *
 * IN NO EVENT WILL MICROCHIP BE LIABLE FOR ANY INDIRECT, SPECIAL, PUNITIVE, 
 * INCIDENTAL OR CONSEQUENTIAL LOSS, DAMAGE, COST OR EXPENSE OF ANY KIND 
 * WHATSOEVER RELATED TO THE SOFTWARE, HOWEVER CAUSED, EVEN IF MICROCHIP HAS 
 * BEEN ADVISED OF THE POSSIBILITY OR THE DAMAGES ARE FORESEEABLE.  TO THE 
 * FULLEST EXTENT ALLOWED BY LAW, MICROCHIP'S TOTAL LIABILITY ON ALL CLAIMS 
 * IN ANY WAY RELATED TO THIS SOFTWARE WILL NOT EXCEED THE AMOUNT OF FEES, IF 
 * ANY, THAT YOU HAVE PAID DIRECTLY TO MICROCHIP FOR THIS SOFTWARE.
 *
 * MICROCHIP PROVIDES THIS SOFTWARE CONDITIONALLY UPON YOUR ACCEPTANCE OF THESE 
 * TERMS. 
 */

/* 
 * File:   
 * Author: 
 * Comments:
 * Revision history: 
 */

// This is a guard condition so that contents of this file are not included
// more than once.  
#ifndef XC_HEADER_TEMPLATE_H
#define	XC_HEADER_TEMPLATE_H

#include <stdint.h>
#include <stdbool.h>
#include "mem.h"

#define TIME_SLICE_TICKS    5U      // M?i ti?n tr�nh ch?y 5 ticks (~10ms) tr??c khi nh??ng CPU
#define PCB_BLOCKS          6U      // M?i PCB_t t?n ?�ng 12 Bytes = 6 � nh? 2-byte
#define MIN_STACK_BLOCKS    32U     // T?i thi?u 64 Bytes (32 �) ?? ch?a 35B ng? c?nh ng?t AVR

typedef enum {
    PROC_READY    = 1,  // S?n s�ng ch?y trong v�ng Round-Robin
    PROC_RUNNING  = 2,  // ?ang chi?m gi? CPU
    PROC_SLEEPING = 3,  // ?ang ng? ch? h?t th?i gian (k_sleep)
    PROC_ZOMBIE   = 4,  // ?� k?t th�c, ch? thu h?i � nh? 2-byte
    PROC_BLOCKED  = 5   // ?ang kh�a ch? tin nh?n IPC / S? ki?n ph?n c?ng
} proc_state_t;


typedef struct pcb {
    uint8_t      *sp;               // 2B (� 1): Con tr? Stack hi?n t?i
    struct pcb   *next;             // 2B (� 2): Con tr? v�ng tr�n Round-Robin
    uint16_t      pcb_block;        // 2B (� 3): Ch? s? � b?t ??u c?a ch�nh PCB n�y
    uint16_t      stack_start_blk;  // 2B (� 4): Ch? s? � b?t ??u v�ng Stack c?a ti?n tr�nh
    uint16_t      stack_blocks;     // 2B (� 5): T?ng s? � 2-byte c?p cho Stack
    uint8_t       pid;              // 1B (N?a � 6): ID ti?n tr�nh (0 = idle, 1..255 = User)
    uint8_t       state;            // 1B (N?a � 6): Tr?ng th�i proc_state_t
    uint16_t      sleep_ticks;      // 2B (� 7 -> m? r?ng th�nh 14B = 7 �)
} PCB_t;

typedef struct {
    uint8_t  pid;           // ID ti?n tr�nh
    uint8_t  state;         // Tr?ng th�i (READY, RUNNING, SLEEPING, BLOCKED)
    uint16_t start_block;   // � nh? 2-byte b?t ??u tr�n SRAM
    uint16_t total_blocks;  // T?ng s? � 2-byte ?ang chi?m (PCB + Stack)
} proc_info_t;

#undef  PCB_BLOCKS
#define PCB_BLOCKS  BYTES_TO_BLOCKS(sizeof(PCB_t))
extern PCB_t * volatile current_proc;
void k_sched_init(void);
void k_sched_start(void) __attribute__((noreturn));
uint8_t k_fork(void (*entry)(void), uint16_t stack_bytes);
void k_yield(void);
void k_sleep(uint16_t ticks);
void k_exit(void) __attribute__((noreturn));
uint8_t k_getpid(void);
bool k_kill(uint8_t target_pid);
uint32_t k_get_ticks(void);
uint8_t k_proc_snapshot(proc_info_t *out_buf, uint8_t max_entries);
extern void k_puts_P(const char *s);
extern void k_put_num(uint16_t num);


#ifdef	__cplusplus
extern "C" {
#endif /* __cplusplus */

    // TODO If C++ is being used, regular C code needs function names to have C 
    // linkage so the functions can be used by the c code. 

#ifdef	__cplusplus
}
#endif /* __cplusplus */

#endif	/* XC_HEADER_TEMPLATE_H */

