/* 
 * File:   vm.h
 * Author: Le Khanh Nam
 * Comments: Virtual Machine Header
 * Revision history: 
 */

// This is a guard condition so that contents of this file are not included
// more than once.  
#ifndef VM_H
#define	VM_H

#include <stdint.h>
#include <stdbool.h>

#define ARCHIVE_ID_VM_SRV       0x0102U
#define HEX_DEV_VM              0x0040U 
#define VM_CMD_EXEC_FILE        0x0401U 
#define VM_OP_HALT              0x00U   
#define VM_OP_LOAD_R0           0x01U   
#define VM_OP_LOAD_R1           0x02U  
#define VM_OP_ADD_R0            0x03U   
#define VM_OP_SUB_R0            0x04U   
#define VM_OP_SHL_R0            0x05U   
#define VM_OP_XOR_R0            0x06U  
#define VM_OP_VFS_IOCTL         0x07U   
#define VM_OP_VFS_WRITE         0x08U   
#define VM_OP_SLEEP             0x09U   
#define VM_OP_JMP               0x0AU   
#define VM_OP_JNZ               0x0BU   
#define VM_OP_JZ                0x0CU   
#define VM_OP_PRINT_R0          0x0DU   
#define VM_INS(opcode, imm8)    ((uint16_t)(((uint16_t)(imm8) << 8) | ((uint8_t)(opcode))))


#ifdef	__cplusplus
extern "C" {
#endif /* __cplusplus */

    // TODO If C++ is being used, regular C code needs function names to have C 
    // linkage so the functions can be used by the c code. 

#ifdef	__cplusplus
}
#endif /* __cplusplus */

#endif	/* XC_HEADER_TEMPLATE_H */

