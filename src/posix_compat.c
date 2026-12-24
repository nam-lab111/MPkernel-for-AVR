#include "posix_compat.h"

#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <avr/pgmspace.h>

#include "avrfs.h"
#include "basicipc.h"
#include "hal_avr.h"
#include "mem.h"
#include "ramdisk.h"
#include "sched.h"
#include "startup_config.h"
#include "vfs.h"

#define POSIX_ALLOC_HEADER_BLOCKS 2U
#define POSIX_ALLOC_MAGIC         0xA7U

typedef struct __attribute__((packed)) {
    uint8_t magic;
    uint8_t owner_pid;
    uint16_t payload_blocks;
} posix_alloc_header_t;

_Static_assert(sizeof(posix_alloc_header_t) ==
               POSIX_ALLOC_HEADER_BLOCKS * BLOCK_SIZE_BYTES,
               "POSIX allocation header must occupy two memory blocks");

k_posix_pid_t k_posix_spawn(void (*entry)(void), uint16_t stack_bytes) {
    if (entry == NULL) {
        errno = K_POSIX_EINVAL;
        return K_POSIX_PID_INVALID;
    }

    uint8_t pid = k_fork(entry, stack_bytes);
    if (pid == 0) {
        errno = K_POSIX_ENOMEM;
        return K_POSIX_PID_INVALID;
    }
    return (k_posix_pid_t)pid;
}

uint8_t k_posix_getpid(void) {
    return k_getpid();
}

int k_posix_yield(void) {
    k_yield();
    return 0;
}

int k_posix_sleep_ticks(uint16_t ticks) {
    k_sleep(ticks);
    return 0;
}

int k_posix_sleep_ticks32(uint32_t ticks) {
    while (ticks > UINT16_MAX) {
        k_sleep(UINT16_MAX);
        ticks -= UINT16_MAX;
    }
    if (ticks != 0) {
        k_sleep((uint16_t)ticks);
    }
    return 0;
}

uint32_t k_posix_clock_ticks(void) {
    return k_get_ticks();
}

void k_posix_exit(void) {
    k_exit();
}

int k_posix_kill(k_posix_pid_t pid, int signal_number) {
    if (signal_number != K_POSIX_SIGKILL) {
        errno = K_POSIX_ENOTSUP;
        return -1;
    }
    if (pid <= 1 || pid > UINT8_MAX) {
        errno = K_POSIX_EPERM;
        return -1;
    }
    if (!k_kill((uint8_t)pid)) {
        errno = K_POSIX_ESRCH;
        return -1;
    }
    return 0;
}

int k_posix_sem_init(k_posix_sem_t *sem, int pshared, unsigned int value) {
    (void)pshared;
    if (sem == NULL || value > INT8_MAX) {
        errno = (sem == NULL) ? K_POSIX_EINVAL : K_POSIX_ERANGE;
        return -1;
    }

    k_sem_init(sem, (int8_t)value);
    return 0;
}

int k_posix_sem_wait(k_posix_sem_t *sem) {
    if (sem == NULL) {
        errno = K_POSIX_EINVAL;
        return -1;
    }

    if (k_sem_trywait(sem)) {
        return 0;
    }
    uint8_t pid = k_posix_getpid();
    if (pid == 0 || pid >= 16U) {
        errno = K_POSIX_ENOTSUP;
        return -1;
    }

    k_sem_wait(sem);
    return 0;
}

int k_posix_sem_trywait(k_posix_sem_t *sem) {
    if (sem == NULL) {
        errno = K_POSIX_EINVAL;
        return -1;
    }
    if (!k_sem_trywait(sem)) {
        errno = K_POSIX_EAGAIN;
        return -1;
    }
    return 0;
}

int k_posix_sem_post(k_posix_sem_t *sem) {
    if (sem == NULL) {
        errno = K_POSIX_EINVAL;
        return -1;
    }

    uint8_t sreg = hal_irq_save();
    if (sem->count >= INT8_MAX && sem->wait_mask == 0) {
        hal_irq_restore(sreg);
        errno = K_POSIX_EOVERFLOW;
        return -1;
    }

    k_sem_post(sem);
    hal_irq_restore(sreg);
    return 0;
}

int k_posix_device_request(uint16_t device, uint16_t command,
                           uint16_t arg1, uint16_t arg2) {
    if (vfs_lookup(device) == 0) {
        errno = K_POSIX_ENODEV;
        return -1;
    }
    if (!vfs_request(device, command, arg1, arg2)) {
        errno = K_POSIX_EIO;
        return -1;
    }
    return 0;
}

static bool startup_service_exists(uint16_t service_id) {
    for (const archive_entry_t *entry = __start_apps; entry < __stop_apps; entry++) {
        if (pgm_read_word(&entry->service_id) == service_id) {
            return true;
        }
    }
    return false;
}

int k_posix_startup_enabled(uint16_t service_id) {
    if (!startup_service_exists(service_id)) {
        errno = K_POSIX_EINVAL;
        return -1;
    }
    return startup_config_is_disabled(service_id) ? 0 : 1;
}

int k_posix_startup_set_enabled(uint16_t service_id, bool enabled) {
    if (service_id == ARCHIVE_ID_INIT) {
        errno = K_POSIX_EPERM;
        return -1;
    }
    if (!startup_service_exists(service_id)) {
        errno = K_POSIX_EINVAL;
        return -1;
    }
    if (!startup_config_set_disabled(service_id, !enabled)) {
        errno = K_POSIX_ENOSPC;
        return -1;
    }
    return 0;
}

