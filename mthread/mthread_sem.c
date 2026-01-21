#include "mthread_internal.h"
#include <errno.h>

	/* Functions for handling semaphore.	*/

int
mthread_sem_init (mthread_sem_t * sem, unsigned int value)
{
	if (value > SEM_VALUE_MAX) {
		/* max value exceeded */
		mthread_log("SEM_INIT", "SEMAPHORE initialization failed : value too high\n");
		errno = EINVAL;
		return -1;
	}

	/* initializing semaphore with specified value, unlocked spinlock and empty waiting list */
	sem->value = (int) value;
	sem->lock = 0;
	mthread_list_t tmp = MTHREAD_LIST_INIT;
	sem->list = tmp;
	mthread_log("SEM_INIT", "SEMAPHORE initialized\n");
	return 0;
}

/* P(sem), wait(sem) */
int
mthread_sem_wait (mthread_sem_t * sem)
{
	if (sem == NULL) {
		mthread_log("SEM_WAIT", "Invalid SEMAPHORE error\n");
		errno = EINVAL;
		return -1;
	}

	/* coherent read-write accesses to a semaphore must be done atomically */
	mthread_spinlock_lock(&(sem->lock));
	if (sem->value == 0) {
		/* blocks itself, passive waiting */
		mthread_t self = mthread_self();
		mthread_insert_last(self, &(sem->list));
		self->status = BLOCKED;
		/* next thread unlocks the spinlock */
		mthread_get_vp()->p = &(sem->lock);
		mthread_yield();
	}
	else {
		/* non-blocking call */
		sem->value--;
		mthread_spinlock_unlock(&(sem->lock));
	}
	/* pretends to increase the semaphore even if it didn't, because if the current thread went to sleep, the thread that woke it up pretended to increase it */
	mthread_log("SEM_WAIT", "SEMAPHORE value decreased\n");
	return 0;
}

/* V(sem), signal(sem) */
int
mthread_sem_post (mthread_sem_t * sem)
{
	if (sem == NULL) {
		mthread_log("SEM_POST", "Invalid SEMAPHORE error\n");
		errno = EINVAL;
		return -1;
	}

	/* coherent read-write accesses to a semaphore must be done atomically */
	mthread_spinlock_lock(&(sem->lock));

	if (sem->list.first != NULL) {
		/* There are threads in the waiting list, so instead of incrementing the semaphore we juste wake up one thread */
		mthread_t first = mthread_remove_first(&(sem->list));
		first->status = RUNNING;
		mthread_insert_last(first, &(mthread_get_vp()->ready_list));
		mthread_spinlock_unlock(&(sem->lock));
		/* pretends to increase the value, the thread that woke up will pretend to decrease it, although the value was never changed */
		mthread_log("SEM_POST", "Increasing SEMAPHORE\n");
		return 0;
	}

	if (sem->value+1 == SEM_VALUE_MAX) {
		/* max value would be exceeded */
		mthread_spinlock_unlock(&(sem->lock));
		mthread_log("SEM_POST", "Increasing SEMAPHORE failed : value too high\n");
		errno = EOVERFLOW;
		return -1;
	}

	/* there's no thread waiting on the semaphore */
	sem->value++;
	mthread_spinlock_unlock(&(sem->lock));
	mthread_log("SEM_POST", "Increasing SEMAPHORE\n");
	return 0;
}

int
mthread_sem_getvalue (mthread_sem_t * sem, int *sval)
{
	if (sem == NULL) {
		mthread_log("SEM_GETVALUE", "Invalid SEMAPHORE error\n");
		errno = EINVAL;
		return -1;
	}

	/* reading an integer from memory is atomic, no need for a spinlock here */
	*sval = sem->value;
	mthread_log("SEM_GETVALUE", "SEMAPHORE value returned\n");
	return 0;
}

int
mthread_sem_trywait (mthread_sem_t * sem)
{
	if (sem == NULL) {
		mthread_log("SEM_TRYWAIT", "Invalid SEMAPHORE error\n");
		errno = EINVAL;
		return -1;
	}

	/* potential read-write access on sem->value, using a spinlock for atomicity */
	mthread_spinlock_lock(&(sem->lock));
	if (sem->value == 0) {
		/* if a call to mthread_sem_wait would've blocked */
		mthread_spinlock_unlock(&(sem->lock));
		mthread_log("SEM_TRYWAIT", "SEMAPHORE value is already zero\n");
		errno = EAGAIN;
		return -1;
	}

	/* otherwise */
	sem->value--;
	mthread_spinlock_unlock(&(sem->lock));
	mthread_log("SEM_TRYWAIT", "SEMAPHORE value decreased\n");
	return 0;
}

/* undo sem_init() */
int
mthread_sem_destroy (mthread_sem_t * sem)
{
	if (sem == NULL) {
		mthread_log("SEM_DESTROY", "Invalid SEMAPHORE error\n");
		errno = EINVAL;
		return -1;
	}

	/* the list is not allocated dynamically : there is nothing to do */
	return 0;
}
