#include "vk.h"

#include "../../third_party/glfw/include/GLFW/glfw3.h"
#include "../../third_party/stb/stb_image.h"

#include "../../shader_manager/shader_manager.h"
#include "../../utils/arena.h"
#include "../../utils/os.h"
#include "../../utils/strings.h"
#include "../../window/glfw.h"
#include "vulkan/vulkan_core.h"

#include <stdio.h>
#include <string.h>

internal void setup_renderer(void) {
  meng_vk_arena = arena_alloc();

  if (volkInitialize() != VK_SUCCESS) {
    printf("could not init initialize volk");
    os_abort(1);
  }

  // validation layers
  if (enable_validation_layers && !check_validation_layers()) {
    os_abort(1);
  }

  // vulkan instance
  VkApplicationInfo appInfo = {
      .sType              = VK_STRUCTURE_TYPE_APPLICATION_INFO,
      .pApplicationName   = "menginer",
      .applicationVersion = VK_MAKE_VERSION(1, 0, 0),
      .pEngineName        = "No Engine",
      .engineVersion      = VK_MAKE_VERSION(1, 0, 0),
      .apiVersion         = VK_API_VERSION_1_0,
  };

  u32 glfwExtensionCount = 0;
  const char **glfwExtensions =
      glfwGetRequiredInstanceExtensions(&glfwExtensionCount);
  u32 enabled_extension_count                           = glfwExtensionCount;
  u32 enabled_layer_count                               = 0;
  const char *const *enabled_validation_layers          = NULL;
  VkDebugUtilsMessengerCreateInfoEXT *create_info_pnext = NULL;

  if (enable_validation_layers) {
    enabled_layer_count       = 1;
    enabled_validation_layers = validation_layers;

    ++enabled_extension_count;
  } else {
    enabled_layer_count = 0;
  }

#ifdef __APPLE__
  enabled_extension_count += 2;
#endif

  const char **extensions =
      arena_push_array(meng_vk_arena, const char *, enabled_extension_count);

  memcpy(extensions, glfwExtensions, glfwExtensionCount * sizeof(char *));

  if (enable_validation_layers) {
    extensions[glfwExtensionCount] = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
  }

  u32 ext_index = glfwExtensionCount;

#ifdef __APPLE__
  extensions[ext_index++] = VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME;
  extensions[ext_index++] = "VK_KHR_get_physical_device_properties2";
#endif

  if (enable_validation_layers) {
    extensions[ext_index++] = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
  }

  // debug messenger
  VkDebugUtilsMessengerCreateInfoEXT debugCreateInfo = {0};
  if (enable_validation_layers) {
    debugCreateInfo = (VkDebugUtilsMessengerCreateInfoEXT){
        .sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
        .messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT |
                           VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                           VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
        .messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                       VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                       VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT,
        .pfnUserCallback = debugCallback,
    };
    create_info_pnext = (VkDebugUtilsMessengerCreateInfoEXT *)&debugCreateInfo;
  }

  VkInstanceCreateInfo createInfo = {
      .sType                   = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
      .pApplicationInfo        = &appInfo,
      .enabledExtensionCount   = enabled_extension_count,
      .ppEnabledExtensionNames = extensions,
      .enabledLayerCount       = enabled_layer_count,
      .ppEnabledLayerNames     = enabled_validation_layers,
      .pNext                   = create_info_pnext,
#ifdef __APPLE__
      .flags = VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR
#endif
  };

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

  create_surface();
  pick_vulkan_device();
  create_swapchain();
  create_render_pass();
  create_layout_binding();
  create_graphics_pipeline();
  create_command_pool();
  create_command_buffers();
  create_image_views();
  create_texture_image();
  create_texture_image_sampler();
  create_3d_model();
  create_depth_resources();
  create_framebuffers();
  create_vertex_buffer();
  create_index_buffer();
  create_descriptor_pools();
  create_uniform_buffers();
  // NOTE: clean this up
  textureImageView = create_image_view(&textureImage, VK_FORMAT_R8G8B8A8_SRGB,
                                       VK_IMAGE_ASPECT_COLOR_BIT);
  create_descriptor_sets();
  create_sync_objects();
}

internal inline void create_swapchain(void) {
  SwapChainSupportDetails scsd = query_swap_chain_support(physicalDevice);

  // format
  VkSurfaceFormatKHR sf = scsd.formats[0];
  for (u32 i = 0; i < scsd.format_count; ++i) {
    VkSurfaceFormatKHR format = scsd.formats[i];
    if (format.format == VK_FORMAT_B8G8R8A8_SRGB &&
        format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
      sf = format;
      break;
    }
  }

  // presentation mode
  VkPresentModeKHR pm = VK_PRESENT_MODE_FIFO_KHR;
  for (u32 i = 0; i < scsd.present_mode_count; ++i) {
    VkPresentModeKHR present_mode = scsd.present_modes[i];
    if (present_mode == VK_PRESENT_MODE_MAILBOX_KHR) {
      pm = present_mode;
      break;
    }
  }

  // extent
  VkExtent2D swap_extent = {0};
  if (scsd.capabilities.currentExtent.width != UINT32_MAX) {
    swap_extent = scsd.capabilities.currentExtent;
  } else {
    i32 width = 0, height = 0;
    glfwGetFramebufferSize(window, &width, &height);

    VkExtent2D min_extent = scsd.capabilities.minImageExtent;
    VkExtent2D max_extent = scsd.capabilities.maxImageExtent;

    swap_extent = (VkExtent2D){
        .width  = CLAMP(min_extent.width, (u32)width, max_extent.width),
        .height = CLAMP(min_extent.height, (u32)height, max_extent.height),
    };
  }

  // image count
  u32 image_count =
      CLAMP_BOT(scsd.capabilities.minImageCount, MAX_FRAMES_IN_FLIGHT) + 1;
  if (scsd.capabilities.maxImageCount != 0)
    image_count = CLAMP_TOP(scsd.capabilities.maxImageCount, image_count);

  VkSwapchainCreateInfoKHR swapChainCreateInfo = {
      .sType            = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
      .surface          = surface,
      .minImageCount    = image_count,
      .imageFormat      = sf.format,
      .imageColorSpace  = sf.colorSpace,
      .imageExtent      = swap_extent,
      .imageArrayLayers = 1,
      .imageUsage       = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
      .imageSharingMode = VK_SHARING_MODE_EXCLUSIVE,
      .preTransform     = scsd.capabilities.currentTransform,
      .compositeAlpha   = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
      .presentMode      = pm,
      .clipped          = VK_TRUE,
      .oldSwapchain     = VK_NULL_HANDLE};

  if (vkCreateSwapchainKHR(device, &swapChainCreateInfo, NULL, &swapChain) !=
      VK_SUCCESS) {
    os_abort(1);
  }

  vkGetSwapchainImagesKHR(device, swapChain, &image_count, NULL);
  swapChainImages = (SwapChainImages){
      .images = arena_push_array(meng_vk_arena, VkImage, image_count),
      .count  = image_count};
  vkGetSwapchainImagesKHR(device, swapChain, &image_count,
                          swapChainImages.images);

  swapChainImageFormat = sf.format;
  swapChainExtent      = swap_extent;
}

internal inline SwapChainSupportDetails
query_swap_chain_support(VkPhysicalDevice device) {
  SwapChainSupportDetails scsd = {0};

  vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device, surface,
                                            &scsd.capabilities);

  vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &scsd.format_count,
                                       NULL);
  if (scsd.format_count != 0) {
    scsd.formats =
        arena_push_array(meng_vk_arena, VkSurfaceFormatKHR, scsd.format_count);
    vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &scsd.format_count,
                                         scsd.formats);
  }

  vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface,
                                            &scsd.present_mode_count, NULL);
  if (scsd.present_mode_count != 0) {
    scsd.present_modes = arena_push_array(meng_vk_arena, VkPresentModeKHR,
                                          scsd.present_mode_count);
    vkGetPhysicalDeviceSurfacePresentModesKHR(
        device, surface, &scsd.present_mode_count, scsd.present_modes);
  }

  return scsd;
}

