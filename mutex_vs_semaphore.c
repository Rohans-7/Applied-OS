// save as mutex_vs_semaphore.c
// compile: gcc -pthread mutex_vs_semaphore.c -o mutex_vs_semaphore

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <semaphore.h>
#include <string.h>

// ---------- MUTEX TEST ----------
pthread_mutex_t test_mutex = PTHREAD_MUTEX_INITIALIZER;

void *mutex_owner(void *arg) {
    printf("[Mutex Owner] trying to lock mutex...\n");
    pthread_mutex_lock(&test_mutex);
    printf("[Mutex Owner] locked mutex, sleeping 3s...\n");
    sleep(10);
    printf("[Mutex Owner] unlocking mutex now.\n");
    pthread_mutex_unlock(&test_mutex);
    return NULL;
}

void *mutex_wrong_unlocker(void *arg) {
    // wait so owner locks first
    sleep(1);
    printf("[Mutex Wrong] attempting to unlock mutex (but this thread never locked it)...\n");
    int rc = pthread_mutex_unlock(&test_mutex);
    if (rc != 0) {
        // pthread_mutex_unlock returns error code, not errno
        printf("[Mutex Wrong] pthread_mutex_unlock failed: %s (code=%d)\n",
               strerror(rc), rc);
    } else {
        printf("[Mutex Wrong] pthread_mutex_unlock succeeded (unexpected!)\n");
    }
    return NULL;
}

// ---------- SEMAPHORE TEST ----------
sem_t binsem;

void *sem_waiter(void *arg) {
    printf("[Semaphore Waiter] calling sem_wait(), will block until sem_post()\n");
    sem_wait(&binsem);
    printf("[Semaphore Waiter] unblocked by sem_post(), proceeding...\n");
    return NULL;
}

void *sem_poster(void *arg) {
    sleep(1); // wait a bit and then signal
    printf("[Semaphore Poster] calling sem_post() to wake waiter\n");
    sem_post(&binsem);
    return NULL;
}

int main(void) {
    pthread_t t1, t2;

    printf("=== MUTEX TEST: demonstrates ownership requirement ===\n");
    pthread_create(&t1, NULL, mutex_owner, NULL);
    pthread_create(&t2, NULL, mutex_wrong_unlocker, NULL);
    pthread_join(t1, NULL);
    pthread_join(t2, NULL);

    printf("\n=== SEMAPHORE TEST: demonstrates signaling by another thread ===\n");
    // initialize binary semaphore with 0 so waiter will block until poster posts
    sem_init(&binsem, 0, 0);

    pthread_create(&t1, NULL, sem_waiter, NULL);
    pthread_create(&t2, NULL, sem_poster, NULL);
    pthread_join(t1, NULL);
    pthread_join(t2, NULL);

    sem_destroy(&binsem);
    return 0;
}
