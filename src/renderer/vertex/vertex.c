#include "vertex.h"

internal VkVertexInputBindingDescription get_binding_description(void) {
  return (VkVertexInputBindingDescription){.binding = 0,
                                           .stride  = sizeof(Vertex),
                                           .inputRate =
                                               VK_VERTEX_INPUT_RATE_VERTEX};
}

internal AttributeDescriptions get_attribute_descriptions(void) {
  return (AttributeDescriptions){
      .count = 3,
      .viad =
          {
              (VkVertexInputAttributeDescription){.binding  = 0,
                                                  .location = 0,
                                                  .format =
                                                      VK_FORMAT_R32G32_SFLOAT,
                                                  .offset = sizeof(vec3)},
              (VkVertexInputAttributeDescription){
                  .binding  = 0,
                  .location = 1,
                  .format   = VK_FORMAT_R32G32B32_SFLOAT,
                  .offset   = 0},
              (VkVertexInputAttributeDescription){
                  .binding  = 0,
                  .location = 2,
                  .format   = VK_FORMAT_R32G32_SFLOAT,
                  .offset   = sizeof(vec3) + sizeof(vec2)},
          },
  };
}
