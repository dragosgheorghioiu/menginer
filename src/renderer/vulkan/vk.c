#include "vk.h"
#include "../../third_party/glfw/include/GLFW/glfw3.h"
#include "../../utils/arena.h"
#include "../../utils/os.h"
#include "../../utils/strings.h"
#include "../../window/glfw.h"
#include <stdio.h>
#include <string.h>
#include <vulkan/vulkan_core.h>

internal void
setup_renderer(void) {
  ArenaTemp scratch_arena = arena_get_scratch(NULL, 0);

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
  const char **glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);
  u32 enabled_extension_count = glfwExtensionCount;
  u32 enabled_layer_count = 0;
  const char * const* enabled_validation_layers = NULL;
  VkDebugUtilsMessengerCreateInfoEXT *create_info_pnext = NULL;

  if (enable_validation_layers) {
    enabled_layer_count   = 1;
    enabled_validation_layers = validation_layers;

    ++enabled_extension_count;
  } else {
    enabled_layer_count = 0;
  }

  enabled_extension_count += 2;

  const char **extensions = arena_push_array(scratch_arena.arena, const char *,
                                             enabled_extension_count);

  memcpy(extensions, glfwExtensions, glfwExtensionCount * sizeof(char *));

  extensions[glfwExtensionCount] = VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME;
  extensions[glfwExtensionCount + 1] = "VK_KHR_get_physical_device_properties2";

  if (enable_validation_layers) {
    extensions[glfwExtensionCount + 2] = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
  }


  // debug messenger
  VkDebugUtilsMessengerCreateInfoEXT debugCreateInfo = {0};
  if (enable_validation_layers) {
    debugCreateInfo = (VkDebugUtilsMessengerCreateInfoEXT){
        .sType =
            VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
        .messageSeverity =
            VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT |
            VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
            VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
        .messageType =
            VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
            VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
            VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT,
        .pfnUserCallback = debugCallback,
      };
    create_info_pnext = (VkDebugUtilsMessengerCreateInfoEXT *)&debugCreateInfo;
  }

  VkInstanceCreateInfo createInfo = {
    .sType                      = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
    .pApplicationInfo           = &appInfo,
    .enabledExtensionCount      = enabled_extension_count,
    .ppEnabledExtensionNames    = extensions,
    .enabledLayerCount          = enabled_layer_count,
    .ppEnabledLayerNames        = enabled_validation_layers,
    .pNext                      = create_info_pnext,
    .flags                      = VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR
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
  create_image_views();

  arena_release_scratch(&scratch_arena);
}

