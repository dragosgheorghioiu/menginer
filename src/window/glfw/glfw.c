#include "glfw.h"
#include "../window.h"

#include "../../renderer/renderer.h"
#include "../../utils/os.h"
#include "glfw_key_code_map.h"

internal void setup_window(void) {
  // initialize glfw
  if (!glfwInit()) {
    // TODO: logging
    os_abort(1);
  }

  glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

  mainWindow.window = glfwCreateWindow(1920, 1080, "menginer", NULL, NULL);
  if (!mainWindow.window) {
    glfwTerminate();
    os_abort(1);
  }
  glfwSetKeyCallback(mainWindow.window, key_callback);
  glfwSetFramebufferSizeCallback(mainWindow.window,
                                 framebuffer_resize_callback);
  glfwSetWindowCloseCallback(mainWindow.window, window_close_callback);

  // mouse callbacks
  glfwSetCursorPosCallback(mainWindow.window, mouse_callback);
  glfwSetMouseButtonCallback(mainWindow.window, mouse_button_callback);
  // glfwSetScrollCallback(mainWindow.window, scroll_callback);

  i32 width = 0, height = 0;
  glfwGetFramebufferSize(mainWindow.window, &width, &height);

  mainWindow.type   = GLFW;
  mainWindow.window = mainWindow.window;
  mainWindow.width  = (u32)width;
  mainWindow.height = (u32)height;
}

internal void key_callback(GLFWwindow *window, int key, int scancode,
                           int action, int mods) {
  UNUSED(scancode);
  UNUSED(mods);

  if (globalInputEvents.count < globalInputEvents.cap) {
    globalInputEvents.events[globalInputEvents.count++] = (InputEvent){
        .event_type = INPUT_EVENT_KEYBOARD,
        .ke =
            {
                .state    = (action != GLFW_RELEASE),
                .key_code = GLFW_KEY_CODE_MAPPING[key],
            },
    };
  }
}

internal void close_window(void) { windowShouldClose = 1; }

internal void cleanup_window(void) {
  glfwDestroyWindow(mainWindow.window);

  glfwTerminate();
}

internal void framebuffer_resize_callback(GLFWwindow *window, int width,
                                          int height) {
  windowResizeEvent = 1;
}

internal BufferSize query_window_framebuffer_size(void) {
  i32 width = 0, height = 0;
  glfwGetFramebufferSize(mainWindow.window, &width, &height);

  return (BufferSize){
      .width  = (u32)width,
      .height = (u32)height,
  };
}

internal void wait_for_window_events(void) { glfwWaitEvents(); }

internal void window_close_callback(GLFWwindow *window) {
  UNUSED(window);
  windowShouldClose = 1;
}

internal void mouse_callback(GLFWwindow *window, f64 xpos, f64 ypos) {
  if (globalInputEvents.count < globalInputEvents.cap) {
    globalInputEvents.events[globalInputEvents.count++] = (InputEvent){
        .event_type = INPUT_EVENT_MOUSE,
        .me =
            {
                .type  = MOUSE_MOVE,
                .pos_x = xpos,
                .pos_y = ypos,
            },
    };
  }
}

internal void mouse_button_callback(GLFWwindow *window, int button, int action,
                                    int mods) {
  if (globalInputEvents.count < globalInputEvents.cap) {
    globalInputEvents.events[globalInputEvents.count++] = (InputEvent){
        .event_type = INPUT_EVENT_MOUSE,
        .me =
            {
                .type   = MOUSE_BUTTON_CLICK,
                .button = GLFW_MOUSE_BUTTON_MAPPING[button],
                .action = (action == GLFW_PRESS),
                .mods   = mods,
            },
    };
  }
}

internal void poll_events(void) { glfwPollEvents(); }

internal void toggle_hidden_cursor(void) {
  if (hiddenCursor) {
    glfwSetInputMode(mainWindow.window, GLFW_CURSOR, GLFW_CURSOR_HIDDEN);
    hiddenCursor = 1;
  } else {
    glfwSetInputMode(mainWindow.window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    hiddenCursor = 0;
  }
}

internal void hide_cursor(void) {
  if (!hiddenCursor) {
    glfwSetInputMode(mainWindow.window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    hiddenCursor = 1;
  }
}
internal void show_cursor(void) {
  if (hiddenCursor) {
    glfwSetInputMode(mainWindow.window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    hiddenCursor = 0;
  }
}
