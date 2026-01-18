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

typedef struct Vec4 Vec4;
struct Vec4 {
  float x;
  float y;
  float z;
  float t;
};

typedef Vec2 Mat2[2];
typedef Vec3 Mat3[3];
typedef Vec4 Mat4[4];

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

typedef struct UniformBufferObject UniformBufferObject;
struct UniformBufferObject {
  Mat4 model;
  Mat4 view;
  Mat4 proj;
};

internal VkVertexInputBindingDescription get_binding_description(void);
internal AttributeDescriptions get_attribute_descriptions(void);


#endif // MENG_VERTEX_H
