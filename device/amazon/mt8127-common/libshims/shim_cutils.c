#include <stdint.h>

/*
 * Compatibility exports for android_atomic_* functions that were turned into
 * static inline C11 <stdatomic.h> helpers in Android 8.1 libcutils.so.
 *
 * Semantics match system/core/libcutils/include/cutils/atomic.h exactly:
 *   - inc/dec/and/or return the PREVIOUS value with release ordering.
 *   - acquire_load performs an acquire load.
 *   - release_load performs a seq_cst fence followed by a relaxed load.
 *   - release_store performs a release store.
 */

int32_t android_atomic_inc(volatile int32_t* addr) {
    return __atomic_fetch_add(addr, 1, __ATOMIC_RELEASE);
}

int32_t android_atomic_dec(volatile int32_t* addr) {
    return __atomic_fetch_sub(addr, 1, __ATOMIC_RELEASE);
}

int32_t android_atomic_and(int32_t value, volatile int32_t* addr) {
    return __atomic_fetch_and(addr, value, __ATOMIC_RELEASE);
}

int32_t android_atomic_or(int32_t value, volatile int32_t* addr) {
    return __atomic_fetch_or(addr, value, __ATOMIC_RELEASE);
}

int32_t android_atomic_acquire_load(volatile const int32_t* addr) {
    return __atomic_load_n(addr, __ATOMIC_ACQUIRE);
}

int32_t android_atomic_release_load(volatile const int32_t* addr) {
    __atomic_thread_fence(__ATOMIC_SEQ_CST);
    return __atomic_load_n(addr, __ATOMIC_RELAXED);
}

void android_atomic_release_store(int32_t value, volatile int32_t* addr) {
    __atomic_store_n(addr, value, __ATOMIC_RELEASE);
}
