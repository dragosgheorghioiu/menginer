#include "vertex.h"

internal VkVertexInputBindingDescription get_binding_description(void) {
  return (VkVertexInputBindingDescription){.binding = 0,
                                           .stride  = sizeof(Vertex),
                                           .inputRate =
                                               VK_VERTEX_INPUT_RATE_VERTEX};
}

internal AttributeDescriptions get_attribute_descriptions(void) {
  return (AttributeDescriptions){
      .count = 4,
      .viad =
          {
              (VkVertexInputAttributeDescription){
                  .binding  = 0,
                  .location = 0,
                  .format   = VK_FORMAT_R32G32B32_SFLOAT,
                  .offset   = 0},
              (VkVertexInputAttributeDescription){
                  .binding  = 0,
                  .location = 1,
                  .format   = VK_FORMAT_R32G32B32_SFLOAT,
                  .offset   = sizeof(vec3)},
              (VkVertexInputAttributeDescription){
                  .binding  = 0,
                  .location = 2,
                  .format   = VK_FORMAT_R32G32B32_SFLOAT,
                  .offset   = 2 * sizeof(vec3)},
              (VkVertexInputAttributeDescription){.binding  = 0,
                                                  .location = 3,
                                                  .format =
                                                      VK_FORMAT_R32G32_SFLOAT,
                                                  .offset = 3 * sizeof(vec3)},
          },
  };
}

internal u64 vertex_gen_hash(Vertex *vert) {
  u64 result = XXH3_64bits_withSeed(vert, sizeof(Vertex), 7090);
  return result;
}

internal b32 vertex_eq(Vertex *v1, Vertex *v2) {
    if (!v1 || !v2) return v1 == v2;

    return glm_vec3_eqv(v1->pos, v2->pos) &&
           glm_vec3_eqv(v1->normal, v2->normal) &&
           glm_vec3_eqv(v1->color, v2->color) &&
           glm_vec2_eqv(v1->tex_coord, v2->tex_coord);
}
