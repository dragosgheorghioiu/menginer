#include "vulkan.h"
#include "../../third_party/glfw/include/GLFW/glfw3.h"
#include "../../utils/os.h"
#include <stdio.h>
#include <vulkan/vulkan_core.h>

internal void setup_renderer(void) {
  ArenaTemp vk_arena = arena_get_scratch(NULL, 0);
  if (volkInitialize() != VK_SUCCESS) {
    // TODO: logging message with install vulkan on device
    os_abort(1);
  }

  if (enable_validation_layers && !check_validation_layers()) {
    os_abort(1);
  }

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

  u32 glfwExtensionCount = 0;
  const char **glfwExtensions;
  glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);
  u32 enabled_extension_count = glfwExtensionCount;

  if (enable_validation_layers) {
    createInfo.enabledLayerCount   = 1;
    createInfo.ppEnabledLayerNames = validation_layers;

    ++enabled_extension_count;
  } else {
    createInfo.enabledLayerCount = 0;
  }

  const char **extensions =
      arena_push_array(vk_arena.arena, const char *, enabled_extension_count);

  memcpy(extensions, glfwExtensions, glfwExtensionCount * sizeof(char *));

  if (enable_validation_layers) {
    extensions[glfwExtensionCount] = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
  }

  createInfo.enabledExtensionCount   = enabled_extension_count;
  createInfo.ppEnabledExtensionNames = extensions;

  VkDebugUtilsMessengerCreateInfoEXT debugCreateInfo = {0};
  if (enable_validation_layers) {
    debugCreateInfo.sType =
        VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
    debugCreateInfo.messageSeverity =
        VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT |
        VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
        VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    debugCreateInfo.messageType =
        VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
        VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
        VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
    debugCreateInfo.pfnUserCallback = debugCallback;

    createInfo.pNext = (VkDebugUtilsMessengerCreateInfoEXT *)&debugCreateInfo;
  }

  if (vkCreateInstance(&createInfo, NULL, &instance) != VK_SUCCESS) {
    // TODO: logging message could not create instance
    os_abort(1);
  }

  volkLoadInstance(instance);

  if (enable_validation_layers) {
    if (vkCreateDebugUtilsMessengerEXT(instance, &debugCreateInfo, NULL,
                                       &debugMessenger) != VK_SUCCESS) {
      os_abort(1);
    }
  }

  arena_release_scratch(&vk_arena);
}

internal void cleanup_renderer(void) {
  if (enable_validation_layers) {
    vkDestroyDebugUtilsMessengerEXT(instance, debugMessenger, NULL);
  }
  vkDestroyInstance(instance, NULL);
}

internal b32 check_validation_layers(void) {
  ArenaTemp vk_arena = arena_get_scratch(NULL, 0);

  u32 layer_count = 0;
  vkEnumerateInstanceLayerProperties(&layer_count, NULL);

  VkLayerProperties *available_layers =
      arena_push_array(vk_arena.arena, VkLayerProperties, layer_count);
  vkEnumerateInstanceLayerProperties(&layer_count, available_layers);

  b32 res = 0;
  for (u32 i = 0; i < sizeof(validation_layers) / sizeof(validation_layers[0]);
       ++i) {
    string validation_layer = str_cstring(validation_layers[i]);
    b32 layer_found         = 0;
    for (u32 j = 0; j < layer_count; ++j) {
      string curr_layer = str_cstring(available_layers[j].layerName);
      if (str_cmp(&validation_layer, &curr_layer)) {
        layer_found = 1;
        break;
      }
    }
    if (!layer_found) {
      res = 0;
      break;
    } else {
      res = 1;
    }
  }

  arena_release_scratch(&vk_arena);
  return (res);
}

internal VKAPI_ATTR VkBool32 VKAPI_CALL
debugCallback(VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
              VkDebugUtilsMessageTypeFlagsEXT messageType,
              const VkDebugUtilsMessengerCallbackDataEXT *pCallbackData,
              void *pUserData) {

  printf("validation layer: %s\n", pCallbackData->pMessage);

  return VK_FALSE;
}
