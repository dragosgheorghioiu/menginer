#include "input.h"
#include "../utils/arena.h"
#include "keymapping.h"
#include "window.h"

internal void input_event_queue_init(Arena *arena, InputEvents *input_events) {
  input_events->count  = 0;
  input_events->cap    = EVENT_CAP;
  input_events->events = arena_push_array(arena, InputEvent, EVENT_CAP);
}

inline internal void handle_mouse_event(InputEvent ie) {
  switch (ie.me.type) {
  case MOUSE_MOVE: {
    newMouse->x_pos = ie.me.pos_x;
    newMouse->y_pos = ie.me.pos_y;

    if (newMouse->right_click_down && oldMouse->right_click_down) {
      f32 delta_x           = (f32)(newMouse->x_pos - oldMouse->x_pos);
      f32 delta_y           = (f32)(newMouse->y_pos - oldMouse->y_pos);
      const f32 sensitivity = 0.1f;
      camera_rotate_fps(&globalCamera, -delta_x, delta_y, sensitivity);
    }
  } break;
  case MOUSE_BUTTON_CLICK: {
    if (ie.me.button == MENG_MOUSE_BUTTON_LEFT) {
      newMouse->left_click_down = ie.me.action;
    } else if (ie.me.button == MENG_MOUSE_BUTTON_RIGHT) {
      newMouse->right_click_down = ie.me.action;
    }
  } break;
  default: {
    puts("unsupported mouse event type");
    os_abort(1);
  }
  }
}

internal void process_input(f64 dt) {
  poll_events();
  newMouse->x_pos            = oldMouse->x_pos;
  newMouse->y_pos            = oldMouse->y_pos;
  newMouse->left_click_down  = oldMouse->left_click_down;
  newMouse->right_click_down = oldMouse->right_click_down;

  for (u32 i = 0; i < MENG_KEY_COUNT; ++i) {
    newInput[i] = oldInput[i];
  }

  for (u32 i = 0; i < globalInputEvents.count; ++i) {
    InputEvent ie = globalInputEvents.events[i];
    switch (ie.event_type) {
    case INPUT_EVENT_KEYBOARD: {
      newInput[ie.ke.key_code].is_down = ie.ke.state;
    } break;
    case INPUT_EVENT_MOUSE: {
      handle_mouse_event(ie);
    } break;
    default: {
      puts("unsupported event type");
      os_abort(1);
    }
    }
  }
  // reset event count
  globalInputEvents.count = 0;

  b32 camera_mode = 0;
  if (newMouse->right_click_down == 1) {
    camera_mode = 1;
    hide_cursor();
  } else {
    show_cursor();
  }

  for (u32 i = 0; i < MENG_KEY_COUNT; ++i) {
    if (i == MENG_KEY_ESCAPE && newInput[i].is_down) {
      close_window();
    }
    if (PRESSED_KEY(i, MENG_KEY_LEFT)) {
      entity_translate(&globalScene.entities[0],
                       (vec3){-1.0f * dt, 0.0f, 0.0f});
    }
    if (PRESSED_KEY(i, MENG_KEY_RIGHT)) {
      entity_translate(&globalScene.entities[0], (vec3){1.0f * dt, 0.0f, 0.0f});
    }
    if (PRESSED_KEY(i, MENG_KEY_UP)) {
      entity_translate(&globalScene.entities[0], (vec3){0.0f, 1.0f * dt, 0.0f});
    }
    if (PRESSED_KEY(i, MENG_KEY_DOWN)) {
      entity_translate(&globalScene.entities[0],
                       (vec3){0.0f, -1.0f * dt, 0.0f});
    }
    if (TAPPED_KEY(i, MENG_KEY_F)) {
      // SCENE 2
      ArenaTemp scratch_arena = arena_get_scratch(NULL, 0);
      globalScene.entity_count = 2;
      globalScene.entities     = arena_push_array(meng_vk_arena, Entity, 2);

      globalScene.entities[1].asset_id = STR_LIT("kowalski");
      globalScene.entities[1].mesh_path =
          "src/asset_store/assets/models/kowalski.obj";
      globalScene.entities[1].texture_path = NULL;
      entity_init(&globalScene.entities[1], (vec3){0, -0.4, 1.5},
                  (vec3){0, 180, 0}, (vec3){1, 1, 1});

      globalScene.entities[0].asset_id = STR_LIT("viking_room");
      globalScene.entities[0].mesh_path =
          "src/asset_store/assets/models/viking_room.obj";
      globalScene.entities[0].texture_path =
          "src/asset_store/assets/models/viking_room.png";
      entity_init(&globalScene.entities[0], (vec3){0, -0.4, 3.5},
                  (vec3){-90, 0, 0}, (vec3){1, 1, 1});

      globalScene.entities[1].parent = &globalScene.entities[0];

      scene_load_resources(&globalScene, scene_arena);
    }

    if (camera_mode && PRESSED_KEY(i, MENG_KEY_D)) {
      camera_move_fps(&globalCamera, (vec3){1.0f, 0.0f, 0.0f}, 1.0f * dt);
    }
    if (camera_mode && PRESSED_KEY(i, MENG_KEY_A)) {
      camera_move_fps(&globalCamera, (vec3){1.0f, 0.0f, 0.0f}, -1.0f * dt);
    }
    if (camera_mode && PRESSED_KEY(i, MENG_KEY_E)) {
      camera_move_fps(&globalCamera, (vec3){0.0f, 1.0f, 0.0f}, 1.0f * dt);
    }
    if (camera_mode && PRESSED_KEY(i, MENG_KEY_Q)) {
      camera_move_fps(&globalCamera, (vec3){0.0f, 1.0f, 0.0f}, -1.0f * dt);
    }
    if (camera_mode && PRESSED_KEY(i, MENG_KEY_S)) {
      camera_move_fps(&globalCamera, (vec3){0.0f, 0.0f, 1.0f}, 1.0f * dt);
    }
    if (camera_mode && PRESSED_KEY(i, MENG_KEY_W)) {
      camera_move_fps(&globalCamera, (vec3){0.0f, 0.0f, 1.0f}, -1.0f * dt);
    }
  }

  // swap buffers
  KeyboardState *temp_keyboard = newInput;
  newInput                     = oldInput;
  oldInput                     = temp_keyboard;

  Mouse *temp_mouse = newMouse;
  newMouse          = oldMouse;
  oldMouse          = temp_mouse;
}
