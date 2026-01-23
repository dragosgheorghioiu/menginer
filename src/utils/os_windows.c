#include "platform.h"
#include <Windows.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <intrin.h>
#include "os.h"

global_variable u64 ticks_per_second = 0;

internal void *os_memory_reserve(u64 size) {
  void *mem = VirtualAlloc(NULL, size, MEM_RESERVE, PAGE_NOACCESS);
  assert(mem != NULL);
  return mem;
}

internal void os_memory_commit(void *ptr, u64 size) {
  void *result = VirtualAlloc(ptr, size, MEM_COMMIT, PAGE_READWRITE);
  // TODO: should do logging here
  assert(result != NULL);
  UNUSED(result);
}

internal void os_memory_uncommit(void *ptr, u64 size) {
  BOOL success = VirtualFree(ptr, size, MEM_DECOMMIT);
  // TODO: should do logging here
  assert(success);
  UNUSED(success);
}

internal void os_memory_release(void *ptr, u64 size) {
  (void)size;
  BOOL success = VirtualFree(ptr, 0, MEM_RELEASE);
  assert(success);
  UNUSED(success);
}

internal void os_memset_zero(void *ptr, u64 size) { 
  memset(ptr, 0, size); 
}

internal void os_abort(i32 exit_code) { 
  exit(exit_code); 
}

internal u64 os_get_page_size() {
  SYSTEM_INFO si;
  GetSystemInfo(&si);
  return (u64)si.dwPageSize;
}

internal void os_init() { 
  os_info.page_size = os_get_page_size(); 

  // setup time
  LARGE_INTEGER perf_freq = {0};
  if (QueryPerformanceFrequency(&perf_freq)) {
    ticks_per_second = ((u64)perf_freq.HighPart << 32) | perf_freq.LowPart;
  }
  timeBeginPeriod(1);
}

// benchmarks
internal u64 get_cpu_tick_count() {
  return __rdtsc(); 
}

// time
internal u64 os_now_microseconds(void) {
  u64 result = 0;
  LARGE_INTEGER perf_counter = {0};
  if (QueryPerformanceCounter(&perf_counter)) {
    u64 ticks = ((u64)perf_counter.HighPart << 32) | perf_counter.LowPart;
    result = ticks * 1000000 / ticks_per_second;
  }
  return result;
}

