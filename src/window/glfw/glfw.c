#include "glfw.h"
#include "../window.h"

#include "../../renderer/renderer.h"
#include "../../utils/os.h"
#include "glfw_key_code_map.h"

void setup_window(void) {
  // initialize glfw
  if (!glfwInit()) {
    // TODO: logging
    os_abort(1);
  }

  glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

  mainWindow.window = glfwCreateWindow(1280, 720, "menginer", NULL, NULL);
  if (!mainWindow.window) {
    glfwTerminate();
    os_abort(1);
  }
  glfwSetKeyCallback(mainWindow.window, key_callback);
  glfwSetFramebufferSizeCallback(mainWindow.window,
                                 framebuffer_resize_callback);

  i32 width = 0, height = 0;
  glfwGetFramebufferSize(mainWindow.window, &width, &height);

  mainWindow.type   = GLFW;
  mainWindow.window = mainWindow.window;
  mainWindow.width  = (u32)width;
  mainWindow.height = (u32)height;
}

void key_callback(GLFWwindow *window, int key, int scancode, int action,
                  int mods) {
  UNUSED(scancode);
  UNUSED(mods);

  if (globalInputEvents.count < globalInputEvents.cap) {
      
      globalInputEvents.events[globalInputEvents.count++] = (InputEvent){
          .state    = (action != GLFW_RELEASE), 
          .key_code = GLFW_KEY_CODE_MAPPING[key],
      };
  }
}

void close_window(void) { windowShouldClose = 1; }

void cleanup_window(void) {
  glfwDestroyWindow(mainWindow.window);

  glfwTerminate();
}

internal void framebuffer_resize_callback(GLFWwindow *window, int width,
                                          int height) {
  windowResizeEvent = 1;
}

BufferSize query_window_framebuffer_size(void) {
  i32 width = 0, height = 0;
  glfwGetFramebufferSize(mainWindow.window, &width, &height);

  return (BufferSize){
      .width  = (u32)width,
      .height = (u32)height,
  };
}

void wait_for_window_events(void) { glfwWaitEvents(); }
