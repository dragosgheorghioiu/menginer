// TODO: should make this more agnostic similar to how os layer works
// at that point the windowing functions would be included in the os layer
// instead of using glfw

#ifndef GLFW_H_
#define GLFW_H_

#include "../third_party/glfw/include/GLFW/glfw3.h"
#include "../utils/platform.h"

GLFWwindow *window = NULL;

internal void setup_window(void);
internal void cleanup_window(void);
internal void loop_window(void);

// TODO: this should be pluggable
internal void key_callback(GLFWwindow *window, int key, int scancode,
                           int action, int mods);

internal void framebufferResizeCallback(GLFWwindow *window, int width, int height);

#endif // GLFW_H_
