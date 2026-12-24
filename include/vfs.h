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
#ifndef VFS_H
#define	VFS_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "mem.h"

#define VFS_HANDLE_MIN      0x0020U
#define VFS_HANDLE_MAX      0x005FU
/* Stable logical VFS handles; these are not physical register addresses. */
#define HEX_DEV_ADC         0x0026U
#define HEX_DEV_UART        0x002CU
#define HEX_DEV_SPI         0x002DU
#define HEX_DEV_TMPFS_RAM   0x002FU
#define HEX_DEV_PORTD       0x0032U
#define HEX_DEV_PORTC       0x0035U
#define HEX_DEV_PORTB       0x0038U
#define HEX_DEV_PORTA       0x003BU
#define HEX_DEV_EEPROM      0x003FU
#define HEX_DEV_I2C         0x0056U
#define HEX_DEV_PORTE       0x0042U
#define HEX_DEV_PORTF       0x0043U
#define HEX_DEV_PORTG       0x0044U
#define HEX_DEV_PORTH       0x0045U
#define HEX_DEV_PORTJ       0x0046U
#define HEX_DEV_PORTK       0x0047U
#define HEX_DEV_PORTL       0x0048U

// M� l?nh chu?n g?i qua IPC t?i ti?n tr�nh Driver gi? m� Hex
#define VFS_CMD_OPEN        0x0101U
#define VFS_CMD_READ        0x0102U
#define VFS_CMD_WRITE       0x0103U
#define VFS_CMD_IOCTL       0x0104U
#define VFS_CMD_CLOSE       0x0105U
#define VFS_CMD_REPLY       0x01FFU

/* GPIO requests use arg1 as an 8-bit pin mask; WRITE uses arg2 as the level. */
#define VFS_GPIO_PIN(pin)          (1U << (pin))
#define VFS_GPIO_ROUTE_FLAG       0x8000U
#define VFS_GPIO_ENCODE(handle, cmd) \
    (VFS_GPIO_ROUTE_FLAG | (((handle) & 0x007FU) << 4) | ((cmd) & 0x000FU))
#define VFS_GPIO_IS_ROUTED(type)  (((type) & VFS_GPIO_ROUTE_FLAG) != 0)
#define VFS_GPIO_HANDLE(type)     (((type) >> 4) & 0x007FU)
#define VFS_GPIO_COMMAND(type)    ((type) & 0x000FU)

// C?u tr�c Vnode ??ng trong SRAM (?�ng 6 Bytes = 3 � nh? 2-byte)
typedef struct vfs_node {
    struct vfs_node *next;      // 2B (� 1): Tr? t?i n�t VFS k? ti?p
    uint16_t         reg_hex;   // Stable logical hardware-device handle
    uint8_t          owner_pid; // 1B (N?a � 3): PID c?a ti?n tr�nh Driver s? h?u
    uint8_t          flags;     // 1B (N?a � 3): Quy?n truy c?p (0x01 = Read-Only, 0x02 = Shared)
} vfs_node_t;

typedef struct {
    uint16_t reg_hex;   // M� Hex thanh ghi (VD: 0x002C, 0x0038)
    uint8_t  owner_pid; // PID ?ang s? h?u
    uint8_t  flags;     // C? truy c?p
} vfs_info_t;

#define VFS_NODE_BLOCKS     BYTES_TO_BLOCKS(sizeof(vfs_node_t)) // 3 � 2-byte (6 Bytes)

bool vfs_bind(uint16_t reg_hex, uint8_t flags);
bool vfs_unbind(uint16_t reg_hex);
uint8_t vfs_lookup(uint16_t reg_hex);
bool vfs_request(uint16_t reg_hex, uint16_t cmd, uint16_t arg1, uint16_t arg2);
void vfs_unbind_pid(uint8_t pid);
uint8_t vfs_snapshot(vfs_info_t *out_buf, uint8_t max_entries);

#ifdef	__cplusplus
extern "C" {
#endif /* __cplusplus */

    // TODO If C++ is being used, regular C code needs function names to have C 
    // linkage so the functions can be used by the c code. 

#ifdef	__cplusplus
}
#endif /* __cplusplus */

#endif	/* XC_HEADER_TEMPLATE_H */

