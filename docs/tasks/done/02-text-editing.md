# Task 02 — Text editing

Status: done

---

## Subtask 02-A — Introduce explicit text editing state

Status: done (#14, `GUI_Temp.focus_status`, `tests/input_contexts.c`)

- Depends on: 01-B. Can run in parallel with 01-C–01-K.
- Scope: move the function-static variables of `GUI_Input()`
  (`last_control_focus_ptr`, `blink_timer`, `blink_state`, `blink_cursor`,
  `_controls.h`) into an explicit state, next to `control_focus_ptr` in
  `GUI_Temp`. Do not delete or rename anything else.
- Why: selection (02-H) and horizontal scrolling (02-M) need more per-editor
  data (anchor, x offset), which cannot be kept in more statics. Today the
  statics are harmless because only one input has focus, but they are shared
  by every GUI context: with two contexts (`GUI_SetContext()` switching between
  two `GUI_State`/`GUI_Temp` sets in one frame) each can have a focused input,
  and the second one clamps the first one's caret (`Clamp(blink_cursor, ...)`)
  and advances the blink timer twice per frame. Broky and `simpler` use a
  single context.
- Accept: behavior with one context is unchanged; two contexts keep separate
  caret and blink state.
- Verify: switch focus repeatedly between two inputs in the smoke example.

## Subtask 02-B — Add UTF-8 boundary helpers

Status: done (#27, `src/_text.h`, `tests/text_utf8.c`)

- Depends on: 02-A.
- Scope: add internal next/previous codepoint and byte-range helpers for valid
  UTF-8 buffers; do not introduce a general Unicode library.
- Accept: navigation and deletion never stop inside a multibyte sequence.
- Verify: focused cases for ASCII and 2-, 3- and 4-byte codepoints.

## Subtask 02-C — Centralize text buffer mutations

Status: done (#29, `GUI_TextReplace`, `tests/text_mutations.c`)

- Depends on: 02-B.
- Scope: implement bounded insert, erase and replace-range operations using
  byte offsets while respecting codepoint boundaries.
- Accept: every operation preserves NUL termination and buffer capacity.
- Verify: cases at start/end, full capacity and multibyte boundaries.

## Subtask 02-D — Load Latin-1 glyphs in the default font

Status: done (#31, `GUI_LoadFontLatin1`, `tests/font_latin1.c`)

- Depends on: 01-B.
- Scope: load the default font (Unifont, `EGUI_Font_Default`) with the
  printable Latin-1 codepoints (32–126 and 160–255) plus U+20AC (€) instead of
  raylib's 95 ASCII glyphs, both in `GUI_LoadFontSetupDefault` and in
  `GUI_ReloadFontSetupAsset`. The stb atlas fonts (`GUI_LoadFontAtlasASCII`,
  ShareTech) stay ASCII.
- Why: Unifont has ñ, accents, ¿, ¡ and €, but `LoadFontEx(path, 16, 0, 0)`
  loads only 32–126, so they draw as `?`. Hit testing (02-F) and navigation
  (02-G) must be checked against the real glyphs.
- Accept: ñ, € and ¿ have their own glyphs after loading and after reloading;
  control characters (127–159) and codepoints outside the set still draw as
  `?`.
- Verify: draw ñ and € and compare them with `?`.

## Subtask 02-E — Type Latin-1 characters

Status: done (#32, `GUI_Utf8IsLatin1Printable`, `tests/input_latin1.c`)

- Depends on: 02-C, 02-D.
- Scope: let `EGUI_Input_Text` accept the codepoints of 02-D and insert them
  as UTF-8 through `GUI_TextInsert`.
- Why: `GUI_Input` only accepts typed characters 32–126.
- Accept: typing ñ or € inserts its UTF-8 bytes and is dropped whole when the
  buffer is full; control characters and codepoints outside the set are still
  ignored.
- Verify: type ñ and € in a text input, with free space and with a full
  buffer; check that U+0100 is ignored.

## Subtask 02-F — Correct caret hit testing

Status: done (#33, `GUI_InputHitTest`, `tests/input_hit_test.c`)

- Depends on: 02-B.
- Scope: map a mouse x-coordinate to the nearest codepoint boundary, including
  border, font delta, scale and horizontal scroll offset.
- Accept: clicks place the caret on the visually nearest side of a glyph.
- Verify: test several fonts/scales and clicks before, inside and after text.

## Subtask 02-G — Make keyboard caret navigation UTF-8 aware

Status: done (#34, `GUI_Utf8Prev`/`GUI_Utf8Next` on Left/Right, `tests/input_navigation.c`)

- Depends on: 02-B, 02-F.
- Scope: update Left, Right, Home and End to use codepoint boundaries and reset
  caret blink after movement.
- Accept: navigation matches visible glyph positions for supported fonts.
- Verify: navigate mixed ASCII and non-ASCII input in both directions.

## Subtask 02-H — Add the selection model and drawing

Status: done (#35, `GUI_Temp.focus_status.select_anchor`, `tests/input_selection.c`)

- Depends on: 02-C, 02-G.
- Scope: store anchor/caret byte offsets and draw a clipped selection range.
- Accept: forward, backward, empty and full selections render correctly.
- Verify: set representative ranges programmatically in the demo.

## Subtask 02-I — Add mouse selection

Status: done (#35, drag keeps the anchor, `tests/input_selection.c`)

- Depends on: 02-F, 02-H.
- Scope: support click-to-place and drag-to-select within one input, retaining
  capture while dragging just outside its horizontal bounds.
- Accept: dragging in either direction updates anchor/caret predictably.
- Verify: select partial and full text at multiple GUI scales.

## Subtask 02-J — Add keyboard selection

Status: done (#35, Shift+arrows/Home/End, `tests/input_selection.c`)

- Note: Ctrl+Left/Right (with Shift, to select) jumps by words; it ships in
  #38 at the user's request (`tests/input_words.c`). Since #41 a word ends at
  a space or a sign (`.`, `,`, `¿`...), and a run of signs is a stop of its
  own.
- Note: double-click selects the word under the mouse with the same rules; on
  a sign or a space it selects that run. It ships in #41 at the user's
  request (`GUI_TextWordAt`, `tests/input_double_click.c`).

- Depends on: 02-G, 02-H.
- Scope: implement Shift+Left/Right/Home/End and collapse selection on an
  unmodified arrow key using conventional direction rules.
- Accept: anchor behavior remains stable as the caret crosses it.
- Verify: cover forward/backward extension and selection collapse.

## Subtask 02-K — Make edits replace the active selection

Status: done (#39, `GUI_TextReplace` on the selection, `tests/input_replace_selection.c`)

- Depends on: 02-C, 02-H.
- Scope: insertion, Backspace and Delete first consume the selected range,
  then perform their normal action when the selection is empty.
- Accept: all mutations use the bounded helper path from task 02-C.
- Verify: replace and delete forward/backward selections near capacity.

## Subtask 02-L — Add Select All and clipboard shortcuts

Status: done (#40, Ctrl+C/X/V with `GUI_InputAccepts`, `tests/input_clipboard.c`)

- Note: Ctrl+A ships with the selection in #35, at the user's request; only
  Ctrl+C/X/V remain.
- Depends on: 02-K.
- Scope: implement Ctrl+A/C/X/V with raylib clipboard calls and bounded UTF-8
  insertion; ignore unsupported control characters.
- Accept: copy is non-mutating, cut/paste update selection and caret correctly.
- Verify: round-trip ASCII and non-ASCII text between two inputs.

## Subtask 02-M — Persist single-line horizontal scrolling

Status: done (#42, `GUI_FocusStatus.scroll_x`, `tests/input_scroll.c`)

- Depends on: 02-A, 02-F.
- Scope: store an x offset per active editor instead of recomputing it from
  zero, and keep the caret visible after mouse, keyboard and clipboard edits.
- Accept: long input can be navigated to both ends without visual jumps.
- Verify: resize the window while editing text wider than the input.

## Subtask 02-N — Add a minimal multiline input API

Status: done (#43, `EGUI_Input_Multi`, `tests/input_multiline.c`)

- Note: #43 adds `EGUI_Input_Multi` and draws the caret (one line high)
  and the selection (one rectangle per line) on their lines
  (`GUI_InputCaretY`, `GUI_FocusStatus.type`).
- Note: at the user's request #43 also ships parts of 15-A and 15-B; see
  their notes in [Multiline wrapping](15-multiline-wrap.md).

- Depends on: 02-C, 02-M.
- Scope: add an input option or additive control that accepts newline insertion
  while reusing the single text state and mutation helpers.
- Accept: the existing single-line API and Enter behavior stay compatible.
- Verify: edit multiple explicit lines and delete across a newline.
