#include "input.h"
#include "../utils/arena.h"
#include "keymapping.h"
#include "window.h"

internal void input_event_queue_init(Arena *arena, InputEvents *input_events) {
  input_events->count  = 0;
  input_events->cap    = EVENT_CAP;
  input_events->events = arena_push_array(arena, InputEvent, EVENT_CAP);
}

void process_input(void) {
  for (u32 i = 0; i <  INPUT_STATE_SIZE; ++i) {
    newInput[i] = oldInput[i];
  }

  for (u32 i = 0; i < globalInputEvents.count; ++i) {
    InputEvent ie = globalInputEvents.events[i];
    if (ie.state && ie.key_code == MENG_KEY_ESCAPE) {
      close_window();
    } else if (ie.key_code == MENG_KEY_A) {
      newInput[0].is_down = ie.state;
    } else if (ie.key_code == MENG_KEY_D) {
      newInput[1].is_down = ie.state;
    }
  }
  globalInputEvents.count = 0;

  if (newInput[0].is_down) {
    obj_direction = 5.0f;
  } else if (newInput[1].is_down) {
    obj_direction = -5.0f;
  } else {
    obj_direction = 0.0f;
  }

  InputState *temp = newInput;
  newInput         = oldInput;
  oldInput         = temp;
}
