# Task 07 — Docking

Status: in progress (6/9 done)

See [the docking reference from `simpler`](../references/simpler-docking.md)
before starting these tasks.

Model (decided by the user in December 2026, before 05 at their request):
slot layouts as in `simpler`, not a split tree. A dock layout
(`GUI_State.dock_layout`) puts a grid of columns x rows (`src/_grid.h`)
over the limits of `GUI_UpdateAndDrawWindows`, and each named slot is a
range of its cells (07-D, at the user's request: the layouts use the
library's grid); a docked window fills its slot, and a slot holds one window
(a group of windows in tabs is 07-F). Per-monitor layouts wait for task 12.

---

## Subtask 07-A — Slot layouts and programmatic docking

Status: done (#82, `tests/window_dock.c`; the Layout and Dock windows
buttons of `examples/smoke.c`)

- Done: `src/_dock.h`. The built-in layouts of `simpler`
  (`EGUI_DockLayout`: Free, Single, TwoColumns, TwoRows, Grid2x2,
  ThreeColumns, LeftMain, TopMain) and RightMain, Left main's mirror (#93),
  `GUI_SetDockLayout` (windows in slots the new layout lacks float again), `GUI_GetDockSlotShape` (whole pixels, so
  neighbor slots share their edge), `GUI_GetDockedWindow`,
  `GUI_DockWindow` (a window already in the slot takes the docked window's
  previous slot, or floats), `GUI_UndockWindow` (returns the shape it had
  before docking: `GUI_Window.float_shape`, the gap `simpler` has) and
  `GUI_DockWindows` (floating windows to the free slots, front window
  first).
- A docked window cannot be resized; dragging its title floats it again with
  its floating size, under the mouse. Maximized wins over docked.

## Subtask 07-B — Drag-and-drop docking

Status: done (#82, at the user's request in the same pull request as 07-A;
`tests/window_dock.c`)

- Done: `GUI_GetDockSlotTarget` (40% of the slot, at most 260×160 at scale
  1), `GUI_GetDockTargetAt` (-1 with Shift held), `GUI_DockDrop` (called by
  the window when a title drag ends) and `GUI_DrawDockPreview` (drawn by
  `GUI_UpdateAndDrawWindows` over the windows while a title is dragged: slot
  outlines and targets in sky blue, the hovered target stronger).
  `GUI_Temp.dock_left_slot` keeps the slot the dragged window left, which a
  swapped window takes.
- Depends on: 07-A.
- Scope: as in `simpler`: while a window is dragged, draw the slots and a
  small target in the middle of each (at most 260×160 px); a drop on a
  target docks the window there, a drop elsewhere floats it; a drop on a
  taken slot swaps the windows (the other takes the dragged window's
  previous slot or floating shape). Shift moves without docking.
- Accept: ordinary moves never dock; the preview does not change any window.
- Verify: a GUI test drags a window onto a free target, a taken one, outside
  every target, and with Shift.

## Subtask 07-C — Dock and undock from the menus

Status: pending (low priority, at the user's request: the title drag and the
application's own buttons already dock and undock)

- Depends on: 07-A.
- Scope: "Dock" (first free slot) and "Undock" in the window's menu and the
  window bar menu (`EGUI_WindowDo`), and in the window manager.
- Verify: a GUI test docks and undocks through each menu.

## Subtask 07-D — Custom layouts

Status: done (#93, `tests/window_dock_custom.c`; the smoke demo's Editor layout)

- Depends on: 07-A.
- Scope: layouts given by the application, besides the built-in ones
  (resizing slots is 07-H). At the user's request every layout is on the
  library's grid: `GUI_DockLayout` gives columns x rows and each slot
  (`GUI_DockSlot`) its first and last cell, so `GUI_SetDockLayout` takes the
  slots from `GUI_GridBetween` on a grid over 0..1 (the caller's grid is
  kept). Dragging an edge still moves the slots freely (07-H), and setting
  a layout puts them back on the grid. `GUI_SetDockLayoutCustom` copies the
  application's layout (`EGUI_DockLayout_Custom`) after checking it: at
  least one column and row, at most `GUI_DOCK_MAX_SLOTS` slots, each a
  non-empty range of cells inside the grid.
- Verify: `tests/window_dock_custom.c` (a built-in layout's slots, a custom
  layout, a window docked in it, an edge resized, four invalid layouts
  rejected); the smoke demo's "Layout" button ends its cycle on the demo's
  own "Editor" layout.

## Subtask 07-E — Docked and floating windows together

Status: done (pull request of branch `docked-behind`,
`tests/window_dock_behind.c`)

- Depends on: 07-A, 05-A.
- Scope: decide and implement the z-order of docked windows against floating
  ones (docked behind, as a desktop, or in the common z-order as today),
  input routing and the window bar for both.
- Accept: a floating window over a docked one takes the input where they
  overlap.
- Verify: overlap floating windows above several docked ones and open menus.
- Done: both, as a setting (the user's choice): `GUI_DOCKED_BEHIND`, a
  compile-time define, is the default of `GUI_Setup.docked_behind`. 0 keeps
  the common z-order: a click raises a docked window over a floating one. 1
  (the default, the user's choice) draws the docked windows behind every
  floating one and gives them the mouse after them; a click on a docked window still gives it
  the focus (the z-order's first window), so its title shows it. The window
  bar keeps the z-order; menus and modals are overlays, over every window in
  both modes. Loading the setting from a `.ini` is task 21.

## Subtask 07-F — Dock tab groups

Status: pending

- Depends on: 06-A, 07-B.
- Scope: several windows in one slot shown as tabs (immediate-mode tab
  visuals); only the selected window runs its contents; dragging a tab out
  of the slot undocks that window.
- Accept: close/minimize/reorder behavior updates the group without stale IDs.
- Verify: group at least three windows and switch/close the middle one.

## Subtask 07-G — Save and restore layouts

Status: done (pull request of branch `dock-layout-save`,
`tests/window_dock_save.c`; "Save layout" and "Load layout" in the smoke
demo, `tmp/layout.ini`)

- Done: `GUI_SaveDockLayout(GUI_Ini *, limits)` and
  `GUI_LoadDockLayout(const GUI_Ini *, limits)` in `src/_dock.h`, on the INI
  of task 21; the format in `docs/integration.md`. One INI with `[dock]`
  (`version`, `layout` by id), `[dock.slot.<id>]` and `[window.<id>]` (the
  window's id); the application owns the file. Saving the custom layouts
  themselves (`layouts/<id>.ini`) is 07-I, split off to keep
  the pull request under 200 lines of `src/`.

- Depends on: 07-E.
- Reference: the `.ini` workspace format in `simpler`
  (see [the simpler reference](../references/simpler-docking.md)):
  `[window] docked`, `slot` by id, floating rectangle normalized to the
  monitor, and custom layouts as `layouts/<id>.ini`.
- Scope: serialize the layout, each window's slot by id, tab groups,
  lifecycle state and floating geometry; validate before applying loaded
  data.
- Accept: unknown/missing IDs or slots degrade to floating windows.
- Verify: round-trip a mixed layout and load malformed/older-version samples.
- Note: at the user's request, task
  [13](13-workspace-persistence.md) builds the rest of the workspace (windows,
  monitors, theme) on this format.

## Subtask 07-H — Resize docked slots

Status: done (#86, at the user's request before 07-C; `tests/window_dock_resize.c`)

- Added at the user's request: resize a docked window by dragging the edge it
  shares with its neighbors, which adjust.
- Done: `GUI_State.dock_rects` keeps the slots as resized
  (`GUI_SetDockLayout` resets them to the layout's). `GUI_UpdateDockSplit`
  runs before the windows take the mouse: over an edge between docked slots
  (a line that is a slot's right or bottom side and another's left or top
  side, within 4 px) it shows the resize cursor and takes the press
  (`EGUI_WindowAction_DockSplit`: no window is raised, moved or undocked);
  dragging moves every slot side on that line, each slot keeping half the
  minimum window size. A floating window over the edge keeps the mouse.
  `GUI_DrawDockSplit` draws the edge, over the windows.
- Save the resized slots with the layout: 07-G.

## Subtask 07-I — Save custom layouts

Status: pending

- Depends on: 07-G.
- Reference: `simpler`'s `layouts/<id>.ini`
  (see [the simpler reference](../references/simpler-docking.md)).
- Scope: write and read an application's custom layout (`GUI_DockLayout`:
  name, columns, rows, slots and their cells) as an INI, keeping the slot
  ids in the state (the layout's names must outlive it today), so that
  `layout=custom` in a saved layout loads without the application's code.
- Accept: an invalid layout (as `GUI_SetDockLayoutCustom` rejects it) is not
  applied.
- Verify: round-trip the smoke demo's Editor layout and load invalid ones.
