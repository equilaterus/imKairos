<p align="center">
  <img src="https://raw.githubusercontent.com/Broky-s-Toolkit/art/d2139d0b26f030b03e8f38779d0324786af39b8a/ai/imkairos.png" alt="ImKairos" width="720">
</p>

# ImKairos

An immediate-mode GUI library written in C and built on top of raylib, originally crafted by hand and now evolving through AI-assisted development.

ImKairos brings the spirit of old-school desktop and game interfaces to modern development: expressive controls, simple drawing code, and direct access to the implementation.

## Why ImKairos?

**Im** stands for Immediate Mode. **Kairos** comes from the Greek *kairós* (καιρός), the right or opportune moment, personified in Greek mythology.

Unlike *chrónos*, which refers to the passage of time, *kairós* is about the moment in which something happens.

That is the idea behind immediate mode: every frame is its own present. The interface is expressed through ordinary C instructions, evaluated and drawn in that moment.

The name also reflects the timing of its creation. ImKairos was built at a particular moment: late enough that the technology was no longer the obstacle, yet early enough that its core components still had to be written by hand, before AI made that work largely automatable. It was the right moment to understand the problem from the ground up.

## Built by hand

ImKairos reached its simplicity through experimentation and implementation, not by starting with an elaborate framework.

Its core brings together immediate-mode controls, overlapping windows, drawing and hit testing in z-order, and a responsive grid for layouts. The goal is to make opening a window as straightforward as writing a line of C, while leaving the implementation open to exploration and modification.

Programming starts with instructions, memory, sequence, selection and iteration. Abstractions should earn their place. The resulting code should be understandable to both humans and AI, without requiring either to decipher unnecessary layers.

## Design principles

- **Immediate mode:** describe the interface directly in C code as part of your frame loop.
- **Handmade C99:** explicit state, simple control flow and minimal abstraction.
- **Customizable:** build your own controls, layouts, themes and cursors.
- **Reusable:** integrate the GUI into existing raylib projects without adopting an entire engine.

## Direction

The library is evolving toward a complete, lightweight GUI for interactive tools:

- Windows, layouts and docking.
- Scrollable panels and tabbed interfaces.
- Text editing, selection, clipboard and multiline input.
- Menus, dropdowns and reusable custom controls.
- Configurable retro-inspired visual styles.

See the [current behavior](docs/current-behavior.md) and [backlog](docs/tasks/README.md) for implementation status.

## Contributing

AI-assisted contributions are welcome. The code must still be understood, reviewed and owned by people.

- Each pull request must contain fewer than 200 lines of direct source-code changes (additions and deletions combined).
- Keep changes small, focused and independently reviewable.
- Every code change must receive manual review for simplicity, clarity and elegance.
- Follow the existing formatting and conventions; do not introduce abstractions just because they are easy to generate.

## Getting started

Set up raylib and your IDE first:

