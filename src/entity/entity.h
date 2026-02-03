#ifndef MENG_ENTITY_
#define MENG_ENTITY_

typedef struct Entity Entity;
struct Entity {
  vec3 position;
  vec3 rotation;
  vec3 scaling;
};

#endif // MENG_ENTITY_
