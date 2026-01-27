#include "shader_manager.h"
#include "../utils/os.h"
#include "../utils/arena.h"
#include "../utils/strings.h"
#include <stdio.h>

internal void setup_global_shader_compiler(void) {
  global_compiler = shaderc_compiler_initialize();
  if (!global_compiler) {
    os_abort(1);
  }
}

internal shaderc_compilation_result_t compile_shader(u8* shader_path, shaderc_shader_kind shader_kind) { 
  ArenaTemp scratch_arena = arena_get_scratch(NULL, 0);

  FILE *shader = fopen((char *)shader_path, "rb");
  if (!shader) {
    os_abort(1);
  }

  fseek(shader, 0, SEEK_END);
  u64 size = ftell(shader);
  fseek(shader, 0, SEEK_SET);

  String shader_sc = (String){
    .str  = arena_push_array(scratch_arena.arena, u8, size),
    .size = size
  };

  fread(shader_sc.str, 1, size, shader);

  shaderc_compilation_result_t res = shaderc_compile_into_spv(global_compiler, 
                           (char*)shader_sc.str, 
                           shader_sc.size, 
                           shader_kind, 
                           (char *)shader_path,
                           "main",
                           NULL);
  if (shaderc_result_get_compilation_status(res) !=
    shaderc_compilation_status_success) {
    const char* err = shaderc_result_get_error_message(res);
    fprintf(stderr, "Shader compile error: %s\n", err);
    os_abort(1);
  }

  fclose(shader);
  arena_release_scratch(&scratch_arena);

  return res;
}

internal void cleanup_global_shader_compiler(void) {
  shaderc_compiler_release(global_compiler);
}


