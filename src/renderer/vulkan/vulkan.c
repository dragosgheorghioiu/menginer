#include "vulkan.h"
#include "../../third_party/glfw/include/GLFW/glfw3.h"
#include "../../utils/os.h"
#include <stdio.h>
#include <vulkan/vulkan_core.h>

internal void setup_renderer(void) {
  if (volkInitialize() != VK_SUCCESS) {
    // TODO: logging message with install vulkan on device
    os_abort(1);
  }

  if (enable_validation_layers && !check_validation_layers()) {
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

  if (enable_validation_layers) {
    createInfo.enabledLayerCount   = 1;
    createInfo.ppEnabledLayerNames = validation_layers;
  } else {
    createInfo.enabledLayerCount = 0;
  }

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
}

internal void cleanup_renderer(void) { vkDestroyInstance(instance, NULL); }

internal b32 check_validation_layers(void) {
  ArenaTemp vk_arena = arena_get_scratch(NULL, 0);

  u32 layer_count = 0;
  vkEnumerateInstanceLayerProperties(&layer_count, NULL);

  VkLayerProperties *available_layers =
      arena_push_array(vk_arena.arena, VkLayerProperties, layer_count);
  vkEnumerateInstanceLayerProperties(&layer_count, available_layers);

  string validation_layer = str_cstring(validation_layers[0]);
  b32 layer_found         = 0;
  for (u32 i = 0; i < layer_count; ++i) {
    string curr_layer = str_cstring(available_layers[i].layerName);
    if (str_cmp(&validation_layer, &curr_layer)) {
      layer_found = 1;
    }
  }

  arena_release_scratch(&vk_arena);

  return layer_found;
}
