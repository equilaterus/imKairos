# Task 20 — Code editor

Status: in progress (1/3 done)

Added at the user's request: a window that edits code as a dark code editor
does (reference: a VS Code-like dark theme with charcoal background, line
numbers, orange directives, strings and types, blue keywords and macros,
cream function names, green comments). 20-A was done before 05 at the
user's request.

The task is numbered after the low priority tasks (14 to 19) so that their
numbers, used in many docs and tests, do not change.

---

## Subtask 20-A — Syntax highlighting in inputs and an Editor window

Status: done (#80, `tests/input_highlight.c`; the Editor window in
`examples/smoke.c`)

- Done: `GUI_Opt.highlight`, a `GUI_Highlight` callback: given the text and
  a byte offset it returns the length of the span that starts there and sets
  its color (left as is: the text color). `GUI_DrawInput` draws the text span
  by span when it is set; a span never crosses a line and covers at least one
  whole UTF-8 character. A span is drawn where the whole line draws its
  first character (the line up to that character, less the character), so
  the caret, selection and hit tests are unchanged.
- The C highlighter is an example, not library code:
  `examples/highlight_c.h` (`HighlightC`): comments, strings, directives,
  numbers, keywords and basic types, macros (all caps), types (capitalized),
  functions (followed by `(`), brackets and operators; the `<file>` of an
  `#include` is a string and a number may start with a point (`.5f`), as in
  Kairos Commander's highlighter. A `/* */` comment
  of several lines is green on every line (`CodeInBlockComment`: the input
  cuts spans at newlines, so the highlighter looks back for an open comment;
  `tests/editor_highlight_c.c`).
- The smoke demo's Editor window: a multiline input that fills the window, in
  `EGUI_ThemeColor_KairosEditor`, with Unifont (monospaced, so columns line
  up).
- Verify: `tests/input_highlight.c` draws an input whole and in
  one-character spans and expects the same pixels (Unifont), and a
  highlighter's color drawn.

## Subtask 20-B — Line numbers

Status: pending

- Scope: an optional gutter with line numbers on the left of a multiline
  input, in a dimmed text color, scrolled with the text.
- Accept: the caret, selection, hit tests and horizontal scroll keep working
  with the gutter; numbers follow the vertical scroll.
- Verify: a GUI test clicks a line under the gutter's right edge and checks
  the caret; the Editor window shows the numbers.

## Subtask 20-C — Exact spans with smooth fonts

Status: pending

- Depends on: 11-B (glyphs rasterized at the drawn size).
- Scope: with ShareTech a span can land 1 px away from where the whole line
  draws its first character: the line's start is snapped once, a span's
  start is snapped again. Draw spans from the line's pen position instead.
- Verify: `tests/input_highlight.c` also expects the same pixels with
  ShareTech.
