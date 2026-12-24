#ifndef POSIX_COMPAT_H
#define POSIX_COMPAT_H

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include "sem.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Namespaced POSIX-style wrappers for the kernel facilities available today.
 * They use avr-libc's errno storage and 0/-1 status returns; this is not a
 * full POSIX process or libc implementation. avr-libc aliases most errno
 * values to ENOERR, so check errno against these namespaced POSIX values.
 * avr-libc errno is global, not task-local. Spawn starts an entry function
 * rather than cloning the caller, and sleep durations are kernel ticks.
 */
typedef int16_t k_posix_pid_t;
typedef k_sem_t k_posix_sem_t;

#define K_POSIX_PID_INVALID ((k_posix_pid_t)-1)
#define K_POSIX_EAGAIN      11
#define K_POSIX_ENOMEM      12
#define K_POSIX_EINVAL      22
#define K_POSIX_ERANGE      34
#define K_POSIX_ENOTSUP     95
#define K_POSIX_EOVERFLOW   75
#define K_POSIX_EPERM       1
#define K_POSIX_ESRCH       3
#define K_POSIX_EIO         5
#define K_POSIX_ENODEV      19
#define K_POSIX_ENOSPC      28

#define K_POSIX_SIGKILL     9

k_posix_pid_t k_posix_spawn(void (*entry)(void), uint16_t stack_bytes);
uint8_t k_posix_getpid(void);
int k_posix_yield(void);
int k_posix_sleep_ticks(uint16_t ticks);
int k_posix_sleep_ticks32(uint32_t ticks);
uint32_t k_posix_clock_ticks(void);
void k_posix_exit(void) __attribute__((noreturn));
int k_posix_kill(k_posix_pid_t pid, int signal_number);
int k_posix_sem_init(k_posix_sem_t *sem, int pshared, unsigned int value);
int k_posix_sem_wait(k_posix_sem_t *sem);
int k_posix_sem_trywait(k_posix_sem_t *sem);
int k_posix_sem_post(k_posix_sem_t *sem);
int k_posix_device_request(uint16_t device, uint16_t command,
                           uint16_t arg1, uint16_t arg2);
int k_posix_startup_enabled(uint16_t service_id);
int k_posix_startup_set_enabled(uint16_t service_id, bool enabled);
int k_posix_file_create(uint8_t file_id, uint16_t word_count);
int k_posix_file_read_word(uint8_t file_id, uint8_t word_offset,
                           uint16_t *value);
int k_posix_file_write_word(uint8_t file_id, uint8_t word_offset,
                            uint16_t value);
int k_posix_file_delete(uint8_t file_id);
void *k_posix_malloc(size_t bytes);
/* Frees only the exact allocation pointer from the process that owns it. */
int k_posix_free(void *ptr);

#ifdef __cplusplus
}
#endif

#endif
