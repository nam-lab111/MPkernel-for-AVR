/* 
 * File:   sem.h
 * Author: Le Khanh Nam
 * Comments: Semaphore header for process synchronization
 * Revision history: 
 */

// This is a guard condition so that contents of this file are not included
// more than once.  
#ifndef SEM_H
#define	SEM_H

#include <stdint.h>
#include <stdbool.h>

typedef struct {
    int8_t   count;      
    uint8_t  owner_pid;  
    uint16_t wait_mask; 
} k_sem_t;

void k_sem_init(k_sem_t *sem, int8_t initial_count);
void k_sem_wait(k_sem_t *sem);
bool k_sem_trywait(k_sem_t *sem);
void k_sem_post(k_sem_t *sem);

#ifdef	__cplusplus
extern "C" {
#endif /* __cplusplus */

    // TODO If C++ is being used, regular C code needs function names to have C 
    // linkage so the functions can be used by the c code. 

#ifdef	__cplusplus
}
#endif /* __cplusplus */

#endif	/* XC_HEADER_TEMPLATE_H */

