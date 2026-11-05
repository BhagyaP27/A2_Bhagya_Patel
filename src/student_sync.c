#include "sync.h"
#include <stdlib.h>
#include <errno.h>
#include <limits.h> // ~~ Note this include... Why might we need this? 

/*
 * Complete one section at a time. It is fine to leave later functions
 * returning ENOSYS while you work on the spinlock or semaphore.
 *
 * Suggested public-test order:
 *   spin_basic
 *   semaphore_blocking, then semaphore_counting
 *   queue_fifo, then queue_basic and queue_capacity_one
 *
 * You may add private helpers or source files. Do not change sync.h.
 */

/*
 * Spinlock
 *
 * Decide which atomic operation claims the flag and which memory ordering is
 * needed on lock and unlock. Check the pointer and initialized flag before
 * touching the atomic flag.
 */

int student_spin_init(StudentSpinlock *lock)
{
    (void)lock;
    return ENOSYS;
}

int student_spin_lock(StudentSpinlock *lock)
{
    (void)lock;
    return ENOSYS;
}

int student_spin_unlock(StudentSpinlock *lock)
{
    (void)lock;
    return ENOSYS;
}

/*
 * Semaphore
 *
 * Keep every access to count protected by the pthread_mutex semaphore->mutex. 
 */

int student_sem_init(StudentSemaphore *semaphore, unsigned int initial_count)
{
    (void)semaphore;
    (void)initial_count;
    return ENOSYS;
}

int student_sem_wait(StudentSemaphore *semaphore)
{
    (void)semaphore;
    return ENOSYS;
}

int student_sem_post(StudentSemaphore *semaphore)
{
    (void)semaphore;
    return ENOSYS;
}

int student_sem_destroy(StudentSemaphore *semaphore)
{
    (void)semaphore;
    return ENOSYS;
}

/*
 * Work queue
 *
 * Check the WorkQueue definition in the header file for details on its structure and 
 * synchronization requirements.
 */
int work_queue_init(WorkQueue *queue, size_t capacity)
{
    (void)queue;
    (void)capacity;
    return ENOSYS;
}

int work_queue_submit(WorkQueue *queue, int job)
{
    (void)queue;
    (void)job;
    return ENOSYS;
}

int work_queue_take(WorkQueue *queue, int *job)
{
    (void)queue;
    (void)job;
    return ENOSYS;
}

int work_queue_destroy(WorkQueue *queue)
{
    (void)queue;
    return ENOSYS;
}
