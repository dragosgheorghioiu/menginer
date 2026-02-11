#include "asset_store.h"

internal void asset_store_init(Arena *arena, AssetStore *asset_store) {
  asset_store->textures  = *hash_map_init(arena, 256);
  asset_store->materials = *hash_map_init(arena, 256);
  asset_store->meshes    = *hash_map_init(arena, 256);
  asset_store->sounds    = *hash_map_init(arena, 256);
  asset_store->allocator = arena;

  OBJModel *cube_mesh   = arena_push_array(arena, OBJModel, 1);
  OBJModel *sphere_mesh = arena_push_array(arena, OBJModel, 1);
  OBJModel *cyl_mesh    = arena_push_array(arena, OBJModel, 1);

  *cube_mesh   = mesh_gen_cube(arena, 1.0f);
  *sphere_mesh = mesh_gen_sphere(arena, 1.0f, 32, 32);
  *cyl_mesh    = mesh_gen_cylinder(arena, 0.5f, 2.0f, 32);

  hash_map_set_str(&asset_store->meshes, STR_LIT("meng_cube"), cube_mesh);
  hash_map_set_str(&asset_store->meshes, STR_LIT("meng_sphere"), sphere_mesh);
  hash_map_set_str(&asset_store->meshes, STR_LIT("meng_cylinder"), cyl_mesh);
}

