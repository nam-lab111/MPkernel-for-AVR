#include "avrfs.h"
#include <avr/pgmspace.h>
#include "mem.h"
#include "sched.h"
#include "basicipc.h"
#include "vfs.h"
#include "ramdisk.h"
#include "sem.h"
#include "blkdev.h"

#define AFS_MAGIC               0xAFU
#define AFS_VERSION             0x03U
#define AFS_MAX_FILES           16U     // T?i ?a 16 t?p (m?i Inode = 4 � = 8 Bytes)

static k_sem_t  afs_bus_lock;
static uint16_t active_blk_dev   = 0;
static uint32_t disk_total_blks  = 0;
static uint32_t bitmap_start_blk = 3UL;
static uint32_t bitmap_blks_cnt  = 0;
static uint32_t inode_start_blk  = 0;
static uint32_t data_start_blk   = 0;

static void afs_compute_geometry(uint32_t total_blocks) {
    disk_total_blks  = total_blocks;
    bitmap_start_blk = 3UL; 
    bitmap_blks_cnt  = (total_blocks + 15UL) >> 4;
    inode_start_blk  = bitmap_start_blk + bitmap_blks_cnt;
    data_start_blk   = inode_start_blk + (AFS_MAX_FILES * 4UL);
}

static void afs_bitmap_set(uint32_t blk_idx, bool used) {
    uint32_t word_idx = blk_idx >> 4;
    uint8_t  bit_pos  = (uint8_t)(blk_idx & 0x0FUL);
    uint16_t word     = 0;

    if (blkdev_read(active_blk_dev, &afs_bus_lock, bitmap_start_blk + word_idx, &word)) {
        if (used) word |=  (1U << bit_pos);
        else      word &= ~(1U << bit_pos);
        blkdev_write(active_blk_dev, &afs_bus_lock, bitmap_start_blk + word_idx, word);
    }
}

static bool afs_bitmap_get(uint32_t blk_idx) {
    uint32_t word_idx = blk_idx >> 4;
    uint8_t  bit_pos  = (uint8_t)(blk_idx & 0x0FUL);
    uint16_t word     = 0;
    if (!blkdev_read(active_blk_dev, &afs_bus_lock, bitmap_start_blk + word_idx, &word)) return true;
    return (word & (1U << bit_pos)) != 0;
}

static void afs_format_disk(void) {
    blkdev_write(active_blk_dev, &afs_bus_lock, 0, ((uint16_t)AFS_VERSION << 8) | AFS_MAGIC);
    blkdev_write(active_blk_dev, &afs_bus_lock, 1, (uint16_t)(disk_total_blks & 0xFFFFUL));
    blkdev_write(active_blk_dev, &afs_bus_lock, 2, (uint16_t)(disk_total_blks >> 16));
    for (uint32_t b = bitmap_start_blk; b < data_start_blk; b++) {
        blkdev_write(active_blk_dev, &afs_bus_lock, b, 0x0000U);
    }
    for (uint32_t m = 0; m < data_start_blk; m++) {
        afs_bitmap_set(m, true);
    }
}

static int8_t afs_find_inode(uint8_t file_id) {
    if (file_id == 0 || file_id == 0xFF) return -1;
    for (uint8_t i = 0; i < AFS_MAX_FILES; i++) {
        uint16_t w0 = 0;
        if (blkdev_read(active_blk_dev, &afs_bus_lock, inode_start_blk + ((uint32_t)i * 4UL), &w0)) {
            if ((uint8_t)(w0 >> 8) == file_id) return (int8_t)i;
        }
    }
    return -1;
}

