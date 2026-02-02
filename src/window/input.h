#ifndef INPUT_MENG_
#define INPUT_MENG_

#define DOWN 0
#define UP 1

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

// TODO: three keys for now
// maybe should make this size variable instead of fixed and configurable from file
#define INPUT_STATE_SIZE 3
typedef InputState Input[INPUT_STATE_SIZE];

global_variable Input inputStates[2];
global_variable InputState *newInput = inputStates[0];
global_variable InputState *oldInput = inputStates[1];

global_variable Arena *globalInputEventsAllocator;
global_variable InputEvents globalInputEvents;

global_variable f32 obj_direction;
global_variable f32 last_frame_time;
global_variable UniformBufferObject ubo;

internal void input_event_queue_init(Arena *arena, InputEvents *input_events);

#endif // INPUT_MENG_