static int k_posix_file_request(uint16_t command, uint16_t arg1, uint16_t arg2,
                                ipc_msg_t *reply) {
    uint8_t server_pid = vfs_lookup(HEX_DEV_EEPROM);
    if (server_pid == 0) {
        errno = K_POSIX_ENODEV;
        return -1;
    }
    if (!vfs_request(HEX_DEV_EEPROM, command, arg1, arg2)) {
        errno = K_POSIX_EIO;
        return -1;
    }
    if (!k_ipc_recv_from(server_pid, VFS_CMD_REPLY, reply)) {
        errno = K_POSIX_EIO;
        return -1;
    }
    if (reply->arg1 == 0) {
        errno = K_POSIX_EIO;
        return -1;
    }
    return 0;
}

int k_posix_file_create(uint8_t file_id, uint16_t word_count) {
    if (file_id == 0 || file_id == UINT8_MAX || word_count == 0) {
        errno = K_POSIX_EINVAL;
        return -1;
    }

    ipc_msg_t reply;
    return k_posix_file_request(AFS_CREATE, (uint16_t)file_id << 8,
                                word_count, &reply);
}

int k_posix_file_read_word(uint8_t file_id, uint8_t word_offset,
                           uint16_t *value) {
    if (file_id == 0 || file_id == UINT8_MAX || value == NULL) {
        errno = K_POSIX_EINVAL;
        return -1;
    }

    ipc_msg_t reply;
    uint16_t request_arg = ((uint16_t)file_id << 8) | word_offset;
    if (k_posix_file_request(AFS_READ, request_arg, 0, &reply) != 0) {
        return -1;
    }
    *value = reply.arg2;
    return 0;
}

int k_posix_file_write_word(uint8_t file_id, uint8_t word_offset,
                            uint16_t value) {
    if (file_id == 0 || file_id == UINT8_MAX) {
        errno = K_POSIX_EINVAL;
        return -1;
    }

    ipc_msg_t reply;
    uint16_t request_arg = ((uint16_t)file_id << 8) | word_offset;
    return k_posix_file_request(AFS_WRITE, request_arg, value, &reply);
}

int k_posix_file_delete(uint8_t file_id) {
    if (file_id == 0 || file_id == UINT8_MAX) {
        errno = K_POSIX_EINVAL;
        return -1;
    }

    ipc_msg_t reply;
    return k_posix_file_request(AFS_DELETE, file_id, 0, &reply);
}

void *k_posix_malloc(size_t bytes) {
    uint32_t payload_blocks = ((uint32_t)bytes + BLOCK_SIZE_BYTES - 1U) /
                              BLOCK_SIZE_BYTES;
    uint32_t allocation_blocks = payload_blocks + POSIX_ALLOC_HEADER_BLOCKS;
    if (allocation_blocks > UINT16_MAX) {
        errno = K_POSIX_ENOMEM;
        return NULL;
    }

    uint16_t start_block = k_alloc_blocks((uint16_t)allocation_blocks);
    if (start_block == 0) {
        errno = K_POSIX_ENOMEM;
        return NULL;
    }

    posix_alloc_header_t *header =
        (posix_alloc_header_t *)(uintptr_t)BLOCK_TO_ADDR(start_block);
    header->magic = POSIX_ALLOC_MAGIC;
    header->owner_pid = k_getpid();
    header->payload_blocks = (uint16_t)payload_blocks;
    return (void *)(uintptr_t)BLOCK_TO_ADDR(start_block + POSIX_ALLOC_HEADER_BLOCKS);
}

int k_posix_free(void *ptr) {
    if (ptr == NULL) {
        return 0;
    }

    uint16_t address = (uint16_t)(uintptr_t)ptr;
    if (address < SRAM_BASE_ADDR +
            POSIX_ALLOC_HEADER_BLOCKS * BLOCK_SIZE_BYTES) {
        errno = K_POSIX_EINVAL;
        return -1;
    }

    uint16_t header_addr =
        address - POSIX_ALLOC_HEADER_BLOCKS * BLOCK_SIZE_BYTES;
    if (((header_addr - SRAM_BASE_ADDR) % BLOCK_SIZE_BYTES) != 0 ||
        !k_mem_is_user_addr(header_addr)) {
        errno = K_POSIX_EINVAL;
        return -1;
    }

    uint16_t start_block = ADDR_TO_BLOCK(header_addr);
    posix_alloc_header_t *header =
        (posix_alloc_header_t *)(uintptr_t)header_addr;
    if (header->magic != POSIX_ALLOC_MAGIC) {
        errno = K_POSIX_EINVAL;
        return -1;
    }
    if (header->owner_pid != k_getpid()) {
        errno = K_POSIX_EPERM;
        return -1;
    }

    uint32_t allocation_blocks =
        (uint32_t)header->payload_blocks + POSIX_ALLOC_HEADER_BLOCKS;
    if (allocation_blocks > TOTAL_MEM_BLOCKS ||
        !k_free_blocks(start_block, (uint16_t)allocation_blocks)) {
        errno = K_POSIX_EINVAL;
        return -1;
    }
    return 0;
}
