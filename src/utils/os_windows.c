#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "os.h"

void *OS_MemoryReserve(usize size)
{
    return VirtualAlloc(
        NULL,
        size,
        MEM_RESERVE,
        PAGE_NOACCESS
    );
}

void OS_MemoryCommit(void *ptr, usize size)
{
    VirtualAlloc(
        ptr,
        size,
        MEM_COMMIT,
        PAGE_READWRITE
    );
}

void OS_MemoryUncommit(void *ptr, usize size)
{
    VirtualFree(ptr, 0, MEM_RELEASE);
}

