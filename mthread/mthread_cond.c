#include "mthread_internal.h"
#include <errno.h>

  /* Functions for handling conditional variables.  */

  /* Initialize condition variable COND using attributes ATTR, or use
     the default values if later is NULL.  */
int
mthread_cond_init (mthread_cond_t * __cond, const mthread_condattr_t * __cond_attr)
{
	/* attributes are not implemented so only the NULL case is handled */
	if (__cond_attr != NULL)
		not_implemented();

	/* initializing the list of threads waiting on __cond */
	mthread_list_t tmp = MTHREAD_LIST_INIT;
	__cond->list = tmp;

	/* initializing the spinlock for accessing __cond atomically */
	__cond->lock = 0;

	mthread_log("COND_INIT", "CONDITION initialized\n");
  return 0;
}

  /* Destroy condition variable COND.  */
int
mthread_cond_destroy (mthread_cond_t * __cond)
{
	/* simple read, is already atomic so it requires no spinlock */
	if (__cond->list.first == NULL) {
		/* at least one thread is waiting on __cond */
		mthread_log("COND_DESTROY", "CONDITION destruction failed : thread(s) currently waiting\n");
		return EBUSY;
	}

	/* nothing to do, the list is not allocated dynamically and it is empty */
	mthread_log("COND_DESTROY", "CONDITION destroyed\n");
	return 0;
}

  /* Wake up one thread waiting for condition variable COND.  */
int
mthread_cond_signal (mthread_cond_t * __cond)
{
	/* atomic accesses to condition, mostly (but not only) to avoid a condition from being signaled while a thread in the waiting list has not yielded yet (would lead to 2 threads with the same stack) */
	mthread_spinlock_lock(&(__cond->lock));
	/* Wake up one thread if there is at least one waiting */
	mthread_t first = mthread_remove_first(&(__cond->list));
	if (first != NULL) {
		first->status = RUNNING;
		mthread_insert_last(first, &(mthread_get_vp()->ready_list));
	}
	mthread_spinlock_unlock(&(__cond->lock));

	if (first != NULL)
		mthread_log("COND_SIGNAL", "Thread %p woke up\n", first);
	else
		mthread_log("COND_SIGNAL", "No thread to be woken up\n");

  return 0;
}

  /* Wake up all threads waiting for condition variables COND.  */
int
mthread_cond_broadcast (mthread_cond_t * __cond)
{
	/* atomic accesses to condition, mostly (but not only) to avoid a condition from being signaled while a thread in the waiting list has not yielded yet (would lead to 2 threads with the same stack) */
	mthread_spinlock_lock(&(__cond->lock));
	/* waking up every thread in the list */
	mthread_t first;
	mthread_list_t *ready_list = &(mthread_get_vp()->ready_list);
	while ((first = mthread_remove_first(&(__cond->list))) != NULL) {
		first->status = RUNNING;
		mthread_insert_last(first, ready_list);
		mthread_log("COND_BROADCAST", "Thread %p woke up\n", first);
	}
	mthread_spinlock_unlock(&(__cond->lock));
  return 0;
}

  /* Wait for condition variable COND to be signaled or broadcast.
     MUTEX is assumed to be locked before.  */
int
mthread_cond_wait (mthread_cond_t * __cond, mthread_mutex_t * __mutex)
{
	/* atomic accesses to condition, mostly (but not only) to avoid a condition from being signaled while a thread in the waiting list has not yielded yet (would lead to 2 threads with the same stack) */
	mthread_spinlock_lock(&(__cond->lock));
	/* going to sleep and unlocking __mutex */
	mthread_t self = mthread_self();
	mthread_insert_last(self, &(__cond->list));
	self->status = BLOCKED;
	mthread_mutex_unlock(__mutex);
	mthread_log("COND_WAIT", "waiting on a condition\n");
	/* __mutex is unlocked, but other threads cannot signal the condition yet due to the spinlock */
	/* next thread will free the spinlock and allow other threads to signal the condition */
	mthread_get_vp()->p = &(__cond->lock);
	mthread_yield();

	/* the thread resumes its execution here */
	mthread_log("COND_WAIT", "execution resumed, trying to lock a mutex\n");
	mthread_mutex_lock(__mutex);
  return 0;
}
