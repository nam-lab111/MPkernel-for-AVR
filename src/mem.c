#include "mem.h"
#include "startup_config.h"

extern uint8_t __bss_end;
vostok_mem_core_t k_mem __attribute__((section(".noinit")));

#if STARTUP_CONFIG_EEPROM_BASE + STARTUP_CONFIG_EEPROM_BYTES > HAL_EEPROM_SIZE_BYTES
#error "Startup configuration exceeds internal EEPROM capacity"
#endif

#if STARTUP_CONFIG_EEPROM_BASE + STARTUP_CONFIG_EEPROM_BYTES > TOTAL_MEM_BLOCKS
#error "Startup configuration overlaps no reserved SRAM block range"
#endif

static uint8_t hw_eeprom_read(uint16_t addr) {
#if HAL_EEPROM_PER_BLOCK_STATUS
    return hal_eeprom_read_byte(addr);
#else
    uint16_t map_addr = HAL_EEPROM_BLOCK_MAP_BASE + (addr >> 3);
    uint8_t map_bit = (uint8_t)(1U << (addr & 0x07U));
    return (hal_eeprom_read_byte(map_addr) & map_bit) ?
           EE_BLOCK_BAD : EE_BLOCK_GOOD;
#endif
}

static void hw_eeprom_update(uint16_t addr, uint8_t val) {
#if HAL_EEPROM_PER_BLOCK_STATUS
    hal_eeprom_update_byte(addr, val);
#else
    if (val == EE_BLOCK_KERNEL) {
        return;
    }
    uint16_t map_addr = HAL_EEPROM_BLOCK_MAP_BASE + (addr >> 3);
    uint8_t map_bit = (uint8_t)(1U << (addr & 0x07U));
    uint8_t map = hal_eeprom_read_byte(map_addr);
    if (val == EE_BLOCK_BAD) {
        map |= map_bit;
    } else {
        map &= (uint8_t)~map_bit;
    }
    hal_eeprom_update_byte(map_addr, map);
#endif
}

static inline void bitmap_set(uint16_t blk) {
    k_mem.bitmap[blk >> 3] |= (uint8_t)(1U << (blk & 0x07U));
}

static inline void bitmap_clear(uint16_t blk) {
    k_mem.bitmap[blk >> 3] &= (uint8_t)~(1U << (blk & 0x07U));
}

static inline uint8_t bitmap_get(uint16_t blk) {
    return (k_mem.bitmap[blk >> 3] >> (blk & 0x07U)) & 0x01U;
}

static inline void alloc_start_set(uint16_t blk) {
    k_mem.alloc_start_bitmap[blk >> 3] |= (uint8_t)(1U << (blk & 0x07U));
}

static inline void alloc_start_clear(uint16_t blk) {
    k_mem.alloc_start_bitmap[blk >> 3] &= (uint8_t)~(1U << (blk & 0x07U));
}

static inline uint8_t alloc_start_get(uint16_t blk) {
    return (k_mem.alloc_start_bitmap[blk >> 3] >> (blk & 0x07U)) & 0x01U;
}

static bool test_single_block(uint16_t blk) {
    volatile uint8_t *ptr = (volatile uint8_t *)BLOCK_TO_ADDR(blk);
    ptr[0] = 0x55;
    ptr[1] = 0x55;
    if (ptr[0] != 0x55 || ptr[1] != 0x55) {
        return false;
    }
    ptr[0] = 0xAA;
    ptr[1] = 0xAA;
    if (ptr[0] != 0xAA || ptr[1] != 0xAA) {
        return false;
    }
    ptr[0] = 0x00;
    ptr[1] = 0x00;
    return true;
}

