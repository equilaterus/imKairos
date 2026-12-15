# Task 21 — Engine settings from a `.ini`

Status: done

At the user's request, next after 07-E (numbered after 20 so that the other
tasks keep their numbers). The GUI's settings are compile-time defines today
(`GUI_SHADOWS`, `GUI_BORDERS`, `GUI_MODAL_DIM`, `GUI_DOCKED_BEHIND`, ...).
They stay as the defaults; an `.ini` file, when it exists, overrides them at
start, so the same build runs with other settings. The INI is also the
format of the workspace (07-G, task 13).

- Rule: a setting is a value read while the GUI runs (a field of
  `GUI_Setup`), never the size of an array: capacities (`GUI_MAX_OPEN_WINS`,
  `GUI_MAX_TEXTBOXES`, `GUI_DOCK_MAX_SLOTS`, `GUI_DOC_UNDO_MAX`,
  `GUI_DOC_FIND_MAX`, `GUI_DOC_PATH_MAX`, `GUI_MAX_TRAIL`,
  `GUI_INPUT_SCROLLS`, `GUI_EDITOR_MAX_LINE`, `GUI_FONT_ATLAS_GLYPHS`) and
  internal constants (`GUI_NO_WIN`, `GUI_SYNTAX_*`, `GUI_RESET_COUNT` ...,
  `GUI_DOCK_EDGE_EPSILON`, `GUI_INSPECTOR_WIN_ID`) stay defines.
- Every define that becomes a setting keeps its `#ifndef` default: no file,
  a missing key or an invalid value gives the define's value.

## The parser: `simpler`'s INI

