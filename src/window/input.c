#include "input.h"
#include "../utils/arena.h"
#include "keymapping.h"
#include "window.h"

internal void input_event_queue_init(Arena *arena, InputEvents *input_events) {
  input_events->count  = 0;
  input_events->cap    = EVENT_CAP;
  input_events->events = arena_push_array(arena, InputEvent, EVENT_CAP);
}

void process_input(f32 dt) {
  for (u32 i = 0; i < MENG_KEY_COUNT; ++i) {
    newInput[i] = oldInput[i];
  }

  // parse input events
  for (u32 i = 0; i < globalInputEvents.count; ++i) {
    InputEvent ie                 = globalInputEvents.events[i];
    newInput[ie.key_code].is_down = ie.state;
  }
  // reset event count
  globalInputEvents.count = 0;

  for (u32 i = 0; i < MENG_KEY_COUNT; ++i) {
    if (i == MENG_KEY_ESCAPE && newInput[i].is_down) {
      close_window();
    }
    if (PRESSED(i, MENG_KEY_1)) {
      entity.rotation[0] += 90.0f * dt;
    }
    if (PRESSED(i, MENG_KEY_2)) {
      entity.rotation[1] += 90.0f * dt;
    }
    if (PRESSED(i, MENG_KEY_3)) {
      entity.rotation[2] += 90.0f * dt;
    }
    if (PRESSED(i, MENG_KEY_LEFT)) {
      entity.position[0] -= 1.0f * dt;
    }
    if (PRESSED(i, MENG_KEY_RIGHT)) {
      entity.position[0] += 1.0f * dt;
    }
    if (PRESSED(i, MENG_KEY_UP)) {
      entity.position[2] -= 1.0f * dt;
    }
    if (PRESSED(i, MENG_KEY_DOWN)) {
      entity.position[2] += 1.0f * dt;
    }
  }

  // swap buffers
  InputState *temp = newInput;
  newInput         = oldInput;
  oldInput         = temp;
}
