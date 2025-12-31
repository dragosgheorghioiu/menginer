#include "arena.h"

#include "os.h"
#include "platform.h"

internal Arena *arena_alloc_(ArenaParams *params) {
  u64 commit_size = params->comm_size;
  u64 res_size    = params->res_size;

  commit_size = align_forward(commit_size, os_info.page_size);
  res_size    = align_forward(res_size, os_info.page_size);

  // commit base position
  void *base = os_memory_reserve(res_size);
  os_memory_commit(base, commit_size);

  Arena *arena     = (Arena *)base;
  arena->current   = arena;
  arena->prev      = 0;
  arena->base_pos  = 0;
  arena->pos       = arena_header_size;
  arena->cmt_pos   = commit_size;
  arena->comm_size = commit_size;
  arena->res       = res_size;
  arena->res_size  = res_size;
  arena->chain     = params->chain;

  return arena;
}

internal void *arena_push(Arena *arena, u64 size, u64 align, b32 zeroes) {
  Arena *current  = arena->current;
  u64 pos_aligned = align_forward(current->pos, align);
  u64 new_pos     = pos_aligned + size;

  // chaining
  if (current->res < new_pos && arena->chain) {
    u64 res_size    = current->res_size;
    u64 commit_size = current->comm_size;

    // reserve more for the next block only if needed
    if (size + arena_header_size > res_size) {
      res_size    = align_forward(size + arena_header_size, align);
      commit_size = align_forward(size + arena_header_size, align);
    }

    Arena *new_block = arena_alloc_(&(ArenaParams){
        .res_size = res_size, .comm_size = commit_size, .chain = 1});

    new_block->base_pos = current->base_pos + current->res_size;

    new_block->prev = current;
    arena->current  = new_block;
    current         = new_block;

    pos_aligned = align_forward(current->pos, align);
    new_pos     = pos_aligned + size;
  }

  if (new_pos > current->res) {
    // TODO: logging
    os_abort(1);
  }

  // commit pages
  if (current->cmt_pos < new_pos) {
    u64 new_comm_pos = new_pos + (current->comm_size - 1);
    new_comm_pos -= new_comm_pos % current->comm_size;
    u64 cmt_size = new_comm_pos - current->cmt_pos;
    u8 *cmt_ptr  = (u8 *)current + current->cmt_pos;

    os_memory_commit(cmt_ptr, cmt_size);

    current->cmt_pos = new_comm_pos;
  }

  // move within the current block
  void *result = (u8 *)current + pos_aligned;
  current->pos = new_pos;

  if (zeroes) {
    os_memset_zero(result, size);
  }

  return result;
}

internal void arena_pop_to(Arena *arena, u64 pos) {
  u64 offset_pos = CLAMP_BOT(arena_header_size, pos);
  Arena *current = arena->current;

  for (Arena *prev = 0; current->base_pos >= offset_pos; current = prev) {
    prev = current->prev;
    os_memory_release(current, current->res);
  }
  arena->current = current;
  u64 new_pos    = offset_pos - current->base_pos;
  current->pos   = new_pos;
}

internal void arena_clear(Arena *arena) { arena_pop_to(arena, 0); }

internal u64 arena_pos(Arena *arena) {
  return arena->current->base_pos + arena->current->pos;
}

internal ArenaTemp arena_temp_begin(Arena *arena) {
  return (ArenaTemp){.arena = arena, .pos = arena->pos};
}

internal void arena_temp_end(ArenaTemp *arena_temp) {
  arena_pop_to(arena_temp->arena, arena_temp->pos);
}

internal ArenaTemp arena_get_scratch(Arena **conflicing_arenas,
                                     u32 num_conflicts) {
  i32 scratch_index = -1;
  for (i32 i = 0; i < 4; ++i) {
    b32 found_conflict = 0;
    for (u32 j = 0; j < num_conflicts; ++j) {
      if (scratch_arenas[i] == conflicing_arenas[j]) {
        found_conflict = 1;
      }
    }

    if (!found_conflict) {
      scratch_index = i;
    }
  }

  Arena **selected = &scratch_arenas[scratch_index];

  if (*selected == NULL) {
    *selected = arena_alloc(&(ArenaParams){
        .comm_size = MB(1),
        .res_size  = MB(64),
        .chain     = 1,
    });
  }

  return arena_temp_begin(*selected);
}

internal void arena_release_scratch(ArenaTemp *arena_temp) {
  arena_temp_end(arena_temp);
}
