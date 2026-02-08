#ifndef INPUT_MENG_
#define INPUT_MENG_

#include "keymapping.h"
#define EVENT_CAP 32

enum MouseEventType {
  MOUSE_MOVE,
  MOUSE_BUTTON_CLICK,
  MOUSE_EVENT_COUNT
};

typedef struct MouseEvent MouseEvent;
struct MouseEvent {
  enum MouseEventType type;
  f32 pos_x;
  f32 pos_y;
  i32 button;
  i32 action;
  i32 mods;
};

typedef struct KeyboardEvent KeyboardEvent;
struct KeyboardEvent {
  b32 state;
  i32 key_code;
};

enum InputEventType {
  INPUT_EVENT_MOUSE,
  INPUT_EVENT_KEYBOARD,
  INPUT_EVENT_COUNT
};

typedef struct InputEvent InputEvent;
struct InputEvent {
  enum InputEventType event_type;
  union {
    KeyboardEvent ke;
    MouseEvent me;
  };
};

typedef struct InputEvents InputEvents;
struct InputEvents {
  InputEvent *events;
  u32 count;
  u32 cap;
};

typedef struct KeyboardState KeyboardState;
struct KeyboardState {
  b32 is_down;
};

typedef KeyboardState KeyboardInput[MENG_KEY_COUNT];

typedef struct Mouse Mouse;
struct Mouse {
  f64 x_pos;
  f64 y_pos;
  b32 left_click_down;
  b32 right_click_down;
};

global_variable KeyboardInput inputStates[2];
global_variable KeyboardState *newInput = inputStates[0];
global_variable KeyboardState *oldInput = inputStates[1];

global_variable Mouse globalMouse[2];
global_variable Mouse *oldMouse = &globalMouse[0];
global_variable Mouse *newMouse = &globalMouse[1];

global_variable Arena *globalInputEventsAllocator;
global_variable InputEvents globalInputEvents;

global_variable f32 obj_direction;
global_variable f32 last_frame_time;
global_variable UniformBufferObject ubo;

internal void input_event_queue_init(Arena *arena, InputEvents *input_events);
internal void poll_events(void);
internal void process_input(f64 dt);

#define TAPPED_KEY(i, key)                                                         \
  ((i) == (key) && (newInput[i].is_down) && !(oldInput[i].is_down))
#define HOLD_KEY(i, key)                                                           \
  ((i) == (key) && (newInput[i].is_down) && (oldInput[i].is_down))
#define PRESSED_KEY(i, key)                                                        \
  ((i) == (key) && (newInput[i].is_down) && (oldInput[i].is_down))

// #define PRESSED_MOUSE_BUTTON(i, key)                                                        \
//   ((i) == (key) && (newMouse.is_down) && (oldInput[i].is_down))

#endif // INPUT_MENG_
