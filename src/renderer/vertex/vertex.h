#ifndef MENG_VERTEX_H
#define MENG_VERTEX_H

#include "../../third_party/cglm/include/cglm/cglm.h"
#include "../../utils/platform.h"
#include "vulkan/vulkan_core.h"

typedef struct Plane Plane;
struct Plane {
    vec3 normal;
    f32 distance;
};

typedef struct Frustum Frustum;
struct Frustum {
    Plane planes[6]; 
};

typedef struct Vertex Vertex;
struct Vertex {
  vec3 pos;
  vec3 normal;
  vec3 color;
  vec2 tex_coord;

  f32 padding;
};

typedef struct AttributeDescriptions AttributeDescriptions;
struct AttributeDescriptions {
  VkVertexInputAttributeDescription viad[4];
  u64 count;
};

typedef struct UniformBufferObject UniformBufferObject;
struct UniformBufferObject {
  mat4 view;
  mat4 proj;

  vec3 cameraPos;
  f32 padding;

  vec3 lightPos;
  f32 pad1;

  vec3 lightColor;
  f32 pad2;
};

typedef struct GPUMaterial GPUMaterial;
struct GPUMaterial {
  vec4 ambient;  // .xyz = Ka, .w = padding or dissolve (d)
  vec4 diffuse;  // .xyz = Kd, .w = padding
  vec4 specular; // .xyz = Ks, .w = shininess (Ns)
};

typedef struct AABB AABB;
struct AABB {
  vec3 min;
  vec3 max;
};

internal VkVertexInputBindingDescription get_binding_description(void);
internal AttributeDescriptions get_attribute_descriptions(void);
internal b32 vertex_eq(Vertex *v1, Vertex *v2);
internal u64 vertex_gen_hash(Vertex *vert);

#endif // MENG_VERTEX_H
