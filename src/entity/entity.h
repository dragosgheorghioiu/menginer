#ifndef MENG_ENTITY_
#define MENG_ENTITY_

typedef struct Entity Entity;
struct Entity {
  vec3 position;
  vec3 rotation;
  vec3 scale;
};

void entity_init(Entity *entity, vec3 position, vec3 rotation, vec3 scale);

#endif // MENG_ENTITY_
