#ifndef MENG_ENTITY_
#define MENG_ENTITY_

typedef struct Entity Entity;
struct Entity {
  mat4 model;
  mat4 normal;
  vec3 position;
  vec3 rotation;
  vec3 scale;

  u64 material_index;
  u64 index_buffer_offset;
  u64 vertex_buffer_offset;
  u64 index_buffer_size;
};

inline internal void _entity_update_matrix(Entity *entity);
internal void entity_init(Entity *entity, vec3 position, vec3 rotation,
                          vec3 scale);
internal void entity_translate(Entity *entity, vec3 velocity);
internal void entity_rotate(Entity *entity, vec3 delta_rotation);
internal void entity_scale(Entity *entity, vec3 scale_factor);

#endif // MENG_ENTITY_
