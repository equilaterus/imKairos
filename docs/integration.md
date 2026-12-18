# Minimal integration

How to use the GUI from your own program. It is enough to rebuild
`examples/smoke.c` from scratch.

## Requirements

- raylib 5.5 (`3rd/raylib` is pinned to the `5.5` tag; see
  [install/steamos.md](install/steamos.md) to build it).
- This repository with its submodules: `src/` (the library), `3rd/stb_truetype.h`
  and `art/broky` (Broky's default art).
- A C compiler; the scripts in `run/` use GCC with `-std=c17 -pedantic`.

## Including it

`gui.h` is the only include: it brings in `global.h` (raylib, rlgl, raymath,
rayext, asset paths), stb_truetype and every module in order. Include it in
one `.c` file, with `IMPLEMENT_ALL` defined before it for the implementation
(stb_truetype's too, unless that file included `stb_truetype.h` itself
before):

```c
#define IMPLEMENT_ALL                   // Emit the implementation
#include "gui.h"
```

The modules in `src/` are not compiled alone. Only one `.c` file can include
`gui.h` today: `rayext.h` defines its helpers outside `IMPLEMENT_ALL`, so a
second one fails to link (multiple definitions).

Include paths: `src/` (for `global.h`, `gui.h`) and the repository root (for
`3rd/stb_truetype.h`). Link raylib, `-lm` and `-pthread`.

```sh
GUI=/path/to/gui
gcc main.c -o main -std=c17 \
    -I"$GUI/3rd/raylib/src" -I"$GUI/src" -I"$GUI" \
    -L"$GUI/3rd/raylib/src" -Wl,-rpath,"$GUI/3rd/raylib/src" -lraylib -lm -pthread
```

With a system raylib, use `pkg-config --cflags --libs raylib` instead of the
`3rd/raylib/src` paths.

## Assets

The default setup loads Broky's art from fixed paths relative to the working
directory: `art/broky/fnt` and `art/broky/ico` (`src/global.h`). Put an `art/`
directory (a copy or a link to `$GUI/art`) next to or above your executable;
`InitArtWorkingDirectory()` changes to the directory that contains it.

Art made by an agent goes in `art/broky/ai` (icons in `art/broky/ai/ico`),
never in `art/broky/ico`: it is a placeholder, to be replaced by hand-made
art later.

To use your own icon, cursor or font, assign it into the setup after loading
(see [current-behavior.md](current-behavior.md#state-ownership)): the setup
then owns it and unloads it; the asset it replaced is yours to unload.

```c
UnloadTexture(gui_setup.icons.icons.Dog);
gui_setup.icons.icons.Dog = LoadTexture("my_dog.png");
```

## Order

```c
int main(void)
{
    InitArtWorkingDirectory();
    InitWindow(800, 450, "My app");            // The setup needs a GL context
    SetTargetFPS(60);
    HideCursor();                              // Optional: GUI cursors (cursors.md)

    // Setup: three structs owned by the caller, kept alive while the GUI runs
    static GUI_State gui_state;
    static GUI_Setup gui_setup;
    static GUI_Temp  gui_temp;
    Vector2 screen_max = { (float)GetMonitorWidth(0), (float)GetMonitorHeight(0) };
    gui_state = GUI_MakeStateDefault(screen_max);  // Render buffer of this size
    gui_setup = GUI_LoadSetupDefault();            // Loads Broky's art
    gui_temp  = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    while (!WindowShouldClose()) {
        // Below a 40 px bar of controls outside the windows
        Rectangle window_limits = { 0, 40, (float)GetScreenWidth(), (float)GetScreenHeight() - 40 };

        // Frame: the GUI draws into its own buffer
        BeginTextureMode(gui_state.buffer);
        GUI_BeginDraw(EGUI_Cursor_Default);
            // Windows first (if you open any), limited to the area that the
            // controls outside them do not use
            GUI_UpdateAndDrawWindows(window_limits);
            // Then the controls outside the windows, drawn over them
            GUI_ResetStyleDefaults();
            GUI_Button(GUI_MakeBox((Rectangle){ 0, 0, 240, 40 }), "Hello", NULL);
        GUI_EndDraw();      // Draws the overlay they opened, over everything
        EndTextureMode();

        // Then draw the buffer (flipped) and the cursor on screen
        BeginDrawing();
            ClearBackground(BLACK);
            DrawTextureRec(gui_state.buffer.texture,
                FlipYRec(GetSourceRec(gui_state.buffer.texture)),
                (Vector2){ 0, 0 }, WHITE);
            GUI_DrawCursor();
        EndDrawing();
    }

    // Cleanup, before CloseWindow
    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return 0;
}
```

What each step does, and the controls and windows available, is in
[current-behavior.md](current-behavior.md).

## A modal

A full-screen dialog that blocks everything under it (`src/_overlay.h`, as in
[examples/smoke.c](../examples/smoke.c), the Buttons window's "Open modal"):

```c
static int confirm;     // The modal's owner: any variable, only its address counts

// Its contents, on the screen's grid; they close it in the if of a control
static void ConfirmContents(void)
{
    Rectangle dialog = { 200, 150, 340, 90 };
    DrawRectangleRec(dialog, GUI_GetThemeColors(EGUI_ThemeColor_Gray).bg_color_2);
    GUI_GridReset(AddRect(dialog, 10, 10, -20, -20));
    GUI_GridForY(35);
    GUI_Text(GUI_MakeBox(GUI_GridNextY()), "Delete the file?");
    GUI_GridForCols(2, 35);
    if (GUI_Button(GUI_MakeBox(GUI_GridNextX()), "Delete", NULL)) {
        DeleteTheFile();
        GUI_ModalClose();
    }
    if (GUI_Button(GUI_MakeBox(GUI_GridNextX()), "Cancel", NULL))
        GUI_ModalClose();
}

// In the frame
GUI_BeginDraw(EGUI_Cursor_Default);
    GUI_UpdateAndDrawWindows(window_limits);
    GUI_ResetStyleDefaults();
    if (GUI_Button(GUI_MakeBox((Rectangle){ 0, 0, 240, 40 }), "Delete", NULL))
        GUI_ModalOpen(&confirm);            // Opens it, in the if of the control
    GUI_Modal(&confirm, ConfirmContents);   // Every frame, last: over everything
GUI_EndDraw();
```

- `GUI_ModalOpen(&owner)` opens it; `GUI_ModalClose()` closes it. It also
  closes in a frame that does not call `GUI_Modal` for it.
- Call `GUI_Modal` every frame after `GUI_UpdateAndDrawWindows` and the
  controls outside the windows: it is drawn where it is called, so anything
  drawn after it would be over it. It does nothing while closed.
- While open it dims the screen (`GUI_MODAL_DIM`, black at 0.5 alpha by
  default) and nothing under it takes the mouse, the wheel or the keyboard;
  its own controls do, and a dropdown (`GUI_ButtonMenu`) in it opens over it.
- The contents start in the caller's style, on the screen's grid: lay out
  the dialog with the grid and set its theme there.
- One modal at a time: it is the overlay `EGUI_Overlay_Modal`, as
  `GUI_ButtonMenu`'s is `EGUI_Overlay_ButtonMenu`; opening it for another
  owner replaces it.

## Dock layouts

A dock layout puts a grid of cells over the limits of
`GUI_UpdateAndDrawWindows`; each slot is a rectangle of those cells, and a
docked window fills its slot (`src/_dock.h`). The built-in ones are
`EGUI_DockLayout` (`GUI_SetDockLayout`); an application gives its own with
`GUI_SetDockLayoutCustom`.

### How a layout is written

`columns` x `rows` split the limits into equal cells, counted from 0. A slot
is the rectangle from its first cell (`x`, `y`: column, row) to its last
(`x_end`, `y_end`), both included. A slot of one cell has the same first and
last cell. The smoke demo's "Editor" layout, 4 columns x 3 rows:

```
           col 0   col 1   col 2   col 3
         +-------+-----------------------+
 row 0   |       |                       |
 row 1   | side  |         main          |
         |       +-----------------------+
 row 2   |       |         panel         |
         +-------+-----------------------+
```

```c
static const GUI_DockLayout editor = {
    .name       = "Editor",
    .columns    = 4,
    .rows       = 3,
    .slot_count = 3,
    .slots      = {
        // Slot 0: column 0, every row
        { .id = "side",     .x = 0, .y = 0,     .x_end = 0, .y_end = 2 },
        // Slot 1: columns 1 to 3, rows 0 and 1
        { .id = "main",     .x = 1, .y = 0,     .x_end = 3, .y_end = 1 },
        // Slot 2: columns 1 to 3, row 2
        { .id = "panel",    .x = 1, .y = 2,     .x_end = 3, .y_end = 2 },
    },
};
```

On limits 800 wide and 360 high, a cell is 200 x 120: `side` is 200 x 360,
`main` 600 x 240, `panel` 600 x 120.

### Using it

```c
// In the `if` of the control that sets it
if (GUI_Button(box, "Editor layout", NULL)) {
    if (!GUI_SetDockLayoutCustom(&editor)) {
        // Not valid: the current layout stays
    }
}

// The slots are numbered in the order they are written
GUI_DockWindow(EXPLORER_ID, 0);     // side
GUI_DockWindow(CODE_ID,     1);     // main
GUI_DockWindow(CONSOLE_ID,  2);     // panel
// Or GUI_DockWindows(): the open windows fill the free slots in order

// Back to a built-in layout
GUI_SetDockLayout(EGUI_DockLayout_LeftMain);
```

Nothing changes in the frame: `GUI_UpdateAndDrawWindows(limits)` puts each
docked window in its slot.

- The layout is copied with its name and slot ids (at most
  `GUI_DOCK_NAME_LEN - 1` characters; ids of letters, digits, `_` and `-`).
  `GUI_GetDockLayout(EGUI_DockLayout_Custom)` returns the copy, and
  `GUI_GetDockLayout(state.dock_layout)->name` the current layout's name.
- It is rejected without columns or rows, with more than
  `GUI_DOCK_MAX_SLOTS` slots, or with a slot whose last cell comes before its
  first or lies out of the grid.
- Dragging the edge between two docked windows resizes their slots freely;
  setting a layout again puts them back on its cells.
- Windows docked in a slot the new layout lacks float again.
- Docked windows stay behind the floating ones, as a desktop: a click on a
  docked window gives it the focus, and a floating window over it still
  takes the input where they overlap. Define `GUI_DOCKED_BEHIND 0` before
  including the GUI (or set `setup.docked_behind = false`) to put them in the
  z-order with the floating ones: a click raises either.
- `GUI_GetDockSlotShape(slot, limits)` is a slot's rectangle,
  `GUI_GetDockedWindow(slot)` the window in it.

### Saving and restoring a layout

`GUI_SaveDockLayout(&ini, limits)` writes the layout and every open window's
place into an INI (`src/_ini.h`); `GUI_LoadDockLayout(&ini, limits)` puts
them back. Open the windows first: a window is found by its id. The
application owns the file:

```c
// Save
GUI_Ini ini;
char error[256];
if (GUI_IniLoadOrEmpty(&ini, "layout.ini", error, sizeof(error))) {
    GUI_SaveDockLayout(&ini, limits);
    GUI_IniSave(&ini, "layout.ini");
    GUI_IniFree(&ini);
}

// Restore, after opening the windows
if (GUI_IniLoad(&ini, "layout.ini", error, sizeof(error))) {
    GUI_LoadDockLayout(&ini, limits);
    GUI_IniFree(&ini);
}
```

The file (rectangles normalized to the limits, 0..1, as `simpler`'s):

```ini
[dock]
version=1
layout=two_columns      ; a built-in layout's name in lower case, spaces as _; custom: the application's

[dock.slot.left]        ; each slot as resized
x=0
y=0
width=0.625
height=1

[window.1]              ; by the window's id
docked=true
slot=left               ; by the slot's id
minimized=false
maximized=false
order=0                 ; in the z-order, 0 = front
x=0.05                  ; its floating rectangle (when undocked or unmaximized)
y=0.054
width=0.4125
height=0.676
```

- Saving keeps comments, unknown keys and the sections of windows that are
  not open.
- Every key is optional and checked before it is used: an unknown layout
  keeps the current one (`custom` loads the saved `[dock.custom]`, below,
  or else the application's own from `GUI_SetDockLayoutCustom`), a missing or invalid slot rectangle
  keeps the layout's cells, a window with an unknown slot floats, an invalid
  rectangle keeps the window's shape, and open windows without a section do
  not change.
- A file of a newer version changes nothing: `GUI_LoadDockLayout` returns
  false.

### Saving a custom layout

When the current layout is the application's own, `GUI_SaveDockLayout` also
writes it, so `layout=custom` loads without the application's code.
`GUI_SaveDockLayoutCustom(&ini, &layout)` and `GUI_LoadDockLayoutCustom(&ini)`
write and read one on its own, for a file per layout (`simpler`'s
`layouts/<id>.ini`):

```ini
[dock.custom]
name=Editor
columns=4
rows=3
slots=3

[dock.custom.slot.0]    ; slot 0, 1, ... in order: GUI_DockWindow takes the number
id=side
x=0                     ; its first cell (column, row) and its last, included
y=0
x_end=0
y_end=2
```

A layout with a value missing, or one `GUI_SetDockLayoutCustom` rejects, is
not applied: `GUI_LoadDockLayoutCustom` returns false and the current layout
stays.

## Settings

The GUI's settings have compile-time defaults (`GUI_SHADOWS`, `GUI_BORDERS`,
`GUI_GAMEPAD_SCROLL`,
`GUI_DOCKED_BEHIND`, `GUI_MODAL_DIM`, `GUI_SCROLL_SPEED`, `GUI_MIN_WIN_RECT`,
`GUI_DOC_*`: define them before including the GUI). A settings file, read
once after `GUI_LoadSetupDefault` and the application's own choices, changes
them without rebuilding:

```c
GUI_State state = GUI_MakeStateDefault(screen);
GUI_Setup setup = GUI_LoadSetupDefault();
GUI_LoadSettings(&setup, &state, "gui.ini");    // No file: the defaults
```

`examples/gui.ini` lists every key, commented out, with its range; the smoke
demo reads it:

| Section    | Keys                                                        |
|------------|-------------------------------------------------------------|
| `[gui]`    | `font` (by its menu name: Default, GUI, ShareTech), `scale` (into the state; NULL state skips it) |
| `[theme]`  | `shadows` (true, false or auto: none under docked windows), `borders`, `bg_alpha`, `color_change` |
| `[window]` | `min_width`, `min_height`                                   |
| `[dock]`   | `docked_behind`                                             |
| `[modal]`  | `dim`                                                       |
| `[scroll]` | `speed`, `gamepad` (wheel steps per second of the left stick; 0: off) |
| `[cursor]` | `scale`, `alpha`: factors of each cursor's own              |
| `[editor]` | `tab_width`, `undo_coalesce`, `disk_poll`, `max_file_mib`   |

- Every key is optional. A missing key keeps its default; an invalid value
  (not `true` / `false`, a number out of range, an unknown font) keeps it
  too, and is logged; unknown keys are ignored.
- A file that cannot be parsed keeps every default: `GUI_LoadSettings`
  returns false and logs the line.
- The format is the library's INI (`src/_ini.h`, as `simpler`'s): `[section]`,
  `key=value`, and `;` or `#` comments on their own line or after a value
  (after a space).
- The values live in `GUI_Setup` (`modal_dim`, `scroll_speed`, `window_min`,
  `editor`, ...), so the application can also change them while it runs.
  A `GUI_Document` used without a GUI context takes the `GUI_DOC_*` defines.
- Array sizes (`GUI_MAX_OPEN_WINS`, `GUI_DOC_UNDO_MAX`, `GUI_DOCK_MAX_SLOTS`,
  ...) stay compile-time only.

## Pitfalls

Mistakes seen in a real program that uses the library, and what to do
instead.

### Use the repository, not a copy of its files

- Add it as a git submodule, pinned to a commit, and move the pin to update
  (`git -C <path> checkout <commit>`). A hand-made copy of `src/` falls
  behind without anyone noticing: fixes such as the centered text of buttons
  and tabs never arrive.
- Fetch the art too; `3rd/raylib` is only needed if you build raylib from it:

  ```sh
  git submodule add https://github.com/equilaterus/imKairos.git lib/gui
  git -C lib/gui submodule update --init art/broky
  ```

- Do not change files inside the submodule: fix the library here, then move
  the pin.

### One font, few sizes

- The library draws window titles, menus and its own controls with
  `gui_setup.font`. If you pick another font for your own text, assign the
  same one to `gui_setup.font` after `GUI_LoadSetupDefault()`; otherwise the
  program shows two fonts.
- Do not drop a font from the art to save space and fall back to
  `EGUI_Font_GUI`: that is raylib's small bitmap font, the odd one out.
- `EGUI_Font_Default` (Unifont) is a 16 px bitmap font: it is sharp only at
  whole scales (1, 2) and small on large screens. `EGUI_Font_ShareTech` is a
  smooth atlas that reads well at any scale.
- Give your own text one or two sizes (as constants), not a size per call:
  many sizes look like many fonts.

### Windows: use the lifecycle API

- Do not edit `GUI_CTX.state->z_index` or `force_z_index`. Use
  `GUI_CountWindows`, `GUI_GetWindowZ`, `GUI_SetWindowZ`, `GUI_RaiseWindow`,
  `GUI_MinimizeWindow`, `GUI_RestoreWindow`, `GUI_MaximizeWindow` and
  `GUI_UnmaximizeWindow` (`src/_window.h`): they keep the focus, the overlay
  and the opening order right.
- Every window has the window menu on its title's arrow (Minimize,
  Maximize) and maximizes with a double click on its title. A minimized
  window is not drawn: give the user a way back, `GUI_WindowBar` or your own
  list that calls `GUI_RestoreWindow` (`GUI_RaiseWindow` does not show a
  minimized window).
- If your program keeps its own maximized state (for example per monitor),
  read `window->maximized` after `GUI_UpdateAndDrawWindows`, apply your own
  maximize and clear it: otherwise the window fills the limits passed to
  `GUI_UpdateAndDrawWindows`.

### Lay out with the grid

- Place controls with the grid (`src/_grid.h`), not with rectangles cut by
  hand (`TakeTop`, `TakeLeft`... helpers): see
  [conventions.md](conventions.md#lay-out-with-the-grid).
- Rows of different heights stack: `GUI_GridForXY(0, h, 0)` then
  `GUI_GridNextY()` for each one; `GUI_GridForXY(0, -min, keep)` takes the
  room left, keeping `keep` at the bottom.
- A row split in columns: `GUI_GridForCols(n, h)`, then `GUI_GridNextX()`
  per cell; for unequal parts, take several cells with `GUI_GridNextXn(k)`
  (a label and a field: 1 and 2 of 3 columns).
- There is one grid. A helper that lays out a part of a row on its own grid
  saves the caller's first and puts it back after:
  `GUI_DrawState saved = GUI_GetDrawState(); GUI_GridReset(part); ...
  GUI_SetDrawState(saved);` (`GUI_TabView` resets the grid to its panel).
- Draw by hand only what is not a control: a video frame, a timeline, a
  waveform.

### Colors from the theme

- Take colors from the theme (`GUI_GetThemeColors`, `EGUI_ThemeColor_*` for
  controls), not raylib's constants (`GOLD`, `SKYBLUE`, `RED`...): those do
  not change with the theme and clash with it.
