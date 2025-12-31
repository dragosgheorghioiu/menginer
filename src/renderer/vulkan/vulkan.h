#ifndef RENDERER_VULKAN_H_
#define RENDERER_VULKAN_H_

#include "../../utils/platform.h"
#include "../../utils/strings.h"

// volk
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

global_variable VkInstance instance;

internal void setup_renderer(void);
internal b32 check_validation_layers(void);

// TODO: should check if should call vkDestroy
// explicitly or should let the os handle the cleanup
// because most vk resources will be global
internal void cleanup_renderer(void);

#endif // RENDERER_VULKAN_H_
