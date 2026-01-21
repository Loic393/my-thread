#include "mthread_internal.h"
#include <errno.h>

/* static variables are initialized with zeros */
/* circular buffer that keeps track of which keys are allocated and which aren't */
static char is_allocated[MTHREAD_KEYS_MAX];
/* area to store destructor function pointers */
static void (*destructors[MTHREAD_KEYS_MAX]) (void*);
/* index whose value is (last key allocated + 1), has high chances of not being allocated */
static volatile int index = 0;
/* making key operations atomic */
static mthread_tst_t key_lock = 0;

  /* Functions for handling thread-specific data.  */

  /* Create a key value identifying a location in the thread-specific
     data area.  Each thread maintains a distinct thread-specific data
     area.  DESTR_FUNCTION, if non-NULL, is called with the value
     associated to that key when the key is destroyed.
     DESTR_FUNCTION is not called if the value associated is NULL when
     the key is destroyed.  */
int
mthread_key_create (mthread_key_t * __key, void (*__destr_function) (void *))
{
	mthread_spinlock_lock(&key_lock);
	int key_found = 0;
	/* circling around the buffer looking for a key that isn't allocated, starting from an index that has high chances of working */
	for (int i = index; i < MTHREAD_KEYS_MAX && (!key_found); i++) {
		if (!is_allocated[i]) {
			*__key = i;
			destructors[i] = __destr_function;
			is_allocated[i] = 1;
			index = (i+1) % MTHREAD_KEYS_MAX;
			key_found = 1;
		}
	}
	for (int i = 0; i < index && (!key_found); i++) {
		if (!is_allocated[i]) {
			*__key = i;
			destructors[i] = __destr_function;
			is_allocated[i] = 1;
			index = (i+1) % MTHREAD_KEYS_MAX;
			key_found = 1;
		}
	}
	mthread_spinlock_unlock(&key_lock);
	if (!key_found)
		return EAGAIN;
  return 0;
}

  /* Destroy KEY.  */
int
mthread_key_delete (mthread_key_t __key)
{
	/* making sure the key isn't deleted between the test and the write */
	mthread_spinlock_lock(&key_lock);
	if (__key >= MTHREAD_KEYS_MAX || !is_allocated[__key]) {
		/* not a valid, allocated key */
		mthread_spinlock_unlock(&key_lock);
		return EINVAL;
	}
	is_allocated[__key] = 0;
	destructors[__key] = NULL;
	mthread_spinlock_unlock(&key_lock);
  return 0;
}

  /* Store POINTER in the thread-specific data slot identified by KEY. */
int
mthread_setspecific (mthread_key_t __key, void *__pointer)
{
	/* making sure the key isn't deleted between the test and the write */
	mthread_spinlock_lock(&key_lock);
	if (__key >= MTHREAD_KEYS_MAX || !is_allocated[__key]) {
		/* not a valid, allocated key */
		mthread_spinlock_unlock(&key_lock);
		return EINVAL;
	}
	mthread_self()->tsd[__key] = __pointer;
	mthread_spinlock_unlock(&key_lock);
  return 0;
}

  /* Return current value of the thread-specific data slot identified by KEY.  */
void *
mthread_getspecific (mthread_key_t __key)
{
	void *result;
	/* making sure the key isn't deleted between the test and the write */
	mthread_spinlock_lock(&key_lock);
	if (__key >= MTHREAD_KEYS_MAX || !is_allocated[__key]) {
		/* not a valid, allocated key */
		mthread_spinlock_unlock(&key_lock);
		return NULL;
	}
	result = mthread_self()->tsd[__key];
	mthread_spinlock_unlock(&key_lock);
  return result;
}

/* Call this when a thread ends to trigger appropriate calls to destructor functions */
void call_destructors(void **tsd) {
	int done = 0;
	/* keep going as long as there are still non-NULL allocated values in the TSD with destructor functions */
	while(!done) {
		done = 1;
		for (int i = 0; i < MTHREAD_KEYS_MAX; i++) {
			/* calling all destructor functions for all allocated keys with non-NULL values associated */
			/* can't lock the spinlock because a destructor function might call mthread_setspecific, if another thread uses mthread_key_delete during this function there will be undefined behaviour */
			if (is_allocated[i] && tsd[i] != NULL && destructors[i] != NULL) {
				done = 0;
				/* not accessing tsd atomically, because we are at thread termination anyway so nothing else should be using the tsd */
				void *arg = tsd[i];
				/* setting associated value to NULL, as */
				tsd[i] = NULL;
				destructors[i](arg);
			}
		}
	}
}
