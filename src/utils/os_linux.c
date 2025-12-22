#include <sys/mman.h>

#include "os.h"

void *OS_MemoryReserve(usize size)
{
    return mmap(NULL, size, PROT_NONE, MAP_PRIVATE | MAP_ANON, -1, 0);
}

void OS_MemoryCommit(void *ptr, usize size)
{
    mprotect(ptr, size, PROT_READ | PROT_WRITE);
}

void OS_MemoryUncommit(void *ptr, usize size)
{
    munmap(ptr, size);
}
