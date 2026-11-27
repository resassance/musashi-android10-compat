#include <stdint.h>

_Static_assert(__atomic_always_lock_free(sizeof(int32_t), 0), "Lock-free 32-bit atomics required");

#if defined(__arm__)
enum { LEGACY_RMW_ORDER = __ATOMIC_RELAXED };
#else
enum { LEGACY_RMW_ORDER = __ATOMIC_ACQ_REL };
#endif

static void legacy_system_barrier(void) {
#if defined(__arm__)
    __asm__ volatile("dmb sy" ::: "memory");
#else
    __atomic_thread_fence(__ATOMIC_SEQ_CST);
#endif
}

__attribute__((visibility("default")))
int32_t android_atomic_acquire_load(const volatile int32_t *address) {
    const int32_t value = __atomic_load_n(address, __ATOMIC_RELAXED);
    legacy_system_barrier();
    return value;
}

static int32_t update_counter(volatile int32_t *address, int32_t amount) {
    legacy_system_barrier();
    return __atomic_fetch_add(address, amount, LEGACY_RMW_ORDER);
}

__attribute__((visibility("default")))
int32_t android_atomic_inc(volatile int32_t *address) {
    return update_counter(address, 1);
}

__attribute__((visibility("default")))
int32_t android_atomic_dec(volatile int32_t *address) {
    return update_counter(address, -1);
}
