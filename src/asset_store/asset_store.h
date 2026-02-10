#ifndef ASSET_STORE_MENG_
#define ASSET_STORE_MENG_

#include "../utils/hash_map.h"
#include "../utils/platform.h"

typedef struct Texture Texture;
struct Texture {
  i32 width;
  i32 height;
  i32 channels;

  u8 *pixels;
};

typedef struct OBJFaceVert OBJFaceVert;
struct OBJFaceVert {
  u64 vertex_index;
  u64 texture_index;
  u64 normal_index;
};

typedef struct OBJFace OBJFace;
struct OBJFace {
  OBJFaceVert *verts;
  u64 count;
};

typedef struct Material Material;
struct Material {
  char name[64];

  vec3 Ka;
  vec3 Kd;
  vec3 Ks;
  vec3 Ke;

  f32 Ns;
  f32 Ni;
  f32 d;
  u8 illum;
};

typedef struct OBJModel OBJModel;
struct OBJModel {
  u64 vertex_count;
  u64 texture_coord_count;
  u64 normal_count;
  u64 parameter_space_count;
  u64 face_count; // lines with faces

  String material_key;

  OBJFace *faces;
  vec4 *vertices;
  vec3 *texture_coords;
  vec3 *normals;
  vec3 *parameter_spaces;

  AABB local_aabb;
};

typedef struct AssetStore AssetStore;
struct AssetStore {
  HashMap textures;
  HashMap materials;
  HashMap meshes;
  HashMap sounds;

  Arena *allocator;
};

// NOTE: should have asset store that is used per scene instead of this one
global_variable AssetStore globalAssetStore;
global_variable Arena *globalAssetStoreAllocator;

// assset store api
internal void asset_store_init(Arena *arena, AssetStore *asset_store);
internal void load_obj_file(AssetStore *asset_store, String key,
                            const char *file_path);
internal void load_texture_file(AssetStore *asset_store, String key,
                                const char *file_path);

// helpers
inline internal void load_material(AssetStore *asset_store, String key,
                                   OBJModel *obj_model, const char *file_path,
                                   String material_name);
internal OBJModel mesh_gen_cube(Arena *arena, f32 size);
internal OBJModel mesh_gen_sphere(Arena *arena, f32 radius, u32 segments,
                                  u32 rings);
internal OBJModel mesh_gen_cylinder(Arena *arena, f32 radius, f32 height,
                                    u32 segments);

#endif // ASSET_STORE_MENG_
