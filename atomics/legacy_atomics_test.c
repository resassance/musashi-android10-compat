#include <assert.h>
#include <pthread.h>
#include <stdint.h>

int32_t android_atomic_acquire_load(const volatile int32_t *address);
int32_t android_atomic_inc(volatile int32_t *address);
int32_t android_atomic_dec(volatile int32_t *address);

static void returns_previous_value(void) {
    volatile int32_t value = -4;
    assert(android_atomic_acquire_load(&value) == -4);
    assert(android_atomic_inc(&value) == -4);
    assert(android_atomic_acquire_load(&value) == -3);
    assert(android_atomic_dec(&value) == -3);
    assert(android_atomic_acquire_load(&value) == -4);
}

static void wraps_at_both_signed_limits(void) {
    volatile int32_t value = INT32_MAX;
    assert(android_atomic_inc(&value) == INT32_MAX);
    assert(android_atomic_acquire_load(&value) == INT32_MIN);
    assert(android_atomic_dec(&value) == INT32_MIN);
    assert(android_atomic_acquire_load(&value) == INT32_MAX);
}

enum { THREAD_COUNT = 4, UPDATES_PER_THREAD = 8000 };

struct counter_job {
    volatile int32_t *value;
    int32_t (*update)(volatile int32_t *address);
};

static void *update_counter(void *arg) {
    const struct counter_job *job = arg;
    for (int i = 0; i < UPDATES_PER_THREAD; ++i) {
        job->update(job->value);
    }
    return NULL;
}

static void run_workers(struct counter_job *job) {
    pthread_t workers[THREAD_COUNT];
    for (int i = 0; i < THREAD_COUNT; ++i) {
        assert(pthread_create(&workers[i], NULL, update_counter, job) == 0);
    }
    for (int i = 0; i < THREAD_COUNT; ++i) {
        assert(pthread_join(workers[i], NULL) == 0);
    }
}

static void concurrent_updates_preserve_the_count(void) {
    volatile int32_t value = 0;
    struct counter_job job = {&value, android_atomic_inc};
    run_workers(&job);
    assert(android_atomic_acquire_load(&value) == THREAD_COUNT * UPDATES_PER_THREAD);
    job.update = android_atomic_dec;
    run_workers(&job);
    assert(android_atomic_acquire_load(&value) == 0);
}

int main(void) {
    returns_previous_value();
    wraps_at_both_signed_limits();
    concurrent_updates_preserve_the_count();
    return 0;
}