internal void cleanup_renderer(void) {
  for (u32 i = 0; i < swapChainImages.count; ++i) {
    vkDestroySemaphore(device, renderFinishedSemaphores.semaphores[i], NULL);
  }
  for (u32 i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i) {
    vkDestroyFence(device, inFlightFences[i], NULL);
    vkDestroySemaphore(device, imageAvailableSemaphores.semaphores[i], NULL);
  }
  vkDestroyCommandPool(device, commandPool, NULL);
  for (u32 i = 0; i < swapChainFramebuffers.count; ++i) {
    vkDestroyFramebuffer(device, swapChainFramebuffers.fbs[i], NULL);
  }
  vkDestroyPipeline(device, graphicsPipeline, NULL);
  vkDestroyPipelineLayout(device, pipelineLayout, NULL);
  vkDestroyRenderPass(device, renderPass, NULL);
  for (u32 i = 0; i < swapChainImageViews.count; ++i) {
    vkDestroyImageView(device, swapChainImageViews.views[i], NULL);
  }
  vkDestroySwapchainKHR(device, swapChain, NULL);
  vkDestroyImage(device, textureImage, NULL);
  vkFreeMemory(device, textureImageMemory, NULL);
  vkDestroyImageView(device, textureImageView, NULL);
  vkDestroyImage(device, depthImage, NULL);
  vkFreeMemory(device, depthImageMemory, NULL);
  vkDestroyImageView(device, depthImageView, NULL);
  vkDestroySampler(device, textureSampler, NULL);
  vkDestroyBuffer(device, indexBuffer, NULL);
  vkFreeMemory(device, indexBufferMemory, NULL);
  vkDestroyBuffer(device, vertexBuffer, NULL);
  vkFreeMemory(device, vertexBufferMemory, NULL);
  for (u32 i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i) {
    vkDestroyBuffer(device, uniformBuffers[i], NULL);
    vkFreeMemory(device, uniformBuffersMemory[i], NULL);
  }
  vkDestroyDescriptorSetLayout(device, descriptorSetLayout, NULL);
  vkDestroyDescriptorPool(device, descriptorPool, NULL);
  if (enable_validation_layers) {
    vkDestroyDebugUtilsMessengerEXT(instance, debugMessenger, NULL);
  }
  vkDestroyDevice(device, NULL);
  vkDestroySurfaceKHR(instance, surface, NULL);
  vkDestroyInstance(instance, NULL);

  arena_clear(meng_vk_arena);
}

inline internal void pick_vulkan_device(void) {
  ArenaTemp scratch_arena = arena_get_scratch(NULL, 0);

  u32 device_count = 0;
  vkEnumeratePhysicalDevices(instance, &device_count, NULL);

  if (device_count == 0) {
    os_abort(1);
  }

  VkPhysicalDevice *physical_devices =
      arena_push_array(scratch_arena.arena, VkPhysicalDevice, device_count);
  vkEnumeratePhysicalDevices(instance, &device_count, physical_devices);

  QueueFamilyIndex familyIndex = {0};
  for (u32 i = 0; i < device_count; ++i) {
    familyIndex = find_graphics_qf_index(physical_devices + i);
    if (!familyIndex.found)
      continue;

    b32 presentSupport = 0;
    vkGetPhysicalDeviceSurfaceSupportKHR(physical_devices[i], familyIndex.index,
                                         surface, &presentSupport);
    if (familyIndex.found && presentSupport) {
      physicalDevice = physical_devices[i];
      break;
    }
  }

  if (!familyIndex.found) {
    // TODO: should find a queue with both graphics and presentation
    // capabilities
    os_abort(1);
  }

  f32 queuePriority                       = 1.0f;
  VkDeviceQueueCreateInfo queueCreateInfo = {
      .sType            = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
      .queueFamilyIndex = familyIndex.index,
      .queueCount       = 1,
      .pQueuePriorities = &queuePriority,
  };

  u32 available_extension_count = 0;
  vkEnumerateDeviceExtensionProperties(physicalDevice, NULL,
                                       &available_extension_count, NULL);
  VkExtensionProperties *available_extensions = arena_push_array(
      scratch_arena.arena, VkExtensionProperties, available_extension_count);
  vkEnumerateDeviceExtensionProperties(
      physicalDevice, NULL, &available_extension_count, available_extensions);

  const char *extensions[MAX_DEVICE_EXTENSION_COUNT];
  u32 extension_count           = 0;
  extensions[extension_count++] = VK_KHR_SWAPCHAIN_EXTENSION_NAME;

#ifdef __APPLE__
  b32 portability_available = 0;
  for (u32 i = 0; i < available_extension_count; ++i) {
    if (strcmp(available_extensions[i].extensionName,
               "VK_KHR_portability_subset") == 0) {
      portability_available = 1;
      break;
    }
  }

  if (portability_available) {
    extensions[extension_count++] = "VK_KHR_portability_subset";
  } else {
    os_abort(1);
  }
#endif

  deviceFeatures.samplerAnisotropy = VK_TRUE;
  VkDeviceCreateInfo createInfo    = {.sType =
                                          VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
                                      .pQueueCreateInfos       = &queueCreateInfo,
                                      .queueCreateInfoCount    = 1,
                                      .pEnabledFeatures        = &deviceFeatures,
                                      .enabledExtensionCount   = extension_count,
                                      .ppEnabledExtensionNames = extensions};

  if (vkCreateDevice(physicalDevice, &createInfo, NULL, &device) !=
      VK_SUCCESS) {
    os_abort(1);
  }

  volkLoadDevice(device);

  vkGetDeviceQueue(device, familyIndex.index, 0, &graphicsQueue);

  arena_release_scratch(&scratch_arena);
}

inline internal QueueFamilyIndex
find_graphics_qf_index(VkPhysicalDevice *device) {
  ArenaTemp scratch_arena = arena_get_scratch(NULL, 0);

  u32 queue_family_count = 0;
  vkGetPhysicalDeviceQueueFamilyProperties(*device, &queue_family_count, NULL);

  VkQueueFamilyProperties *queue_families = arena_push_array(
      scratch_arena.arena, VkQueueFamilyProperties, queue_family_count);
  vkGetPhysicalDeviceQueueFamilyProperties(*device, &queue_family_count,
                                           queue_families);

  for (u32 i = 0; i < queue_family_count; ++i) {
    if (queue_families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
      return (QueueFamilyIndex){
          .found = 1,
          .index = i,
      };
    }
  }

  return (QueueFamilyIndex){
      .found = 0,
      .index = 0,
  };

  arena_release_scratch(&scratch_arena);
}

internal inline void create_surface(void) {
  if (glfwCreateWindowSurface(instance, window, NULL, &surface) != VK_SUCCESS) {
    os_abort(1);
  }
}

