#!/bin/bash

# Builds and runs every tests/*.c. Each test opens a real raylib window,
# drives the GUI with scripted input and returns 1 on failure.

set -e

ROOT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)"
cd "${ROOT_DIR}"

# A new worktree has no submodules: the fonts and icons of art/broky
[ -d art/broky/fnt ] || git submodule update --init art/broky

mkdir -p bin/tests-linux

RAYLIB_DIR="${RAYLIB_DIR:-${ROOT_DIR}/3rd/raylib}"
if [ -f "${RAYLIB_DIR}/src/raylib.h" ] && [ -f "${RAYLIB_DIR}/src/libraylib.so" ]; then
    RAYLIB_CFLAGS="-I${RAYLIB_DIR}/src"
    RAYLIB_LIBS="-L${RAYLIB_DIR}/src -Wl,-rpath,${RAYLIB_DIR}/src -lraylib"
elif pkg-config --exists raylib 2>/dev/null; then
    RAYLIB_CFLAGS="$(pkg-config --cflags raylib)"
    RAYLIB_PKG_LIBDIR="$(pkg-config --variable=libdir raylib)"
    RAYLIB_LIBS="$(pkg-config --libs raylib) -Wl,-rpath,${RAYLIB_PKG_LIBDIR}"
else
    echo "raylib no está disponible. Sigue docs/install/steamos.md." >&2
    exit 1
fi

# Raylib input functions replaced by tests/input.h
WRAP="-Wl,--wrap=GetMousePosition,--wrap=GetMouseWheelMove"
WRAP="${WRAP},--wrap=IsMouseButtonDown,--wrap=IsMouseButtonPressed"
WRAP="${WRAP},--wrap=IsGamepadAvailable,--wrap=GetGamepadAxisMovement"
WRAP="${WRAP},--wrap=GetCharPressed,--wrap=IsKeyPressed,--wrap=IsKeyPressedRepeat,--wrap=IsKeyDown"
WRAP="${WRAP},--wrap=GetClipboardText,--wrap=SetClipboardText,--wrap=SetTargetFPS,--wrap=GetTime,--wrap=GetFrameTime,--wrap=InitWindow,--wrap=CloseWindow"

# Tests run inside a headless gamescope when it is available (also from a
# flatpak, through the host), so no window shows up. TEST_VISIBLE=1 shows them.
HOST=""
[ -n "${FLATPAK_ID:-}" ] && HOST="flatpak-spawn --host --directory=${ROOT_DIR}"
RUNNER=""
if [ -z "${TEST_VISIBLE:-}" ] && ${HOST} sh -c "command -v gamescope" >/dev/null 2>&1; then
    RUNNER="${HOST} gamescope --backend headless -W 800 -H 450 --"
fi

# Every test in one unity build (run/tests-unity.sh writes it): one compile,
# one program, one gamescope. Arguments run only the tests whose names
# contain them (sh run/test-linux.sh dock tabs_).
bash run/tests-unity.sh
gcc -Wall -Wextra -Wno-unused-function -Wno-unused-value \
    bin/tests-linux/all.c -g -o bin/tests-linux/all -std=c17 -pedantic \
    ${RAYLIB_CFLAGS} -Isrc -I. ${RAYLIB_LIBS} ${WRAP} -lm -pthread

# gamescope does not return the program's exit code, so it goes through a file
STATUS="bin/tests-linux/all.status"
rm -f "${STATUS}"
${RUNNER} sh -c "./bin/tests-linux/all $* > bin/tests-linux/all.log 2>&1; echo \$? > ${STATUS}" \
    > /dev/null 2>&1 || true
grep -E "^(== |FAIL|FAILED|[0-9]+ of )" bin/tests-linux/all.log

if [ "$(cat "${STATUS}" 2>/dev/null)" != "0" ]; then
    echo "Some tests failed (bin/tests-linux/all.log)." >&2
    exit 1
fi
echo "All tests passed."