The user's choice: our own INI, as `simpler` (`~/source/simpler`,
`src/ini.h`, `src/ini.c`, 268 lines; syntax in
`simpler/docs/project-format.md`). [raysan5/rini](https://github.com/raysan5/rini)
was reviewed first and set aside: it has no `[sections]`, which the
workspace of task 13 (`simpler`'s `[window]`, `[monitor.<id>]`) needs.

- Syntax: `[section]`, `key=value`, `;` and `#` comments. Keys and values
  are trimmed; values are literal (no quotes, no escapes). Any other line
  makes the file unreadable: it is reported and never rewritten.
- Comments at the end of a line, at the user's request (`simpler`'s
  workspace documents them, `x=0.25  ; used when not docked`, but its parser
  keeps them in the value): a `;` or `#` after a space or a tab ends a pair
  or a header; one inside a value (`color=#ff0000`, `url=a;b`) stays. They
  are kept with their spaces, and saved again.
- Model: a document that keeps every line it read (`Ini_Line`: blank,
  comment, section, pair), so saving keeps comments, blank lines and unknown
  keys; hand edits are never lost.
- API to bring: `Ini_Parse`, `Ini_Load`, `Ini_LoadOrEmpty`, `Ini_Get`,
  `Ini_GetOr`, `Ini_GetInt64`, `Ini_HasSection` to read; `Ini_Set`,
  `Ini_Serialize`, `Ini_Save` (atomic: temporary file and rename),
  `Ini_Remove`, ... to write. `GUI_` names (`GUI_IniLoad`, ...) and a
  `src/_ini.h` in the unity build; its `Util_` and `Error_` helpers become
  the library's own.
- Booleans are `true` / `false` and floats `0.5`, as `simpler`'s workspace;
  the settings code parses them over `Ini_Get`.

A settings file:

```ini
; gui.ini: every key is optional, a missing one keeps its default
[theme]
shadows=true
borders=true

[dock]
docked_behind=true
```

---

## Subtask 21-A — INI files

Status: done (#98, `tests/ini_parse.c`, `tests/ini_write.c`)

- Depends on: none.
- Scope: `src/_ini.h`, `simpler`'s INI whole, at the user's request in one
  pull request (over 200 lines of `src/`; 21-D, its writing half, came with
  it): the document (`GUI_Ini`, its lines in `__core.h`), `GUI_IniParse`,
  `GUI_IniLoad`, `GUI_IniLoadOrEmpty`, `GUI_IniGet`, `GUI_IniGetOr`,
  `GUI_IniGetInt64`, `GUI_IniHasSection`, and the comments at the end of a
  line (above). Adapted to the library's names; errors go to the caller's
  buffer (as `GUI_Document`) instead of `simpler`'s `Error_Set`, and files
  are read with raylib.
- Accept: the line kinds and errors of `simpler` (a section without `]`, a
  line without `=`, with the line's number; also text after a header); a key
  of another section is not found.
- Verify: `tests/ini_parse.c` parses a sample with every line kind and end
  comments, reads keys of two sections, rejects the malformed lines, and
  loads a file, a malformed one and a missing one.

## Subtask 21-B — Load the settings file

Status: done (#99, `tests/settings_ini.c`; `examples/gui.ini`, read by the
smoke demo)

- Depends on: 21-A, 07-E (`GUI_DOCKED_BEHIND`).
- Scope: `GUI_LoadSettings(GUI_Setup *setup, GUI_State *state, const char
  *path)` (the state since 21-E) reads the
  file over the setup's defaults; no file changes nothing and is not an
  error. Its first keys are the settings already in `GUI_Setup`:

  | Section, key              | Field                   | Default             |
  |---------------------------|-------------------------|---------------------|
  | `[theme]` `shadows`       | `theme.shadows`         | `GUI_SHADOWS`       |
  | `[theme]` `borders`       | `theme.borders`         | `GUI_BORDERS`       |
  | `[theme]` `bg_alpha`      | `theme.bg_alpha`        | 1.0, in code        |
  | `[theme]` `color_change`  | `theme.color_change`    | 0.05, in code       |
  | `[dock]` `docked_behind`  | `docked_behind`         | `GUI_DOCKED_BEHIND` |

- Accept: unknown keys are ignored; an invalid value (text for a number, out
  of range) keeps the default and is logged; an unreadable file keeps every
  default; the smoke demo reads `gui.ini` next to it.
- Verify: a GUI test loads a file that sets each key and checks the drawing
  or behavior changes (shadows off, docked windows in the z-order); a
  missing file and a malformed one keep the defaults.

## Subtask 21-C — Move the runtime constants into the setup

Status: done (pull request of branch `settings-runtime`, with 21-E at the user's
request; `tests/settings_ini.c`)

- Depends on: 21-B.
- Scope: the defines read while the GUI runs become `GUI_Setup` fields with
  the define as default, and keys of the file:

  | Section, key              | Define                | Used by                           |
  |---------------------------|-----------------------|-----------------------------------|
  | `[modal]` `dim`           | `GUI_MODAL_DIM`       | `GUI_Modal`'s backdrop            |
  | `[scroll]` `speed`        | `GUI_SCROLL_SPEED`    | windows, multiline inputs, tabs   |
  | `[window]` `min_width`, `min_height` | `GUI_MIN_WIN_RECT` | window resize, docked slots |
  | `[editor]` `tab_width`    | `GUI_DOC_TAB_WIDTH`   | `GUI_Document` (Tab, columns)     |
  | `[editor]` `undo_coalesce`| `GUI_DOC_COALESCE_S`  | one undo step of typing           |
  | `[editor]` `disk_poll`    | `GUI_DOC_POLL_S`      | `GUI_FileEditor`'s disk check     |
  | `[editor]` `max_file_mib` | `GUI_DOC_MAX_BYTES`   | the largest file it opens         |

  `GUI_MIN_WIN_RECT` stays the default shape of `GUI_MakeWindowOpt`. A
  `GUI_Document` without a GUI context (it works alone) takes the defines.

- Accept: with no file every behavior is as today (the existing tests pass
  unchanged).
- Verify: `tests/settings_ini.c` also sets these keys: a faster wheel
  scrolls further, a narrower tab indents less, a smaller minimum window
  keeps a small window small.

## Subtask 21-D — Write INI files

Status: done (#98, with 21-A at the user's request; `tests/ini_write.c`)

- Depends on: 21-A.
- Scope: the writing half of `simpler`'s INI: `GUI_IniSet` (a value
  changes in place and keeps its comment), `GUI_IniSetInt64`,
  `GUI_IniRemove`, `GUI_IniClearSection`, `GUI_IniRemoveSection`,
  `GUI_IniEnsureSection`, `GUI_IniSerialize`, `GUI_IniSave` (through a
  temporary file, renamed over the old one). Needed by 07-G and task 13,
  which save the workspace; the settings themselves are only read.
- Accept: a file written as `key=value` and saved again is byte for byte the
  same, its comments included; a set key keeps the comments and unknown keys
  around it.
- Verify: `tests/ini_write.c` round-trips a commented sample, edits keys and
  sections, saves over the old file and reads it again.

## Subtask 21-E — Choices of the setup

Status: done (pull request of branch `settings-runtime`, with 21-C;
`tests/settings_ini.c`)

- Depends on: 21-B.
- Scope: the choices the application makes at start that are not defines:
  `[gui]` `font` (`setup.font`, by its menu name: `font=ShareTech`, any
  case), `[gui]` `scale` (`GUI_State.scale`: `GUI_LoadSettings` takes the
  state too, NULL skips it), `[cursor]` `scale` and `alpha` (factors of each
  cursor's own, as they differ). Theme palettes stay in
  task 09 (palettes from a description), which can read them from this file
  later.
- Verify: `tests/settings_ini.c` loads a font, a scale and the cursors' factors, and rejects an unknown font and a scale out of range.
