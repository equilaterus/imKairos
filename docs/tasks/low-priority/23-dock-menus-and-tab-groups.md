# Task 23 — Dock menus and dock tab groups

Status: pending (low priority, at the user's request)

Moved from task 07 (they were 07-C and 07-F) at the user's request, so that
task 07 can close. See [task 07](../done/07-docking.md) for the docking model.

---

## Subtask 23-A — Dock and undock from the menus

Status: pending (low priority, at the user's request: the title drag and the
application's own buttons already dock and undock)

- Depends on: 07-A.
- Scope: "Dock" (first free slot) and "Undock" in the window's menu and the
  window bar menu (`EGUI_WindowDo`), and in the window manager.
- Verify: a GUI test docks and undocks through each menu.

## Subtask 23-B — Dock tab groups

Status: pending (low priority, at the user's request)

- Depends on: 06-A, 07-B.
- Scope: several windows in one slot shown as tabs (immediate-mode tab
  visuals); only the selected window runs its contents; dragging a tab out
  of the slot undocks that window.
- Accept: close/minimize/reorder behavior updates the group without stale IDs.
- Verify: group at least three windows and switch/close the middle one.
- Note: the saved layouts (07-G) gain the groups when they ship.
