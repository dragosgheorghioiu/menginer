// headers
#include "utils/arena.h"
#include "utils/os.h"
#include "utils/platform.h"
#include "utils/strings.h"
#include <stdio.h>

// source
#include "utils/arena.c"
#include "utils/os.c"
#include "utils/strings.c"

// third-party 
// glfw
#include "third_party/glfw/include/GLFW/glfw3.h"
// volk
#include "third_party/volk/volk.h"
#include "third_party/volk/volk.c"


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

  // initialize vulkan
  if (volkInitialize() != VK_SUCCESS) {
    // TODO: logging message with install vulkan on device
    return -1;
  }

  VkInstance instance;
  VkApplicationInfo appInfo  = {0};
  appInfo.sType              = VK_STRUCTURE_TYPE_APPLICATION_INFO;
  appInfo.pApplicationName   = "menginer";
  appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
  appInfo.pEngineName        = "No Engine";
  appInfo.engineVersion      = VK_MAKE_VERSION(1, 0, 0);
  appInfo.apiVersion         = VK_API_VERSION_1_0;

  VkInstanceCreateInfo createInfo = {0};
  createInfo.sType                = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
  createInfo.pApplicationInfo     = &appInfo;

  uint32_t glfwExtensionCount = 0;
  const char **glfwExtensions;

  glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);

  createInfo.enabledExtensionCount   = glfwExtensionCount;
  createInfo.ppEnabledExtensionNames = glfwExtensions;

  if (vkCreateInstance(&createInfo, NULL, &instance) != VK_SUCCESS) {
    // TODO: logging message could not create instance
    return -1;
  }

  volkLoadInstance(instance);

  uint32_t deviceCount = 0;
  vkEnumeratePhysicalDevices(instance, &deviceCount, NULL);

  if (deviceCount == 0) {
    printf("failed to find GPUs with Vulkan support!\n");
    return -1;
  }

  printf("Vulkan initialized! Found %d device(s).\n", deviceCount);

  Arena *vkArena = arena_alloc();
  VkPhysicalDevice *devices =
      arena_push_array(vkArena, VkPhysicalDevice, deviceCount);
  vkEnumeratePhysicalDevices(instance, &deviceCount, devices);

  VkPhysicalDeviceProperties deviceProperties;
  vkGetPhysicalDeviceProperties(devices[0], &deviceProperties);
  printf("Device Name: %s\n", deviceProperties.deviceName);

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

  vkDestroyInstance(instance, NULL);
  arena_clear(vkArena);

  glfwDestroyWindow(window);

  glfwTerminate();
  return 0;
}