// NOTE: not final
// - does not support comments in the middle of the line
// - does not support triangulation
// - does not support line elements
internal void load_obj_file(AssetStore *asset_store, String key,
                            const char *file_path) {
  ArenaTemp load_obj_scratch_arena = arena_get_scratch(NULL, 0);
  OBJModel *parsed_obj = arena_push_struct(asset_store->allocator, OBJModel);

  FILE *file = fopen((char *)file_path, "rb");
  if (!file) {
    printf("Error: Could not open OBJ file: %s\n", file_path);
    os_abort(1);
  }

  String material_file_name = {0};
  String material_name      = {0};

  String v_char  = STR_LIT("v");
  String vt_char = STR_LIT("vt");
  String vn_char = STR_LIT("vn");
  String vp_char = STR_LIT("vp");
  String f_char  = STR_LIT("f");
  String mtllib  = STR_LIT("mtllib");
  String usemtl  = STR_LIT("usemtl");
  String s       = STR_LIT("s");

  u8 line[256];
  for (; fgets((char *)line, sizeof(line), file);) {
    ArenaTemp scratch_arena = arena_get_scratch(NULL, 0);

    String line_str   = str_from_cstr((char *)line);
    StringArray words = str_split_array_words_ws(scratch_arena.arena, line_str);

    parsed_obj->vertex_count += str_eq(words.strs[0], v_char);
    parsed_obj->texture_coord_count += str_eq(words.strs[0], vt_char);
    parsed_obj->normal_count += str_eq(words.strs[0], vn_char);
    parsed_obj->parameter_space_count += str_eq(words.strs[0], vp_char);
    parsed_obj->face_count += str_eq(words.strs[0], f_char);

    arena_release_scratch(&scratch_arena);
  }

  parsed_obj->vertices =
      arena_push_array(asset_store->allocator, vec4, parsed_obj->vertex_count);
  parsed_obj->texture_coords = arena_push_array(
      asset_store->allocator, vec3, parsed_obj->texture_coord_count);
  parsed_obj->normals =
      arena_push_array(asset_store->allocator, vec3, parsed_obj->normal_count);
  parsed_obj->parameter_spaces = arena_push_array(
      asset_store->allocator, vec3, parsed_obj->parameter_space_count);
  parsed_obj->faces =
      arena_push_array(asset_store->allocator, OBJFace, parsed_obj->face_count);

  fseek(file, 0, SEEK_SET);

  u64 vertices_offset         = 0;
  u64 texture_coords_offset   = 0;
  u64 normals_offset          = 0;
  u64 parameter_spaces_offset = 0;
  u64 faces_offset            = 0;

  AABB aabb = {0};

  for (; fgets((char *)line, sizeof(line), file);) {
    ArenaTemp scratch_arena =
        arena_get_scratch(&load_obj_scratch_arena.arena, 1);

    String line_str   = str_from_cstr((char *)line);
    StringArray words = str_split_array_words_ws(scratch_arena.arena, line_str);

    if (words.count == 0)
      continue;

    if (str_eq(words.strs[0], v_char)) {
      assert(words.count >= 4);

      vec4 vert = {1.0f, 1.0f, 1.0f, 1.0f};

      for (u32 i = 0; i < words.count - 1; ++i) {
        vert[i] = str_to_f32(words.strs[i + 1]);
      }

      for (u32 i = 0; i < 4; ++i) {
        parsed_obj->vertices[vertices_offset][i] = vert[i];
        if (i < 3) {
          aabb.min[i] = MIN(vert[i], aabb.min[i]);
          aabb.max[i] = MAX(vert[i], aabb.max[i]);
        }
      }
      ++vertices_offset;
    } else if (str_eq(words.strs[0], vt_char)) {
      assert(words.count < 4);

      vec3 texture_coords = {0.0f, 0.0f, 0.0f};

      for (u32 i = 0; i < words.count - 1; ++i) {
        texture_coords[i] = str_to_f32(words.strs[i + 1]);
      }

      for (u32 i = 0; i < 3; ++i) {
        parsed_obj->texture_coords[texture_coords_offset][i] =
            texture_coords[i];
      }
      ++texture_coords_offset;
    } else if (str_eq(words.strs[0], vn_char)) {
      assert(words.count == 4);

      vec4 normal = {1.0f, 1.0f, 1.0f};

      for (u32 i = 0; i < words.count - 1; ++i) {
        normal[i] = str_to_f32(words.strs[i + 1]);
      }

      for (u32 i = 0; i < 3; ++i) {
        parsed_obj->normals[normals_offset][i] = normal[i];
      }
      ++normals_offset;
    } else if (str_eq(words.strs[0], vp_char)) {
      assert(words.count < 4);

      vec3 parameter_spaces = {0.0f, 0.0f, 0.0f};

      for (u32 i = 0; i < words.count - 1; ++i) {
        parameter_spaces[i] = str_to_f32(words.strs[i + 1]);
      }

      for (u32 i = 0; i < 3; ++i) {
        parsed_obj->parameter_spaces[parameter_spaces_offset][i] =
            parameter_spaces[i];
      }
      ++parameter_spaces_offset;
    } else if (str_eq(words.strs[0], f_char)) {
      OBJFace curr_face = {.count = words.count - 1,
                           .verts =
                               arena_push_array(asset_store->allocator,
                                                OBJFaceVert, words.count - 1)};

      for (u32 i = 1; i < words.count; ++i) {
        u32 slash_count = 0;
        for (u32 j = 0; j < words.strs[i].size; ++j) {
          if (char_is_slash(words.strs[i].str[j]))
            ++slash_count;
        }
        assert(slash_count <= 2);

        StringArray indices = str_split_array_words(
            scratch_arena.arena, words.strs[i], char_is_slash);

        switch (slash_count) {
        case 0: {
          curr_face.verts[i - 1].vertex_index = str_to_i32(indices.strs[0]) - 1;
        } break;
        case 1: {
          curr_face.verts[i - 1].vertex_index = str_to_i32(indices.strs[0]) - 1;
          curr_face.verts[i - 1].texture_index =
              str_to_i32(indices.strs[1]) - 1;
        } break;
        case 2: {
          assert(indices.count >= 2);
          curr_face.verts[i - 1].vertex_index = str_to_i32(indices.strs[0]) - 1;
          switch (indices.count) {
          case 2: {
            curr_face.verts[i - 1].normal_index =
                str_to_i32(indices.strs[1]) - 1;
          } break;
          case 3: {
            curr_face.verts[i - 1].texture_index =
                str_to_i32(indices.strs[1]) - 1;
            curr_face.verts[i - 1].normal_index =
                str_to_i32(indices.strs[2]) - 1;
          } break;
          default: {
            os_abort(1);
          }
          }
        } break;
        default: {
          os_abort(1);
        }
        }
      }
      parsed_obj->faces[faces_offset] = curr_face;
      ++faces_offset;
    } else if (str_eq(words.strs[0], mtllib)) {
      material_file_name = str_cp(load_obj_scratch_arena.arena, words.strs[1]);
    } else if (str_eq(words.strs[0], usemtl)) {
      material_name = str_cp(load_obj_scratch_arena.arena, words.strs[1]);
    }

    arena_release_scratch(&scratch_arena);
  }

  fclose(file);

  if (material_file_name.size != 0 && material_name.size != 0) {
    String file_path_str        = str_from_cstr(file_path);
    StringArray file_path_split = str_split_array_words(
        load_obj_scratch_arena.arena, file_path_str, char_is_slash);

    file_path_split.strs[file_path_split.count - 1] = material_file_name;

    String material_file = str_array_join(load_obj_scratch_arena.arena,
                                          &file_path_split, STR_LIT("/"));

    load_material(asset_store, key, parsed_obj,
                  str_to_cstr(load_obj_scratch_arena.arena, material_file),
                  material_name);
  }

  for (u32 i = 0; i < 3; ++i) {
    parsed_obj->local_aabb.min[i] = aabb.min[i];
    parsed_obj->local_aabb.max[i] = aabb.max[i];
  }

  hash_map_set_str(&asset_store->meshes, key, parsed_obj);
  arena_release_scratch(&load_obj_scratch_arena);
}

