# GUI dependencies outside raylib

Inventory for subtask 01-C: every symbol and macro that the GUI headers
(`src/gui.h`, `src/__core.h`, `src/_*.h`) take from somewhere other than
raylib, and how each one is kept.

- **Kept**: stays where it is; the GUI builds with it (subtask 01-D).
- **Public option**: the caller may set it at compile time.
- **Demo-only**: used by `examples/` or `tests/`, not by the GUI headers.

## `src/global.h`

| Symbol | Used by | Class |
|---|---|---|
| `ART_ROOT`, `BROKY_ART_ROOT` | roots of the two below (`art/broky`) | Kept |
| `BROKY_FNT_ROOT` | `_setup.h` (font files) | Kept |
| `BROKY_ICO_ROOT` | `_setup.h` (icons, cursors) | Kept |
| `BROKY_AI_ROOT` | not used by the GUI | Kept |
| `<stdio.h>`, `<ctype.h>`, `<stdlib.h>`, `<string.h>`, `raylib.h`, `rlgl.h`, `raymath.h` | all headers | Kept |

## `src/rayext/rayext.h`

All kept (subtask 01-D).

| Symbol | Used by |
|---|---|
| `Assert` | `gui.h`, `__core.h`, `_controls.h`, `_grid.h`, `_overlay.h`, `_setup.h` |
| `StaticAssert` | `_setup.h` |
| `AddRect` | `__core.h`, `_window.h` |
| `AddVector2`, `LimitRect` | `_window.h` |
| `BeginScissorModeRect`, `RectIntersection` | `__core.h` |
| `FloatAbs`, `RelativeToRect` | `_grid.h` |
| `FloatMax`, `LimitVector2Rect` | `gui.h`, `_window.h` |
| `GetScreenRect` | `gui.h`, `_grid.h` |
| `IntMax`, `ParseFloatStrict`, `StringSize` | `_controls.h` |
| `MakeColor` | `_setup.h` |
| `RectFromVector2` | `_controls.h`, `_window.h` |
| `SnapFloat` | `_controls.h`, `_font.h` |
| `DrawDebugRect` | `__core.h`, `_controls.h`, `_overlay.h`, `_window.h`, only inside `DEV_DEBUG_GUI*` blocks |

## `3rd/stb_truetype.h`

`stbtt_*` in `_font.h` (ASCII font atlas). Kept; `gui.h` includes it, with
its implementation where `IMPLEMENT_ALL` is defined (unless the caller
included `stb_truetype.h` before).

## Broky game configuration

| Macro | Used by | Class |
|---|---|---|
| `DEV_DEBUG_GUI` | `_window.h` | Public option |
| `DEV_DEBUG_GUI_OVERLAY` | `_overlay.h` | Public option |
| `DEV_DEBUG_GUI_SCROLL` | `__core.h` | Public option |

Not defined in this repository (they came from Broky's game build);
undefined means off, `1` draws debug rectangles.

## Demo-only

`InitArtWorkingDirectory`, `GetSourceRec` and `FlipYRec` (`rayext.h`), used
by `examples/smoke.c` and `tests/`.

## How to check

Compile the GUI with raylib only, without `global.h` and `rayext.h` (take
out, for the check, the `#include "global.h"` line and the stb_truetype
lines at the top of `gui.h`):

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <raylib.h>
#include <rlgl.h>
#include <raymath.h>
#define IMPLEMENT_ALL
#include "gui.h"
```

```sh
gcc -fsyntax-only -std=c17 -I3rd/raylib/src -Isrc -I. check.c
```

Every undeclared symbol reported is in the tables above: the `rayext.h`
helpers, `BROKY_FNT_ROOT`, `BROKY_ICO_ROOT` and the `stbtt_*` names. The
`DEV_DEBUG_GUI*` macros produce no error because `#if` treats them as 0.
