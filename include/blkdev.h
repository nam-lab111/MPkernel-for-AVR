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
#ifndef BLKDEV_H
#define	BLKDEV_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "vfs.h"
#include "basicipc.h"
#include "sem.h"

#define HEX_BLK_I2C_EEPROM      0x0056U // Logical I2C block-device handle
#define HEX_BLK_SPI_FLASH       0x002DU // Driver SPI Flash ngo�i
#define BLK_CMD_PROBE           0x0101U // Reply: arg1 = Dung l??ng KB (4..512), arg2 = 512 (blks/KB)
#define BLK_CMD_READ_BLK        0x0102U // Req: arg1=blk_lo16, arg2=blk_hi16 -> Reply: arg1=1, arg2=Data16
#define BLK_CMD_WRITE_BASE      0x0200U // Req: type=(0x0200 | blk_hi8), arg1=blk_lo16, arg2=Data16

static inline uint32_t blkdev_probe(uint16_t dev_hex, k_sem_t *bus_lock) {
    if (bus_lock) k_sem_wait(bus_lock);
    uint32_t total_blocks = 0;
    if (vfs_request(dev_hex, BLK_CMD_PROBE, 0, 0)) {
        ipc_msg_t rep;
        k_ipc_recv(&rep);
        if (rep.arg1 > 0) {
            total_blocks = (uint32_t)rep.arg1 * (uint32_t)rep.arg2;
        }
    }
    if (bus_lock) k_sem_post(bus_lock);
    return total_blocks;
}

static inline bool blkdev_read(uint16_t dev_hex, k_sem_t *bus_lock, uint32_t blk_idx, uint16_t *out_val) {
    if (bus_lock) k_sem_wait(bus_lock);
    bool ok = false;
    uint16_t lo = (uint16_t)(blk_idx & 0xFFFFUL);
    uint16_t hi = (uint16_t)(blk_idx >> 16);
    if (vfs_request(dev_hex, BLK_CMD_READ_BLK, lo, hi)) {
        ipc_msg_t rep;
        k_ipc_recv(&rep);
        if (rep.arg1 == 1) {
            *out_val = rep.arg2;
            ok = true;
        }
    }
    if (bus_lock) k_sem_post(bus_lock);
    return ok;
}

static inline bool blkdev_write(uint16_t dev_hex, k_sem_t *bus_lock, uint32_t blk_idx, uint16_t val) {
    if (bus_lock) k_sem_wait(bus_lock);
    bool ok = false;
    uint16_t cmd_with_bank = BLK_CMD_WRITE_BASE | (uint8_t)(blk_idx >> 16);
    uint16_t lo            = (uint16_t)(blk_idx & 0xFFFFUL);
    if (vfs_request(dev_hex, cmd_with_bank, lo, val)) {
        ipc_msg_t rep;
        k_ipc_recv(&rep);
        ok = (rep.arg1 == 1);
    }
    if (bus_lock) k_sem_post(bus_lock);
    return ok;
}

#ifdef	__cplusplus
extern "C" {
#endif /* __cplusplus */

    // TODO If C++ is being used, regular C code needs function names to have C 
    // linkage so the functions can be used by the c code. 

#ifdef	__cplusplus
}
#endif /* __cplusplus */

#endif	/* XC_HEADER_TEMPLATE_H */

