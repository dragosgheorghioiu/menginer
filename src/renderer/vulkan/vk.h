#ifndef RENDERER_VULKAN_H_
#define RENDERER_VULKAN_H_

#include "../../utils/arena.h"
#include "../../utils/platform.h"

#include "../../third_party/shaderc/libshaderc/include/shaderc/shaderc.h"
#include "vulkan/vulkan_core.h"

#include "../../renderer/vertex/vertex.h"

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
    "VK_LAYER_KHRONOS_validation"};

typedef struct SwapChainSupportDetails SwapChainSupportDetails;
struct SwapChainSupportDetails {
  VkSurfaceCapabilitiesKHR capabilities;
  VkSurfaceFormatKHR *formats;
  VkPresentModeKHR *present_modes;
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

typedef struct SwapChainFramebuffers SwapChainFramebuffers;
struct SwapChainFramebuffers {
  VkFramebuffer *fbs;
  u64 count;
};

typedef struct Semaphores Semaphores;
struct Semaphores {
  VkSemaphore *semaphores;
  u64 count;
};

global_variable Vertex vertices[8] = {
    // first square
    {.color     = {1.0f, 0.0f, 0.0f},
     .pos       = {-0.5f, -0.5f, 0.0f},
     .tex_coord = {1.0f, 0.0f}},
    {.color     = {0.0f, 1.0f, 0.0f},
     .pos       = {0.5f, -0.5f, 0.0f},
     .tex_coord = {0.0f, 0.0f}},
    {.color     = {0.0f, 0.0f, 1.0f},
     .pos       = {0.5f, 0.5f, 0.0f},
     .tex_coord = {0.0f, 1.0f}},
    {.color     = {0.0f, 1.0f, 0.0f},
     .pos       = {-0.5f, 0.5f, 0.0f},
     .tex_coord = {1.0f, 1.0f}},

    // second square
    {.color     = {1.0f, 0.0f, 0.0f},
     .pos       = {-0.5f, -0.5f, -0.5f},
     .tex_coord = {1.0f, 0.0f}},
    {.color     = {0.0f, 1.0f, 0.0f},
     .pos       = {0.5f, -0.5f, -0.5f},
     .tex_coord = {0.0f, 0.0f}},
    {.color     = {0.0f, 0.0f, 1.0f},
     .pos       = {0.5f, 0.5f, -0.5f},
     .tex_coord = {0.0f, 1.0f}},
    {.color     = {0.0f, 1.0f, 0.0f},
     .pos       = {-0.5f, 0.5f, -0.5f},
     .tex_coord = {1.0f, 1.0f}},
};

#define INDICES_NUMBER 12
global_variable u16 indices[INDICES_NUMBER] = {
    // first square
    0,
    1,
    2,
    2,
    3,
    0,
    // second square
    4,
    5,
    6,
    6,
    7,
    4,
};

#define MAX_FRAMES_IN_FLIGHT 2
#define MAX_DEVICE_EXTENSION_COUNT 2
global_variable Arena *meng_vk_arena;

global_variable VkInstance instance;
global_variable VkDebugUtilsMessengerEXT debugMessenger;
global_variable VkPhysicalDevice physicalDevice;
global_variable VkDevice device;
global_variable VkPhysicalDeviceFeatures deviceFeatures;
global_variable VkQueue graphicsQueue;
global_variable VkSurfaceKHR surface;
global_variable VkSwapchainKHR swapChain;
global_variable SwapChainImages swapChainImages;
global_variable VkFormat swapChainImageFormat;
global_variable VkExtent2D swapChainExtent;
global_variable SwapChainImageViews swapChainImageViews;
global_variable VkRenderPass renderPass;
global_variable VkDescriptorSetLayout descriptorSetLayout;
global_variable VkPipelineLayout pipelineLayout;
global_variable VkPipeline graphicsPipeline;
global_variable SwapChainFramebuffers swapChainFramebuffers;

// command pool
global_variable VkCommandPool commandPool;
global_variable VkCommandBuffer commandBuffers[MAX_FRAMES_IN_FLIGHT];

// buffers
global_variable VkBuffer vertexBuffer;
global_variable VkDeviceMemory vertexBufferMemory;
global_variable VkBuffer indexBuffer;
global_variable VkDeviceMemory indexBufferMemory;
global_variable VkBuffer uniformBuffers[MAX_FRAMES_IN_FLIGHT];
global_variable VkDeviceMemory uniformBuffersMemory[MAX_FRAMES_IN_FLIGHT];
global_variable void *uniformBuffersMapped[MAX_FRAMES_IN_FLIGHT];

// descriptors
global_variable VkDescriptorPool descriptorPool;
global_variable VkDescriptorSet descriptorSets[MAX_FRAMES_IN_FLIGHT];

// sync objects
global_variable Semaphores imageAvailableSemaphores;
global_variable Semaphores renderFinishedSemaphores;
global_variable VkFence inFlightFences[MAX_FRAMES_IN_FLIGHT];

// texture
global_variable VkImage textureImage;
global_variable VkDeviceMemory textureImageMemory;
global_variable VkImageView textureImageView;
global_variable VkSampler textureSampler;

// depth buffer
global_variable VkImage depthImage;
global_variable VkDeviceMemory depthImageMemory;
global_variable VkImageView depthImageView;

global_variable u32 currentFrame;
global_variable b32 framebufferResized;

// setup functions
internal void setup_renderer(void);
inline internal b32 check_validation_layers(void);
inline internal void pick_vulkan_device(void);
inline internal void create_surface(void);
inline internal SwapChainSupportDetails
query_swap_chain_support(VkPhysicalDevice device);
inline internal void create_swapchain(void);
inline internal QueueFamilyIndex
find_graphics_qf_index(VkPhysicalDevice *device);
inline internal void create_image_views(void);
inline internal void create_render_pass(void);
inline internal void create_graphics_pipeline(void);
inline internal void create_framebuffers(void);
inline internal void create_command_pool(void);
inline internal void create_command_buffers(void);
inline internal void record_command_buffer(VkCommandBuffer command_buffer,
                                           u32 index);
internal VkShaderModule create_shader_module(char *shader_path,
                                             shaderc_shader_kind shader_kind);
inline internal void create_sync_objects(void);
inline internal void create_vertex_buffer(void);
inline internal void create_index_buffer(void);
inline internal void create_uniform_buffers(void);
inline internal void create_buffer(u64 size, VkBufferUsageFlags usage,
                                   VkMemoryPropertyFlags properties,
                                   VkBuffer *buffer,
                                   VkDeviceMemory *bufferMemory);
inline internal void recreate_swapchain(void);
inline internal void cleanup_swapchain(void);
inline internal u32 find_memory_type(u32 type_filter,
                                     VkMemoryPropertyFlags property_flags);
inline internal void copy_buffer(VkBuffer src, VkBuffer dest, u64 size);
inline internal void copy_buffer_image(VkCommandBuffer *command_buffer,
                                       VkBuffer src, VkImage dest, u32 width,
                                       u32 height);
inline internal void transition_image_layout(VkCommandBuffer *command_buffer,
                                             VkImage img, VkFormat format,
                                             VkImageLayout old_layout,
                                             VkImageLayout layout);
inline internal void create_layout_binding(void);
inline internal void create_descriptor_pools(void);
inline internal void create_descriptor_sets(void);
inline internal void update_uniform_buffer(u32 currentFrame);
inline internal void create_texture_image(void);
inline internal VkImageView create_image_view(VkImage *image, VkFormat format,
                                       VkImageAspectFlags flags);
inline internal void create_texture_image_sampler(void);
inline internal void create_depth_resources(void);
inline internal void create_image(u32 width, u32 height, VkFormat format,
                                  VkImageTiling tiling, VkImageUsageFlags usage,
                                  VkMemoryPropertyFlags properties,
                                  VkImage *img, VkDeviceMemory *img_mem);
inline internal VkFormat find_supported_format(void);

// loop functions
inline internal void draw_frame(void);

// TODO: should check if should call vkDestroy
// explicitly or should let the os handle the cleanup
// because most vk resources will be static
internal void cleanup_renderer(void);

internal VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
    VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
    VkDebugUtilsMessageTypeFlagsEXT messageType,
    const VkDebugUtilsMessengerCallbackDataEXT *pCallbackData, void *pUserData);

#endif // RENDERER_VULKAN_H_
