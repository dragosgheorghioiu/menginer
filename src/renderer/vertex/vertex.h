#ifndef MENG_VERTEX_H
#define MENG_VERTEX_H

#include "../../utils/platform.h"
#include "vulkan/vulkan_core.h"

typedef struct Vec2 Vec2;
struct Vec2 {
  float x;
  float y;
};

typedef struct Vec3 Vec3;
struct Vec3 {
  float x;
  float y;
  float z;
};

typedef struct Vertex Vertex;
struct Vertex {
  Vec3 color;
  Vec2 pos;
};

typedef struct AttributeDescriptions AttributeDescriptions;
struct AttributeDescriptions {
  VkVertexInputAttributeDescription viad[2];
  u64 count;
};

internal VkVertexInputBindingDescription get_binding_description(void);
internal AttributeDescriptions get_attribute_descriptions(void);


#endif // MENG_VERTEX_H
