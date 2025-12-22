#include "arena.h"
#include "os.h"
#include "platform.h"
#include <assert.h>
#include <string.h>
#include <sys/mman.h>

u8 is_power_of_two(usize x)
{
    return (x != 0) && (x & (x - 1)) == 0;
}

usize align_forward(usize ptr, usize align)
{
    assert(is_power_of_two(align));
    return (ptr + (align - 1)) & ~(align - 1);
}

void *arena_alloc_algined_(Arena *arena, usize size, usize align)
{
    usize aligned_offset = align_forward(arena->alloc_pos, align);
    usize needed = aligned_offset + size;

    if (needed + size > arena->commit_pos)
    {
        usize commit_end = align_forward(needed, DEFAULT_COMMIT_SIZE);
        usize commit_size = commit_end - arena->commit_pos;

        assert(arena->commit_pos + commit_size <= arena->capacity);

        OS_MemoryCommit(arena->buf + arena->commit_pos, commit_size);
        arena->commit_pos += commit_size;
    }

    void *mem = arena->buf + aligned_offset;
    arena->alloc_pos = aligned_offset + size;
    return mem;
}

void arena_init_sized(Arena *arena, usize capacity)
{
    *arena = (Arena){0};
    arena->capacity = capacity;
    arena->buf = OS_MemoryReserve(capacity);
    assert(arena->buf != MAP_FAILED);
}

void arena_init(Arena *arena)
{
    arena_init_sized(arena, Gigabytes(1));
}

void arena_clear(Arena *arena)
{
    arena->alloc_pos = 0;
}

void arena_free(Arena *arena)
{
    if (arena->buf)
    {
        OS_MemoryUncommit(arena->buf, arena->capacity);
        arena->buf = NULL;
    }
    arena->capacity = 0;
    arena->alloc_pos = 0;
    arena->commit_pos = 0;
}
