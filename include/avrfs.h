/* 
 * File:   avrfs.h
 * Author: Le Khanh Nam
 * Comments: AVR File System for EEPROM Header
 * Revision history: 
 */

// This is a guard condition so that contents of this file are not included
// more than once.  
#ifndef AVRFS_H
#define	AVRFS_H

#include <stdint.h>
#include <stdbool.h>

#ifndef ARCHIVE_ID_AFS_SRV
#define ARCHIVE_ID_AFS_SRV      0x003FU
#endif

#define AFS_FORMAT          0x0301U 
#define AFS_CREATE          0x0302U 
#define AFS_WRITE           0x0303U 
#define AFS_READ            0x0304U 
#define AFS_DELETE          0x0305U 
#define AFS_STAT            0x0306U 

#ifdef	__cplusplus
extern "C" {
#endif /* __cplusplus */

    // TODO If C++ is being used, regular C code needs function names to have C 
    // linkage so the functions can be used by the c code. 

#ifdef	__cplusplus
}
#endif /* __cplusplus */

#endif	/* XC_HEADER_TEMPLATE_H */

