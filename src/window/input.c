#include "input.h"
#include "../utils/arena.h"
#include "window.h"
#include "keymapping.h"

internal void input_event_queue_init(Arena *arena, InputEvents *input_events) {
  input_events->count  = 0;
  input_events->cap    = EVENT_CAP;
  input_events->events = arena_push_array(arena, InputState, EVENT_CAP);
}

void process_input(void) {
  for (u32 i = 0; i < globalInputEvents.count; ++i) {
    InputState is = globalInputEvents.events[i];

    if (is.state && is.key_code == MENG_KEY_ESCAPE) {
      close_window();
    }
  }
  globalInputEvents.count = 0;
}
