# Task 15 — Multiline wrapping

Status: done (2/2, at the user's request; pull request of branch `input-wrap`)

Split from [Text editing](02-text-editing.md) at the user's request:
what is left of the multiline input is wrapping long lines by the available
width, and moving over the wrapped lines. Everything else these subtasks
asked for already ships for explicit lines (#43–#47); see the notes.

---

## Subtask 15-A — Add multiline layout and wrapping

Status: done (pull request of branch `input-wrap`, `tests/input_wrap.c`;
"Wrapped" in the smoke demo's Inputs window)

- Done: `EGUI_Input_Wrap`, a multiline input whose lines wrap by its width
  (`EGUI_Input_Multi` keeps explicit lines and the horizontal scroll).
  `GUI_Editor` takes the type too (at the user's request: their editors
  wrap; the smoke demo's Editor does): its highlighted spans also end where
  a row is cut, in the same drawing loop as wrapped plain text.
  `GUI_FileEditor` does not wrap, at the user's choice (its own cell model
  over `GUI_Document` would need a row map and row moves of its own). Rows (`src/_controls.h`, `GUI_InputRowNext`): a line
  is cut after its last space that fits (spaces may hang past the width),
  or after its last character that fits when a word does not; a row keeps
  at least one character, and a byte where a row is cut starts the next
  row. The width is the inner width less the scrollbar and the caret
  (`GUI_Temp.current_input_wrap_w`, set while `GUI_Input` runs), so the rows follow
  a resize. `GUI_InputCaretX/Y`, `GUI_InputHitTest`, `GUI_InputLineAt` (now
  with the font) and the drawing and selection use those rows. No
  horizontal scroll.

- Note: #43 (at the user's request, with 02-N) draws and hit tests by
  explicit line: a click or drag lands on the line under the mouse
  (`GUI_InputLineAt`). Pending: wrapping by the available width.

- Depends on: 02-N.
- Scope: calculate visual lines from newlines and available width, with a
  simple deterministic wrap rule and no retained document tree.
- Accept: drawing and hit testing use the same line boundaries.
- Verify: resize the editor and compare caret/selection with wrapped glyphs.

## Subtask 15-B — Add vertical navigation and selection

Status: done (with 15-A, `tests/input_wrap.c`)

- Done: Up/Down, PageUp/PageDown, Home/End and their Shift variants move by
  rows: Home goes to the row's start; End goes before its newline, or
  before the space (or character) a wrapped row is cut after.

- Note: #43 (at the user's request, with 02-N) ships Up/Down and
  PageUp/PageDown keeping the x where the vertical move started
  (`GUI_FocusStatus.multi_goal_x`), Home/End per line (Ctrl+Home/End for the whole
  text) and their Shift variants (`tests/input_multiline_navigation.c`).
  Pending: the same moves over wrapped lines (15-A).
- Note: the vertical scroll that keeps the caret visible ships in #44
  (`GUI_FocusStatus.scroll_y`, `GUI_InputScrollY`,
  `tests/input_multiline_scroll.c`).
- Note: at the user's request, #45 adds a scrollbar drawn
  like the windows' and mouse wheel scrolling to a multiline input whose text
  is taller than it; the window that holds it skips the wheel meanwhile
  (`GUI_Temp.window_wheel_child`, `tests/input_multiline_wheel.c`). Without
  focus, the wheel over it gives it the focus (#49). General scroll
  regions are task 14.
- Note: in a multiline input the horizontal scroll stops at the end of the
  widest line (not of the last one) and leaves out the scrollbar (#47,
  `GUI_InputScrollbarW`, `tests/input_multiline_both.c`).

- Depends on: 15-A.
- Scope: implement Up/Down with a preferred x position, multiline Home/End,
  Shift variants and vertical caret visibility.
- Accept: navigation crosses wrapped and explicit lines without corrupting
  UTF-8 state.
- Verify: exercise short/long lines, blank lines and selections across lines.
