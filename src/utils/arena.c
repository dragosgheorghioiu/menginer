#include "arena.h"

#include <assert.h>
#include <string.h>
#include <sys/mman.h>

#include "os.h"
#include "platform.h"

u8 is_power_of_two(usize x)
{
    return (x != 0) && (x & (x - 1)) == 0;
}

usize align_forward(usize ptr, usize align)
{
    assert(is_power_of_two(align));
    return (ptr + (align - 1)) & ~(align - 1);
}

void *arena_alloc_aligned_(Arena *arena, usize size, usize align)
{
    usize aligned_offset = align_forward(arena->alloc_pos, align);
    usize needed         = aligned_offset + size;

    if (needed > arena->commit_pos)
    {
        usize commit_end  = align_forward(needed, DEFAULT_COMMIT_SIZE);
        usize commit_size = commit_end - arena->commit_pos;

        assert(commit_end <= arena->capacity);

        OS_MemoryCommit(arena->buf + arena->commit_pos, commit_size);
        arena->commit_pos += commit_size;
    }

    void *mem        = arena->buf + aligned_offset;
    arena->alloc_pos = aligned_offset + size;
    return mem;
}

Arena arena_init_sized(usize capacity)
{
    Arena arena = (Arena){0};
    arena.capacity = capacity;
    arena.buf      = OS_MemoryReserve(capacity);

    return arena;
}

Arena arena_init()
{
    return arena_init_sized(Gigabytes(1));
}

void arena_clear(Arena *arena)
{
    arena->alloc_pos = 0;
}

void arena_pop(Arena *arena, usize size)
{
    assert(size <= arena->capacity);
    arena->alloc_pos -= size;
}

void arena_pop_to(Arena *arena, u8 *pos)
{
    assert(pos >= arena->buf);
    assert(pos <= arena->buf + arena->alloc_pos);
    arena->alloc_pos = (usize)(pos - arena->buf);
}

void arena_release(Arena *arena)
{
    if (arena->buf)
    {
        OS_MemoryRelease(arena->buf, arena->capacity);
        arena->buf = NULL;
    }
    arena->capacity   = 0;
    arena->alloc_pos  = 0;
    arena->commit_pos = 0;
}
