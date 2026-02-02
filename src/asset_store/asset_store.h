#ifndef ASSET_STORE_MENG_
#define ASSET_STORE_MENG_

#include "../utils/platform.h"
#include "../utils/hash_map.h"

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

typedef struct OBJModel OBJModel;
struct OBJModel {
  vec4     *vertices;
  vec3     *texture_coords;
  vec3     *normals;
  vec3     *parameter_spaces;
  OBJFace  *faces;

  u64      vertex_count;
  u64      texture_coord_count;
  u64      normal_count;
  u64      parameter_space_count;
  u64      face_count; // lines with faces
};

typedef struct AssetStore AssetStore;
struct AssetStore {
	HashMap materials;
	HashMap models;
	HashMap sounds;

	Arena* allocator;
};



// NOTE: should have asset store that is used per scene instead of this one
global_variable AssetStore globalAssetStore;
global_variable Arena *globalAssetStoreAllocator;

internal void asset_store_init(Arena *arena, AssetStore* asset_store);
internal void load_obj_file(AssetStore *asset_store, String key, const char *file_path);
internal void load_texture_file(AssetStore *asset_store, String key, const char *file_path);


#endif // ASSET_STORE_MENG_
