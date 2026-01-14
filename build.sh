#!/usr/bin/env bash
set -euo pipefail

# -------------------------
# Build GLFW (static)
# -------------------------
build_glfw() {
  echo "Building GLFW (static)..."

  local GLFW_DIR="src/third_party/glfw"
  local BUILD_DIR="$GLFW_DIR/build"

  mkdir -p "$BUILD_DIR"

  cmake -S "$GLFW_DIR" -B "$BUILD_DIR" \
    -DCMAKE_BUILD_TYPE=Release \
    -DBUILD_SHARED_LIBS=OFF \
    -DGLFW_BUILD_EXAMPLES=OFF \
    -DGLFW_BUILD_TESTS=OFF \
    -DGLFW_BUILD_DOCS=OFF \
    -DCMAKE_POSITION_INDEPENDENT_CODE=ON

  cmake --build "$BUILD_DIR"
}

# -------------------------
# Build shaderc (shared)
# -------------------------
build_shaderc() {
  echo "Building shaderc..."

  local SHADERC_DIR="src/third_party/shaderc"
  local BUILD_DIR="$SHADERC_DIR/build"
  local ARCH=$(uname -m)
  local CMAKE_ARCH_ARGS=""

  # Sync dependencies if needed
  if [[ ! -d "$SHADERC_DIR/third_party/spirv-tools" ]]; then
    (cd "$SHADERC_DIR" && python3 utils/git-sync-deps)
  fi

  case "$(uname -s)" in
    Darwin)
      [[ "$ARCH" == "x86_64" || "$ARCH" == "arm64" ]] || { echo "Unsupported macOS arch: $ARCH"; exit 1; }
      CMAKE_ARCH_ARGS="-DCMAKE_OSX_ARCHITECTURES=$ARCH"
      ;;
    Linux)
      CMAKE_ARCH_ARGS="-DCMAKE_SYSTEM_PROCESSOR=$ARCH"
      ;;
    *)
      echo "Unsupported OS: $(uname -s)"; exit 1
      ;;
  esac

  mkdir -p "$BUILD_DIR"

  cmake -S "$SHADERC_DIR" -B "$BUILD_DIR" \
    -DCMAKE_BUILD_TYPE=Release \
    -DSHADERC_SKIP_TESTS=ON \
    -DSHADERC_SKIP_EXAMPLES=ON \
    -DSHADERC_SKIP_COPYRIGHT_CHECK=ON \
    -DSHADERC_ENABLE_WERROR_COMPILE=OFF \
    -DBUILD_SHARED_LIBS=ON \
    $CMAKE_ARCH_ARGS

  cmake --build "$BUILD_DIR"
}

# -------------------------
# Prepare build
# -------------------------
GLFW_LIB="src/third_party/glfw/build/src/libglfw3.a"
[[ -f "$GLFW_LIB" ]] || build_glfw

SHADERC_LIB_DIR="src/third_party/shaderc/build/libshaderc"
[[ -d "$SHADERC_LIB_DIR" ]] || build_shaderc

# -------------------------
# Compiler flags
# -------------------------
gcc_common_flags="
  -std=c17 -pedantic
  -Wall
  -fPIE -fstack-protector-strong
  -fno-omit-frame-pointer
  -fno-common
  -D_GNU_SOURCE
"

gcc_debug_flags="-O0 -g3 -D_MENG_DEBUG_MODE"
gcc_release_flags="-O2"

case "${1:-release}" in
  debug) CFLAGS="$gcc_common_flags $gcc_debug_flags" ;;
  release) CFLAGS="$gcc_common_flags $gcc_release_flags" ;;
  *)
    echo "Usage: $0 [debug|release]"; exit 1 ;;
esac

LDFLAGS=""
case "$(uname -s)" in
    Darwin)
      LDFLAGS="
           $SHADERC_LIB_DIR/libshaderc_shared.1.dylib                                 \
           -Wl,-rpath,@executable_path/../../src/third_party/shaderc/build/libshaderc \
           -framework Cocoa -framework OpenGL -framework IOKit -framework QuartzCore  \
      "
      ;;
    Linux)
      LDFLAGS="
           $SHADERC_LIB_DIR/libshaderc_shared.so                                      \
           -Wl,-rpath,'\$ORIGIN/../../src/third_party/shaderc/build/libshaderc'       \
           -lm -ldl -lpthread                                                         \
      "
       ;;
    *)
      echo "unsupported platform"
      exit 1
esac

# -------------------------
# Build engine
# -------------------------
mkdir -p "bin/$1"
cc $CFLAGS src/main.c \
  $GLFW_LIB \
  $LDFLAGS \
  -o "bin/$1/menginer"

echo "Build complete: bin/$1/menginer"
