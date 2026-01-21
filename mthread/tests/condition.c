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
mthread_cond_t global_cond;
volatile int sum = 0;

void *increment(void *data) {
	/* atomic accesses to sum, using sum to count how many threads resumed */
	mthread_mutex_lock(&global_mutex);
	mthread_cond_wait(&global_cond, &global_mutex);
	sum++;
	mthread_mutex_unlock(&global_mutex);
	return data;
}

void *do_nothing(void *data) {
	return data;
}

int check_cond(mthread_cond_t cond) {
	/* checks whether a condition is in its default state after initialization */
	return cond.lock == 0 &&
	       cond.list.lock == 0 &&
	       cond.list.first == NULL &&
	       cond.list.last == NULL;
}

int main() {
	/* creating a thread that does nothing, just to initialize mthread, otherwise calls to mthread_log will segfault */
	mthread_t init;
	mthread_create(&init, NULL, do_nothing, NULL);
	mthread_join(init, NULL);

	/* mthread_cond_init test */
	mthread_cond_init(&global_cond, NULL);
	if (check_cond(global_cond))
		printf("mthread_cond_init check : OK\n");
	else
		logq("mthread_cond_init check : not OK\n");

	mthread_t threads[10];
	for (int i = 0; i < 10; i++)
		mthread_create(&threads[i], NULL, increment, NULL);

	/* mthread_cond_{signal,wait} test */
	mthread_cond_signal(&global_cond);
	usleep(50000);
	if (sum == 1)
		printf("mthread_cond_{signal,wait} check : OK\n");
	else
		logq("mthread_cond_{signal,wait} check : not OK\n");

	/* mthread_cond_destroy check */
	if (mthread_cond_destroy(&global_cond) != EBUSY)
		printf("mthread_cond_destroy check : OK\n");
	else
		logq("mthread_cond_destroy check : not OK\n");

	/* mthread_cond_{broadcast,wait} test */
	mthread_cond_broadcast(&global_cond);
	usleep(50000);
	if (sum == 10)
		printf("mthread_cond_{broadcast,wait} check : OK\n");
	else
		logq("mthread_cond_{broadcast,wait} check : not OK\n");

	
	for (int i = 0; i < 10; i++)
		mthread_join(threads[i], NULL);
	return 0;
}
