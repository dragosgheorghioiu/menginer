#ifndef RENDERER_VULKAN_H_
#define RENDERER_VULKAN_H_

#include "../../utils/platform.h"
#include "../../utils/strings.h"

#include "../../third_party/volk/volk.c"
#include "../../third_party/volk/volk.h"

// validation layers
#ifdef _MENG_DEBUG_MODE
const b32 enable_validation_layers = 1;
#else
const b32 enable_validation_layers = 0;
#endif

global_variable const char *const validation_layers[] = {
    "VK_LAYER_KHRONOS_validation"};

global_variable VkInstance instance = 0;
global_variable VkDebugUtilsMessengerEXT debugMessenger = 0;
global_variable VkPhysicalDevice physicalDevice = 0;

internal void setup_renderer(void);
inline internal b32 check_validation_layers(void);
inline internal void pick_vulkan_device(void);
internal b32 is_device_suitable(VkPhysicalDevice *device);

// TODO: should check if should call vkDestroy
// explicitly or should let the os handle the cleanup
// because most vk resources will be global
internal void cleanup_renderer(void);

internal VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
    VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
    VkDebugUtilsMessageTypeFlagsEXT messageType,
    const VkDebugUtilsMessengerCallbackDataEXT *pCallbackData, void *pUserData);

#endif // RENDERER_VULKAN_H_
