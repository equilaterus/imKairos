# Task 13 — Built-in workspace persistence

Status: pending

Added at the user's request: the library saves and restores the whole
workspace, so applications do not write their own format. Docking layouts
are saved by 07-G; this task builds on it and adds everything else. Reference:
the workspace format of `simpler` (`docs/workspace-format.md` in
`~/source/simpler`: `workspace/active.ini`, `windows/<id>.ini`,
`presets/<name>/`; INI files that keep unknown keys and comments, every key
optional, rectangles normalized to the window's monitor).

---

## Subtask 13-A — Define the workspace format

Status: pending

- Depends on: 07-G, 12-A.
- Scope: a versioned, text (INI) format for the workspace: the application
  window (mode, geometry, monitors), every window by stable ID (open,
  minimized, maximized, floating and previous geometry normalized to its
  monitor, z-order, focus, scroll offset), the docking layout of 07-G and
  the active theme (task 09). Applications can add their own sections and
  keys, which are kept.
- Accept: the format is documented in `docs/` with defaults for every key.
- Verify: review of the document with sample files.

## Subtask 13-B — Save and load the workspace

Status: pending

- Depends on: 13-A.
- Scope: `GUI_SaveWorkspace(path)` and `GUI_LoadWorkspace(path)` (names to
  confirm) that write and apply the format; loading validates first and
  falls back to defaults per key.
- Accept: unknown or missing IDs, missing monitors and malformed values
  degrade to a usable workspace; unknown keys and comments survive a save.
- Verify: round-trip a mixed workspace; load malformed and older-version
  samples.

## Subtask 13-C — Restore on start and save on exit

Status: pending

- Depends on: 13-B.
- Scope: an opt-in setting that loads the workspace when the GUI starts and
  saves it on exit (and optionally on change), with windows opened later by
  the application taking their saved state when their ID appears.
- Accept: closing and reopening the smoke demo restores its windows where
  they were.
- Verify: test that saves, rebuilds the state and loads.

## Subtask 13-D — Named presets

Status: pending

- Depends on: 13-B.
- Scope: save the current workspace as a named preset and load it later,
  as `simpler`'s `presets/<name>/`.
- Accept: loading a preset does not lose the windows the application opened
  that the preset does not know.
- Verify: save two presets, switch between them and back.
