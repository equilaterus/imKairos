# Broky GUI backlog

This directory turns the extraction brief into small, ordered changes. The
tasks are intentionally implementation-ready, but none of them is an
authorization to redesign the library.

## Format

Each file is a **Task** with one number, its priority: the file name starts
with it, so the files list in the order to work on them. A Task is made of
**Subtasks** named by that number and a letter: `09-A`, `09-B`, ... Both
start with a `Status:` line:

```md
# Task 01 — Foundation and extraction

Status: in progress (3/11 done)

---

## Subtask 01-C — Inventory non-raylib GUI dependencies

Status: pending

- Depends on: 01-B.
- Scope: ...
- Accept: ...
- Verify: ...
```

- Subtask status: `pending`, `in progress (#PR)`, `done (#PR, evidence)` or
  `not needed (#PR, reason)`. A low priority task or subtask says so and
  why: `pending (low priority, ...)`.
- Task status: `pending`, `in progress (n/total done)` or `done`. Update it
  with every subtask status change.
- When every subtask of a Task is done or not needed, move its file to `done/` with a pure
  `git mv` commit (see `AGENTS.md`) and update the links below.
- Low priority tasks live in `low-priority/`, numbered after the others. A
  task keeps no low priority subtasks: move them to a low priority task (new
  or existing, the old id noted in it), so the task can close. A new
  task takes the number of its place in the priority list; renumbering the
  ones after it is a pure `git mv` commit followed by the text changes.

## Baseline

The repository starts from Broky commit `75258da` and preserves its history.
The current GUI already provides:

- the `GUI_` API and `GUI_MakeStateDefault()` / `GUI_SetContext()` model;
- unity-build headers in `src/`;
- grid layout, overlays and themed controls;
- floating windows with move, resize, close, focus and z-order;
- basic wheel scrolling and a drawn vertical scrollbar;
- single-line ASCII input with a caret, Backspace, Delete, Home and End;
- contextual mouse cursors (see [`docs/cursors.md`](../cursors.md));
- a standalone smoke example (`examples/smoke.c`).

The current implementation does not yet provide persistent per-control text
state, UTF-8 editing, selection, clipboard operations, multiline editing,
general nested scroll regions, tabs, minimize/maximize, docking, layout
persistence. Asset paths are fixed to Broky's `art/broky` layout
(`global.h`), which stays the default art.

## Review rules

Every subtask is one reviewable change:

- Preserve public APIs unless the task explicitly introduces an additive API.
- Each pull request changes at most 200 lines of library code (`src/`);
  tests, examples and docs do not count (see `AGENTS.md`). Split the task into several pull requests before
  coding if it is likely to exceed that.
- Do not combine cleanup, renaming or formatting with feature work.
- Keep C99, `GUI_` naming, explicit state and unity-build compatibility.
- Build with the scripts in `run/`; add focused demo coverage when requested.
- A task is complete only when its acceptance and verification bullets pass.

## Tasks

In order of priority (the task number):

- [01 — Foundation and extraction](done/01-foundation-and-extraction.md) (done)
- [02 — Text editing](done/02-text-editing.md) (done)
- [03 — Dropdowns](done/03-dropdowns.md) (done): placement and mouse of
  `GUI_ButtonMenu`; keyboard moved to 18, long lists to 17.
- [04 — Window lifecycle](done/04-windows.md) (done): window options,
  minimize, maximize, z-order, a window bar and a window manager (on tabs).
- [05 — Focus and input routing](done/05-focus-routing.md) (done): input
  precedence and the wheel (05-A), focus of controls no longer drawn
  (05-B), a full-screen modal on the overlay's blocking (05-C).
- [06 — Immediate-mode tabs](done/06-tabs.md) (done): 06-A to 06-D done before
  05 at the user's request; the icon animation moved to 22.
- [07 — Docking](done/07-docking.md) (done): slot layouts as in `simpler` (the user's
  choice); 07-A done before 05 at the user's request; the menus and the dock tab
  groups moved to 23.
- [08 — Demo, verification and documentation](08-demo-verification-docs.md)
- [09 — Theme construction](09-theme-construction.md): palettes from a
  description, runtime themes and style values.
