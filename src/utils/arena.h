#ifndef ARENA_H
#define ARENA_H

#include "platform.h"
#include <assert.h>
#include <threads.h>

internal inline b32 is_power_of_two(u64 x) {
  return (x != 0) && (x & (x - 1)) == 0;
}

internal inline u64 align_forward(u64 ptr, u64 align) {
  assert(is_power_of_two(align));
  return (ptr + (align - 1)) & ~(align - 1);
}

typedef struct ArenaParams ArenaParams;
struct ArenaParams {
  u64 comm_size;
  u64 res_size;
  b32 chain;
};

typedef struct Arena Arena;
struct Arena {
  Arena *prev;
  Arena *current;
  usize res_size;
  usize comm_size;
  usize base_pos;
  usize res;
  usize pos;
  usize cmt_pos;
  b32 chain;
};

typedef struct ArenaTemp ArenaTemp;
struct ArenaTemp {
  Arena *arena;
  u64 pos;
};

global_variable const u32 arena_header_size    = sizeof(Arena);
global_variable const u64 default_reserve_size = MB(64);
global_variable const u64 default_commit_size  = KB(64);

internal Arena *arena_alloc_(ArenaParams *params);
#define arena_alloc(...)                                                       \
  arena_alloc_(&(ArenaParams){.comm_size = default_commit_size,                \
                              .res_size  = default_reserve_size,               \
                              .chain     = 1})

internal void arena_clear(Arena *arena);

internal void *arena_push(Arena *arena, u64 size, u64 align, b32 zeroes);
#define arena_push_array_no_zero_aligned(a, T, c, align)                       \
  (T *)arena_push((a), sizeof(T) * (c), (align), (0))
#define arena_push_array_aligned(a, T, c, align)                               \
  (T *)arena_push((a), sizeof(T) * (c), (align), (1))
#define arena_push_array_no_zero(a, T, c)                                      \
  arena_push_array_no_zero_aligned(a, T, c, MAX(8, _Alignof(T)))
#define arena_push_array(a, T, c)                                              \
  arena_push_array_aligned(a, T, c, MAX(8, _Alignof(T)))

#define arena_push_struct(a, T)                                                \
  (T *)arena_push((a), (sizeof(T)), MAX(8, _Alignof(T)), (1))
#define arena_push_struct_no_zero(a, T)                                        \
  (T *)arena_push((a), (sizeof(T)), MAX(8, _Alignof(T)), (0))

internal void arena_pop_to(Arena *arena, u64 pos);

internal ArenaTemp arena_temp_begin(Arena *arena);
internal void arena_temp_end(ArenaTemp *arena_temp);

thread_local internal Arena *scratch_arenas[4] = {NULL, NULL, NULL, NULL};

internal ArenaTemp arena_get_scratch(Arena **conflicing_arenas,
                                     u32 num_conflicts);
internal void arena_release_scratch(ArenaTemp *arena_temp);

#endif // ARENA_H
