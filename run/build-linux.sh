#!/bin/bash

set -e

ROOT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)"
cd "${ROOT_DIR}"

# A new worktree has no submodules: the fonts and icons of art/broky
[ -d art/broky/fnt ] || git submodule update --init art/broky

mkdir -p bin/dbg-linux
rm -f bin/dbg-linux/run

RAYLIB_DIR="${RAYLIB_DIR:-${ROOT_DIR}/lib/raylib}"
if [ -f "${RAYLIB_DIR}/src/raylib.h" ] && [ -f "${RAYLIB_DIR}/src/libraylib.so" ]; then
    RAYLIB_CFLAGS="-I${RAYLIB_DIR}/src"
    RAYLIB_LIBS="-L${RAYLIB_DIR}/src -Wl,-rpath,${RAYLIB_DIR}/src -lraylib"
elif pkg-config --exists raylib 2>/dev/null; then
    RAYLIB_CFLAGS="$(pkg-config --cflags raylib)"
    RAYLIB_PKG_LIBDIR="$(pkg-config --variable=libdir raylib)"
    RAYLIB_LIBS="$(pkg-config --libs raylib) -Wl,-rpath,${RAYLIB_PKG_LIBDIR}"
else
    echo "raylib no está disponible." >&2
    echo "Sigue docs/install/steamos.md o define RAYLIB_DIR con la raíz de su código fuente." >&2
    exit 1
fi

gcc -Wall -Wextra -Wunused-variable -Wunused-parameter -Wno-unused-value \
    examples/smoke.c \
    -g -ggdb -o bin/dbg-linux/run -std=c17 -pedantic \
    ${RAYLIB_CFLAGS} -Isrc -I. \
    ${RAYLIB_LIBS} -lm -pthread
