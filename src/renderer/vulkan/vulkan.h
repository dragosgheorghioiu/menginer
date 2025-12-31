#ifndef RENDERER_VULKAN_H_
#define RENDERER_VULKAN_H_

#include "../../utils/arena.h"
#include "../../utils/platform.h"

// volk
#include "../../third_party/volk/volk.c"
#include "../../third_party/volk/volk.h"

global_variable VkInstance instance;

internal void setup_renderer(void);

// TODO: should check if should call vkDestroy
// explicitly or should let the os handle the cleanup
// because most vk resources will be global
internal void cleanup_renderer(void);

#endif // RENDERER_VULKAN_H_
