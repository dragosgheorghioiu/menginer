#include "vulkan.h"
#include "../../third_party/glfw/include/GLFW/glfw3.h"
#include "../../utils/os.h"
#include <stdio.h>

internal void setup_renderer(void) {
  if (volkInitialize() != VK_SUCCESS) {
    // TODO: logging message with install vulkan on device
    os_abort(1);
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
    os_abort(1);
  }

  volkLoadInstance(instance);

  uint32_t deviceCount = 0;
  vkEnumeratePhysicalDevices(instance, &deviceCount, NULL);

  if (deviceCount == 0) {
    printf("failed to find GPUs with Vulkan support!\n");
    os_abort(1);
  }

  printf("Vulkan initialized! Found %d device(s).\n", deviceCount);

  ArenaTemp vk_arena = arena_get_scratch(0, 0);
  VkPhysicalDevice *devices =
      arena_push_array(vk_arena.arena, VkPhysicalDevice, deviceCount);
  vkEnumeratePhysicalDevices(instance, &deviceCount, devices);

  VkPhysicalDeviceProperties deviceProperties;
  vkGetPhysicalDeviceProperties(devices[0], &deviceProperties);
  printf("Device Name: %s\n", deviceProperties.deviceName);

  arena_release_scratch(&vk_arena);
}

internal void cleanup_renderer(void) { vkDestroyInstance(instance, NULL); }
