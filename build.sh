 #!/usr/bin/env bash 

set -euo pipefail

case $1 in
  debug)
    CFLAGS="
      -O0 -g3
      -Wall -Wextra -Werror -Wconversion
      -std=c23 -pedantic
      -fPIE -fstack-protector-strong
      -fsanitize=address
      -fno-omit-frame-pointer
      -fno-common
      -D_GNU_SOURCE
    "
    LDFLAGS="
      -pie
      -fsanitize=address
      -Wl,-z,noexecstack
      -Wl,-z,relro
    "
    ;;

  release)
    CFLAGS="
      -O2
      -D_FORTIFY_SOURCE=2
      -Wall -Wextra -Werror
      -std=c23 -pedantic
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
    echo "invalid argument"
    exit 1
    ;;
esac

mkdir -p bin/$1
cc $CFLAGS src/main.c -o bin/$1/mengine $LDFLAGS

