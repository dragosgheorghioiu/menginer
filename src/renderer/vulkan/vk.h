#ifndef RENDERER_VULKAN_H_
#define RENDERER_VULKAN_H_

#include "../../utils/arena.h"
#include "../../utils/platform.h"

#include "../../third_party/shaderc/libshaderc/include/shaderc/shaderc.h"
#include "vulkan/vulkan_core.h"

#include "../../renderer/vertex/vertex.h"

#include "../../entity/entity.h"
typedef struct Entities Entities;
struct Entities {
  Entity *entities;
  u64 count;
};
global_variable Entities entities;

global_variable struct {
    VkImage image;
    VkDeviceMemory memory;
    VkImageView view;
} defaultTexture;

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

typedef struct Images Images;
struct Images {
  VkImage *images;
  u64 count;
};

typedef struct TextureImages TextureImages;
struct TextureImages {
  VkImage *images;
  u64 count;
  u32 current_index;
};

typedef struct ImageViews ImageViews;
struct ImageViews {
  VkImageView *views;
  u64 count;
};

typedef struct DeviceMemories DeviceMemories;
struct DeviceMemories {
  VkDeviceMemory *deviceMemories;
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

typedef struct Vertices Vertices;
struct Vertices {
  Vertex *verts;
  u64 count;

  Arena *allocator;
};
global_variable Vertices vertices;

typedef struct Indices Indices;
struct Indices {
  u32 *indices;
  u64 count;

  Arena *allocator;
};
global_variable Indices indices;

// TODO: make this variable length
typedef struct MaterialResource MaterialResource;
struct MaterialResource {
  VkBuffer buffer;
  VkDeviceMemory memory;
  VkDescriptorSet descriptor_set;
};

typedef struct MaterialResources MaterialResources;
struct MaterialResources {
  MaterialResource *resources;
  u64 count;
};

global_variable MaterialResources material_resources;

#define MAX_FRAMES_IN_FLIGHT 2
#define MAX_DEVICE_EXTENSION_COUNT 2
global_variable Arena *meng_vk_arena;
global_variable Arena *scene_arena;

global_variable VkInstance instance;
global_variable VkDebugUtilsMessengerEXT debugMessenger;
global_variable VkPhysicalDevice physicalDevice;
global_variable VkDevice device;
global_variable VkPhysicalDeviceFeatures deviceFeatures;
global_variable VkQueue graphicsQueue;
global_variable VkSurfaceKHR surface;
global_variable VkSwapchainKHR swapChain;
global_variable Images swapChainImages;
global_variable ImageViews swapChainImageViews;
global_variable VkFormat swapChainImageFormat;
global_variable VkExtent2D swapChainExtent;
global_variable VkRenderPass renderPass;
global_variable VkDescriptorSetLayout uboLayout;
global_variable VkDescriptorSetLayout materialLayout;
global_variable VkPipelineLayout pipelineLayout;
global_variable VkPipeline graphicsPipeline;
global_variable SwapChainFramebuffers swapChainFramebuffers;
global_variable VkSampler textureSampler;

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
global_variable VkDescriptorSet frameDescriptorSets[MAX_FRAMES_IN_FLIGHT];

// sync objects
global_variable Semaphores imageAvailableSemaphores;
global_variable Semaphores renderFinishedSemaphores;
global_variable VkFence inFlightFences[MAX_FRAMES_IN_FLIGHT];

// texture
global_variable TextureImages textureImages;
global_variable ImageViews textureImageViews;
global_variable DeviceMemories textureImageMemories;

// depth buffer
global_variable VkImage depthImage;
global_variable VkDeviceMemory depthImageMemory;
global_variable VkImageView depthImageView;

global_variable u32 currentFrame;
global_variable b32 framebufferResized;

// setup functions
inline internal b32 check_validation_layers(void);
inline internal void pick_vulkan_device(void);
inline internal void create_surface(void);
inline internal SwapChainSupportDetails
query_swap_chain_support(VkPhysicalDevice device);
inline internal void create_swapchain(void);
inline internal QueueFamilyIndex
find_graphics_qf_index(VkPhysicalDevice *device);
inline internal void create_swapchain_image_views(void);
inline internal void create_render_pass(void);
inline internal void create_graphics_pipeline(void);
inline internal void create_framebuffers(void);
inline internal void create_command_pool(void);
inline internal void create_command_buffers(void);
inline internal void record_command_buffer(VkCommandBuffer command_buffer,
                                           u32 index);
internal VkShaderModule create_shader_module(u8 *shader_path,
                                             shaderc_shader_kind shader_kind);
inline internal void create_sync_objects(void);
inline internal void create_vertex_buffer(void);
inline internal void create_index_buffer(void);
inline internal void create_uniform_buffers(void);
inline internal void create_buffer(u64 size, VkBufferUsageFlags usage,
                                   VkMemoryPropertyFlags properties,
                                   VkBuffer *buffer,
                                   VkDeviceMemory *bufferMemory);
inline internal void
create_buffer_with_data(u64 size, VkBufferUsageFlags usage,
                        VkMemoryPropertyFlags properties,
                        void *data, // Pointer to the data (e.g., &gpu_mat)
                        VkBuffer *buffer, VkDeviceMemory *bufferMemory);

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
inline internal void create_frame_descriptor_sets(void);
inline internal void create_texture_descriptor_set(u32 texture_index);
inline internal void create_material_descriptor_set(AssetStore *store,
                                                    u32 mat_index,
                                                    Material *asset_mat,
                                                    String texture_key);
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
void scene_load_resources(Scene *scene, Arena *arena);

internal void cleanup_scene_gpu_resources(void);

internal void load_asset_for_entity(Entity *entity, String asset_name,
                                    char *obj_path, char *texture_path,
                                    u32 material_index);

inline internal VkFormat find_supported_format(void);

internal VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
    VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
    VkDebugUtilsMessageTypeFlagsEXT messageType,
    const VkDebugUtilsMessengerCallbackDataEXT *pCallbackData, void *pUserData);

u32 create_texture_from_asset(AssetStore *asset_store, String key);

// TODO: should check if should call vkDestroy
// explicitly or should let the os handle the cleanup
// because most vk resources will be static
void cleanup_renderer(void);

#endif // RENDERER_VULKAN_H_
