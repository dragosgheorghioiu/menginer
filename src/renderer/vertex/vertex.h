#ifndef MENG_VERTEX_H
#define MENG_VERTEX_H

#include "../../third_party/cglm/include/cglm/cglm.h"
#include "../../utils/platform.h"
#include "vulkan/vulkan_core.h"

typedef struct Vertex Vertex;
struct Vertex {
  vec3 color;
  vec3 pos;
  vec2 tex_coord;
};

typedef struct AttributeDescriptions AttributeDescriptions;
struct AttributeDescriptions {
  VkVertexInputAttributeDescription viad[3];
  u64 count;
};

typedef struct UniformBufferObject UniformBufferObject;
struct UniformBufferObject {
  mat4 model;
  mat4 view;
  mat4 proj;
};

internal VkVertexInputBindingDescription get_binding_description(void);
internal AttributeDescriptions get_attribute_descriptions(void);
internal u64 vertex_gen_hash(Vertex *vert);

#endif // MENG_VERTEX_H
