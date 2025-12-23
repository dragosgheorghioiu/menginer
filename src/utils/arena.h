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

#define DEFAULT_COMMIT_SIZE 8 * 1024

#define arena_push(arena, size) arena_alloc_aligned_((arena), (size), (alignof(max_align_t)))
#define arena_push_array(arena, type, count)                                                                           \
    (type *)arena_alloc_aligned_((arena), sizeof(type) * (count), (alignof(max_align_t)))
void arena_reset(Arena *arena);

void *arena_alloc_aligned_(Arena *arena, usize size, usize align);
Arena arena_init_sized(usize capacity);
Arena arena_init();
void arena_clear(Arena *arena);
void arena_release(Arena *arena);

void arena_pop(Arena *arena, usize size);
void arena_pop_to(Arena *arena, u8 *pos);

u8 is_power_of_two(usize x);
usize align_forward(usize ptr, usize align);

#endif // ARENA_H
