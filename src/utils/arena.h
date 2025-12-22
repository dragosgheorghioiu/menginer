#ifndef ARENA_H
#define ARENA_H

#include "platform.h"

typedef struct Arena
{
    u8 *buf;
    usize capacity;
    usize alloc_pos;
    usize commit_pos;
} Arena;

#define DEFAULT_COMMIT_SIZE 8*1024

#define arena_alloc(arena, size) arena_alloc_algined_(arena, size, alignof(max_align_t))
void arena_reset(Arena *arena);

void *arena_alloc_algined_(Arena *arena, usize size, usize align);
void arena_init_sized(Arena *arena, usize capacity);
void arena_init(Arena *arena);
void arena_clear(Arena *arena);
void arena_free(Arena *arena);

u8 is_power_of_two(usize x);
usize align_forward(usize ptr, usize align);

#endif // ARENA_H
