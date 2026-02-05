#ifndef GLFW_H_
#define GLFW_H_

#include "../../third_party/glfw/include/GLFW/glfw3.h"
#include "../../utils/platform.h"

internal void key_callback(GLFWwindow *window, int key, int scancode,
                           int action, int mods);

internal void framebuffer_resize_callback(GLFWwindow *window, int width, int height);
internal void window_close_callback(GLFWwindow *window);
internal void mouse_callback(GLFWwindow *window, f64 xpos, f64 ypos);
internal void mouse_button_callback(GLFWwindow* window, int button, int action, int mods);

#endif // GLFW_H_
