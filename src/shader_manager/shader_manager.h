#ifndef _MENG_SHADER_MODUEL
#define _MENG_SHADER_MODUEL

#include "../utils/platform.h"
#include "../third_party/shaderc/libshaderc/include/shaderc/shaderc.h"

global_variable shaderc_compiler_t global_compiler = { 0 };

internal shaderc_compilation_result_t compile_shader(char* shader_path,
                                                     shaderc_shader_kind shader_kind);
internal void setup_global_shader_compiler(void);
internal void cleanup_global_shader_compiler(void);

#endif // _MENG_SHADER_MODUEL
