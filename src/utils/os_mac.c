#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include <time.h>
#include "os.h"

internal void *os_memory_reserve(u64 size) {
    void *mem = mmap(NULL, size, PROT_NONE, MAP_PRIVATE | MAP_ANON, -1, 0);
    assert(mem != MAP_FAILED);
    return mem;
}

internal void os_memory_commit(void *ptr, u64 size) {
    int rc = mprotect(ptr, size, PROT_READ | PROT_WRITE);
    // TODO: should do logging here
    assert(rc == 0);
}

internal void os_memory_uncommit(void *ptr, u64 size) {
    madvise(ptr, size, MADV_DONTNEED);
    mprotect(ptr, size, PROT_NONE);
    // TODO: should do logging here
}

internal void os_memory_release(void *ptr, u64 size) {
    munmap(ptr, size);
}

internal void os_memset_zero(void *ptr, u64 size) {
    memset(ptr, 0, size);
}

internal void os_abort(i32 exit_code) {
    exit(exit_code);
}

internal u64 os_get_page_size(void) {
    i64 size = sysconf(_SC_PAGESIZE);
    if (size <= 0) {
        // TODO: logging
        return 0;
    }
    return (u64)size;
}

internal void os_init(void) {
    os_info.page_size = os_get_page_size();
}

// time
internal u64 os_now_microseconds(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);

    return (u64)ts.tv_sec * 1000000LL +
           (u64)ts.tv_nsec / 1000LL;
}


// Benchmarks
internal u64 get_cpu_tick_count(void) {
    struct timespec time;
    if (clock_gettime(CLOCK_MONOTONIC, &time) == -1) {
        return 0;
    }
    return (u64)time.tv_sec * 1000000000ULL + (u64)time.tv_nsec;
}