static uint32_t afs_create_file(uint8_t file_id, uint16_t req_blocks) {
    if (file_id == 0 || file_id == 0xFF || req_blocks == 0) return 0;
    if (afs_find_inode(file_id) >= 0) return 0;

    int8_t free_inode = -1;
    for (uint8_t i = 0; i < AFS_MAX_FILES; i++) {
        uint16_t w0 = 0;
        blkdev_read(active_blk_dev, &afs_bus_lock, inode_start_blk + ((uint32_t)i * 4UL), &w0);
        uint8_t id = (uint8_t)(w0 >> 8);
        if (id == 0 || id == 0xFF) {
            free_inode = (int8_t)i;
            break;
        }
    }
    if (free_inode < 0) return 0;

    uint16_t consecutive = 0;
    uint32_t start_blk   = 0;

    for (uint32_t b = data_start_blk; b < disk_total_blks; b++) {
        if (!afs_bitmap_get(b)) {
            if (consecutive == 0) start_blk = b;
            consecutive++;
            if (consecutive == req_blocks) break;
        } else {
            consecutive = 0;
        }
    }
    if (consecutive < req_blocks) return 0;

    for (uint16_t k = 0; k < req_blocks; k++) {
        afs_bitmap_set(start_blk + k, true);
    }

    uint32_t inode_blk = inode_start_blk + ((uint32_t)free_inode * 4UL);
    blkdev_write(active_blk_dev, &afs_bus_lock, inode_blk,     ((uint16_t)file_id << 8) | 0x01U);
    blkdev_write(active_blk_dev, &afs_bus_lock, inode_blk + 1, (uint16_t)(start_blk & 0xFFFFUL));
    blkdev_write(active_blk_dev, &afs_bus_lock, inode_blk + 2, (uint16_t)(start_blk >> 16));
    blkdev_write(active_blk_dev, &afs_bus_lock, inode_blk + 3, req_blocks);

    return start_blk;
}

static bool afs_rw_file_word(uint8_t file_id, uint16_t word_offset, uint16_t *data, bool is_write) {
    int8_t idx = afs_find_inode(file_id);
    if (idx < 0) return false;

    uint32_t inode_blk = inode_start_blk + ((uint32_t)idx * 4UL);
    uint16_t st_lo = 0, st_hi = 0, size_blk = 0;
    blkdev_read(active_blk_dev, &afs_bus_lock, inode_blk + 1, &st_lo);
    blkdev_read(active_blk_dev, &afs_bus_lock, inode_blk + 2, &st_hi);
    blkdev_read(active_blk_dev, &afs_bus_lock, inode_blk + 3, &size_blk);

    if (word_offset >= size_blk) return false;
    uint32_t start_blk = ((uint32_t)st_hi << 16) | st_lo;

    if (is_write) return blkdev_write(active_blk_dev, &afs_bus_lock, start_blk + word_offset, *data);
    else          return blkdev_read(active_blk_dev, &afs_bus_lock, start_blk + word_offset, data);
}

static bool afs_delete_file(uint8_t file_id) {
    int8_t idx = afs_find_inode(file_id);
    if (idx < 0) return false;

    uint32_t inode_blk = inode_start_blk + ((uint32_t)idx * 4UL);
    uint16_t st_lo = 0, st_hi = 0, size_blk = 0;
    blkdev_read(active_blk_dev, &afs_bus_lock, inode_blk + 1, &st_lo);
    blkdev_read(active_blk_dev, &afs_bus_lock, inode_blk + 2, &st_hi);
    blkdev_read(active_blk_dev, &afs_bus_lock, inode_blk + 3, &size_blk);

    uint32_t start_blk = ((uint32_t)st_hi << 16) | st_lo;
    for (uint16_t k = 0; k < size_blk; k++) {
        afs_bitmap_set(start_blk + k, false);
    }

    for (uint8_t w = 0; w < 4; w++) {
        blkdev_write(active_blk_dev, &afs_bus_lock, inode_blk + w, 0x0000U);
    }
    return true;
}