internal void load_texture_file(AssetStore *asset_store, String key,
                                const char *file_path) {
  Texture *texture = arena_push_array(asset_store->allocator, Texture, 1);

  i32 width    = 0;
  i32 height   = 0;
  i32 channels = 0;

  stbi_set_flip_vertically_on_load(1);
  u8 *pixels = stbi_load(file_path, &width, &height, &channels, STBI_rgb_alpha);

  if (!pixels) {
    printf("failed to load texture: %s\n", stbi_failure_reason());
    return;
  }

  texture->width    = width;
  texture->height   = height;
  texture->channels = channels;
  texture->pixels   = pixels;

  hash_map_set_str(&asset_store->textures, key, texture);
}

inline internal void load_material(AssetStore *asset_store, String key,
                                   OBJModel *obj_model, const char *file_path,
                                   String material_name) {
  FILE *file = fopen((char *)file_path, "rb");
  if (!file) {
    puts("could not find material file for model");
    return;
  }

  Material *material = arena_push_array(asset_store->allocator, Material, 1);

  b32 enable_parsing = 0;
  u8 line[256];
  for (; fgets((char *)line, sizeof(line), file);) {
    ArenaTemp scratch_arena = arena_get_scratch(NULL, 0);

    String line_str   = str_from_cstr((char *)line);
    StringArray words = str_split_array_words_ws(scratch_arena.arena, line_str);

    if (words.count == 0) {
      continue;
    }

    if (str_eq(words.strs[0], STR_LIT("newmtl")) &&
        str_eq(words.strs[1], material_name)) {
      enable_parsing = 1;
      continue;
    }

    if (!enable_parsing) {
      continue;
    }

    if (str_eq(words.strs[0], STR_LIT("Kd"))) {
      assert(words.count == 4);
      material->Kd[0] = str_to_f32(words.strs[1]);
      material->Kd[1] = str_to_f32(words.strs[2]);
      material->Kd[2] = str_to_f32(words.strs[3]);
    } else if (str_eq(words.strs[0], STR_LIT("Ka"))) {
      assert(words.count == 4);
      material->Ka[0] = str_to_f32(words.strs[1]);
      material->Ka[1] = str_to_f32(words.strs[2]);
      material->Ka[2] = str_to_f32(words.strs[3]);
    } else if (str_eq(words.strs[0], STR_LIT("Ks"))) {
      assert(words.count == 4);
      material->Ks[0] = str_to_f32(words.strs[1]);
      material->Ks[1] = str_to_f32(words.strs[2]);
      material->Ks[2] = str_to_f32(words.strs[3]);
    } else if (str_eq(words.strs[0], STR_LIT("Ke"))) {
      assert(words.count == 4);
      material->Ke[0] = str_to_f32(words.strs[1]);
      material->Ke[1] = str_to_f32(words.strs[2]);
      material->Ke[2] = str_to_f32(words.strs[3]);
    } else if (str_eq(words.strs[0], STR_LIT("Ni"))) {
      assert(words.count == 2);
      material->Ni = str_to_f32(words.strs[1]);
    } else if (str_eq(words.strs[0], STR_LIT("d"))) {
      assert(words.count == 2);
      material->d = str_to_f32(words.strs[1]);
    } else if (str_eq(words.strs[0], STR_LIT("illum"))) {
      assert(words.count == 2);
      material->illum = str_to_i32(words.strs[1]);
    } else if (str_eq(words.strs[0], STR_LIT("map_Kd"))) {
      assert(words.count == 2);
      String file_path_str        = str_from_cstr(file_path);
      StringArray file_path_split = str_split_array_words(
          scratch_arena.arena, file_path_str, char_is_slash);

      file_path_split.strs[file_path_split.count - 1] = words.strs[1];

      String texture_file_path =
          str_array_join(scratch_arena.arena, &file_path_split, STR_LIT("/"));
      load_texture_file(asset_store, key,
                        str_to_cstr(scratch_arena.arena, texture_file_path));
    }

    arena_release_scratch(&scratch_arena);
  }

  hash_map_set_str(&asset_store->materials, key, material);

  fclose(file);
}

