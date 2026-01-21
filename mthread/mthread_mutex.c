#include <errno.h>
#include "mthread_internal.h"



  /* Functions for mutex handling.  */

  /* Initialize MUTEX using attributes in *MUTEX_ATTR, or use the
	 default values if later is NULL.  */
int
mthread_mutex_init (mthread_mutex_t * __mutex, const mthread_mutexattr_t * __mutex_attr)
{
	/* attributes are not implemented so only the NULL case is handled */
	if (__mutex_attr != NULL) 
		not_implemented ();

	/* initializing the list of threads waiting on __mutex */
	mthread_list_t tmp = MTHREAD_LIST_INIT;
	__mutex->list = tmp;

	/* making sure __mutex is unlocked */
	__mutex->is_locked = 0;

	/* initializing the spinlock for accessing __mutex atomically */
	__mutex->lock = 0;

	mthread_log("MUTEX_INIT", "MUTEX initialized\n");
	return 0;
}

  /* Destroy MUTEX.  */
int
mthread_mutex_destroy (mthread_mutex_t * __mutex)
{
	/* simple read, is already atomic so it requires no spinlock */
	if (__mutex->is_locked) {
		/* __mutex is currently locked */
		mthread_log("MUTEX_DESTROY", "MUTEX destruction failed : currently locked\n");
		return EBUSY;
	}

	/* nothing to do, the list is not allocated dynamically and it is supposedly empty */
	mthread_log("MUTEX_DESTROY", "MUTEX destroyed\n");
	return 0;
}

  /* Try to lock MUTEX.  */
int
mthread_mutex_trylock (mthread_mutex_t * __mutex)
{
	if (__mutex == NULL) {
		mthread_log("MUTEX_TRYLOCK", "Invalid value error\n");
		return EINVAL;
	}

	/* potentially read-write operation on the mutex, requires atomicity */
	mthread_spinlock_lock(&(__mutex->lock));
	if (__mutex->is_locked) {
		/* __mutex is already locked */
		mthread_spinlock_unlock(&(__mutex->lock));
		mthread_log("MUTEX_TRYLOCK", "MUTEX acquisition failed : already locked\n");
		return EBUSY;
	}
	/* locking __mutex */
	__mutex->is_locked = 1;
	mthread_spinlock_unlock(&(__mutex->lock));
	mthread_log("MUTEX_TRYLOCK", "MUTEX acquired\n");
	return 0;
}

  /* Wait until lock for MUTEX becomes available and lock it.  */
int
mthread_mutex_lock (mthread_mutex_t * __mutex)
{
	if (__mutex == NULL) {
		mthread_log("MUTEX_LOCK", "Invalid value error\n");
		return EINVAL;
	}

	/* read-write operation on the mutex, requires atomicity */
	mthread_spinlock_lock(&__mutex->lock);
	if (__mutex->is_locked) {
		/* if __mutex is locked, the thread inserts itself in the waiting list */
		mthread_t self = mthread_self();
		mthread_insert_last(self, &(__mutex->list));
		self->status = BLOCKED;
		mthread_get_vp()->p = &(__mutex->lock);
		mthread_yield();
	}
	else {
		/* otherwise, locks the mutex */
		__mutex->is_locked = 1;
		mthread_spinlock_unlock(&__mutex->lock);
	}


	mthread_log("MUTEX_LOCK", "MUTEX acquired\n");
	return 0;
}

  /* Unlock MUTEX.  */
int
mthread_mutex_unlock (mthread_mutex_t * __mutex)
{
	if (__mutex == NULL) {
		mthread_log("MUTEX_UNLOCK", "Invalid value error\n");
		return EINVAL;
	}

	mthread_spinlock_lock(&__mutex->lock);
	if (__mutex->list.first != NULL) {
		/* if a thread was waiting on the mutex, wake one thread up */
		mthread_t first = mthread_remove_first(&(__mutex->list));
		first->status = RUNNING;
		mthread_insert_last(first, &(mthread_get_vp()->ready_list));
	} else {
		/* otherwise, unlocks the mutex */
		__mutex->is_locked = 0;
	}
	mthread_spinlock_unlock(&__mutex->lock);
	
	mthread_log("MUTEX_UNLOCK", "MUTEX released\n");
	return 0;
}
