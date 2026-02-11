#!/usr/bin/env bash
set -euo pipefail

# -------------------------
# Configuration
# -------------------------
MENG_BUILD_DIR="bin/$1/"
mkdir -p $MENG_BUILD_DIR

LUA_DIR="src/third_party/lua-5.5.0"
GLFW_DIR="src/third_party/glfw"
SHADERC_DIR="src/third_party/shaderc"

# -------------------------
# build glfw
# -------------------------
build_glfw() {
  echo "Building GLFW (static)..."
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
# build lua
# -------------------------
build_lua() {
  echo "Building Lua..."
  
  local LUA_SRC_DIR="$LUA_DIR/src"
  
  if [[ ! -d "$LUA_SRC_DIR" ]]; then
      echo "Error: Lua source directory not found at $LUA_SRC_DIR"
      echo "Did you extract the lua tarball correctly?"
      exit 1
  fi

  local PLATFORM_FLAGS=""
  case "$(uname -s)" in
    Darwin) PLATFORM_FLAGS="-DLUA_USE_MACOSX" ;;
    Linux)  PLATFORM_FLAGS="-DLUA_USE_LINUX"  ;;
  esac

  (
    cd "$LUA_SRC_DIR"
    
    echo "Compiling Lua sources..."
    
    clang -c -O2 -std=gnu99 $PLATFORM_FLAGS *.c

    rm -f lua.o luac.o

    ar rcs "../liblua.a" *.o

    rm -f *.o
  )
  
  mkdir -p "$LUA_DIR/build"
  mv "$LUA_DIR/liblua.a" "$LUA_DIR/build/liblua.a"
}

# -------------------------
# build shaderc
# -------------------------
build_shaderc() {
  echo "Building shaderc..."
  local BUILD_DIR="$SHADERC_DIR/build"
  local ARCH=$(uname -m)
  local CMAKE_ARCH_ARGS=""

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
  
  # Copy shared lib to bin immediately
  cp "$BUILD_DIR/libshaderc/$SHADERC_DYN_LIB" "$MENG_BUILD_DIR"
}

# -------------------------
# Platform & Deps Setup
# -------------------------

LDFLAGS=""
case "$(uname -s)" in
    Darwin)
      SHADERC_DYN_LIB="libshaderc_shared.1.dylib"
      LDFLAGS="
           -Wl,-rpath,@executable_path                                        \
           -framework Cocoa -framework OpenGL -framework IOKit -framework QuartzCore  \
           -lshaderc                                                          \
      "
      ;;
    Linux)
      SHADERC_DYN_LIB="libshaderc_shared.so.1"
      LDFLAGS="
           -Wl,-rpath,'\$ORIGIN'                                              \
           -lm -ldl -lpthread -lshaderc                                       \
      "
       ;;
    *)
      echo "unsupported platform"
      exit 1
esac

# 1. Check/Build GLFW
GLFW_LIB="$GLFW_DIR/build/src/libglfw3.a"
[[ -f "$GLFW_LIB" ]] || build_glfw

# 2. Check/Build Lua
LUA_LIB="$LUA_DIR/build/liblua.a"
[[ -f "$LUA_LIB" ]] || build_lua

# 3. Check/Build Shaderc
# We check the build dir, not the destination bin dir, to decide if we need to rebuild
SHADERC_DYN_LIB_BUILD="$SHADERC_DIR/build/libshaderc/$SHADERC_DYN_LIB"
if [[ ! -f "$SHADERC_DYN_LIB_BUILD" ]]; then 
    build_shaderc
else
    # Ensure the lib is in the bin folder even if we didn't rebuild
    cp "$SHADERC_DYN_LIB_BUILD" "$MENG_BUILD_DIR"
fi


# -------------------------
# Compiler Flags
# -------------------------
gcc_common_flags="
  -std=c17 -pedantic
  -fPIE -fstack-protector-strong
  -fno-omit-frame-pointer
  -fno-common
  -D_GNU_SOURCE
  -I$LUA_DIR/src
"

gcc_debug_flags="-O0 -g3 -D_MENG_DEBUG_MODE"
gcc_release_flags="-O2"

case "${1:-release}" in
  debug) CFLAGS="$gcc_common_flags $gcc_debug_flags" ;;
  release) CFLAGS="$gcc_common_flags $gcc_release_flags" ;;
  *)
    echo "Usage: $0 [debug|release]"; exit 1 ;;
esac

# -------------------------
# Build Engine
# -------------------------
echo "Compiling Engine..."

# Note: LUA_LIB is added before LDFLAGS
clang $CFLAGS src/main.c \
  $SHADERC_DYN_LIB_BUILD \
  $GLFW_LIB \
  $LUA_LIB \
  $LDFLAGS \
  -o "bin/$1/menginer"

echo "Build complete: bin/$1/menginer"
