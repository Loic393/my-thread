#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include "mthread.h"

mthread_key_t global_key;
mthread_sem_t global_sem;
mthread_cond_t global_cond;
mthread_mutex_t global_mutex = MTHREAD_MUTEX_INITIALIZER;

void *hello(void *arg) {
	mthread_setspecific(global_key, arg);
	long number = (long) mthread_getspecific(global_key);
	printf("Hello ! I'm thread number %ld !\n", number);
	/* synchronisation with main() */
	mthread_mutex_lock(&global_mutex);
	mthread_sem_post(&global_sem);
	mthread_cond_wait(&global_cond, &global_mutex);
	mthread_mutex_unlock(&global_mutex);
	return NULL;
}

void *do_nothing(void *arg) {
	return arg;
}

void destroy(void *arg) {
	printf("Goodbye ! I'm thread number %ld ! It's been a pleasure to meet you!\n", (long) arg);
}

int main() {
	/* keep mthread_log from doing a segfault */
	mthread_t init;
	mthread_create(&init, NULL, do_nothing, NULL);
	mthread_join(init, NULL);

	mthread_sem_init(&global_sem, 0);
	mthread_cond_init(&global_cond, NULL);
	mthread_key_create(&global_key, destroy);

	mthread_t threads[10];
	for (long i = 0; i < 10; i++)
		mthread_create(&threads[i], NULL, hello, (void*)(i+1));

	mthread_setspecific(global_key, NULL);
	long number = (long) mthread_getspecific(global_key);
	printf("Hello ! I'm thread number %ld ! The master thread !\n", number);

	/* synchronisation with threads */
	for (int i = 0; i < 10; i++)
		mthread_sem_wait(&global_sem);
	mthread_mutex_lock(&global_mutex);
	mthread_cond_broadcast(&global_cond);
	printf("Now let's end the threads and see what happens !\n");
	mthread_mutex_unlock(&global_mutex);


	usleep(50000);
	for (long i = 0; i < 10; i++)
		mthread_join(threads[i], NULL);
	return 0;
}
