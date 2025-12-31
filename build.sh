#!/usr/bin/env bash 

set -euo pipefail

detect_backend() {
  if [[ -n "${WAYLAND_DISPLAY:-}" ]]; then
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

# build glfw if cannot find it
BACKEND="$(detect_backend)"
select_backend_flags "$BACKEND"

GLFW_LIB="src/third_party/glfw/build/src/libglfw3.a"

if [[ ! -f "$GLFW_LIB" ]]; then
  build_glfw
fi


case $1 in
  debug)
    CFLAGS="
      -O0 -g3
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
      -D_MENG_DEBUG_MODE
    "
    LDFLAGS="
      -pie
      -Wl,-z,noexecstack
      -Wl,-z,relro
    "
    ;;

  release)
    CFLAGS="
      -O2
      -D_FORTIFY_SOURCE=2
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
      -Werror -Wextra -Wconversion
      -std=c17 -pedantic
      -fPIE
      -fstack-protector-strong
      -fno-common
      -D_GNU_SOURCE
    "
    LDFLAGS="
      -pie
      -Wl,-z,noexecstack
      -Wl,-z,relro
      -Wl,-z,now
    "
    ;;

  *)
    echo "Invalid argument: $1"
    echo 'Usage: ./build.sh [debug|release]'

    exit 1
    ;;
esac


mkdir -p bin/$1
cc $CFLAGS src/main.c \
  "$GLFW_LIB" \
  $GLFW_LIBS \
  $LDFLAGS \
  -o bin/$1/menginer


