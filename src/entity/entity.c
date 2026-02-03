#include "entity.h"

void entity_init(Entity *entity, vec3 position, vec3 rotation, vec3 scale) {
  entity->position[0] = position[0];
  entity->position[1] = position[1];
  entity->position[2] = position[2];

  entity->rotation[0] = rotation[0];
  entity->rotation[1] = rotation[1];
  entity->rotation[2] = rotation[2];

  entity->scale[0] = scale[0];
  entity->scale[1] = scale[1];
  entity->scale[2] = scale[2];
}
