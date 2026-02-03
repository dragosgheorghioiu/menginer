#ifndef INPUT_MENG_
#define INPUT_MENG_

#include "keymapping.h"

#define EVENT_CAP 32

typedef struct InputEvent InputEvent;
struct InputEvent {
  b32 state;
  i32 key_code;
};

typedef struct InputEvents InputEvents;
struct InputEvents {
  InputEvent *events;
  u32 count;
  u32 cap;
};

typedef struct InputState InputState;
struct InputState {
  b32 is_down;
};

typedef InputState Input[MENG_KEY_COUNT];

global_variable Input inputStates[2];
global_variable InputState *newInput = inputStates[0];
global_variable InputState *oldInput = inputStates[1];

global_variable Arena *globalInputEventsAllocator;
global_variable InputEvents globalInputEvents;

global_variable f32 obj_direction;
global_variable f32 last_frame_time;
global_variable UniformBufferObject ubo;

internal void input_event_queue_init(Arena *arena, InputEvents *input_events);
void process_input(f32 dt);

#define TAPPED(i, key) ((i) == (key) && (newInput[i].is_down) && !(oldInput[i].is_down))
#define HOLD(i, key) ((i) == (key) && (newInput[i].is_down) && (oldInput[i].is_down))
#define PRESSED(i, key) ((i) == (key) && (newInput[i].is_down) && (oldInput[i].is_down))

#endif // INPUT_MENG_