internal OBJModel mesh_gen_cube(Arena *arena, f32 size) {
    OBJModel model = {0};
    f32 h = size * 0.5f;

    model.vertex_count        = 24;
    model.normal_count        = 24;
    model.texture_coord_count = 24;
    model.face_count          = 6;

    model.vertices       = arena_push_array(arena, vec4, model.vertex_count);
    model.normals        = arena_push_array(arena, vec3, model.normal_count);
    model.texture_coords = arena_push_array(arena, vec3, model.texture_coord_count);
    model.faces          = arena_push_array(arena, OBJFace, model.face_count);

    vec4 p[8] = {
        {-h, -h,  h, 1}, { h, -h,  h, 1}, { h,  h,  h, 1}, {-h,  h,  h, 1}, // Front Z+
        {-h, -h, -h, 1}, { h, -h, -h, 1}, { h,  h, -h, 1}, {-h,  h, -h, 1}  // Back Z-
    };
    
    vec3 n[6] = {
        { 0,  0,  1}, // Front
        { 0,  0, -1}, // Back
        { 0,  1,  0}, // Top
        { 0, -1,  0}, // Bottom
        { 1,  0,  0}, // Right
        {-1,  0,  0}  // Left
    };

    vec3 uv[4] = {
        {0, 0, 0}, {1, 0, 0}, {1, 1, 0}, {0, 1, 0}
    };

    u32 pos_indices[6][4] = {
        {0, 1, 2, 3}, // Front
        {5, 4, 7, 6}, // Back
        {3, 2, 6, 7}, // Top
        {0, 4, 5, 1}, // Bottom
        {1, 5, 6, 2}, // Right
        {4, 0, 3, 7}  // Left
    };

    u32 v_idx = 0; // Global vertex counter (0 to 23)

    for (u32 face_i = 0; face_i < 6; ++face_i) {
        
        model.faces[face_i].count = 4;
        model.faces[face_i].verts = arena_push_array(arena, OBJFaceVert, 4);

        for (u32 vert_i = 0; vert_i < 4; ++vert_i) {
            u32 corner_idx = pos_indices[face_i][vert_i];
            glm_vec4_copy(p[corner_idx], model.vertices[v_idx]);

            glm_vec3_copy(n[face_i], model.normals[v_idx]);

            glm_vec3_copy(uv[vert_i], model.texture_coords[v_idx]);

            model.faces[face_i].verts[vert_i].vertex_index  = v_idx;
            model.faces[face_i].verts[vert_i].normal_index  = v_idx;
            model.faces[face_i].verts[vert_i].texture_index = v_idx;

            v_idx++;
        }
    }

    model.local_aabb = (AABB){{-h, -h, -h}, {h, h, h}};
    return model;
}
internal OBJModel mesh_gen_sphere(Arena *arena, f32 radius, u32 segments,
                                  u32 rings) {
  OBJModel model            = {0};
  model.vertex_count        = (rings + 1) * (segments + 1);
  model.normal_count        = model.vertex_count;
  model.texture_coord_count = model.vertex_count;
  model.face_count          = rings * segments;

  model.vertices = arena_push_array(arena, vec4, model.vertex_count);
  model.normals  = arena_push_array(arena, vec3, model.normal_count);
  model.texture_coords =
      arena_push_array(arena, vec3, model.texture_coord_count);
  model.faces = arena_push_array(arena, OBJFace, model.face_count);

  u64 v_idx = 0;
  for (u32 y = 0; y <= rings; ++y) {
    for (u32 x = 0; x <= segments; ++x) {
      f32 x_segment = (f32)x / (f32)segments;
      f32 y_segment = (f32)y / (f32)rings;
      f32 px        = cosf(x_segment * 2.0f * M_PI) * sinf(y_segment * M_PI);
      f32 py        = cosf(y_segment * M_PI);
      f32 pz        = sinf(x_segment * 2.0f * M_PI) * sinf(y_segment * M_PI);

      glm_vec4_copy((vec4){px * radius, py * radius, pz * radius, 1.0f},
                    model.vertices[v_idx]);
      glm_vec3_copy((vec3){px, py, pz}, model.normals[v_idx]);
      glm_vec3_copy((vec3){x_segment, y_segment, 0},
                    model.texture_coords[v_idx]);
      v_idx++;
    }
  }

  u64 f_idx = 0;
  for (u32 y = 0; y < rings; ++y) {
    for (u32 x = 0; x < segments; ++x) {
      u64 i0 = y * (segments + 1) + x;
      u64 i1 = i0 + 1;
      u64 i2 = (y + 1) * (segments + 1) + x;
      u64 i3 = i2 + 1;

      model.faces[f_idx].count = 4;
      model.faces[f_idx].verts = arena_push_array(arena, OBJFaceVert, 4);
      u64 indices[]            = {i0, i1, i3, i2};
      for (int k = 0; k < 4; ++k) {
        model.faces[f_idx].verts[k] =
            (OBJFaceVert){indices[k], indices[k], indices[k]};
      }
      f_idx++;
    }
  }

  model.local_aabb =
      (AABB){{-radius, -radius, -radius}, {radius, radius, radius}};
  return model;
}

