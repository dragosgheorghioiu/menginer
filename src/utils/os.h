#ifndef OS_H_
#define OS_H_

#include "platform.h"

typedef struct OSInfo OSInfo;
struct OSInfo {
  u64 page_size;
};

global_variable OSInfo os_info;

// memory internals
internal void *os_memory_reserve(u64 capacity);
internal void os_memory_commit(void *ptr, u64 size);
internal void os_memory_uncommit(void *ptr, u64 size);
internal void os_memory_release(void *ptr, u64 size);
internal void os_memset_zero(void *ptr, u64 size);

// abort
internal void os_abort(i32 exit_code);

// os info
internal void os_init(void);
internal u64 os_get_page_size(void);

//time
global_variable u64 precision_timer = 0;
internal u64 os_now_microseconds(void);

// benchmarks
internal u64 get_cpu_tick_count(void);



#endif // OS_H_
