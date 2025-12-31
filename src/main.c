
// headers
#include "utils/arena.h"
#include "utils/os.h"
#include "utils/platform.h"
#include "utils/strings.h"
#include "renderer/vulkan/vulkan.h"

// source
#include "utils/arena.c"
#include "utils/os.c"
#include "utils/strings.c"
#include "renderer/vulkan/vulkan.c"

// third-party 
// glfw
#include "third_party/glfw/include/GLFW/glfw3.h"

void key_callback(GLFWwindow *window, int key, int scancode, int action,
                  int mods) {
  UNUSED(scancode);
  UNUSED(mods);

  if (key == GLFW_KEY_Q && action == GLFW_PRESS) {
    glfwSetWindowShouldClose(window, GL_TRUE);
  }
}

int main(void) {
  os_get_info(); 
  setup_renderer();

  // initialize glfw
  if (!glfwInit()) {
    // TODO: logging
    return -1;
  }

  GLFWwindow *window = NULL;
  window             = glfwCreateWindow(640, 480, "menginer", NULL, NULL);
  if (!window) {
    glfwTerminate();
    return -1;
  }

  glfwMakeContextCurrent(window);
  glfwSetKeyCallback(window, key_callback);

  while (!glfwWindowShouldClose(window)) {
    glfwSwapBuffers(window);
    glfwPollEvents();
  }

  glfwDestroyWindow(window);

  glfwTerminate();

  cleanup_renderer();
  return 0;
}