static void srv_afs_filesystem(void) {
    if (!vfs_bind(HEX_DEV_EEPROM, 0)) {
        k_exit();
    }

    k_sem_init(&afs_bus_lock, 1);
    k_sleep(40);

    uint32_t blks = blkdev_probe(HEX_BLK_I2C_EEPROM, &afs_bus_lock);
    if (blks > 0) {
        active_blk_dev = HEX_BLK_I2C_EEPROM;
    } else {
        k_puts_P(PSTR("[W-AvrFS] No block device detected. Unloading...\n"));
        k_exit();
    }
    afs_compute_geometry(blks);

    uint16_t sb_magic = 0, sb_lo = 0, sb_hi = 0;
    blkdev_read(active_blk_dev, &afs_bus_lock, 0, &sb_magic);
    blkdev_read(active_blk_dev, &afs_bus_lock, 1, &sb_lo);
    blkdev_read(active_blk_dev, &afs_bus_lock, 2, &sb_hi);
    uint32_t recorded_blks = ((uint32_t)sb_hi << 16) | sb_lo;
    if ((uint8_t)(sb_magic & 0xFF) != AFS_MAGIC || recorded_blks != disk_total_blks) {
        k_puts_P(PSTR("[AvrFS] Formatting volume...\n"));
        afs_format_disk();
    }

    k_puts_P(PSTR("[AvrFS] Mounted "));
    k_put_num(disk_total_blks / 512UL);
    k_puts_P(PSTR("KB ("));
    k_put_num(disk_total_blks);
    k_puts_P(PSTR(" blks) | Free Data="));
    k_put_num(disk_total_blks - data_start_blk);
    k_puts_P(PSTR(" blks\n"));

    ipc_msg_t req;
    while (1) {
        k_ipc_recv(&req);

        switch (req.type) {
            case AFS_FORMAT:
                afs_format_disk();
                k_ipc_send(req.sender_pid, VFS_CMD_REPLY, 1, 0);
                break;

            case AFS_CREATE: {
                uint8_t fid = (uint8_t)(req.arg1 >> 8);
                uint16_t sz = (req.arg2 > 0) ? req.arg2 : (uint16_t)(req.arg1 & 0xFF);
                uint32_t st = afs_create_file(fid, sz);
                k_ipc_send(req.sender_pid, VFS_CMD_REPLY, (st > 0) ? 1 : 0, (uint16_t)(st & 0xFFFFUL));
                break;
            }

            case AFS_WRITE: {
                uint8_t fid  = (uint8_t)(req.arg1 >> 8);
                uint8_t off  = (uint8_t)(req.arg1 & 0xFF);
                uint16_t val = req.arg2;
                bool ok      = afs_rw_file_word(fid, off, &val, true);
                k_ipc_send(req.sender_pid, VFS_CMD_REPLY, ok ? 1 : 0, 0);
                break;
            }
            
            case AFS_READ: {
                uint8_t fid  = (uint8_t)(req.arg1 >> 8);
                uint8_t off  = (uint8_t)(req.arg1 & 0xFF);
                uint16_t val = 0;
                bool ok      = afs_rw_file_word(fid, off, &val, false);
                k_ipc_send(req.sender_pid, VFS_CMD_REPLY, ok ? 1 : 0, val);
                break;
            }

            case AFS_DELETE: {
                bool ok = afs_delete_file((uint8_t)(req.arg1 & 0xFF));
                k_ipc_send(req.sender_pid, VFS_CMD_REPLY, ok ? 1 : 0, 0);
                break;
            }

            case AFS_STAT: {
                uint16_t active_files = 0;
                for (uint8_t i = 0; i < AFS_MAX_FILES; i++) {
                    uint16_t w0 = 0;
                    blkdev_read(active_blk_dev, &afs_bus_lock, inode_start_blk + ((uint32_t)i * 4UL), &w0);
                    uint8_t id = (uint8_t)(w0 >> 8);
                    if (id != 0 && id != 0xFF) active_files++;
                }
                k_ipc_send(req.sender_pid, VFS_CMD_REPLY, (uint16_t)(disk_total_blks / 512UL), active_files);
                break;
            }

            default:
                k_ipc_send(req.sender_pid, VFS_CMD_REPLY, 0, 0);
                break;
        }
    }
}

AUTO_REGISTER_APP(ARCHIVE_ID_AFS_SRV, srv_afs_filesystem, 192);

