#ifndef MENG_ENTITY_
#define MENG_ENTITY_

#ifndef ENTITY_H
#define ENTITY_H

#include "lauxlib.h"
#include "lua.h"
#include "lualib.h"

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

  Entity *parent;
  Entity *first_child;
  Entity *next_sibling;

  AABB local_aabb;
  AABB world_aabb;
  b32 visible;
  b32 has_custom_bounds;

  String asset_id;
  char *mesh_path;
  char *texture_path;

  char *script_path;
  int script_ref;

  b32 is_static;
  b32 is_trigger;

};

internal void entity_init(Entity *entity, vec3 position, vec3 rotation,
                          vec3 scale);

internal void entity_translate(Entity *entity, vec3 velocity);
internal void entity_rotate(Entity *entity, vec3 delta_rotation);
internal void entity_scale(Entity *entity, vec3 scale_factor);

internal void entity_set_scale(Entity *entity, vec3 scale);

internal void entity_add_child(Entity *parent, Entity *child);
internal void entity_remove_parent(Entity *child);
internal void entity_update_global(Entity *entity);

inline internal void _aabb_transform(AABB local, mat4 model, AABB *dest_world);
inline internal void _get_local_matrix(Entity *entity, mat4 dest);
inline internal void _entity_update_matrix(Entity *entity);

#endif

#endif // MENG_ENTITY_