internal OBJModel mesh_gen_cylinder(Arena *arena, f32 radius, f32 height,
                                    u32 segments) {
  OBJModel model = {0};
  f32 hh         = height * 0.5f;

  u32 ring_verts            = segments + 1;
  model.vertex_count        = (ring_verts * 2) + (ring_verts * 2) + 2;
  model.normal_count        = model.vertex_count;
  model.texture_coord_count = model.vertex_count;
  model.face_count          = segments * 3;

  model.vertices = arena_push_array(arena, vec4, model.vertex_count);
  model.normals  = arena_push_array(arena, vec3, model.normal_count);
  model.texture_coords =
      arena_push_array(arena, vec3, model.texture_coord_count);
  model.faces = arena_push_array(arena, OBJFace, model.face_count);

  u64 v_ptr = 0;

  u32 side_start = v_ptr;
  for (u32 i = 0; i <= segments; ++i) {
    f32 u     = (f32)i / segments;
    f32 theta = u * 2.0f * M_PI;
    f32 x     = cosf(theta);
    f32 z     = sinf(theta);

    glm_vec4_copy((vec4){x * radius, hh, z * radius, 1.0f},
                  model.vertices[v_ptr]);
    glm_vec3_copy((vec3){x, 0, z}, model.normals[v_ptr]);
    glm_vec3_copy((vec3){u, 1.0f, 0}, model.texture_coords[v_ptr]);
    v_ptr++;

    glm_vec4_copy((vec4){x * radius, -hh, z * radius, 1.0f},
                  model.vertices[v_ptr]);
    glm_vec3_copy((vec3){x, 0, z}, model.normals[v_ptr]);
    glm_vec3_copy((vec3){u, 0.0f, 0}, model.texture_coords[v_ptr]);
    v_ptr++;
  }

  u32 top_center_idx = v_ptr;
  glm_vec4_copy((vec4){0, hh, 0, 1}, model.vertices[v_ptr]);
  glm_vec3_copy((vec3){0, 1, 0}, model.normals[v_ptr]);
  glm_vec3_copy((vec3){0.5f, 0.5f, 0}, model.texture_coords[v_ptr]);
  v_ptr++;

  u32 top_rim_start = v_ptr;
  for (u32 i = 0; i <= segments; ++i) {
    f32 theta = ((f32)i / segments) * 2.0f * M_PI;
    f32 x     = cosf(theta);
    f32 z     = sinf(theta);
    glm_vec4_copy((vec4){x * radius, hh, z * radius, 1}, model.vertices[v_ptr]);
    glm_vec3_copy((vec3){0, 1, 0}, model.normals[v_ptr]);
    glm_vec3_copy((vec3){(x + 1.0f) * 0.5f, (z + 1.0f) * 0.5f, 0},
                  model.texture_coords[v_ptr]);
    v_ptr++;
  }

  u32 bot_center_idx = v_ptr;
  glm_vec4_copy((vec4){0, -hh, 0, 1}, model.vertices[v_ptr]);
  glm_vec3_copy((vec3){0, -1, 0}, model.normals[v_ptr]);
  glm_vec3_copy((vec3){0.5f, 0.5f, 0}, model.texture_coords[v_ptr]);
  v_ptr++;

  u32 bot_rim_start = v_ptr;
  for (u32 i = 0; i <= segments; ++i) {
    f32 theta = ((f32)i / segments) * 2.0f * M_PI;
    f32 x     = cosf(theta);
    f32 z     = sinf(theta);
    glm_vec4_copy((vec4){x * radius, -hh, z * radius, 1},
                  model.vertices[v_ptr]);
    glm_vec3_copy((vec3){0, -1, 0}, model.normals[v_ptr]);
    glm_vec3_copy((vec3){(x + 1.0f) * 0.5f, (z + 1.0f) * 0.5f, 0},
                  model.texture_coords[v_ptr]);
    v_ptr++;
  }

  u32 f_idx = 0;
  for (u32 i = 0; i < segments; ++i) {
    // Sides (Quad) - FIXED WINDING ORDER
    u32 i0 = side_start + (i * 2);
    u32 i1 = i0 + 1;
    u32 i2 = i0 + 2;
    u32 i3 = i0 + 3;

    model.faces[f_idx].count    = 4;
    model.faces[f_idx].verts    = arena_push_array(arena, OBJFaceVert, 4);
    model.faces[f_idx].verts[0] = (OBJFaceVert){i0, i0, i0};
    model.faces[f_idx].verts[1] = (OBJFaceVert){i2, i2, i2}; // Swapped
    model.faces[f_idx].verts[2] = (OBJFaceVert){i3, i3, i3}; // Swapped
    model.faces[f_idx].verts[3] = (OBJFaceVert){i1, i1, i1}; // Swapped
    f_idx++;

    model.faces[f_idx].count = 3;
    model.faces[f_idx].verts = arena_push_array(arena, OBJFaceVert, 3);
    model.faces[f_idx].verts[0] =
        (OBJFaceVert){top_center_idx, top_center_idx, top_center_idx};
    model.faces[f_idx].verts[1] = (OBJFaceVert){
        top_rim_start + i + 1, top_rim_start + i + 1, top_rim_start + i + 1};
    model.faces[f_idx].verts[2] =
        (OBJFaceVert){top_rim_start + i, top_rim_start + i, top_rim_start + i};
    f_idx++;

    model.faces[f_idx].count = 3;
    model.faces[f_idx].verts = arena_push_array(arena, OBJFaceVert, 3);
    model.faces[f_idx].verts[0] =
        (OBJFaceVert){bot_center_idx, bot_center_idx, bot_center_idx};
    model.faces[f_idx].verts[1] =
        (OBJFaceVert){bot_rim_start + i, bot_rim_start + i, bot_rim_start + i};
    model.faces[f_idx].verts[2] = (OBJFaceVert){
        bot_rim_start + i + 1, bot_rim_start + i + 1, bot_rim_start + i + 1};
    f_idx++;
  }

  glm_vec3_copy((vec3){-radius, -hh, -radius}, model.local_aabb.min);
  glm_vec3_copy((vec3){radius, hh, radius}, model.local_aabb.max);

  return model;
}