inline internal b32 check_validation_layers(void) {
  ArenaTemp scratch_arena = arena_get_scratch(NULL, 0);

  u32 layer_count = 0;
  vkEnumerateInstanceLayerProperties(&layer_count, NULL);

  VkLayerProperties *available_layers =
      arena_push_array(scratch_arena.arena, VkLayerProperties, layer_count);
  vkEnumerateInstanceLayerProperties(&layer_count, available_layers);

  b32 res = 0;
  for (u32 i = 0; i < sizeof(validation_layers) / sizeof(validation_layers[0]);
       ++i) {
    String validation_layer = str_from_cstr(validation_layers[i]);
    b32 layer_found         = 0;
    for (u32 j = 0; j < layer_count; ++j) {
      String curr_layer = str_from_cstr(available_layers[j].layerName);
      if (str_eq(&validation_layer, &curr_layer)) {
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

  arena_release_scratch(&scratch_arena);
  return (res);
}

internal VKAPI_ATTR VkBool32 VKAPI_CALL
debugCallback(VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
              VkDebugUtilsMessageTypeFlagsEXT messageType,
              const VkDebugUtilsMessengerCallbackDataEXT *pCallbackData,
              void *pUserData) {
  UNUSED(messageSeverity);
  UNUSED(messageType);
  UNUSED(pUserData);

  printf("validation layer: %s\n", pCallbackData->pMessage);

  return VK_FALSE;
}

inline internal void create_image_views(void) {
  swapChainImageViews.views =
      arena_push_array(meng_vk_arena, VkImageView, swapChainImages.count);
  swapChainImageViews.count = swapChainImages.count;

  for (u32 i = 0; i < swapChainImages.count; ++i) {
    VkImageViewCreateInfo create_info = {
        .sType            = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image            = swapChainImages.images[i],
        .viewType         = VK_IMAGE_VIEW_TYPE_2D,
        .format           = swapChainImageFormat,
        .components       = {.r = VK_COMPONENT_SWIZZLE_IDENTITY,
                             .g = VK_COMPONENT_SWIZZLE_IDENTITY,
                             .b = VK_COMPONENT_SWIZZLE_IDENTITY,
                             .a = VK_COMPONENT_SWIZZLE_IDENTITY},
        .subresourceRange = {.aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT,
                             .baseMipLevel   = 0,
                             .levelCount     = 1,
                             .baseArrayLayer = 0,
                             .layerCount     = 1},
    };

    if (vkCreateImageView(device, &create_info, NULL,
                          &swapChainImageViews.views[i]) != VK_SUCCESS) {
      os_abort(1);
    }
  }
}

inline internal void create_graphics_pipeline(void) {
  // shader modules
  VkShaderModule vert_shader_module = create_shader_module(
      (u8 *)"./src/shader_manager/base_shaders/__mengine_base.vert",
      shaderc_vertex_shader);
  VkShaderModule frag_shader_module = create_shader_module(
      (u8 *)"./src/shader_manager/base_shaders/__mengine_base.frag",
      shaderc_fragment_shader);

  VkPipelineShaderStageCreateInfo vert_shader_stage_info = {
      .sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
      .stage  = VK_SHADER_STAGE_VERTEX_BIT,
      .module = vert_shader_module,
      .pName  = "main"};

  VkPipelineShaderStageCreateInfo frag_shader_stage_info = {
      .sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
      .stage  = VK_SHADER_STAGE_FRAGMENT_BIT,
      .module = frag_shader_module,
      .pName  = "main"};

  VkPipelineShaderStageCreateInfo shader_stages[] = {vert_shader_stage_info,
                                                     frag_shader_stage_info};

  // vertex info
  VkVertexInputBindingDescription bdescs = get_binding_description();
  AttributeDescriptions adescs           = get_attribute_descriptions();

  VkPipelineVertexInputStateCreateInfo vis_ci = {
      .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
      .vertexBindingDescriptionCount   = 1,
      .pVertexBindingDescriptions      = &bdescs,
      .vertexAttributeDescriptionCount = adescs.count,
      .pVertexAttributeDescriptions    = adescs.viad};

  // input assembly
  VkPipelineInputAssemblyStateCreateInfo ias_ci = {
      .sType    = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
      .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
      .primitiveRestartEnable = VK_FALSE};

  // dynamic state
  VkDynamicState dynamicStates[]         = {VK_DYNAMIC_STATE_VIEWPORT,
                                            VK_DYNAMIC_STATE_SCISSOR};
  VkPipelineDynamicStateCreateInfo ds_ci = {
      .sType             = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
      .dynamicStateCount = 2,
      .pDynamicStates    = dynamicStates};

  // viewport + scissor
  VkViewport viewport = {.x        = 0.0f,
                         .y        = 0.0f,
                         .width    = (f32)swapChainExtent.width,
                         .height   = (f32)swapChainExtent.height,
                         .minDepth = 0.0f,
                         .maxDepth = 1.0f};

  VkRect2D scissor = {.offset = {0, 0}, .extent = swapChainExtent};

  VkPipelineViewportStateCreateInfo vs = {
      .sType         = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
      .viewportCount = 1,
      .scissorCount  = 1};

  // rasterizer
  VkPipelineRasterizationStateCreateInfo r_ci = {
      .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
      .depthClampEnable        = VK_FALSE,
      .rasterizerDiscardEnable = VK_FALSE,
      .polygonMode             = VK_POLYGON_MODE_FILL,
      .lineWidth               = 1.0f,
      .cullMode                = VK_CULL_MODE_BACK_BIT,
      .frontFace               = VK_FRONT_FACE_COUNTER_CLOCKWISE};

  // multisampling
  VkPipelineMultisampleStateCreateInfo mm_ci = {
      .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
      .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
  };

  // color blending
  VkPipelineColorBlendAttachmentState cbas = {
      .colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                        VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT,
      .blendEnable         = VK_FALSE,
      .srcColorBlendFactor = VK_BLEND_FACTOR_ONE,
      .dstColorBlendFactor = VK_BLEND_FACTOR_ZERO,
      .colorBlendOp        = VK_BLEND_OP_ADD,
      .srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE,
      .dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO,
      .alphaBlendOp        = VK_BLEND_OP_ADD,
  };

  VkPipelineColorBlendStateCreateInfo cb_ci = {
      .sType         = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
      .logicOpEnable = VK_FALSE,
      .logicOp       = VK_LOGIC_OP_COPY,
      .attachmentCount = 1,
      .pAttachments    = &cbas};

  // pipeline layout (uniforms)
  VkPipelineLayoutCreateInfo p_ci = {
      .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
      .setLayoutCount         = 1,
      .pSetLayouts            = &descriptorSetLayout,
      .pushConstantRangeCount = 0,
      .pPushConstantRanges    = NULL};

  if (vkCreatePipelineLayout(device, &p_ci, NULL, &pipelineLayout) !=
      VK_SUCCESS) {
    os_abort(1);
  }

  // depth
  VkPipelineDepthStencilStateCreateInfo depth_stencil_state = {
      .sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
      .depthTestEnable       = VK_TRUE,
      .depthWriteEnable      = VK_TRUE,
      .depthCompareOp        = VK_COMPARE_OP_LESS,
      .depthBoundsTestEnable = VK_FALSE,
      .stencilTestEnable     = VK_FALSE};

  // graphics pipeline
  VkGraphicsPipelineCreateInfo gp_ci = {
      .sType               = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
      .stageCount          = 2,
      .pStages             = shader_stages,
      .pVertexInputState   = &vis_ci,
      .pInputAssemblyState = &ias_ci,
      .pViewportState      = &vs,
      .pRasterizationState = &r_ci,
      .pMultisampleState   = &mm_ci,
      .pColorBlendState    = &cb_ci,
      .pDynamicState       = &ds_ci,
      .layout              = pipelineLayout,
      .renderPass          = renderPass,
      .subpass             = 0,
      .pDepthStencilState  = &depth_stencil_state,
  };

  if (vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &gp_ci, NULL,
                                &graphicsPipeline) != VK_SUCCESS) {
    os_abort(1);
  }

  vkDestroyShaderModule(device, frag_shader_module, NULL);
  vkDestroyShaderModule(device, vert_shader_module, NULL);
}

internal VkShaderModule create_shader_module(u8 *shader_path,
                                             shaderc_shader_kind shader_kind) {
  shaderc_compilation_result_t res = compile_shader(shader_path, shader_kind);

  VkShaderModuleCreateInfo createInfo = {
      .sType    = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
      .codeSize = shaderc_result_get_length(res),
      .pCode    = (u32 *)shaderc_result_get_bytes(res),
  };

  VkShaderModule shader_module;
  if (vkCreateShaderModule(device, &createInfo, NULL, &shader_module) !=
      VK_SUCCESS) {
    os_abort(1);
  }

  return shader_module;
}

inline internal void create_render_pass(void) {
  VkSubpassDependency dependency = {
      .srcSubpass   = VK_SUBPASS_EXTERNAL,
      .dstSubpass   = 0,
      .srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
                      VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,
      .srcAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
      .dstStageMask  = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
                      VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT,
      .dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT |
                       VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT};

  VkAttachmentDescription color_ad = {
      .format         = swapChainImageFormat,
      .samples        = VK_SAMPLE_COUNT_1_BIT,
      .loadOp         = VK_ATTACHMENT_LOAD_OP_CLEAR,
      .storeOp        = VK_ATTACHMENT_STORE_OP_STORE,
      .stencilLoadOp  = VK_ATTACHMENT_LOAD_OP_DONT_CARE,
      .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
      .initialLayout  = VK_IMAGE_LAYOUT_UNDEFINED,
      .finalLayout    = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR};

  VkAttachmentDescription depth_ad = {
      .format         = VK_FORMAT_D32_SFLOAT,
      .samples        = VK_SAMPLE_COUNT_1_BIT,
      .loadOp         = VK_ATTACHMENT_LOAD_OP_CLEAR,
      .storeOp        = VK_ATTACHMENT_STORE_OP_DONT_CARE,
      .stencilLoadOp  = VK_ATTACHMENT_LOAD_OP_DONT_CARE,
      .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
      .initialLayout  = VK_IMAGE_LAYOUT_UNDEFINED,
      .finalLayout    = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};

  VkAttachmentReference color_ar = {
      .attachment = 0, .layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
  VkAttachmentReference depth_ar = {
      .attachment = 1,
      .layout     = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};

  VkSubpassDescription sd = {.pipelineBindPoint =
                                 VK_PIPELINE_BIND_POINT_GRAPHICS,
                             .colorAttachmentCount    = 1,
                             .pColorAttachments       = &color_ar,
                             .pDepthStencilAttachment = &depth_ar};

  VkAttachmentDescription attachments[2] = {color_ad, depth_ad};

  VkRenderPassCreateInfo rp_ci = {.sType =
                                      VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO,
                                  .attachmentCount = 2,
                                  .pAttachments    = attachments,
                                  .subpassCount    = 1,
                                  .pSubpasses      = &sd,
                                  .dependencyCount = 1,
                                  .pDependencies   = &dependency};

  if (vkCreateRenderPass(device, &rp_ci, NULL, &renderPass) != VK_SUCCESS) {
    os_abort(1);
  }
}

internal inline void create_framebuffers(void) {
  swapChainFramebuffers = (SwapChainFramebuffers){
      .count = swapChainImages.count,
      .fbs   = arena_push_array(meng_vk_arena, VkFramebuffer,
                                swapChainImages.count)};

  for (u32 i = 0; i < swapChainFramebuffers.count; ++i) {
    VkImageView attachments[2] = {swapChainImageViews.views[i], depthImageView};
    VkFramebufferCreateInfo fb_ci = {
        .sType           = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,
        .renderPass      = renderPass,
        .attachmentCount = 2,
        .pAttachments    = attachments,
        .width           = swapChainExtent.width,
        .height          = swapChainExtent.height,
        .layers          = 1};

    if (vkCreateFramebuffer(device, &fb_ci, NULL,
                            &swapChainFramebuffers.fbs[i]) != VK_SUCCESS) {
      os_abort(1);
    }
  }
}

internal inline void create_command_pool(void) {
  VkCommandPoolCreateInfo cmdp_ci = {
      .sType            = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
      .flags            = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
      .queueFamilyIndex = find_graphics_qf_index(&physicalDevice).index};

  if (vkCreateCommandPool(device, &cmdp_ci, NULL, &commandPool) != VK_SUCCESS) {
    os_abort(1);
  }
}

internal inline void create_command_buffers(void) {
  VkCommandBufferAllocateInfo cb_ai = {
      .sType              = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
      .commandPool        = commandPool,
      .level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
      .commandBufferCount = MAX_FRAMES_IN_FLIGHT};

  if (vkAllocateCommandBuffers(device, &cb_ai, commandBuffers) != VK_SUCCESS) {
    os_abort(1);
  }
}

inline internal void record_command_buffer(VkCommandBuffer command_buffer,
                                           u32 image_index) {
  VkCommandBufferBeginInfo cb_bi = {
      .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
  };

  if (vkBeginCommandBuffer(command_buffer, &cb_bi) != VK_SUCCESS) {
    os_abort(1);
  }

  VkClearValue cl_values[2]   = {{.color = {0.0f, 0.0f, 0.0f, 0.0f}},
                                 {.depthStencil = {1.0f, 0.0f}}};
  VkRenderPassBeginInfo rp_bi = {
      .sType           = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
      .renderPass      = renderPass,
      .framebuffer     = swapChainFramebuffers.fbs[image_index],
      .renderArea      = {.offset = {0, 0}, .extent = swapChainExtent},
      .clearValueCount = 2,
      .pClearValues    = cl_values};

  vkCmdBeginRenderPass(command_buffer, &rp_bi, VK_SUBPASS_CONTENTS_INLINE);
  vkCmdBindPipeline(command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
                    graphicsPipeline);

  VkViewport viewport = {.x        = 0.0f,
                         .y        = 0.0f,
                         .width    = (f32)swapChainExtent.width,
                         .height   = (f32)(swapChainExtent.height),
                         .minDepth = 0.0f,
                         .maxDepth = 1.0f};
  vkCmdSetViewport(command_buffer, 0, 1, &viewport);

  VkRect2D scissor = {.offset = {0, 0}, .extent = swapChainExtent};
  vkCmdSetScissor(command_buffer, 0, 1, &scissor);

  VkBuffer vertexBuffers[] = {vertexBuffer};
  u64 offsets[]            = {0};
  vkCmdBindVertexBuffers(command_buffer, 0, 1, vertexBuffers, offsets);
  vkCmdBindIndexBuffer(command_buffer, indexBuffer, 0, VK_INDEX_TYPE_UINT32);

  vkCmdBindDescriptorSets(command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
                          pipelineLayout, 0, 1, &descriptorSets[currentFrame],
                          0, NULL);
  vkCmdDrawIndexed(command_buffer, indices.count, 1, 0, 0, 0);

  vkCmdEndRenderPass(command_buffer);
  if (vkEndCommandBuffer(command_buffer) != VK_SUCCESS) {
    os_abort(1);
  }
}

inline internal void create_sync_objects(void) {
  VkSemaphoreCreateInfo sm_ci = {.sType =
                                     VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
  VkFenceCreateInfo f_ci      = {.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
                                 .flags = VK_FENCE_CREATE_SIGNALED_BIT};

  imageAvailableSemaphores =
      (Semaphores){.count      = MAX_FRAMES_IN_FLIGHT,
                   .semaphores = arena_push_array(meng_vk_arena, VkSemaphore,
                                                  MAX_FRAMES_IN_FLIGHT)};

  renderFinishedSemaphores =
      (Semaphores){.count      = swapChainImages.count,
                   .semaphores = arena_push_array(meng_vk_arena, VkSemaphore,
                                                  swapChainImages.count)};

  for (u32 i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i) {
    if (vkCreateSemaphore(device, &sm_ci, NULL,
                          &imageAvailableSemaphores.semaphores[i]) !=
        VK_SUCCESS) {
      os_abort(1);
    }
    if (vkCreateFence(device, &f_ci, NULL, &inFlightFences[i]) != VK_SUCCESS) {
      os_abort(1);
    }
  }

  for (u32 i = 0; i < swapChainImages.count; ++i) {
    if (vkCreateSemaphore(device, &sm_ci, NULL,
                          &renderFinishedSemaphores.semaphores[i]) !=
        VK_SUCCESS) {
      os_abort(1);
    }
  }
}

inline internal void draw_frame(void) {
  vkWaitForFences(device, 1, &inFlightFences[currentFrame], 1, UINT64_MAX);

  u32 image_index = 0;
  VkResult acquire_result =
      vkAcquireNextImageKHR(device, swapChain, UINT64_MAX,
                            imageAvailableSemaphores.semaphores[currentFrame],
                            VK_NULL_HANDLE, &image_index);

  if (acquire_result == VK_ERROR_OUT_OF_DATE_KHR) {
    recreate_swapchain();
    return;
  } else if (acquire_result != VK_SUCCESS &&
             acquire_result != VK_SUBOPTIMAL_KHR) {
    os_abort(1);
  }

  vkResetFences(device, 1, &inFlightFences[currentFrame]);

  vkResetCommandBuffer(commandBuffers[currentFrame], 0);
  record_command_buffer(commandBuffers[currentFrame], image_index);

  update_uniform_buffer(currentFrame);

  VkPipelineStageFlags wait_stages[] = {
      VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};

  VkSubmitInfo si = {
      .sType              = VK_STRUCTURE_TYPE_SUBMIT_INFO,
      .waitSemaphoreCount = 1,
      .pWaitSemaphores    = &imageAvailableSemaphores.semaphores[currentFrame],
      .pWaitDstStageMask  = wait_stages,
      .commandBufferCount = 1,
      .pCommandBuffers    = &commandBuffers[currentFrame],
      .signalSemaphoreCount = 1,
      .pSignalSemaphores    = &renderFinishedSemaphores.semaphores[image_index],
  };

  if (vkQueueSubmit(graphicsQueue, 1, &si, inFlightFences[currentFrame]) !=
      VK_SUCCESS) {
    os_abort(1);
  }

  VkPresentInfoKHR pi = {.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
                         .waitSemaphoreCount = 1,
                         .pWaitSemaphores =
                             &renderFinishedSemaphores.semaphores[image_index],
                         .swapchainCount = 1,
                         .pSwapchains    = &swapChain,
                         .pImageIndices  = &image_index};

  VkResult present_result = vkQueuePresentKHR(graphicsQueue, &pi);

  if (present_result == VK_ERROR_OUT_OF_DATE_KHR ||
      present_result == VK_SUBOPTIMAL_KHR || framebufferResized) {
    framebufferResized = 0;
    recreate_swapchain();
  } else if (present_result != VK_SUCCESS) {
    os_abort(1);
  }

  currentFrame = (currentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
}

inline internal void recreate_swapchain(void) {
  i32 width = 0, height = 0;
  glfwGetFramebufferSize(window, &width, &height);

  while (width == 0 || height == 0) {
    glfwGetFramebufferSize(window, &width, &height);
    glfwWaitEvents();
  }

  vkDeviceWaitIdle(device);

  cleanup_swapchain();

  create_swapchain();
  create_image_views();
  create_depth_resources();
  create_framebuffers();
}

inline internal void cleanup_swapchain(void) {
  vkDestroyImage(device, depthImage, NULL);
  vkFreeMemory(device, depthImageMemory, NULL);
  vkDestroyImageView(device, depthImageView, NULL);
  for (u32 i = 0; i < swapChainFramebuffers.count; ++i) {
    vkDestroyFramebuffer(device, swapChainFramebuffers.fbs[i], NULL);
  }

  for (u32 i = 0; i < swapChainImageViews.count; ++i) {
    vkDestroyImageView(device, swapChainImageViews.views[i], NULL);
  }

  vkDestroySwapchainKHR(device, swapChain, NULL);
}

inline internal void create_buffer(u64 size, VkBufferUsageFlags usage,
                                   VkMemoryPropertyFlags properties,
                                   VkBuffer *buffer,
                                   VkDeviceMemory *bufferMemory) {
  VkBufferCreateInfo b_ci = {.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
                             .size  = size,
                             .usage = usage,
                             .sharingMode = VK_SHARING_MODE_EXCLUSIVE};

  if (vkCreateBuffer(device, &b_ci, NULL, buffer) != VK_SUCCESS) {
    os_abort(1);
  }

  VkMemoryRequirements mem_reqs = {0};
  vkGetBufferMemoryRequirements(device, *buffer, &mem_reqs);

  u32 memory_type_index = find_memory_type(mem_reqs.memoryTypeBits, properties);

  VkMemoryAllocateInfo mem_ai = {
      .sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
      .memoryTypeIndex = memory_type_index,
      .allocationSize  = mem_reqs.size,
  };

  if (vkAllocateMemory(device, &mem_ai, NULL, bufferMemory) != VK_SUCCESS) {
    os_abort(1);
  }

  vkBindBufferMemory(device, *buffer, *bufferMemory, 0);
}

inline internal void create_vertex_buffer(void) {
  u64 buffer_size = sizeof(Vertex) * vertices.count;

  VkBuffer staging_buffer;
  VkDeviceMemory staging_buffer_memory;
  create_buffer(buffer_size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                    VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                &staging_buffer, &staging_buffer_memory);

  void *data;
  vkMapMemory(device, staging_buffer_memory, 0, buffer_size, 0, &data);
  memcpy(data, vertices.verts, buffer_size);
  vkUnmapMemory(device, staging_buffer_memory);

  create_buffer(
      buffer_size,
      VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
      VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, &vertexBuffer, &vertexBufferMemory);

  copy_buffer(staging_buffer, vertexBuffer, buffer_size);

  vkDestroyBuffer(device, staging_buffer, NULL);
  vkFreeMemory(device, staging_buffer_memory, NULL);
}

inline internal void create_index_buffer(void) {
  u64 buffer_size = sizeof(u32) * indices.count;

  VkBuffer staging_buffer;
  VkDeviceMemory staging_buffer_memory;
  create_buffer(buffer_size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                    VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                &staging_buffer, &staging_buffer_memory);

  void *data;
  vkMapMemory(device, staging_buffer_memory, 0, buffer_size, 0, &data);
  memcpy(data, indices.indices, buffer_size);
  vkUnmapMemory(device, staging_buffer_memory);

  create_buffer(
      buffer_size,
      VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
      VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, &indexBuffer, &indexBufferMemory);

  copy_buffer(staging_buffer, indexBuffer, buffer_size);

  vkDestroyBuffer(device, staging_buffer, NULL);
  vkFreeMemory(device, staging_buffer_memory, NULL);
}

inline internal void copy_buffer(VkBuffer src, VkBuffer dest, u64 size) {
  VkCommandBufferAllocateInfo cb_ai = {
      .sType              = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
      .commandBufferCount = 1,
      .level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
      .commandPool        = commandPool};

  VkCommandBuffer cb = 0;
  vkAllocateCommandBuffers(device, &cb_ai, &cb);

  VkCommandBufferBeginInfo cb_bi = {
      .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
      .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};

  // recording command buffer
  vkBeginCommandBuffer(cb, &cb_bi);
  VkBufferCopy copy_region = {.srcOffset = 0, .dstOffset = 0, .size = size};

  vkCmdCopyBuffer(cb, src, dest, 1, &copy_region);

  vkEndCommandBuffer(cb);

  // submit command buffer to queue
  VkSubmitInfo si = {.sType              = VK_STRUCTURE_TYPE_SUBMIT_INFO,
                     .commandBufferCount = 1,
                     .pCommandBuffers    = &cb};

  vkQueueSubmit(graphicsQueue, 1, &si, VK_NULL_HANDLE);
  vkQueueWaitIdle(graphicsQueue);

  vkFreeCommandBuffers(device, commandPool, 1, &cb);
}

inline internal u32 find_memory_type(u32 type_filter,
                                     VkMemoryPropertyFlags property_flags) {
  VkPhysicalDeviceMemoryProperties mem_props = {0};
  vkGetPhysicalDeviceMemoryProperties(physicalDevice, &mem_props);

  for (u32 i = 0; i < mem_props.memoryTypeCount; ++i) {
    if (type_filter & (1 << i) &&
        (mem_props.memoryTypes[i].propertyFlags & property_flags)) {
      return i;
    }
  }

  os_abort(1);
  // NOTE: SHOULD NOT GET HERE
  return -1;
}

inline internal void create_layout_binding(void) {
  VkDescriptorSetLayoutBinding uniform_layout_binding = {
      .binding         = 0,
      .descriptorCount = 1,
      .descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
      .stageFlags      = VK_SHADER_STAGE_VERTEX_BIT};

  VkDescriptorSetLayoutBinding combined_image_sampler_layout_binding = {
      .binding         = 1,
      .descriptorCount = 1,
      .descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
      .stageFlags      = VK_SHADER_STAGE_FRAGMENT_BIT};

  VkDescriptorSetLayoutBinding layout_bindings[2] = {
      uniform_layout_binding, combined_image_sampler_layout_binding};

  VkDescriptorSetLayoutCreateInfo layoutInfo = {
      .sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
      .bindingCount = 2,
      .pBindings    = layout_bindings};

  if (vkCreateDescriptorSetLayout(device, &layoutInfo, NULL,
                                  &descriptorSetLayout) != VK_SUCCESS) {
    os_abort(1);
  }
}

inline internal void create_uniform_buffers(void) {
  u64 buffer_size = sizeof(UniformBufferObject);

  for (u32 i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i) {
    create_buffer(buffer_size, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                  VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                      VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                  &uniformBuffers[i], &uniformBuffersMemory[i]);
    vkMapMemory(device, uniformBuffersMemory[i], 0, buffer_size, 0,
                &uniformBuffersMapped[i]);
  }
}

inline internal void update_uniform_buffer(u32 currentFrame) {
  UniformBufferObject ubo = {0};

  vec3 axis = {0.0f, 0.0f, 1.0f};
  glm_mat4_identity(ubo.model);
  glm_mat4_identity(ubo.view);
  glm_mat4_identity(ubo.proj);
  u64 elapsed_us  = os_now_microseconds() - precision_timer;
  f32 elapsed_sec = (f32)elapsed_us / 1000000.0f;
  f32 angle       = elapsed_sec * glm_rad(45.0f);
  glm_rotate(ubo.model, angle, axis);

  vec3 eye    = {2.0f, 2.0f, 2.0f};
  vec3 center = {0.0f, 0.0f, 0.0f};
  vec3 up     = {0.0f, 0.0f, 1.0f};
  glm_lookat(eye, center, up, ubo.view);

  glm_perspective(glm_rad(45.0f),
                  swapChainExtent.width / (f32)swapChainExtent.height, 0.1f,
                  10.0f, ubo.proj);
  ubo.proj[1][1] *= -1;

  memcpy(uniformBuffersMapped[currentFrame], &ubo, sizeof(ubo));
}

inline internal void create_descriptor_pools(void) {
  VkDescriptorPoolSize uniform_pool_size = {
      .type            = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
      .descriptorCount = (u32)MAX_FRAMES_IN_FLIGHT,
  };
  VkDescriptorPoolSize combined_image_sampler_pool_size = {
      .type            = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
      .descriptorCount = (u32)MAX_FRAMES_IN_FLIGHT,
  };

  VkDescriptorPoolSize pool_sizes[2] = {uniform_pool_size,
                                        combined_image_sampler_pool_size};

  VkDescriptorPoolCreateInfo pool_ci = {
      .sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
      .poolSizeCount = 2,
      .pPoolSizes    = pool_sizes,
      .maxSets       = MAX_FRAMES_IN_FLIGHT,
  };

  if (vkCreateDescriptorPool(device, &pool_ci, NULL, &descriptorPool) !=
      VK_SUCCESS) {
    os_abort(1);
  }
}

inline internal void create_descriptor_sets(void) {
  VkDescriptorSetLayout layouts[MAX_FRAMES_IN_FLIGHT] = {0};
  for (u32 i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i) {
    layouts[i] = descriptorSetLayout;
  }

  VkDescriptorSetAllocateInfo allocInfo = {
      .sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
      .descriptorPool     = descriptorPool,
      .descriptorSetCount = MAX_FRAMES_IN_FLIGHT,
      .pSetLayouts        = layouts,
  };

  if (vkAllocateDescriptorSets(device, &allocInfo, descriptorSets) !=
      VK_SUCCESS) {
    os_abort(1);
  }

  for (u32 i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i) {
    VkDescriptorBufferInfo uniform_d_bi = {.buffer = uniformBuffers[i],
                                           .offset = 0,
                                           .range =
                                               sizeof(UniformBufferObject)};

    VkDescriptorImageInfo combined_image_sampler_d_bi = {
        .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
        .sampler     = textureSampler,
        .imageView   = textureImageView};

    VkWriteDescriptorSet descriptorWrites[2] = {
        {.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
         .dstSet          = descriptorSets[i],
         .dstBinding      = 0,
         .dstArrayElement = 0,
         .descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
         .descriptorCount = 1,
         .pBufferInfo     = &uniform_d_bi},
        {.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
         .dstSet          = descriptorSets[i],
         .dstBinding      = 1,
         .dstArrayElement = 0,
         .descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
         .descriptorCount = 1,
         .pImageInfo      = &combined_image_sampler_d_bi}};

    vkUpdateDescriptorSets(device, 2, descriptorWrites, 0, NULL);
  }
}

inline internal void create_texture_image(void) {
  i32 width    = 0;
  i32 height   = 0;
  i32 channels = 0;

  stbi_set_flip_vertically_on_load(1);
  u8 *pixels = stbi_load("src/assets/models/viking_room.png", &width, &height,
                         &channels, STBI_rgb_alpha);
  u64 image_size = width * height * STBI_rgb_alpha;

  if (!pixels) {
    printf("failed to load texture: %s\n", stbi_failure_reason());
    return;
  }

  VkBuffer staging_buffer              = {0};
  VkDeviceMemory staging_buffer_memory = {0};

  create_buffer(image_size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                    VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                &staging_buffer, &staging_buffer_memory);

  void *data = 0;
  vkMapMemory(device, staging_buffer_memory, 0, image_size, 0, &data);
  memcpy(data, pixels, image_size);
  vkUnmapMemory(device, staging_buffer_memory);

  stbi_image_free(pixels);

  create_image(width, height, VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_TILING_OPTIMAL,
               VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
               VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, &textureImage,
               &textureImageMemory);

  VkCommandBufferAllocateInfo cb_ai = {
      .sType              = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
      .commandBufferCount = 1,
      .level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
      .commandPool        = commandPool};

  VkCommandBuffer cb = 0;
  vkAllocateCommandBuffers(device, &cb_ai, &cb);

  VkCommandBufferBeginInfo cb_bi = {
      .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
      .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};

  vkBeginCommandBuffer(cb, &cb_bi);
  // ===========================================================================================

  transition_image_layout(&cb, textureImage, VK_FORMAT_R8G8B8A8_SRGB,
                          VK_IMAGE_LAYOUT_UNDEFINED,
                          VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
  copy_buffer_image(&cb, staging_buffer, textureImage, width, height);
  transition_image_layout(&cb, textureImage, VK_FORMAT_R8G8B8A8_SRGB,
                          VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                          VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

  // ===========================================================================================
  vkEndCommandBuffer(cb);

  VkSubmitInfo si = {.sType              = VK_STRUCTURE_TYPE_SUBMIT_INFO,
                     .commandBufferCount = 1,
                     .pCommandBuffers    = &cb};

  vkQueueSubmit(graphicsQueue, 1, &si, VK_NULL_HANDLE);
  vkQueueWaitIdle(graphicsQueue);

  vkFreeCommandBuffers(device, commandPool, 1, &cb);

  vkDestroyBuffer(device, staging_buffer, NULL);
  vkFreeMemory(device, staging_buffer_memory, NULL);
}

inline internal void create_image(u32 width, u32 height, VkFormat format,
                                  VkImageTiling tiling, VkImageUsageFlags usage,
                                  VkMemoryPropertyFlags properties,
                                  VkImage *img, VkDeviceMemory *img_mem) {
  VkImageCreateInfo image_ci = {
      .sType         = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
      .imageType     = VK_IMAGE_TYPE_2D,
      .extent        = {.height = height, .width = width, .depth = 1},
      .mipLevels     = 1,
      .arrayLayers   = 1,
      .format        = format,
      .tiling        = tiling,
      .usage         = usage,
      .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
      .sharingMode   = VK_SHARING_MODE_EXCLUSIVE,
      .samples       = VK_SAMPLE_COUNT_1_BIT};

  if (vkCreateImage(device, &image_ci, NULL, img) != VK_SUCCESS) {
    os_abort(1);
  }

  VkMemoryRequirements ti_mr = {0};
  vkGetImageMemoryRequirements(device, *img, &ti_mr);

  VkMemoryAllocateInfo m_ai = {
      .sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
      .memoryTypeIndex = find_memory_type(ti_mr.memoryTypeBits, properties),
      .allocationSize  = ti_mr.size,
  };

  if (vkAllocateMemory(device, &m_ai, NULL, img_mem) != VK_SUCCESS) {
    os_abort(1);
  }

  vkBindImageMemory(device, *img, *img_mem, 0);
}

inline internal void transition_image_layout(VkCommandBuffer *command_buffer,
                                             VkImage img, VkFormat format,
                                             VkImageLayout old_layout,
                                             VkImageLayout layout) {
  VkImageMemoryBarrier barrier = {
      .sType               = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
      .oldLayout           = old_layout,
      .newLayout           = layout,
      .image               = img,
      .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
      .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
      .subresourceRange =
          {.aspectMask =
               layout == VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL
                   ? VK_IMAGE_ASPECT_DEPTH_BIT
                   : VK_IMAGE_ASPECT_COLOR_BIT,
           .baseArrayLayer = 0,
           .baseMipLevel   = 0,
           .levelCount     = 1,
           .layerCount     = 1},
  };

  VkPipelineStageFlags sourceStage;
  VkPipelineStageFlags destinationStage;

  if (old_layout == VK_IMAGE_LAYOUT_UNDEFINED &&
      layout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL) {
    barrier.srcAccessMask = 0;
    barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;

    sourceStage      = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
    destinationStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
  } else if (old_layout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL &&
             layout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) {
    barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;

    sourceStage      = VK_PIPELINE_STAGE_TRANSFER_BIT;
    destinationStage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
  } else if (old_layout == VK_IMAGE_LAYOUT_UNDEFINED &&
             layout == VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL) {
    barrier.srcAccessMask = 0;
    barrier.dstAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT |
                            VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

    sourceStage      = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
    destinationStage = VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
  } else {
    os_abort(1);
  }

  vkCmdPipelineBarrier(*command_buffer, sourceStage, destinationStage, 0, 0,
                       NULL, 0, NULL, 1, &barrier);
}

inline internal void copy_buffer_image(VkCommandBuffer *command_buffer,
                                       VkBuffer src, VkImage dest, u32 width,
                                       u32 height) {
  VkBufferImageCopy buffer_image_copy = {
      .bufferOffset      = 0,
      .bufferRowLength   = 0,
      .bufferImageHeight = 0,
      .imageSubresource  = {.aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT,
                            .baseArrayLayer = 0,
                            .mipLevel       = 0,
                            .layerCount     = 1},
      .imageOffset       = {.x = 0, .y = 0, .z = 0},
      .imageExtent       = {.width = width, .height = height, .depth = 1}};

  vkCmdCopyBufferToImage(*command_buffer, src, dest,
                         VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1,
                         &buffer_image_copy);
}

inline internal VkImageView create_image_view(VkImage *image, VkFormat format,
                                              VkImageAspectFlags flags) {
  VkImageView img_view              = {0};
  VkImageViewCreateInfo create_info = {
      .sType            = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
      .image            = *image,
      .viewType         = VK_IMAGE_VIEW_TYPE_2D,
      .format           = format,
      .components       = {.r = VK_COMPONENT_SWIZZLE_IDENTITY,
                           .g = VK_COMPONENT_SWIZZLE_IDENTITY,
                           .b = VK_COMPONENT_SWIZZLE_IDENTITY,
                           .a = VK_COMPONENT_SWIZZLE_IDENTITY},
      .subresourceRange = {.aspectMask     = flags,
                           .baseMipLevel   = 0,
                           .levelCount     = 1,
                           .baseArrayLayer = 0,
                           .layerCount     = 1},
  };

  if (vkCreateImageView(device, &create_info, NULL, &img_view) != VK_SUCCESS) {
    os_abort(1);
  }

  return img_view;
}

inline internal void create_texture_image_sampler(void) {
  VkPhysicalDeviceProperties properties = {0};
  vkGetPhysicalDeviceProperties(physicalDevice, &properties);

  VkSamplerCreateInfo sampler_ci = {
      .sType                   = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
      .magFilter               = VK_FILTER_LINEAR,
      .minFilter               = VK_FILTER_LINEAR,
      .addressModeU            = VK_SAMPLER_ADDRESS_MODE_REPEAT,
      .addressModeV            = VK_SAMPLER_ADDRESS_MODE_REPEAT,
      .addressModeW            = VK_SAMPLER_ADDRESS_MODE_REPEAT,
      .anisotropyEnable        = VK_TRUE,
      .maxAnisotropy           = properties.limits.maxSamplerAnisotropy,
      .borderColor             = VK_BORDER_COLOR_INT_OPAQUE_BLACK,
      .unnormalizedCoordinates = VK_FALSE,
      .compareEnable           = VK_FALSE,
      .compareOp               = VK_COMPARE_OP_ALWAYS,
      .mipmapMode              = VK_SAMPLER_MIPMAP_MODE_LINEAR,
      .mipLodBias              = 0.0f,
      .minLod                  = 0.0f,
      .maxLod                  = 0.0f};

  if (vkCreateSampler(device, &sampler_ci, NULL, &textureSampler) !=
      VK_SUCCESS) {
    os_abort(1);
  }
}

inline internal void create_depth_resources(void) {
  create_image(
      swapChainExtent.width, swapChainExtent.height, VK_FORMAT_D32_SFLOAT,
      VK_IMAGE_TILING_OPTIMAL, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
      VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, &depthImage, &depthImageMemory);
  depthImageView = create_image_view(&depthImage, VK_FORMAT_D32_SFLOAT,
                                     VK_IMAGE_ASPECT_DEPTH_BIT);

  VkCommandBufferAllocateInfo cb_ai = {
      .sType              = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
      .commandBufferCount = 1,
      .level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
      .commandPool        = commandPool};

  VkCommandBuffer cb = 0;
  vkAllocateCommandBuffers(device, &cb_ai, &cb);

  VkCommandBufferBeginInfo cb_bi = {
      .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
      .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};

  vkBeginCommandBuffer(cb, &cb_bi);

  // ===========================================================================================

  transition_image_layout(&cb, depthImage, VK_FORMAT_D32_SFLOAT,
                          VK_IMAGE_LAYOUT_UNDEFINED,
                          VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL);

  // ===========================================================================================

  vkEndCommandBuffer(cb);

  VkSubmitInfo si = {.sType              = VK_STRUCTURE_TYPE_SUBMIT_INFO,
                     .commandBufferCount = 1,
                     .pCommandBuffers    = &cb};
  vkQueueSubmit(graphicsQueue, 1, &si, VK_NULL_HANDLE);
  vkQueueWaitIdle(graphicsQueue);

  vkFreeCommandBuffers(device, commandPool, 1, &cb);
}


// NOTE: not final 
// - does not support comments in the middle of the line
// - does not support triangulation
// - does not support line elements
internal OBJModel load_obj_file(Arena *arena, const char *file_path) {
  OBJModel parsed_obj = {0};

  FILE *file = fopen((char *)file_path, "rb");
  if (!file) {
    os_abort(1);
  }

  String v_char = STR_LIT("v");
  String vt_char = STR_LIT("vt");
  String vn_char = STR_LIT("vn");
  String vp_char = STR_LIT("vp");
  String f_char = STR_LIT("f");

  u8 line[256];

  while (fgets((char*)line, sizeof(line), file)) {
    ArenaTemp scratch_arena = arena_get_scratch(NULL, 0);

    String line_str   = str_from_cstr((char *)line);
    StringArray words = str_split_array_words_ws(scratch_arena.arena, &line_str);

    parsed_obj.vertex_count          += str_eq(&words.strs[0], &v_char);
    parsed_obj.texture_coord_count   += str_eq(&words.strs[0], &vt_char);
    parsed_obj.normal_count          += str_eq(&words.strs[0], &vn_char);
    parsed_obj.parameter_space_count += str_eq(&words.strs[0], &vp_char);
    parsed_obj.face_count            += str_eq(&words.strs[0], &f_char);

    arena_release_scratch(&scratch_arena);
  }

  parsed_obj.vertices         = arena_push_array(arena, vec4, parsed_obj.vertex_count);
  parsed_obj.texture_coords   = arena_push_array(arena, vec3, parsed_obj.texture_coord_count);
  parsed_obj.normals          = arena_push_array(arena, vec3, parsed_obj.normal_count);
  parsed_obj.parameter_spaces = arena_push_array(arena, vec3, parsed_obj.parameter_space_count);
  parsed_obj.faces            = arena_push_array(arena, OBJFace, parsed_obj.face_count);

  fseek(file, 0, SEEK_SET);
  
  u64 vertices_offset = 0;
  u64 texture_coords_offset = 0;
  u64 normals_offset = 0;
  u64 parameter_spaces_offset = 0;
  u64 faces_offset = 0;

  while (fgets((char*)line, sizeof(line), file)) {
    ArenaTemp scratch_arena = arena_get_scratch(NULL, 0);

    String line_str = str_from_cstr((char *)line);
    StringArray words = str_split_array_words_ws(scratch_arena.arena, &line_str);

    if (words.count == 0) continue;

    if (str_eq(&words.strs[0], &v_char)) {
      assert(words.count >= 4);

      vec4 vert = {1.0f, 1.0f, 1.0f, 1.0f};

      for (u32 i = 0; i < words.count - 1; ++i) {
        vert[i] = str_to_f32(words.strs[i + 1]);
      }

      for (u32 i = 0; i < 4; ++i) {
        parsed_obj.vertices[vertices_offset][i] = vert[i];
      }
      ++vertices_offset;
    } else if (str_eq(&words.strs[0], &vt_char)) {
      assert(words.count < 4);

      vec3 texture_coords = {0.0f, 0.0f, 0.0f};

      for (u32 i = 0; i < words.count - 1; ++i) {
        texture_coords[i] = str_to_f32(words.strs[i + 1]);
      }

      for (u32 i = 0; i < 3; ++i) {
        parsed_obj.texture_coords[texture_coords_offset][i] = texture_coords[i];
      }
      ++texture_coords_offset;
    } else if (str_eq(&words.strs[0], &vn_char)) {
      assert(words.count == 4);

      vec4 normal = {1.0f, 1.0f, 1.0f};

      for (u32 i = 0; i < words.count - 1; ++i) {
        normal[i] = str_to_f32(words.strs[i + 1]);
      }

      for (u32 i = 0; i < 3; ++i) {
        parsed_obj.normals[normals_offset][i] = normal[i];
      }
      ++normals_offset;
    } else if (str_eq(&words.strs[0], &vp_char)) {
      assert(words.count < 4);

      vec3 parameter_spaces = {0.0f, 0.0f, 0.0f};

      for (u32 i = 0; i < words.count - 1; ++i) {
        parameter_spaces[i] = str_to_f32(words.strs[i + 1]);
      }

      for (u32 i = 0; i < 3; ++i) {
        parsed_obj.parameter_spaces[parameter_spaces_offset][i] = parameter_spaces[i];
      }
      ++parameter_spaces_offset;
    } else if (str_eq(&words.strs[0], &f_char)) {
      OBJFace curr_face = {
        .count = words.count - 1,
        .verts = arena_push_array(arena, OBJFaceVert, words.count - 1)
      };

      for (u32 i = 1; i < words.count; ++i) {
        u32 slash_count = 0;
        for (u32 j = 0; j < words.strs[i].size; ++j) {
          if (char_is_slash(words.strs[i].str[j])) ++slash_count;
        }
        assert(slash_count <= 2);

        StringArray indices = str_split_array_words(scratch_arena.arena, &words.strs[i], char_is_slash);

        switch (slash_count) {
        case 0: {
          curr_face.verts[i - 1].vertex_index      = str_to_i32(indices.strs[0]) - 1;
        } break;
        case 1: {
          curr_face.verts[i - 1].vertex_index      = str_to_i32(indices.strs[0]) - 1;
          curr_face.verts[i - 1].texture_index     = str_to_i32(indices.strs[1]) - 1;
        } break;
        case 2: {
          assert(indices.count >= 2);
          curr_face.verts[i - 1].vertex_index      = str_to_i32(indices.strs[0]) - 1;
          switch (indices.count) {
          case 2: {
            curr_face.verts[i - 1].normal_index    = str_to_i32(indices.strs[1]) - 1;
          } break;
          case 3: {
            curr_face.verts[i - 1].texture_index   = str_to_i32(indices.strs[1]) - 1;
            curr_face.verts[i - 1].normal_index    = str_to_i32(indices.strs[2]) - 1;
          } break;
          default: {
            os_abort(1);
          }
          }
        } break;
        default: {
          os_abort(1);
        }
        }
      }
      parsed_obj.faces[faces_offset] = curr_face;
      ++faces_offset;
    }

    arena_release_scratch(&scratch_arena);
  }

  fclose(file);
  return parsed_obj;
}

inline internal void create_3d_model(void) {
  // TODO: this should be allocated somewhere else
  // fine for a demo
  OBJModel obj_model = load_obj_file(meng_vk_arena, "src/assets/models/viking_room.obj");

  u64 total_vertices = 0;
  for (u32 i = 0; i < obj_model.face_count; ++i) {
    total_vertices += obj_model.faces[i].count;
  }

  vertices.count = total_vertices;
  vertices.verts = arena_push_array(meng_vk_arena, Vertex, total_vertices);

  indices.count  = total_vertices;
  indices.indices  = arena_push_array(meng_vk_arena, u32, total_vertices);

  u32 face_offset = 0;
  for (u32 i = 0; i < obj_model.face_count; ++i) {
    OBJFace face = obj_model.faces[i];

    for (u32 j = 0; j < face.count; ++j) {
      u64 vertex_index  = face.verts[j].vertex_index;
      u64 normal_index  = face.verts[j].normal_index;
      u64 texture_index = face.verts[j].texture_index;

      vertices.verts[face_offset + j] = (Vertex){
        .pos = {
          obj_model.vertices[vertex_index][0],
          obj_model.vertices[vertex_index][1],
          obj_model.vertices[vertex_index][2],
        },
        .tex_coord = {
          obj_model.texture_coords[texture_index][0],
          obj_model.texture_coords[texture_index][1],
        },
        .color = {1.0f, 1.0f, 1.0f}
      };

      indices.indices[face_offset + j] = face_offset + j;
    }

    face_offset += face.count;
  }
}
