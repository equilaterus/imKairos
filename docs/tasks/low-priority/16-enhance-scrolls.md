# Task 16 — Enhance scrolls

Status: in progress (1/5 done; low priority: internal cleanup)

Added at the user's request, out of the scrolling task (14): the
reusable scroll region (`GUI_ScrollRegion`, 14-A) lands next to the two
scrolls that already exist, without touching them. Until these subtasks,
four implementations draw their own scrollbar:

- windows: `GUI_Window.scroll_offset` and `content_height`, wheel in
  `GUI_AfterWindowContents`, scrollbar in `GUI_DrawWindow`;
- the multiline input: `GUI_FocusStatus.scroll_x/scroll_y`, moved by the
  caret and the wheel (`GUI_InputScrollY`), scrollbar in `GUI_DrawInput`;
- scroll regions (task 14);
- `GUI_FileEditor` (task 20-F): `GUI_Document.scroll_x/scroll_y`, its own
  vertical and horizontal scrollbars, the only ones that can be dragged
  (16-D).

---

## Subtask 16-A — Scroll windows through the scroll region

Status: pending

- Depends on: 14-E.
- Scope: make the window wheel, clamping and scrollbar (drawing and drag)
  use the scroll region functions instead of their own code. Keep
  `GUI_Window.scroll_offset` and `content_height` working for existing
  callers.
- Accept: a window scrolls exactly as before, and its scrollbar gains the
  region's drag and track clicks (14-C).
- Verify: the window scroll tests (`window_wheel_target.c`,
  `window_workspace_controls.c`, `input_multiline_wheel.c`) pass
  unchanged; drag a window scrollbar.

## Subtask 16-B — Share the scrollbar with the multiline input

Status: pending

- Depends on: 16-A.
- Scope: draw the multiline input scrollbar with the region's scrollbar
  code. Its offset stays in `GUI_FocusStatus`, moved by the caret.
- Accept: one scrollbar drawing for windows, regions and the input.
- Verify: the multiline scroll tests pass unchanged; the scrollbar looks
  the same in the three places.

## Subtask 16-C — Keep each input's scroll without focus

Status: done (#87, at the user's request before 05; `tests/input_scroll_kept.c`,
`tests/window_scroll_focus.c`)

- Added at the user's request: changing the focused window sent the Editor
  (a multiline input) back to the top. An input's scroll lived only in
  `GUI_FocusStatus`, so an input without focus was drawn unscrolled.
- Done: `GUI_State.input_scrolls` keeps the scroll of up to
  `GUI_INPUT_SCROLLS` (256) inputs by text buffer (the least recently focused
  entry is reused, `tests/input_scroll_lru.c`).
  The focused input saves its scroll there every frame; without focus,
  `GUI_DrawInput` draws it where it was left (kept inside its text); when it
  gets the focus again it takes that scroll back, so the click lands on the
  text drawn under the mouse.
- Windows already kept their scroll on a focus change
  (`tests/window_scroll_focus.c` checks it).

## Subtask 16-D — One scrollbar for GUI_FileEditor and the rest

Status: pending

- Added at the user's request (after #91): the scrollbars of
  `GUI_FileEditor` can be clicked and dragged (from Kairos Commander's
  editor), and those of windows and the multiline input cannot. Do not lose
  this difference: review both and make them standard, either taking the
  editor's drag into the shared scrollbar (14-C, 16-A, 16-B) or moving the
  editor onto the shared one, whichever is better.
- Scope: `GUI_FileEditor` draws and drags its two scrollbars with the same
  code as windows, regions and the input; its offsets stay in
  `GUI_Document`.
- Accept: every scrollbar looks the same and drags the same, vertical and
  horizontal.
- Verify: `tests/file_editor.c` and the window and input scroll tests pass;
  drag the File window's and a window's scrollbar in the smoke demo.

## Subtask 16-E — Scroll with the gamepad

Status: pending

- Added at the user's request (December 2026): scrolling must work with the
  Steam Deck's left pad and with a gamepad's left stick, over the scroll
  under the mouse or the focused one (windows, multiline inputs, scroll
  regions, `GUI_FileEditor`).
- Scope: read the gamepad's left stick (and the Deck's left pad, as Steam
  Input sends it) once per frame as a scroll amount, given to the same
  owner the mouse wheel goes to (the child under the mouse first, then its
  window), or to the focused scroll when the mouse is not over one.
- Accept: the pad and the stick scroll exactly what the wheel would; the
  mouse keeps working. Task 18's navigation stays on the d-pad (see its
  note).
- Verify: a GUI test drives the gamepad axis through `tests/input.h` (wrap
  the gamepad functions in `run/test-linux.sh`) over a window, a multiline
  input and a focused input with the mouse outside.