* EN: [Installation guide](https://thescienceofcode.com/raylib-vscode-c-cpp-debug/)
* ES: [Guía de instalación](https://thescienceofcode.com/es/raylib-vscode-c-cpp-debug/)
* SteamOS: [docs/install/steamos.md](docs/install/steamos.md)

Clone with the submodules (art and raylib), then build, run and test with the scripts in `run/`:

```bash
git clone --recurse-submodules https://github.com/equilaterus/imKairos.git
cd imKairos
sh run/build-linux.sh
sh run/run-linux.sh
sh run/test-linux.sh
```

## Documentation

| Topic                     | Document                                             |
| ------------------------- | ---------------------------------------------------- |
| Use the GUI in a program  | [docs/integration.md](docs/integration.md)           |
| Custom mouse cursors      | [docs/cursors.md](docs/cursors.md)                   |
| Writing library code      | [docs/conventions.md](docs/conventions.md)           |
| Tests                     | [docs/testing.md](docs/testing.md)                   |
| Current GUI behavior      | [docs/current-behavior.md](docs/current-behavior.md) |
| Dependencies outside raylib | [docs/dependencies.md](docs/dependencies.md)     |
| Backlog                   | [docs/tasks/](docs/tasks/README.md)                  |

## Project structure

**Repository layout:**

```
art     assets (includes the art submodule)
bin     dbg-OS / rel-OS builds (linux/win)
3rd     external libraries (raylib submodule, stb_truetype)
src     source code
run     build, execution and test scripts
examples interactive demonstrations
tests    automated tests
tmp     temporary build folder
docs    documentation and conventions
```

### Source layout

```
src/global.h           shared includes and asset paths
src/gui.h              public entry point and unity implementation
src/__core.h           core types and context
src/_controls.h        controls
src/_grid.h            responsive grid
src/_window.h          window lifecycle and rendering
src/_overlay.h         overlays
src/_tabs.h            tabs
examples/smoke.c       interactive demonstration
tests/                 automated GUI tests
```

## IDE

* VSCode:
  * Tasks already created.
  * dev/dc/settings.json contains some experimental settings for the IDE.
* CLion:
  * Build/run uses the scripts in `run/`.
  * Debugger files.
  * Tasks.
  * .idea/settings contain a settings backup ready to set your env.
  * .idea/colorScheme contains color schemes that you can import. (**Settings/Editor/Color Schemes**)

## Development philosophy

Write code that tells a story. Prefer explicit data, small functions, meaningful names and simple control flow.

The library follows a C99-style procedural approach. The current build and test scripts compile with GCC using `-std=c17 -pedantic`.

### Coding conventions

| Kind | Example |
| --- | --- |
| Module | `GUI_` |
| Type | `GUI_Window` |
| Function | `GUI_DrawWindow()` |
| Variable | `window_shape` |
| Constant | `GUI_MAX_OPEN_WINS` |

Use four-space indentation. Align consecutive declarations, assignments, member initializers and related fields as in the existing source. Function braces open on a new line; control-flow braces open on the same line. Indent code nested between Begin / End calls one level.

### Immediate-mode controls

Controls draw and return their result in the same call. Act on it immediately instead of collecting events to process later.

```c
static int buttons_pressed = 0;

static void ButtonsWindowContents(GUI_Window *window)
{
    (void)window;
    static char label[32];
    GUI_GridForY(30);
    snprintf(label, sizeof(label), "Pressed: %d", buttons_pressed);
    GUI_Text(GUI_MakeBox(GUI_GridNextY()), label);
    for (int i = 0; i < 10; i++)
        if (GUI_Button(GUI_MakeBox(GUI_GridNextY()), "Press me", NULL))
            buttons_pressed++;
}
```

Source: [examples/smoke.c](examples/smoke.c).

### Window options

Use callback-based window contents and explicit configuration. The following constructor demonstrates the library's alignment style.

```c
static GUI_WindowOpt GUI_MakeManagerWindow(void)
{
    GUI_WindowOpt opt   = GUI_MakeWindowOpt(MANAGER_WINDOW_ID, ManagerWindowContents);
    opt.title           = "Window manager";
    opt.focused_face    = false;
    opt.shape           = (Rectangle){ 235, 90, 560, 320 };
    return opt;
}
```

Source: [examples/smoke.c](examples/smoke.c).

### State initialization

Use designated initializers and explicit state ownership.

```c
GUI_State GUI_MakeStateDefault(Vector2 screen_max)
{
    GUI_State state = {
        .buffer         = LoadRenderTexture((int)screen_max.x, (int)screen_max.y),
        .scale          = 1.0f,
        .force_z_index  = 0
    };

    // IMPORTANT: keep GUI buffer pixel-perfect
    SetTextureFilter(state.buffer.texture, TEXTURE_FILTER_POINT);

    for (int i = 0; i < GUI_MAX_OPEN_WINS; i++) {
        state.window_s[i] = GUI_MakeEmptyWindow();
    }
    memset(state.z_index, 0, sizeof(state.z_index));
    return state;
}
```

Source: [src/gui.h](src/gui.h).

### Overlays and layout

Use the grid to place controls, and indent the contents of each Begin / End scope.

```c
static void GUI_WindowPanelMenu(void)
{
    GUI_Window *window      = GUI_GetWindowByZindex(0);
    EGUI_Font font          = GUI_GetFont();
    float border            = GUI_GetFontSetup(font)->border * GUI_CTX.state->scale;
    float row_h             = GUI_LineControlHeight(font);
    const char *maximize    = window->maximized ? "Unmaximize" : "Maximize";
    float width             = SnapFloat(GUI_MeasureAdjustedText("Unmaximize", font).x + border * 4);

    GUI_BeginOverlay(false, false);
        Rectangle owner         = GUI_OverlayCurrent()->owner_shape;
        Rectangle list          = { owner.x + owner.width - width, owner.y + owner.height, width, row_h * 2 };
        Vector2 offset          = GUI_OverlayFitOffset(list);
        list                    = AddRect(list, offset.x, offset.y, 0, 0);
        EGUI_ThemeColor colors  = GUI_OverlayColors();

        GUI_GridReset(list);
        GUI_GridForY(row_h);
        if (GUI_Button(GUI_MakeBoxColor(GUI_GridNextY(), colors), "Minimize", NULL))
            GUI_MinimizeWindow(window->id);
        if (GUI_Button(GUI_MakeBoxColor(GUI_GridNextY(), colors), maximize, NULL)) {
            if (window->maximized)  GUI_UnmaximizeWindow(window->id);
            else                    GUI_MaximizeWindow(window->id);
        }
    GUI_EndOverlay(list, true);     // true: a click closes it
}
```

Source: [src/_window.h](src/_window.h). A full-screen modal is an overlay too:
`GUI_ModalOpen(&owner)`, then `GUI_Modal(&owner, contents)` every frame after
the windows (see [docs/integration.md](docs/integration.md#a-modal)).

Read [docs/conventions.md](docs/conventions.md) before adding controls or changing library code.

## Unity build integration

Include the implementation in exactly one translation unit, as in [examples/smoke.c](examples/smoke.c):

```c
#define IDE_SYNTAX_HL 0
#define IMPLEMENT_ALL 1
#define STB_TRUETYPE_IMPLEMENTATION
#include "3rd/stb_truetype.h"
#include "global.h"
#include "gui.h"
```

The public entry point is `src/gui.h`; it includes the core and the GUI submodules. `IMPLEMENT_ALL` enables the implementation sections. `IDE_SYNTAX_HL` disables the editor-only include path when explicitly defined as above.

Add the repository root and `src/` to your include paths, link raylib, libm and pthread. See [docs/integration.md](docs/integration.md) for the complete initialization, frame loop, asset setup and cleanup.

---

**ImKairos** — *Every frame is its own moment.*
