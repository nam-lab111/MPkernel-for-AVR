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
#ifndef RAMDISK_H
#define	RAMDISK_H

#include <stdint.h>
#include <stdbool.h>
#include <avr/pgmspace.h>

#define BOOT_ARCHIVE_MAGIC      0xB007U

// M� d?ch v? chu?n trong boot_archive
#define ARCHIVE_ID_INIT         0x0001U // Ti?n tr�nh kh?i t?o g?c (PID 1 - B?t bu?c)
#define ARCHIVE_ID_TMPFS_SRV    0x002FU // Ramdisk tmpfs SPI SRAM (4KB - 64KB) + VM
#define ARCHIVE_ID_GPIO_DRV     0x0038U // Driver PORTB
#define ARCHIVE_ID_MONITOR      0x0101U // Ti?n tr�nh gi�m s�t t�i nguy�n
#define ARCHIVE_ID_SHELL        0x0103U

typedef struct {
    uint16_t service_id;       // 2B: M� d?ch v? / M� Hex
    void (*entry_point)(void); // Function pointer; size depends on the AVR ABI
    uint16_t stack_bytes;      // 2B: K�ch th??c Stack y�u c?u (Bytes)
} archive_entry_t;

typedef struct {
    uint16_t magic;                 // 2B: 0xB007
    uint16_t count;                 // 2B: S? l??ng d?ch v?
    const archive_entry_t *entries; // 2B: Con tr? m?ng m?c l?c tr�n Flash
} boot_archive_t;

static inline void (*vostok_read_entry_point(const archive_entry_t *entry))(void) {
    void (*entry_fn)(void);
    memcpy_P(&entry_fn, &entry->entry_point, sizeof(entry_fn));
    return entry_fn;
}

void vostok_auto_register(uint16_t id, void (*entry_fn)(void), uint16_t stack_sz);
uint8_t vostok_get_service_count(void);
const archive_entry_t *vostok_get_service_at(uint8_t index);

extern const archive_entry_t __start_apps[];
extern const archive_entry_t __stop_apps[];
#define AUTO_REGISTER_APP(id, entry_fn, stack_sz) \
    static const archive_entry_t __reg_##entry_fn \
    __attribute__((section(".vostok_apps"), used)) = { \
        .service_id  = (id), \
        .entry_point = (entry_fn), \
        .stack_bytes = (stack_sz) \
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

