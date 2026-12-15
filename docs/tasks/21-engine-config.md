# Task 21 — Engine settings from a `.ini`

Status: pending

At the user's request, next after 07-E (numbered after 20 so that the other
tasks keep their numbers). The GUI's settings are compile-time defines today
(`GUI_SHADOWS`, `GUI_BORDERS`, `GUI_MODAL_DIM`, `GUI_DOCKED_BEHIND`, ...).
They stay as the defaults; an `.ini` file, when it exists, overrides them at
start, so the same build runs with other settings.

- Rule: a setting is a value read while the GUI runs (a field of
  `GUI_Setup`), never the size of an array: capacities (`GUI_MAX_OPEN_WINS`,
  `GUI_MAX_TEXTBOXES`, `GUI_DOCK_MAX_SLOTS`, `GUI_DOC_UNDO_MAX`,
  `GUI_DOC_FIND_MAX`, `GUI_DOC_PATH_MAX`, `GUI_MAX_TRAIL`,
  `GUI_INPUT_SCROLLS`, `GUI_EDITOR_MAX_LINE`, `GUI_FONT_ATLAS_GLYPHS`) and
  internal constants (`GUI_NO_WIN`, `GUI_SYNTAX_*`, `GUI_RESET_COUNT` ...,
  `GUI_DOCK_EDGE_EPSILON`, `GUI_INSPECTOR_WIN_ID`) stay defines.
- Every define that becomes a setting keeps its `#ifndef` default: no file,
  a missing key or an invalid value gives the define's value.

## The parser: rini

[raysan5/rini](https://github.com/raysan5/rini) (v3.0, zlib license, one
header, only the C library; by raylib's author) was reviewed for this task:

- Fits: `key = value` lines, `#` comments, integer and text values,
  `rini_get_value_fallback` / `rini_get_value_text_fallback` give the default
  when a key is missing. It also writes files (`rini_save`) and keeps their
  comments (`rini_load_full`), for a later "save settings".
- Limits: no `[sections]` (their lines are skipped), so keys carry a prefix
  (`theme.shadows`, `dock.docked_behind`); floats are text (`atof` on
  `rini_get_value_text`); the value delimiter is a space unless
  `RINI_VALUE_DELIMITER` is `'='`; at most 256 entries and a 4 KiB file by
  default (`RINI_MAX_ENTRY_CAPACITY`, `RINI_MAX_TEXT_FILE_SIZE`); it uses
  `malloc`. No releases are tagged: vendor a pinned copy.
- Enough for these settings (a few dozen flat keys). The workspace of task 13
  (windows, slots, monitors: the `simpler` format with `[window]` sections)
  does not fit it as is; decide there whether to use prefixed keys, rini's
  sections when it has them, or another parser.

---

## Subtask 21-A — Load the settings file

Status: pending

- Depends on: 07-E (`GUI_DOCKED_BEHIND`).
- Scope: vendor `rini.h` in `3rd/` (as `stb_truetype.h`, with
  `RINI_VALUE_DELIMITER '='`). `GUI_LoadSettings(GUI_Setup *setup, const char
  *path)` reads the file over the setup's defaults; no file changes nothing
  and is not an error. Its first keys are the settings already in
  `GUI_Setup`:

  | Key                   | Field                   | Define              |
  |-----------------------|-------------------------|---------------------|
  | `theme.shadows`       | `theme.shadows`         | `GUI_SHADOWS`       |
  | `theme.borders`       | `theme.borders`         | `GUI_BORDERS`       |
  | `theme.bg_alpha`      | `theme.bg_alpha`        | (1.0, in code)      |
  | `theme.color_change`  | `theme.color_change`    | (0.05, in code)     |
  | `dock.docked_behind`  | `docked_behind`         | `GUI_DOCKED_BEHIND` |

- Accept: unknown keys are ignored; an invalid value (text for a number, out
  of range) keeps the default and is logged; the smoke demo reads
  `gui.ini` next to it.
- Verify: a GUI test loads a file that sets each key and checks the drawing
  or behavior changes (shadows off, docked windows behind); a missing file
  and a malformed one keep the defaults.

## Subtask 21-B — Move the runtime constants into the setup

Status: pending

- Depends on: 21-A.
- Scope: the defines read while the GUI runs become `GUI_Setup` fields with
  the define as default, and keys of the file:

  | Key                   | Define                | Used by                           |
  |-----------------------|-----------------------|-----------------------------------|
  | `modal.dim`           | `GUI_MODAL_DIM`       | `GUI_Modal`'s backdrop            |
  | `scroll.speed`        | `GUI_SCROLL_SPEED`    | windows, multiline inputs, tabs   |
  | `window.min_width`, `window.min_height` | `GUI_MIN_WIN_RECT` | window resize, docked slots |
  | `editor.tab_width`    | `GUI_DOC_TAB_WIDTH`   | `GUI_Document` (Tab, columns)     |
  | `editor.undo_coalesce`| `GUI_DOC_COALESCE_S`  | one undo step of typing           |
  | `editor.disk_poll`    | `GUI_DOC_POLL_S`      | `GUI_FileEditor`'s disk check     |
  | `editor.max_file_mib` | `GUI_DOC_MAX_BYTES`   | the largest file it opens         |

- Accept: with no file every behavior is as today (the existing tests pass
  unchanged).
- Verify: the test of 21-A also sets these keys (a faster wheel scrolls
  further, a wider tab, a smaller minimum window).

## Subtask 21-C — Choices of the setup

Status: pending

- Depends on: 21-A.
- Scope: the choices the application makes at start that are not defines:
  the GUI's font (`setup.font`, by name: `font = unifont`), the scale
  (`GUI_State.scale`), the cursor's scale and alpha. Theme palettes stay in
  task 09 (palettes from a description), which can read them from this file
  later.
- Verify: a test loads a font and a scale from the file.
