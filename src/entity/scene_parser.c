#include "scene_parser.h"
#include <stdio.h>

internal SceneFile *load_scene_file(Arena *allocator, const char *file_path) {
  ArenaTemp load_scene_scratch_arena = arena_get_scratch(NULL, 0);
  SceneFile *parsed_scene            = arena_push_struct(allocator, SceneFile);

  parsed_scene->camera.type        = PERSPECTIVE;
  parsed_scene->camera.fov         = 45.0f;
  parsed_scene->camera.near_plane  = 0.1f;
  parsed_scene->camera.far_plane   = 100.0f;
  parsed_scene->camera.ortho_size  = 5.0f;
  parsed_scene->camera.yaw         = -90.0f;
  parsed_scene->camera.pitch       = 0.0f;
  parsed_scene->camera.position[0] = 0.0f;
  parsed_scene->camera.position[1] = 0.0f;
  parsed_scene->camera.position[2] = 0.0f;

  glm_vec3_copy((vec3){0.0f, 0.0f, 0.0f}, parsed_scene->light.position);
  glm_vec3_copy((vec3){1.0f, 1.0f, 1.0f}, parsed_scene->light.color);

  FILE *file = fopen((char *)file_path, "rb");
  if (!file) {
    printf("Error: Could not open scene file: %s\n", file_path);
    os_abort(1);
  }

  String entity_keyword = STR_LIT("entity");
  String camera_keyword = STR_LIT("camera");

  String type_key     = STR_LIT("type:");
  String persp_val    = STR_LIT("perspective");
  String ortho_val    = STR_LIT("orthographic");
  String fov_key      = STR_LIT("fov:");
  String near_key     = STR_LIT("near:");
  String far_key      = STR_LIT("far:");
  String asset_id_key = STR_LIT("asset_id:");
  String mesh_key     = STR_LIT("mesh:");
  String texture_key  = STR_LIT("texture:");
  String position_key = STR_LIT("position:");
  String rotation_key = STR_LIT("rotation:");
  String scale_key    = STR_LIT("scale:");
  String parent_key   = STR_LIT("parent:");
  String bounds_key   = STR_LIT("bounds:");
  String static_key   = STR_LIT("static:");
  String trigger_key  = STR_LIT("trigger:");

  String light_keyword = STR_LIT("light");
  String pos_key_short = STR_LIT("pos:");
  String color_key     = STR_LIT("color:");

  String yaw_key   = STR_LIT("yaw:");
  String pitch_key = STR_LIT("pitch:");

  String script_key = STR_LIT("script:");

  String true_val     = STR_LIT("true");
  String true_num_val = STR_LIT("1");

  String open_brace  = STR_LIT("{");
  String close_brace = STR_LIT("}");

  u8 line[512];

  for (; fgets((char *)line, sizeof(line), file);) {
    ArenaTemp scratch_arena = arena_get_scratch(NULL, 0);

    String line_str   = str_from_cstr((char *)line);
    StringArray words = str_split_array_words_ws(scratch_arena.arena, line_str);

    if (words.count == 0) {
      arena_release_scratch(&scratch_arena);
      continue;
    }

    if (str_eq(words.strs[0], entity_keyword)) {
      parsed_scene->entity_count++;
    }

    arena_release_scratch(&scratch_arena);
  }

  parsed_scene->entities =
      arena_push_array(allocator, SceneEntity, parsed_scene->entity_count);

  for (u64 i = 0; i < parsed_scene->entity_count; ++i) {
    parsed_scene->entities[i].asset_id     = (String){0};
    parsed_scene->entities[i].mesh_path    = (String){0};
    parsed_scene->entities[i].texture_path = (String){0};
    parsed_scene->entities[i].parent_index = 0;
    parsed_scene->entities[i].has_mesh     = 0;
    parsed_scene->entities[i].has_texture  = 0;
    parsed_scene->entities[i].has_parent   = 0;

    parsed_scene->entities[i].scale[0] = 1.0f;
    parsed_scene->entities[i].scale[1] = 1.0f;
    parsed_scene->entities[i].scale[2] = 1.0f;

    for (u32 j = 0; j < 3; ++j) {
      parsed_scene->entities[i].position[j] = 0.0f;
      parsed_scene->entities[i].rotation[j] = 0.0f;
    }
  }

  fseek(file, 0, SEEK_SET);

  u64 entity_offset = 0;
  b32 in_entity     = 0;
  b32 in_camera     = 0;
  b32 in_light      = 0;

  for (; fgets((char *)line, sizeof(line), file);) {
    ArenaTemp scratch_arena =
        arena_get_scratch(&load_scene_scratch_arena.arena, 1);

    String line_str   = str_from_cstr((char *)line);
    StringArray words = str_split_array_words_ws(scratch_arena.arena, line_str);

    if (words.count == 0) {
      arena_release_scratch(&scratch_arena);
      continue;
    }

    if (line_str.str[0] == '#') {
      arena_release_scratch(&scratch_arena);
      continue;
    }

    if (str_eq(words.strs[0], entity_keyword)) {
      in_entity = 1;
      arena_release_scratch(&scratch_arena);
      continue;
    }

    if (str_eq(words.strs[0], camera_keyword)) {
      in_camera = 1;
      arena_release_scratch(&scratch_arena);
      continue;
    }

    if (str_eq(words.strs[0], light_keyword)) {
      in_light = 1;
      arena_release_scratch(&scratch_arena);
      continue;
    }

    if (str_eq(words.strs[0], close_brace)) {
      if (in_entity) {
        entity_offset++;
        in_entity = 0;
      }
      if (in_camera) {
        in_camera = 0;
      }
      if (in_light) {
        in_light = 0;
      }
      arena_release_scratch(&scratch_arena);
      continue;
    }

    if (in_camera) {
      if (str_eq(words.strs[0], position_key)) {
        assert(words.count >= 4);
        parsed_scene->camera.position[0] = str_to_f32(words.strs[1]);
        parsed_scene->camera.position[1] = str_to_f32(words.strs[2]);
        parsed_scene->camera.position[2] = str_to_f32(words.strs[3]);
      } else if (str_eq(words.strs[0], yaw_key)) {
        assert(words.count >= 2);
        parsed_scene->camera.yaw = str_to_f32(words.strs[1]);
      } else if (str_eq(words.strs[0], pitch_key)) {
        assert(words.count >= 2);
        parsed_scene->camera.pitch = str_to_f32(words.strs[1]);
      } else if (str_eq(words.strs[0], type_key)) {
        assert(words.count >= 2);
        if (str_eq(words.strs[1], persp_val)) {
          parsed_scene->camera.type = PERSPECTIVE;
        } else if (str_eq(words.strs[1], ortho_val)) {
          parsed_scene->camera.type = ORTHOGRAPHIC;
        }
      } else if (str_eq(words.strs[0], fov_key)) {
        assert(words.count >= 2);
        parsed_scene->camera.fov = str_to_f32(words.strs[1]);
      } else if (str_eq(words.strs[0], near_key)) {
        assert(words.count >= 2);
        parsed_scene->camera.near_plane = str_to_f32(words.strs[1]);
      } else if (str_eq(words.strs[0], far_key)) {
        assert(words.count >= 2);
        parsed_scene->camera.far_plane = str_to_f32(words.strs[1]);
      }
    }

    else if (in_light) {
      if (str_eq(words.strs[0], pos_key_short) ||
          str_eq(words.strs[0], position_key)) {
        assert(words.count >= 4);
        parsed_scene->light.position[0] = str_to_f32(words.strs[1]);
        parsed_scene->light.position[1] = str_to_f32(words.strs[2]);
        parsed_scene->light.position[2] = str_to_f32(words.strs[3]);
      } else if (str_eq(words.strs[0], color_key)) {
        assert(words.count >= 4);
        parsed_scene->light.color[0] = str_to_f32(words.strs[1]);
        parsed_scene->light.color[1] = str_to_f32(words.strs[2]);
        parsed_scene->light.color[2] = str_to_f32(words.strs[3]);
      }
    }

    else if (in_entity && entity_offset < parsed_scene->entity_count) {
      SceneEntity *curr_entity = &parsed_scene->entities[entity_offset];

      if (str_eq(words.strs[0], asset_id_key)) {
        assert(words.count >= 2);
        curr_entity->asset_id = str_cp(allocator, words.strs[1]);
      } else if (str_eq(words.strs[0], mesh_key)) {
        assert(words.count >= 2);
        curr_entity->mesh_path = str_cp(allocator, words.strs[1]);
        curr_entity->has_mesh  = 1;
      } else if (str_eq(words.strs[0], texture_key)) {
        assert(words.count >= 2);
        curr_entity->texture_path = str_cp(allocator, words.strs[1]);
        curr_entity->has_texture  = 1;
      } else if (str_eq(words.strs[0], static_key)) {
        assert(words.count >= 2);
        if (str_eq(words.strs[1], true_val) ||
            str_eq(words.strs[1], true_num_val)) {
          curr_entity->is_static = 1;
        } else {
          curr_entity->is_static = 0;
        }
      } else if (str_eq(words.strs[0], trigger_key)) {
        assert(words.count >= 2);
        if (str_eq(words.strs[1], true_val) ||
            str_eq(words.strs[1], true_num_val)) {
          curr_entity->is_trigger = 1;
        } else {
          curr_entity->is_trigger = 0;
        }
      } else if (str_eq(words.strs[0], position_key)) {
        assert(words.count >= 4);
        for (u32 i = 0; i < 3; ++i) {
          curr_entity->position[i] = str_to_f32(words.strs[i + 1]);
        }
      } else if (str_eq(words.strs[0], rotation_key)) {
        assert(words.count >= 4);
        for (u32 i = 0; i < 3; ++i) {
          curr_entity->rotation[i] = str_to_f32(words.strs[i + 1]);
        }
      } else if (str_eq(words.strs[0], scale_key)) {
        assert(words.count >= 4);
        for (u32 i = 0; i < 3; ++i) {
          curr_entity->scale[i] = str_to_f32(words.strs[i + 1]);
        }
      } else if (str_eq(words.strs[0], bounds_key)) {
        assert(words.count >= 4);
        SceneEntity *curr = &parsed_scene->entities[entity_offset];

        curr->custom_bounds_size[0] = str_to_f32(words.strs[1]);
        curr->custom_bounds_size[1] = str_to_f32(words.strs[2]);
        curr->custom_bounds_size[2] = str_to_f32(words.strs[3]);

        curr->has_custom_bounds = 1;
      } else if (str_eq(words.strs[0], script_key)) {
        assert(words.count >= 2);
        curr_entity->script_path = str_cp(allocator, words.strs[1]);
      } else if (str_eq(words.strs[0], parent_key)) {
        assert(words.count >= 2);

        i64 p_index = (i64)str_to_f32(words.strs[1]);

        if (p_index >= 0 && p_index < (i64)parsed_scene->entity_count) {
          if (p_index != (i64)entity_offset) {
            curr_entity->parent_index = p_index;
            curr_entity->has_parent   = 1;
          } else {
            printf("Warning: Entity %llu cannot be its own parent.\n",
                   entity_offset);
          }
        } else {
          printf("Warning: Parent index %lld is out of bounds (Entity count: "
                 "%llu)\n",
                 p_index, parsed_scene->entity_count);
        }
      }
    }

    arena_release_scratch(&scratch_arena);
  }

  fclose(file);
  arena_release_scratch(&load_scene_scratch_arena);

  return parsed_scene;
}

internal void camera_setup_from_file(Camera *camera, SceneFile *file) {
  glm_vec3_copy(file->camera.position, camera->position);

  camera->yaw   = file->camera.yaw;
  camera->pitch = file->camera.pitch;

  camera_update_vectors(camera);

  _camera_update_view_proj(camera);
}

internal i64 find_entity_index(SceneEntity *entities, u64 count, String name) {
  for (u64 i = 0; i < count; ++i) {
    if (str_eq(entities[i].asset_id, name)) {
      return (i64)i;
    }
  }
  return -1;
}
