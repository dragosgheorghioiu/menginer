#ifndef OS_H_
#define OS_H_

#include "platform.h"

void *OS_MemoryReserve(usize capacity);
void OS_MemoryCommit(void *ptr, usize size);
void OS_MemoryUncommit(void *ptr, usize size);
void OS_MemoryRelease(void *ptr, usize size);

#endif // OS_H_