void k_mem_boot_init(void) {
    uint8_t sreg = hal_irq_save();
    for (uint16_t i = 0; i < BITMAP_SIZE_BYTES; i++) {
        k_mem.bitmap[i] = 0x00;
        k_mem.alloc_start_bitmap[i] = 0x00;
    }
    uint16_t kmem_end_addr = (uint16_t)&k_mem + sizeof(vostok_mem_core_t);
    uint16_t bss_end_addr  = (uint16_t)&__bss_end;
    uint16_t kernel_static_end = (kmem_end_addr > bss_end_addr) ? kmem_end_addr : bss_end_addr;

    if (kernel_static_end < SRAM_BASE_ADDR) {
        kernel_static_end = SRAM_BASE_ADDR;
    }
    k_mem.kernel_end_block = ADDR_TO_BLOCK(kernel_static_end) + 32U;
    uint16_t config_last_block =
        STARTUP_CONFIG_EEPROM_BASE + STARTUP_CONFIG_EEPROM_BYTES - 1U;
    if (k_mem.kernel_end_block < config_last_block) {
        k_mem.kernel_end_block = config_last_block;
    }
    uint16_t current_sp = hal_get_sp();
    uint16_t boot_stack_start_blk = ADDR_TO_BLOCK(current_sp) - 32U;
    k_mem.free_blocks = 0;
    k_mem.bad_blocks  = 0;
    for (uint16_t blk = 0; blk <= k_mem.kernel_end_block; blk++) {
        bitmap_set(blk);
        if (blk < STARTUP_CONFIG_EEPROM_BASE ||
            blk >= STARTUP_CONFIG_EEPROM_BASE + STARTUP_CONFIG_EEPROM_BYTES) {
            hw_eeprom_update(blk, EE_BLOCK_KERNEL);
        }
    }
    for (uint16_t blk = k_mem.kernel_end_block + 1U; blk < TOTAL_MEM_BLOCKS; blk++) {
        uint8_t ee_prev_state = hw_eeprom_read(blk);
        bool is_ok = true;

        if (blk < boot_stack_start_blk) {
            is_ok = test_single_block(blk);
        }

        if (is_ok) {
            bitmap_clear(blk);
            k_mem.free_blocks++;
            if (ee_prev_state != EE_BLOCK_GOOD) {
                hw_eeprom_update(blk, EE_BLOCK_GOOD);
            }
        } else {
            bitmap_set(blk);
            k_mem.bad_blocks++;
            if (ee_prev_state != EE_BLOCK_BAD) {
                hw_eeprom_update(blk, EE_BLOCK_BAD);
            }
        }
    }

    hal_irq_restore(sreg);
}

uint16_t k_alloc_blocks(uint16_t count) {
    if (count == 0 || count > k_mem.free_blocks) {
        return 0;
    }

    uint8_t sreg = hal_irq_save();

    uint16_t consecutive = 0;
    uint16_t candidate_start = 0;

    for (uint16_t blk = k_mem.kernel_end_block + 1U; blk < TOTAL_MEM_BLOCKS; blk++) {
        if (bitmap_get(blk) == 0) {
            if (consecutive == 0) {
                candidate_start = blk;
            }
            consecutive++;

            if (consecutive == count) {
                for (uint16_t i = 0; i < count; i++) {
                    bitmap_set(candidate_start + i);
                }
                alloc_start_set(candidate_start);
                k_mem.free_blocks -= count;
                hal_irq_restore(sreg);
                return candidate_start;
            }
        } else {
            consecutive = 0;
        }
    }

    hal_irq_restore(sreg);
    return 0;
}

bool k_free_blocks(uint16_t start_block, uint16_t count) {
    if (count == 0 || start_block <= k_mem.kernel_end_block ||
        (uint32_t)start_block + count > TOTAL_MEM_BLOCKS) {
        return false;
    }

    uint8_t sreg = hal_irq_save();

    if (alloc_start_get(start_block) == 0) {
        hal_irq_restore(sreg);
        return false;
    }

    for (uint16_t i = 0; i < count; i++) {
        uint16_t curr_blk = start_block + i;
        if ((i != 0 && alloc_start_get(curr_blk) != 0) ||
            bitmap_get(curr_blk) == 0 ||
            hw_eeprom_read(curr_blk) == EE_BLOCK_BAD) {
            hal_irq_restore(sreg);
            return false;
        }
    }

    for (uint16_t i = 0; i < count; i++) {
        uint16_t curr_blk = start_block + i;
        bitmap_clear(curr_blk);
        k_mem.free_blocks++;
        volatile uint8_t *ptr = (volatile uint8_t *)BLOCK_TO_ADDR(curr_blk);
        ptr[0] = 0x00;
        ptr[1] = 0x00;
    }
    alloc_start_clear(start_block);

    hal_irq_restore(sreg);
    return true;
}

bool k_mem_is_user_addr(uint16_t phys_addr) {
    if (phys_addr < SRAM_BASE_ADDR) return false;
    uint16_t blk = ADDR_TO_BLOCK(phys_addr);
    return (blk > k_mem.kernel_end_block && blk < TOTAL_MEM_BLOCKS);
}
