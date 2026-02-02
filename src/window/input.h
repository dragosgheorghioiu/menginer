#ifndef INPUT_MENG_
#define INPUT_MENG_

#define DOWN 0
#define UP 1

#define EVENT_CAP 32

typedef struct InputState InputState;
struct InputState {
  b32 state;
  i32 key_code;
};

typedef struct InputEvents InputEvents;
struct InputEvents {
  InputState *events;
  u32 count;
  u32 cap;
};

global_variable Arena *globalInputEventsAllocator;
global_variable InputEvents globalInputEvents;

internal void input_event_queue_init(Arena* arena, InputEvents *input_events);

#endif // INPUT_MENG_
