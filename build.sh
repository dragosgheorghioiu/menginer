#!/usr/bin/env bash 

set -euo pipefail

detect_backend() {
  if [[ "$OSTYPE" == "darwin"* ]]; then
    echo "macos"
  elif [[ -n "${WAYLAND_DISPLAY:-}" ]]; then
    echo "wayland"
  elif [[ -n "${DISPLAY:-}" ]]; then
    echo "x11"
  else
    echo "none"
  fi
}

select_backend_flags() {
  case "$1" in
    wayland)
      GLFW_CMAKE_FLAGS="
        -DGLFW_BUILD_WAYLAND=ON
        -DGLFW_BUILD_X11=OFF
      "
      GLFW_LIBS="
        -lGL
        -lwayland-client
        -lwayland-cursor
        -lwayland-egl
        -lxkbcommon
        -ldl -lpthread -lm
      "
      ;;

    x11)
      GLFW_CMAKE_FLAGS="
        -DGLFW_BUILD_WAYLAND=OFF
        -DGLFW_BUILD_X11=ON
      "
      GLFW_LIBS="
        -lGL
        -lX11
        -lXrandr
        -lXinerama
        -lXcursor
        -lXi
        -ldl -lpthread -lm
      "
      ;;

    macos)
      GLFW_CMAKE_FLAGS="
        -DGLFW_BUILD_WAYLAND=OFF
        -DGLFW_BUILD_X11=OFF
      "
      GLFW_LIBS="
        -framework Cocoa 
        -framework OpenGL 
        -framework IOKit
        -framework QuartzCore
      "
      ;;

    *)
      echo "error: could not detect X11 or Wayland"
      exit 1
      ;;
  esac
}

build_glfw() {
  echo "Building GLFW (static, $BACKEND)..."

  local GLFW_DIR="src/third_party/glfw"
  local BUILD_DIR="$GLFW_DIR/build"

  mkdir -p "$BUILD_DIR"

  cmake -S "$GLFW_DIR" -B "$BUILD_DIR" \
    -DCMAKE_BUILD_TYPE=Release \
    -DBUILD_SHARED_LIBS=OFF \
    -DGLFW_BUILD_EXAMPLES=OFF \
    -DGLFW_BUILD_TESTS=OFF \
    -DGLFW_BUILD_DOCS=OFF \
    -DCMAKE_POSITION_INDEPENDENT_CODE=ON \
    $GLFW_CMAKE_FLAGS

  cmake --build "$BUILD_DIR" --parallel
}

build_shaderc() {
  echo "Building shaderc..."

  local SHADERRC_DIR="src/third_party/glfw"
  local BUILD_DIR="$SHADERRC_DIR/build"

  mkdir -p "$BUILD_DIR"
}

# build glfw if cannot find it
BACKEND="$(detect_backend)"
select_backend_flags "$BACKEND"

GLFW_LIB="src/third_party/glfw/build/src/libglfw3.a"

if [[ ! -f "$GLFW_LIB" ]]; then
  build_glfw
fi

vulkan_link() {
  if [[ "$BACKEND" == "macos" ]]; then
    LDFLAGS="
      -L$HOME/VulkanSDK/1.4.335.1/macOS/lib
    "
  fi
}

gcc_debug_flags="
      -O0 -g3
      -D_MENG_DEBUG_MODE
"
gcc_release_flags="
      -O2
"
gcc_common_flags="
      -Wno-unknown-warning-option
      -Wall
      -Wno-missing-braces
      -Wno-unused-function
      -Wno-attributes
      -Wno-unused-value
      -Wno-unused-variable
      -Wno-unused-local-typedef
      -Wno-deprecated-declarations
      -Wno-unused-but-set-variable
      -Wno-compare-distinct-pointer-types
      -D_USE_MATH_DEFINES
      -Dstrdup=_strdup
      -Dgnu_printf=printf
      -std=c17 -pedantic
      -fPIE -fstack-protector-strong
      -fno-omit-frame-pointer
      -fno-common
      -D_GNU_SOURCE
    "

case $1 in
  debug)
    CFLAGS="$gcc_common_flags $gcc_debug_flags"
    ;;

  release)
    CFLAGS="$gcc_common_flags $gcc_release_flags"
    ;;

  *)
    echo "Invalid argument: $1"
    echo 'Usage: ./build.sh [debug|release]'

    exit 1
    ;;
esac

vulkan_link

mkdir -p bin/$1
cc $CFLAGS src/main.c \
  "$GLFW_LIB" \
  $GLFW_LIBS \
  $LDFLAGS \
  -o bin/$1/menginer


