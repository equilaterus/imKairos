# Task 20 — Code editor

Status: in progress (2/6 done)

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

Status: not needed (pull request of branch `file-editor`: `GUI_FileEditor`
has them, 20-F; `GUI_Editor` stays a plain multiline input)

- Scope: an optional gutter with line numbers on the left of a multiline
  input, in a dimmed text color, scrolled with the text.

## Subtask 20-C — Exact spans with smooth fonts

Status: pending

- Depends on: 11-B (glyphs rasterized at the drawn size).
- Scope: with ShareTech a span can land 1 px away from where the whole line
  draws its first character: the line's start is snapped once, a span's
  start is snapped again. Draw spans from the line's pen position instead.
- Verify: `tests/editor_draw.c` also expects the same pixels with
  ShareTech.

## Subtask 20-D — A document: the text of one file being edited

Status: in progress (pull request of branch `file-editor`)

At the user's request: Kairos Commander's editor moves into the library,
as `GUI_FileEditor` (20-D to 20-F, one pull request; the user waived the
200 lines for it). This one is its text, `src/_document.h`, from Kairos
Commander's `_document.h`.

- Scope: `GUI_Document`, owned by the caller like `GUI_Tabs`: one UTF-8
  buffer that grows, with an index of line starts (positions are byte
  offsets). Every change goes through `GUI_DocReplace`, which records it
  for undo (`GUI_DocUndo`, `GUI_DocRedo`; typing within a second is one
  step). Editing: insert, Enter with the indentation of the line (one level
  more after `{`), Tab and Shift+Tab (at the caret, or every selected line;
  tabs or spaces as the file uses), Backspace back to the previous tab stop
  in the indentation, words with Ctrl. Moving and selecting: characters,
  words, lines (keeping the column), line start (first non-blank, then
  column 0), document start and end; select a word, a line, all. Find: the
  next or previous match, wrapping, with or without case; count matches.
  Columns count tabs to the next tab stop (`GUI_DOC_TAB_WIDTH`). The syntax
  state at the start of each line is kept per version of the text
  (`GUI_DocSyntaxState`), so a view highlights only the lines it shows.
- Verify: `tests/document_edit.c` (editing, indentation, undo and redo,
  moving, words, columns with tabs, UTF-8, find), on real files.

## Subtask 20-E — The document's file

Status: in progress (pull request of branch `file-editor`)

- Depends on: 20-D.
- Scope: `GUI_DocOpen` reads a text file (`\r\n` becomes `\n` and is
  written back on save; a file with NUL bytes, a directory or one over
  16 MiB is refused with a message) and guesses the language from its name
  (`GUI_LangForPath`). `GUI_DocSave` writes a copy beside the file first,
  then the file itself (in place: a link stays a link, the mode stays) and
  removes the copy, so a failed save leaves the text on disk. Changes on
  disk (another program editing the file): `GUI_DocPollDisk` reloads a
  clean document as one undoable edit, marks a dirty one as a conflict that
  the caller settles with `GUI_DocReload` (also undoable: the unsaved text
  stays one undo away) or `GUI_DocKeepMine`, and notices a deleted file.
  Only C and raylib file functions, no POSIX: a change within the second of
  the last one (same modification time) is found by the text's hash.
- Verify: `tests/document_file.c` (open, CRLF round trip, binary and missing
  files refused, save, reload of a clean document, conflict and both ways
  to settle it, deleted file).

## Subtask 20-F — `GUI_FileEditor`

Status: in progress (pull request of branch `file-editor`)

- Depends on: 20-D, 20-E.
- Scope: `GUI_FileEditor(box, doc)` edits a `GUI_Document` as a code
  editor: line numbers in a gutter (the caret's line brighter), the caret's
  line highlighted, only the visible lines drawn, highlighted as the
  document's language, the matches of `doc->find` while
  `doc->show_matches`, vertical and horizontal scrollbars (wheel, Shift+
  wheel, dragging the bars, dragging the selection past the edges). Mouse:
  click, Shift+click, double click (word), click in the gutter (line),
  drag. Keys while focused: typing (any codepoint), arrows, Ctrl+arrows,
  Home, End, Ctrl+Home/End, PageUp/PageDown, Enter, Tab, Shift+Tab,
  Backspace, Delete (Ctrl: words), Ctrl+A/C/X/V (copy and cut take the line
  without a selection), Ctrl+Z, Ctrl+Y and Ctrl+Shift+Z, F3 and Shift+F3
  (find `doc->find`), Escape (drop the selection); keys repeat while held.
  It checks the disk once a second (`GUI_DocPollDisk`) and returns what it
  found, so the caller can tell the user. It draws in the box's font (a
  monospaced one: Unifont, the default) and colors from its theme. Saving,
  tabs of documents, a find bar and messages stay with the caller.
- `GUI_IsFocused(owner)` and `GUI_SetFocus(owner)` (`gui.h`): the caller
  routes its own keys (Ctrl+S) while the editor has the keyboard, and gives
  it the keyboard (after opening a file, closing a find bar).
- The smoke demo gets a File window: a `GUI_FileEditor` of
  `tmp/smoke-copy.c` (a copy of `examples/smoke.c`, so saving does not touch
  the example) with Save, Undo, Redo, a find bar, Ctrl+S and banners for
  changes on disk.
- Verify: `tests/file_editor.c` (click and type, the gutter's line numbers
  and line selection, keys and their repeat, scrolling to the caret, the
  wheel, `GUI_SetFocus`, reload from disk while shown).
