#include "platform.h"
#define WIN32_LEAN_AND_MEAN
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <intrin.h>
#include "os.h"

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

internal void os_get_info() { 
  os_info.page_size = os_get_page_size(); 
}

// benchmarks
internal u64 get_cpu_tick_count() {
  return __rdtsc(); 
}
