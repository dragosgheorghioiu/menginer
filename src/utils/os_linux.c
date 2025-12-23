#include <assert.h>
#include <sys/mman.h>

#include "os.h"

void *OS_MemoryReserve(usize size)
{
    void *mem = mmap(NULL, size, PROT_NONE, MAP_PRIVATE | MAP_ANON, -1, 0);
    assert(mem != MAP_FAILED);
    return mem;
}

void OS_MemoryCommit(void *ptr, usize size)
{
    mprotect(ptr, size, PROT_READ | PROT_WRITE);
}

void OS_MemoryUncommit(void *ptr, usize size)
{
    madvise(ptr, size, MADV_DONTNEED);
    mprotect(ptr, size, PROT_NONE);
}

void OS_MemoryRelease(void *ptr, usize size)
{
    munmap(ptr, size);
}