- [10 — Modern dark and retro themes](10-themes.md): after 09. Pastel and
  Kairos (ImKairos art) palettes were added before 05 at the user's request
  ([`docs/themes.md`](../themes.md)).
- [11 — Font rendering](11-font-rendering.md): one glyph path, sharp text at
  any scale, kerning and wider coverage. 11-D (pixel fonts) done before 05 at
  the user's request; the optional gamma and FreeType moved to 24.
- [12 — Multi-monitor and fullscreen](12-monitors.md): monitor regions,
  fullscreen modes and one window over several monitors, as `simpler`.
- [13 — Built-in workspace persistence](13-workspace-persistence.md): save
  and restore windows, docking (07-G), monitors and theme; after 07 and 12.
- [20 — Code editor](20-code-editor.md): `GUI_Editor`, a multiline input of
  code highlighted line by line, a dark editor window, and `GUI_FileEditor`,
  Kairos Commander's editor of files (20-D to 20-F, at the user's request). Numbered after the low priority tasks so
  that 14 to 19 keep their numbers; 20-A done before 05 at the user's
  request.
- [21 — Engine settings from a `.ini`](done/21-engine-config.md) (done): the
  compile-time settings (`GUI_SHADOWS`, `GUI_DOCKED_BEHIND`, ...) stay the
  defaults; an INI file (our own, as `simpler`'s) overrides them. At the
  user's request, next after 07-E.

Low priority (`low-priority/`: technical or optional; no other task waits for
them):

- [14 — Scrolling](low-priority/14-scrolling.md): scroll regions, wheel,
  scrollbar drag, horizontal and nested scrolling. Windows and multiline
  inputs already scroll with the wheel.
- [15 — Multiline wrapping](low-priority/15-multiline-wrap.md), at the user's
  request.
- [16 — Enhance scrolls](low-priority/16-enhance-scrolls.md): move the window
  and multiline input scrolls onto the scroll region of 14; 16-D makes
  `GUI_FileEditor`'s draggable scrollbars and the rest standard.
- [17 — Dropdown scroll](low-priority/17-dropdown-scroll.md): long dropdown
  lists scroll inside the screen, on the scroll region of 14.
- [18 — Keyboard and gamepad navigation](low-priority/18-keyboard-gamepad.md):
  dropdowns and the rest of the GUI without the mouse.
- [19 — Avoid redraws](low-priority/19-redraw-performance.md): skip idle
  frames and cache windows; not a bottleneck yet.
- [22 — Tab icon animation](low-priority/22-tab-icon-animation.md) (optional):
  was 06-E.
- [23 — Dock menus and dock tab groups](low-priority/23-dock-menus-and-tab-groups.md):
  were 07-C and 07-F.
- [24 — Optional font rendering](low-priority/24-font-rendering-optional.md):
  gamma-correct coverage and FreeType, were 11-E and 11-F.

The "Depends on" lines of each subtask decide what can start. Later tasks
assume the APIs accepted in earlier reviews.

## Old numbers

Pull requests up to #54, commits and some test comments use older numbers.
Up to #54 the low priority tasks were 09 Scrolling, 10 Multiline wrapping,
11 Enhance scrolls, 12 Dropdown scroll and 13 Keyboard and gamepad (now 14
to 18); the tasks 09 to 13 that come after 08 were added then.
In #50 the tasks after text editing were 03 Scrolling, 04 Dropdowns,
05 Windows, 06 Focus, 07 Tabs, 08 Docking and 09 Demo (now 14, 03, 04, 05,
06, 07 and 08).
Pull requests before #50 number every subtask on its own (`027`, `045`...):
that subtask is the one in the task with the highest old number not above it,
in the same order (027 is the second subtask of old task 026, so 14-B; 014a
and 014b are 02-D and 02-E). Old task numbers:

| Old | 001 | 012 | 024 | 026 | 031 | 034 | 035 | 040 | 046 | 055 | 059 |
|-----|-----|-----|-----|-----|-----|-----|-----|-----|-----|-----|-----|
| New | 01  | 02  | 15  | 14  | 03  | 05  | 06  | 04  | 07  | 08  | 16  |
