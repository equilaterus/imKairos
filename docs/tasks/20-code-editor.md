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

## Subtask 20-A — Syntax highlighting and an Editor window

Status: done (#80, #83; reworked into `GUI_Editor` in the pull request of
branch `editor-control`; the Editor window in `examples/smoke.c`)

- `GUI_Editor(box, owner, buffer, buffer_size, lang)`: a multiline input of
  code. It edits as an `EGUI_Input_Multi` input and draws its text
  highlighted as `lang` (`EGUI_Lang`). `GUI_Input` draws in one color: the
  span callback (`GUI_Opt.highlight`, `GUI_Highlight`) was removed, and so
  was the example `examples/highlight_c.h`.
- The highlighter is library code, `src/_highlight.h`, from Kairos
  Commander's editor: `GUI_HighlightLine(lang, line, length, state,
  classes)` gives the class of each byte of a line (`EGUI_Syntax`) and
  returns the state the next line starts in (inside a `/* */` comment,
  inside a Markdown fence). The editor goes through its text line by line
  in order, so a comment of several lines needs no looking back.
  `GUI_SyntaxColor` gives each class its color (a VS Code-like palette for
  `EGUI_ThemeColor_KairosEditor`); `GUI_LangForPath` and `GUI_LangName`
  pick and name a language by its file.
- Languages: C (keywords, basic and raylib types, macros in ALL_CAPS,
  Capitalized types, functions followed by `(`, directives with the
  `<file>` of an `#include` as a string, numbers such as `.5f`, brackets
  and operators), C++ (and its keywords), JSON, Markdown, shell and
  configuration files (INI, TOML, YAML, Makefiles).
- Drawing: a span of one class draws where the whole line draws its first
  character (the line up to that character, less the character), so the
  caret, selection and hit tests are unchanged. A line longer than
  `GUI_EDITOR_MAX_LINE` (4096 bytes) has its rest in the text color.
- The smoke demo's Editor window: a `GUI_Editor` of C that fills the window,
  in `EGUI_ThemeColor_KairosEditor`, with Unifont (monospaced, so columns
  line up).
- Verify: `tests/highlight_line.c` (the classes and states of every
  language), `tests/editor_draw.c` (plain text draws as an input; C covers
  the same pixels as plain text, in its colors; Unifont),
  `tests/editor_highlight.c` (a block comment green on every line).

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
- Verify: `tests/editor_draw.c` also expects the same pixels with
  ShareTech.
