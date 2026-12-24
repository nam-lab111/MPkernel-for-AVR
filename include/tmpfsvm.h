/* 
 * File:   tmpfsvm.h
 * Author: Le Khanh Nam
 * Comments: Temporary filesystem virtual machine header
 * Revision history: 
 */

// This is a guard condition so that contents of this file are not included
// more than once.  
#ifndef TMPFSVM_H
#define	TMPFSVM_H

#include <stdint.h>
#include <stdbool.h>

#define SPI_RAM_CMD_READ    0x03U
#define SPI_RAM_CMD_WRITE   0x02U
#define SPI_RAM_CMD_WRMR    0x01U 
#define TMPFS_MAGIC_BYTE    0xA5U
#define VM_OP_NOP           0x00U 
#define VM_OP_VFS_IOCTL     0x01U 
#define VM_OP_SLEEP         0x02U
#define VM_OP_JMP           0x03U 
#define VM_OP_EXIT          0xFFU 
void srv_tmpfs_ramdisk(void);

#ifdef	__cplusplus
extern "C" {
#endif /* __cplusplus */

    // TODO If C++ is being used, regular C code needs function names to have C 
    // linkage so the functions can be used by the c code. 

#ifdef	__cplusplus
}
#endif /* __cplusplus */

#endif	/* XC_HEADER_TEMPLATE_H */