internal inline void create_swapchain(void) {
  ArenaTemp scratch = arena_get_scratch(NULL, 0);

  SwapChainSupportDetails scsd = query_swap_chain_support(physicalDevice);

  // format
  VkSurfaceFormatKHR sf = scsd.formats[0];
  for (u32 i = 0; i < scsd.format_count; ++i) {
    VkSurfaceFormatKHR format = scsd.formats[i];
    if (format.format == VK_FORMAT_B8G8R8A8_SRGB && format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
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
  VkExtent2D swap_extent = { 0 };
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
  u32 image_count = scsd.capabilities.minImageCount + 1;
  if (scsd.capabilities.maxImageCount != 0) image_count = CLAMP_TOP(scsd.capabilities.maxImageCount, image_count);

  // create the swapchain
  VkSwapchainCreateInfoKHR swapChainCreateInfo = {
    .sType                = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
    .surface              = surface,
    .minImageCount        = image_count,
    .imageFormat          = sf.format,
    .imageColorSpace      = sf.colorSpace,
    .imageExtent          = swap_extent,
    .imageArrayLayers     = 1,
    .imageUsage           = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
    .imageSharingMode     = VK_SHARING_MODE_EXCLUSIVE,
    .preTransform         = scsd.capabilities.currentTransform,
    .compositeAlpha       = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
    .presentMode          = pm,
    .clipped              = VK_TRUE,
    .oldSwapchain         = VK_NULL_HANDLE
  };

  if (vkCreateSwapchainKHR(device, &swapChainCreateInfo, NULL, &swapChain) != VK_SUCCESS) {
    os_abort(1);
  }

  vkGetSwapchainImagesKHR(device, swapChain, &image_count, NULL);
  swapChainImages = (SwapChainImages){
    .images = arena_push_array(scratch.arena, VkImage, image_count),
    .count  = image_count
  };
  vkGetSwapchainImagesKHR(device, swapChain, &image_count, swapChainImages.images);

  swapChainImageFormat = sf.format;
  swapChainExtent      = swap_extent;
}

internal inline SwapChainSupportDetails
query_swap_chain_support(VkPhysicalDevice device) {
  ArenaTemp scratch = arena_get_scratch(NULL, 0);
  SwapChainSupportDetails scsd = { 0 };

  vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device,
                                            surface,
                                            &scsd.capabilities);

  vkGetPhysicalDeviceSurfaceFormatsKHR(device,
                                       surface,
                                       &scsd.format_count,
                                       NULL);
  if (scsd.format_count != 0) {
    scsd.formats = arena_push_array(scratch.arena,
                                    VkSurfaceFormatKHR,
                                    scsd.format_count);
    vkGetPhysicalDeviceSurfaceFormatsKHR(device,
                                         surface,
                                         &scsd.format_count,
                                         scsd.formats);
  }

  vkGetPhysicalDeviceSurfacePresentModesKHR(device,
                                            surface,
                                            &scsd.present_mode_count,
                                            NULL);
  if (scsd.present_mode_count != 0) {
    scsd.present_modes = arena_push_array(scratch.arena,
                                          VkPresentModeKHR,
                                          scsd.present_mode_count);
    vkGetPhysicalDeviceSurfacePresentModesKHR(device,
                                              surface,
                                              &scsd.present_mode_count,
                                              scsd.present_modes);
  }

  return scsd;
}

internal void
cleanup_renderer(void) {
  for (u32 i = 0; i < swapChainImageViews.count; ++i) {
    vkDestroyImageView(device, swapChainImageViews.views[i], NULL);
  }
  vkDestroySwapchainKHR(device, swapChain, NULL);
  if (enable_validation_layers) {
    vkDestroyDebugUtilsMessengerEXT(instance, debugMessenger, NULL);
  }
  vkDestroyDevice(device, NULL);
  vkDestroySurfaceKHR(instance, surface, NULL);
  vkDestroyInstance(instance, NULL);
}

inline internal void
pick_vulkan_device(void) {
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
    familyIndex             = is_device_suitable(physical_devices + i);
    if (!familyIndex.found) continue;

    b32 presentSupport = 0;
    vkGetPhysicalDeviceSurfaceSupportKHR(physical_devices[i], familyIndex.index, surface,
                                         &presentSupport);
    if (familyIndex.found && presentSupport) {
      physicalDevice = physical_devices[i];
      break;
    }
  }

  if (!familyIndex.found) {
    // TODO: should find a queue with both graphics and presentation capabilities
    os_abort(1);
  }

  float queuePriority              = 1.0f;
  VkDeviceQueueCreateInfo queueCreateInfo = {
    .sType            = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
    .queueFamilyIndex = familyIndex.index,
    .queueCount       = 1,
    .pQueuePriorities = &queuePriority,
  };

  const char* extensions[] = {
    VK_KHR_SWAPCHAIN_EXTENSION_NAME,
    "VK_KHR_portability_subset"
  };

  VkDeviceCreateInfo createInfo   = {
    .sType                = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
    .pQueueCreateInfos    = &queueCreateInfo,
    .queueCreateInfoCount = 1,
    .pEnabledFeatures = &deviceFeatures,
    .enabledExtensionCount = 2,
    .ppEnabledExtensionNames = extensions
  };

  if (vkCreateDevice(physicalDevice, &createInfo, NULL, &device) !=
      VK_SUCCESS) {
    os_abort(1);
  }

  volkLoadDevice(device);

  vkGetDeviceQueue(device, familyIndex.index, 0, &graphicsQueue);
}

inline internal QueueFamilyIndex
is_device_suitable(VkPhysicalDevice *device) {
  ArenaTemp scratch_arena = arena_get_scratch(NULL, 0);
  u32 queue_family_count  = 0;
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
}

internal inline void
create_surface(void) {
  if (glfwCreateWindowSurface(instance, window, NULL, &surface) != VK_SUCCESS) {
    os_abort(1);
  }
}

inline internal b32
check_validation_layers(void) {
  ArenaTemp scratch_arena = arena_get_scratch(NULL, 0);

  u32 layer_count = 0;
  vkEnumerateInstanceLayerProperties(&layer_count, NULL);

  VkLayerProperties *available_layers =
      arena_push_array(scratch_arena.arena, VkLayerProperties, layer_count);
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
  ArenaTemp scratch_arena = arena_get_scratch(NULL, 0);

  swapChainImageViews.views = arena_push_array(scratch_arena.arena, VkImageView, swapChainImages.count);
  swapChainImageViews.count = swapChainImages.count;

  for (u32 i = 0; i < swapChainImages.count; ++i) {
    VkImageViewCreateInfo create_info = { 
      .sType            = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
      .image            = swapChainImages.images[i],
      .viewType         = VK_IMAGE_VIEW_TYPE_2D,
      .format           = swapChainImageFormat,
      .components       = {
        .r = VK_COMPONENT_SWIZZLE_IDENTITY,
        .g = VK_COMPONENT_SWIZZLE_IDENTITY,
        .b = VK_COMPONENT_SWIZZLE_IDENTITY,
        .a = VK_COMPONENT_SWIZZLE_IDENTITY
      },
      .subresourceRange = {
        .aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT,
        .baseMipLevel   = 0,
        .levelCount     = 1,
        .baseArrayLayer = 0,
        .layerCount     = 1
      },
    };

    if (vkCreateImageView(device, &create_info, NULL, &swapChainImageViews.views[i]) != VK_SUCCESS) {
      os_abort(1);
    }
  }
}

inline internal void create_graphics_pipeline(void) {

}
