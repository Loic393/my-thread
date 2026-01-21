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

mthread_mutex_t global_mutex = MTHREAD_MUTEX_INITIALIZER;
volatile int sum = 0;

void *increment(void *data) {
	for (int i = 0; i < 2000; i++) {
		/* checking for atomic accesses, if 3 threads do these accesses without protection the result should be less than 6000 */
		mthread_mutex_lock(&global_mutex);
		sum++;
		mthread_mutex_unlock(&global_mutex);
	}
	/* avoiding "unused variable" warning */
	return data;
}

int check_mutex(mthread_mutex_t mut) {
	/* checks whether a mutex is in its default state after initialization */
	return mut.lock == 0 &&
	       mut.is_locked == 0 &&
	       mut.list.lock == 0 &&
	       mut.list.first == NULL &&
	       mut.list.last == NULL;
}

int main () {
	/* MTHREAD_MUTEX_INITIALIZER test */
	if (check_mutex(global_mutex))
		printf("MTHREAD_MUTEX_INITIALIZER macro check : OK\n");
	else
		logq("MTHREAD_MUTEX_INITIALIZER macro check : not OK\n");


	/* mthread_mutex_lock and mthread_mutex_unlock test */
	/* a global variable is incremented 6000 times by 3 threads in a mutex-protected way */
	mthread_t threads[3];
	for (int i = 0; i < 3; i++)
		mthread_create(&threads[i], NULL, increment, NULL);

	/* avoiding the "too many logs" problem */
	sleep(1);
	for (int i = 0; i < 3; i++)
		mthread_join(threads[i], NULL);

	if (sum == 6000)
		printf("mutex_lock and mutex_unlock atomic access check : OK\n");
	else
		logq("mutex_lock and mutex_unlock atomic access check : not OK\n");


	/* mthread_mutex_destroy and mthread_mutex_init test */
	mthread_mutex_lock(&global_mutex);
	int destroy_check = (mthread_mutex_destroy(&global_mutex) == EBUSY);
	mthread_mutex_unlock(&global_mutex);
	/* checking both possibilities */
	if (destroy_check && (mthread_mutex_destroy(&global_mutex) == 0))
		printf("mthread_mutex_destroy check : OK\n");
	else
		logq("mthread_mutex_destroy check : not OK\n");

	if (mthread_mutex_init(&global_mutex, NULL) == 0 && check_mutex(global_mutex))
		printf("mthread_mutex_init check : OK\n");
	else
		logq("mthread_mutex_init check : not OK\n");


	/* mthread_mutex_trylock check */
	mthread_mutex_lock(&global_mutex);
	int trylock_check = (mthread_mutex_trylock(&global_mutex) == EBUSY);
	mthread_mutex_unlock(&global_mutex);
	/* checking both possibilities */
	if (trylock_check && (mthread_mutex_trylock(&global_mutex) == 0))
		printf("mthread_mutex_trylock check : OK\n");
	else
		logq("mthread_mutex_trylock check : not OK\n");
	mthread_mutex_unlock(&global_mutex);

	return 0;
}
