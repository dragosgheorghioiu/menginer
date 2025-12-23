#define WIN32_LEAN_AND_MEAN
#include "os.h"
#include <assert.h>
#include <windows.h>

void *OS_MemoryReserve(usize size)
{
    void *ptr = VirtualAlloc(NULL, size, MEM_RESERVE, PAGE_NOACCESS);
    assert(ptr != NULL);
    return ptr;
}

void OS_MemoryCommit(void *ptr, usize size)
{
    void *res = VirtualAlloc(ptr, size, MEM_COMMIT, PAGE_READWRITE);
    assert(res != NULL);
}

void OS_MemoryUncommit(void *ptr, usize size)
{
    BOOL success = VirtualFree(ptr, size, MEM_DECOMMIT);
    assert(success);
}

void OS_MemoryRelease(void *ptr, usize size)
{
    BOOL success = VirtualFree(ptr, 0, MEM_RELEASE);
    assert(success);
}
