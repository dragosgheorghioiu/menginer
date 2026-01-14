#ifndef RENDERER_VULKAN_H_
#define RENDERER_VULKAN_H_

#include "../../utils/platform.h"
#include "../../utils/strings.h"

#include "../../third_party/volk/volk.c"
#include "../../third_party/volk/volk.h"

#include "../../third_party/shaderc/libshaderc/include/shaderc/shaderc.h"

// validation layers
#ifdef _MENG_DEBUG_MODE
const b32 enable_validation_layers = 1;
#else
const b32 enable_validation_layers = 0;
#endif

typedef struct QueueFamilyIndex QueueFamilyIndex;
struct QueueFamilyIndex {
  b32 found;
  u32 index;
};

global_variable const char *const validation_layers[] = {
    "VK_LAYER_KHRONOS_validation"
};

typedef struct SwapChainSupportDetails SwapChainSupportDetails;
struct SwapChainSupportDetails {
    VkSurfaceCapabilitiesKHR capabilities;
    VkSurfaceFormatKHR* formats;
    VkPresentModeKHR* present_modes;
    u32 format_count;
    u32 present_mode_count;
};

typedef struct SwapChainImages SwapChainImages;
struct SwapChainImages {
  VkImage *images;
  u64 count;
};

typedef struct SwapChainImageViews SwapChainImageViews;
struct SwapChainImageViews {
  VkImageView *views;
  u64 count;
};


global_variable VkInstance                 instance              = { 0 };
global_variable VkDebugUtilsMessengerEXT   debugMessenger        = { 0 };
global_variable VkPhysicalDevice           physicalDevice        = { 0 };
global_variable VkDevice                   device                = { 0 };
global_variable VkPhysicalDeviceFeatures   deviceFeatures        = { 0 };
global_variable VkQueue                    graphicsQueue         = { 0 };
global_variable VkSurfaceKHR               surface               = { 0 };
global_variable VkSwapchainKHR             swapChain             = { 0 };
global_variable SwapChainImages            swapChainImages       = { 0 };
global_variable VkFormat                   swapChainImageFormat  = { 0 };
global_variable VkExtent2D                 swapChainExtent       = { 0 };
global_variable SwapChainImageViews        swapChainImageViews   = { 0 };
global_variable VkPipelineLayout           pipelineLayout        = { 0 };


internal void setup_renderer(void);
inline internal b32 check_validation_layers(void);
inline internal void pick_vulkan_device(void);
inline internal void create_surface(void);
inline internal SwapChainSupportDetails query_swap_chain_support(VkPhysicalDevice device);
inline internal void create_swapchain(void);
inline internal QueueFamilyIndex is_device_suitable(VkPhysicalDevice *device);
inline internal void create_image_views(void);
inline internal void create_graphics_pipeline(void);

internal VkShaderModule 
create_shader_module(char* shader_path, shaderc_shader_kind shader_kind);


// TODO: should check if should call vkDestroy
// explicitly or should let the os handle the cleanup
// because most vk resources will be static
internal void cleanup_renderer(void);

internal VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
    VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
    VkDebugUtilsMessageTypeFlagsEXT messageType,
    const VkDebugUtilsMessengerCallbackDataEXT *pCallbackData, void *pUserData);

#endif // RENDERER_VULKAN_H_
