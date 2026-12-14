# Reference: docking in `simpler`

The `simpler` video editor (local checkout `~/source/simpler`, commit
`e22c405`) docks Broky GUI windows. Read it before tasks 04 and 07. It is a
reference, not a design decision for this library. Paths starting with
`simpler/` are in that repository, not in this one.

## Where it lives

Docking is implemented entirely in the application. Its vendored GUI copy
(`simpler/lib/broky`, Broky `75258da`) has no docking changes.

- `simpler/src/layout.h`, `simpler/src/layout.c`: pure geometry, no raylib, tested with
  synthetic monitor setups (negative coordinates, stacked monitors, a window
  smaller than requested).
- `simpler/src/gui.c`, section `// > DOCKING`: drag detection, drop, swap and preview.
- `simpler/docs/monitor-layouts.md`, `simpler/docs/workspace.md`,
  `simpler/docs/workspace-format.md`.

## Model

- Coordinates: *desktop* (OS, can be negative), *canvas* (the raylib window)
  and *normalized* (0..1 of a monitor region, used for saved rectangles and
  slots).
- A layout is a flat list of named slots, each a normalized rectangle; at most
  16 slots and 16 monitors. Built-in layouts: `free`, `single`, `two_columns`,
  `two_rows`, `grid_2x2`, `three_columns`, `left_main`, `top_main`. Custom
  layouts are `.ini` files.
- Per-window state kept by the application: `docked`, `slot`, `monitor`,
  `maximized` and the floating rectangle. The shape is chosen as maximized,
  else the slot, else the floating rectangle.

## Interaction

- A drag is detected from
  `GUI_CTX.temp->window_current_action == EGUI_WindowAction_Moving` on the
  front window; the drop is the frame it stops moving.
- Only a drop on a small target in the middle of a slot docks
  (at most 260×160 px), so ordinary moves never snap. Shift disables docking.
- A drop elsewhere floats the window and keeps it inside its monitor.
- A drop on an occupied slot swaps the windows: the other one takes the
  dragged window's previous slot or floating rectangle.
- Moving or resizing a docked window undocks it.
- "Dock windows" fills free slots with floating windows, front window first.
- While dragging, slot outlines and targets are drawn.

## Missing: undocking a docked window

`simpler` has no way to undock a window that is already docked:

- There is no undock or float action (no button, menu entry or CLI command);
  the Workspace panel only docks floating windows.
- Dragging a docked window clears `docked`, but its floating rectangle is
  overwritten with the slot geometry (`state->rect` is recomputed from the
  current shape), so the size and position it had before docking are lost.

This library should provide an explicit undock that restores the window's
previous floating rectangle (done in 07-A: `GUI_UndockWindow`).

## Missing: Broky's contextual mouse cursors

Not docking, but noted from the same review: `simpler` shows the operating
system's mouse cursor instead of Broky's. It calls
`GUI_BeginDraw(EGUI_Cursor_Default)` but never `HideCursor()` nor
`GUI_DrawCursor()` / `GUI_DrawCursorTrail()`, so the contextual cursors the GUI
already selects are never drawn:

- `EGUI_Cursor_Default` (`pointer.png`) in general;
- `EGUI_Cursor_Text` (`pointer_txt.png`) over text inputs (this repo, `src/_controls.h`);
- `EGUI_Cursor_Resize` (`pointer_resize.png`) over a window's resize area
  (this repo, `src/_window.h`).

Task for `simpler`: do what Broky's original `src/main.c` did (removed in
#2, see commit `591fa3b`): call `HideCursor()` once after `InitWindow()`, and
call `GUI_DrawCursorTrail()` and `GUI_DrawCursor()` last in each frame, inside
`BeginDrawing()` / `EndDrawing()`.

## Model chosen for this library

Task 07 first planned a binary split tree. In December 2026 the user chose
`simpler`'s model: flat slot layouts (`src/_dock.h`, task 07). Per-monitor
layouts wait for task 12.
