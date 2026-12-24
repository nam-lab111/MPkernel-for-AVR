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
#ifndef BASICIPC_H
#define	BASICIPC_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "mem.h"

typedef struct {
    uint8_t  sender_pid;    // 1B: PID ng??i g?i (Kernel t? x�c th?c)
    uint8_t  target_pid;    // 1B: PID ng??i nh?n
    uint16_t type;          // 2B: M� l?nh (VD: READ, WRITE, IRQ, ACK...)
    uint16_t arg1;          // 2B: Tham s? 1 (D? li?u ho?c ??a ch? Hex)
    uint16_t arg2;          // 2B: Tham s? 2 (?? d�i ho?c Ch? s? � nh? 2-byte)
} ipc_msg_t;

// N�t h�ng ??i tin nh?n ??ng trong SRAM (10 Bytes = 5 � nh? 2-byte)
typedef struct ipc_node {
    struct ipc_node *next;  // 2B: Tr? t?i tin nh?n k? ti?p trong h?p th?
    ipc_msg_t        msg;   // 8B: N?i dung g�i tin
} ipc_node_t;

#define IPC_NODE_BLOCKS     BYTES_TO_BLOCKS(sizeof(ipc_node_t)) 
bool k_ipc_send(uint8_t target_pid, uint16_t type, uint16_t arg1, uint16_t arg2);
void k_ipc_recv(ipc_msg_t *out_msg);
bool k_ipc_poll(ipc_msg_t *out_msg);
bool k_ipc_recv_from(uint8_t sender_pid, uint16_t type, ipc_msg_t *out_msg);
void k_ipc_purge_pid(uint8_t pid);

#ifdef	__cplusplus
extern "C" {
#endif /* __cplusplus */

    // TODO If C++ is being used, regular C code needs function names to have C 
    // linkage so the functions can be used by the c code. 

#ifdef	__cplusplus
}
#endif /* __cplusplus */

#endif	/* XC_HEADER_TEMPLATE_H */

