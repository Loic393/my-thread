#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include "mthread.h"

/* log and quit (abort) */
void logq (const char *msg) {
	printf(msg);
	fflush(stdout);
	abort();
}

mthread_sem_t global_sem;
volatile int sum = 0;

void *increment(void *data) {
	while(1) {
		/* checking whether the thread blocks when the semaphore count reaches zero by testing sum */
		mthread_sem_wait(&global_sem);
		sum++;
	}
	/* avoiding "unused variable" warning */
	return data;
}

void *do_nothing(void *data) {
	return data;
}

int check_sem(mthread_sem_t sem, int value) {
	/* checks whether a semaphore is in its default state after initialization */
	return sem.value == value &&
	       sem.lock == 0 &&
	       sem.list.lock == 0 &&
	       sem.list.first == NULL &&
	       sem.list.last == NULL;
}

int main () {
	/* creating a thread that does nothing, just to initialize mthread, otherwise calls to mthread_log will segfault */
	mthread_t init;
	mthread_create(&init, NULL, do_nothing, NULL);
	mthread_join(init, NULL);

	/* mthread_sem_init test */
	unsigned int more_than_max = SEM_VALUE_MAX;
	more_than_max++;
	mthread_sem_init(&global_sem, more_than_max);
	int init_check = (errno == EINVAL);
	init_check &= (mthread_sem_init(&global_sem, 11) == 0);
	if (init_check && check_sem(global_sem, 11))
		printf("mthread_sem_init check : OK\n");
	else
		logq("mthread_sem_init check : not OK\n");



	/* mthread_sem_getvalue check */
	int value_tracker;
	mthread_sem_getvalue(&global_sem, &value_tracker);
	if (value_tracker == 11)
		printf("mthread_sem_getvalue check : OK\n");
	else
		logq("mthread_sem_getvalue check : not OK\n");

	/* mthread_sem_{post,wait,trywait} tests, all at once */

	mthread_sem_post(&global_sem);
	mthread_sem_getvalue(&global_sem, &value_tracker);
	/* checking whether mthread_sem_post increases the value */
	int postwait_check = (value_tracker == 12);
	mthread_sem_trywait(&global_sem);
	mthread_sem_getvalue(&global_sem, &value_tracker);
	/* checking whether mthread_sem_trywait decreases the value */
	postwait_check &= (value_tracker == 11);
	mthread_t will_never_end;
	mthread_create(&will_never_end, NULL, increment, NULL);
	/* leaving time for the newly created thread to exhaust the semaphore */
	usleep(50000);
	/* checking whether the thread blocked after the 12th call to sem_wait */
	postwait_check &= (sum == 11);
	mthread_sem_trywait(&global_sem);
	/* semaphore value should be zero, checking whether mthread_sem_trywait fails as expected */
	postwait_check &= (errno == EAGAIN);
	mthread_sem_post(&global_sem);
	/* leaving time for the newly created thread to wake up and go back to sleep */
	usleep(50000);
	/* checking whether the thread was woken up by the call to mthread_sem_post */
	postwait_check &= (sum == 12);
	if (postwait_check)
		printf("mthread_sem_{post,wait,trywait} check : OK\n");
	else
		logq("mthread_sem_{post,wait,trywait} check : not OK\n");

	/* this function does literally nothing, there is nothing to check */
	mthread_sem_destroy(&global_sem);
	return 0;
}
