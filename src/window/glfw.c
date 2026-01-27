#include "glfw.h"
#include "../utils/os.h"
#include "../renderer/vulkan/vk.h"

internal void setup_window(void) {
  // initialize glfw
  if (!glfwInit()) {
    // TODO: logging
    os_abort(1);
  }

  glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

  window = glfwCreateWindow(1920, 1080, "menginer", NULL, NULL);
  if (!window) {
    glfwTerminate();
    os_abort(1);
  }

  glfwSetKeyCallback(window, key_callback);
  glfwSetFramebufferSizeCallback(window, framebufferResizeCallback);
}

void key_callback(GLFWwindow *window, int key, int scancode, int action,
                  int mods) {
  UNUSED(scancode);
  UNUSED(mods);

  if (key == GLFW_KEY_Q && action == GLFW_PRESS) {
    glfwSetWindowShouldClose(window, GL_TRUE);
  }
}

internal void cleanup_window(void) {
  glfwDestroyWindow(window);

  glfwTerminate();
}

internal void loop_window(void) {
  while (!glfwWindowShouldClose(window)) {
    glfwPollEvents();
    draw_frame();
  }
  vkDeviceWaitIdle(device);
}

internal void framebufferResizeCallback(GLFWwindow *window, int width, int height) {
  framebufferResized = 1;
}
