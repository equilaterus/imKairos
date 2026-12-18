# Task 16 — Enhance scrolls

Status: done (16-C, 16-D and 16-E done; 16-A and 16-B not needed: task 14 is not needed)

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

Status: not needed (task 14 is not needed; the windows share the scrollbar
of 16-D)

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

Status: not needed (done by 16-D without the scroll region)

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

Status: done (pull request of branch `shared-scrollbar`,
`tests/scrollbar_drag.c`)

- Done: the file editor's scrollbar, moved to `src/_controls.h`, is the one
  scrollbar: `GUI_DrawScrollbar` (track, thumb in the text color at 60%, at
  least four borders long) and `GUI_ScrollbarDrag` (a press on the track
  starts it, `GUI_Temp.scrollbar_drag` keeps whose; while held the thumb's
  middle follows the mouse; the caller clamps). Windows
  (`GUI_GetWindowScrollbar`) and multiline inputs gain the drag; a press on
  an input's scrollbar keeps its caret and selection. `EGUI_DocDrag_VBar`
  and `HBar` are gone. The windows' and inputs' thumb now looks like the
  editor's (60% and a minimum length).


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

Status: done (#108, `tests/gamepad_scroll.c`)

- Added at the user's request (December 2026): scrolling works with the
  Steam Deck's left pad and with a gamepad's left stick.
- Done: `GUI_GetWheel()` is the mouse wheel plus the left stick (dead zone
  0.2, `GUI_Setup.gamepad_scroll`, `[scroll] gamepad`; 0 turns it off). It
  replaces `GetMouseWheelMove()` where the GUI scrolled with the wheel, so
  the stick scrolls exactly what the wheel scrolls, by the same rules (what
  is under the mouse; the child before its window). The Deck's left
  trackpad already arrives as the wheel.
- At the user's request the stick adds nothing else: a first version also
  scrolled the focused control with the mouse elsewhere, with new state to
  decide who took it; the user rejected it as bloat (see
  `docs/conventions.md`, "Reuse before adding").
