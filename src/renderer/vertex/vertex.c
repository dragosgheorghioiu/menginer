#include "vertex.h"

internal VkVertexInputBindingDescription get_binding_description(void) {
  return (VkVertexInputBindingDescription){.binding = 0,
                                           .stride  = sizeof(Vertex),
                                           .inputRate =
                                               VK_VERTEX_INPUT_RATE_VERTEX};
}

internal AttributeDescriptions get_attribute_descriptions(void) {
  return (AttributeDescriptions){
      .count = 2,
      .viad =
          {
              (VkVertexInputAttributeDescription){.binding  = 0,
                                                  .location = 0,
                                                  .format =
                                                      VK_FORMAT_R32G32_SFLOAT,
                                                  .offset = sizeof(Vec3)},
              (VkVertexInputAttributeDescription){
                  .binding  = 0,
                  .location = 1,
                  .format   = VK_FORMAT_R32G32B32_SFLOAT,
                  .offset   = 0},
          },
  };
}
