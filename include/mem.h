#ifndef VOSTOK_MEM_H
#define VOSTOK_MEM_H

#include <stdint.h>
#include <stdbool.h>
#include "hal_avr.h"

#define SRAM_BASE_ADDR      HAL_SRAM_START_ADDR
#define TOTAL_MEM_BLOCKS    HAL_SRAM_TOTAL_CELLS
#define BLOCK_SIZE_BYTES    2U
#define BITMAP_SIZE_BYTES   ((TOTAL_MEM_BLOCKS + 7U) / 8U)

#ifndef HAL_EEPROM_PER_BLOCK_STATUS
#define HAL_EEPROM_PER_BLOCK_STATUS 1U
#endif

#if HAL_EEPROM_PER_BLOCK_STATUS && HAL_EEPROM_SIZE_BYTES < TOTAL_MEM_BLOCKS
#error "Internal EEPROM must have at least one byte per SRAM block"
#endif

#if !HAL_EEPROM_PER_BLOCK_STATUS && \
    HAL_EEPROM_BLOCK_MAP_BASE + BITMAP_SIZE_BYTES > HAL_EEPROM_SIZE_BYTES
#error "Block metadata exceeds internal EEPROM capacity"
#endif

#define EE_BLOCK_GOOD       0x00    
#define EE_BLOCK_KERNEL     0x01    
#define EE_BLOCK_BAD        0xFF   

#define BLOCK_TO_ADDR(blk)  ((uint16_t)(SRAM_BASE_ADDR + ((blk) << 1)))
#define ADDR_TO_BLOCK(addr) ((uint16_t)(((addr) - SRAM_BASE_ADDR) >> 1))

#define BYTES_TO_BLOCKS(sz) ((uint16_t)(((sz) + 1U) >> 1))

typedef struct {
    uint8_t  bitmap[BITMAP_SIZE_BYTES];
    uint8_t  alloc_start_bitmap[BITMAP_SIZE_BYTES];
    uint16_t kernel_end_block;          
    uint16_t free_blocks;               
    uint16_t bad_blocks;                
} vostok_mem_core_t;

extern vostok_mem_core_t k_mem;
void k_mem_boot_init(void);
uint16_t k_alloc_blocks(uint16_t count);
bool k_free_blocks(uint16_t start_block, uint16_t count);
bool k_mem_is_user_addr(uint16_t phys_addr);

#ifdef __cplusplus
extern "C" {
#endif

#ifdef __cplusplus
}
#endif

#endif // VOSTOK_MEM_H
