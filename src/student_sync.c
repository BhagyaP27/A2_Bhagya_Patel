#include "sync.h"
#include <stdlib.h>
#include <errno.h>
#include <limits.h> // ~~ Note this include... Why might we need this? (for UINT_MAX: the maximum value of an unsigned int, which is useful for checking overflow conditions)
#include <sched.h> /* for sched_yield */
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
    if(lock == NULL){
        return EINVAL;
    }
    atomic_flag_clear(&lock->flag); // just leave the lock unlocked
    lock->initialized = true;
    return 0;
}

int student_spin_lock(StudentSpinlock *lock)
{
    if (lock == NULL || !lock->initialized){
        return EINVAL;
    }
    while(atomic_flag_test_and_set_explicit(&lock->flag, memory_order_acquire)){
        sched_yield(); // yield the CPU to other threads while waiting for the lock to be released
    }
    return 0;
}

int student_spin_unlock(StudentSpinlock *lock)
{
    if (lock == NULL || !lock->initialized){
        return EINVAL;
    }
    atomic_flag_clear_explicit(&lock->flag, memory_order_release);
    return 0;
}

/*
 * Semaphore
 *
 * Keep every access to count protected by the pthread_mutex semaphore->mutex. 
 */

int student_sem_init(StudentSemaphore *semaphore, unsigned int initial_count)
{
    if (semaphore == NULL){
        return EINVAL;
    }
    int status = pthread_mutex_init(&semaphore->mutex, NULL);
    if (status != 0){
        return status;
    }

    status = pthread_cond_init(&semaphore->condition, NULL);
    if(status != 0){
        pthread_mutex_destroy(&semaphore->mutex);
        return status;
    }
    semaphore->count = initial_count;
    semaphore->initialized = true;
    return 0;
}

int student_sem_wait(StudentSemaphore *semaphore)
{
    if(semaphore == NULL || !semaphore->initialized){
        return EINVAL;
    }
    int status = pthread_mutex_lock(&semaphore->mutex);
    if (status != 0){
        return status;
    }

    while (semaphore->count == 0){
        status = pthread_cond_wait(&semaphore->condition, &semaphore->mutex);
        if (status != 0){
            pthread_mutex_unlock(&semaphore->mutex);
            return status;
        }
    }
    semaphore->count--;
    return pthread_mutex_unlock(&semaphore->mutex);
    
}

int student_sem_post(StudentSemaphore *semaphore)
{
    if(semaphore == NULL || !semaphore->initialized){
        return EINVAL;
    }
    int status = pthread_mutex_lock(&semaphore->mutex);
    if (status != 0){
        return status;
    }

    if (semaphore->count == UINT_MAX){
        pthread_mutex_lock(&semaphore->mutex);
        return EOVERFLOW;
    }
    semaphore->count++;
    status = pthread_cond_signal(&semaphore->condition);
    int unlock_status = pthread_mutex_unlock(&semaphore->mutex);
    return status != 0 ? status : unlock_status;

}

int student_sem_destroy(StudentSemaphore *semaphore)
{
    if (semaphore == NULL || !semaphore->initialized) {
        return EINVAL;
    }
    int cond_status = pthread_cond_destroy(&semaphore->condition);
    int mutex_status = pthread_mutex_destroy(&semaphore->mutex);
    if (cond_status != 0) {
        return cond_status;
    }
    if (mutex_status != 0) {
        return mutex_status;
    }
    semaphore->initialized = false;
    return 0;
}

/*
 * Work queue
 *
 * Check the WorkQueue definition in the header file for details on its structure and 
 * synchronization requirements.
 */
int work_queue_init(WorkQueue *queue, size_t capacity)
{
    if (queue == NULL || capacity == 0 || capacity > UINT_MAX){
        return EINVAL;
    }
    int *items = calloc(capacity, sizeof *items);
    if (items == NULL){
        return ENOMEM;
    }
    int status = student_sem_init(&queue->slots, (unsigned int)capacity);/* all slots free */
    if (status != 0) {
        free(items);
        return status;
    }
    status = student_sem_init(&queue->items_available, 0);/* nothing queued */
    if (status != 0) {
        student_sem_destroy(&queue->slots);
        free(items);
        return status;
    }
    status = student_spin_init(&queue->guard);
    if (status != 0) {
        student_sem_destroy(&queue->items_available);
        student_sem_destroy(&queue->slots);
        free(items);
        return status;
    }
    queue->items = items;
    queue->capacity = capacity;
    queue->head = 0;
    queue->tail = 0;
    queue->count = 0;
    queue->initialized = true;
    return 0;

}

int work_queue_submit(WorkQueue *queue, int job)
{
    if (queue == NULL || !queue->initialized){
        return EINVAL;
    }
    int status = student_sem_wait(&queue->slots);
    if (status != 0){
        return status;
    }
    status = student_spin_lock(&queue->guard);
    if (status != 0){
        student_sem_post(&queue->slots);
        return status;
    }
    queue->items[queue->tail] = job;
    queue->tail = (queue->tail + 1) % queue->capacity;
    queue->count++;
    student_spin_unlock(&queue->guard);
    status = student_sem_post(&queue->items_available);
    if (status != 0){
        return status;
    }
    return 0;
}

int work_queue_take(WorkQueue *queue, int *job)
{
    if (queue == NULL || job == NULL || !queue->initialized) {
        return EINVAL;
    }
    int status = student_sem_wait(&queue->items_available); 
    if (status != 0) {
        return status;
    }
    status = student_spin_lock(&queue->guard);              
    if (status != 0) {
        student_sem_post(&queue->items_available);          
        return status;
    }
    int value = queue->items[queue->head];  
    queue->head = (queue->head + 1) % queue->capacity;
    queue->count--;
    student_spin_unlock(&queue->guard);
    *job = value;
    return student_sem_post(&queue->slots);
}

int work_queue_destroy(WorkQueue *queue)
{
    if (queue == NULL || !queue->initialized){
        return EINVAL;
    }
    queue->initialized = false;
    free(queue->items);
    queue->items = NULL;
    int item_status = student_sem_destroy(&queue->items_available);
    int slot_status = student_sem_destroy(&queue->slots);
    return item_status != 0 ? item_status : slot_status;
}
