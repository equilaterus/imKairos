# Task 06 — Immediate-mode tabs

Status: done

The optional icon animation (06-E) moved to low priority task
[22](../low-priority/22-tab-icon-animation.md) at the user's request.

At the user's request, 06-A to 06-D ship in one pull request before 05-A
(focus routing), on the input routing that exists today (#49).

---

## Subtask 06-A — Add the immediate-mode tab API

Status: done (#57, `tests/tabs_api.c`; global tabs and a Tabs window in
`examples/smoke.c`)

- Done: `src/_tabs.h`. `GUI_Tab` (label, icon, `void (*contents)(void)`, as
  the overlay draw call) and `GUI_Tabs` (selected index pointer, count, tabs,
  strip scroll, last shown tab), both owned by the caller.
  `GUI_TabView(box, &tabs)` draws the strip and a panel and runs only the
  selected callback, in the caller's layer: inside a window, or outside the
  windows (global tabs; drawn before `GUI_UpdateAndDrawWindows` they are a
  desktop under the windows). `GUI_TabStrip` draws only the strip.

- Depends on: 05-A.
- Scope: create `src/_tabs.h` with tab descriptions, selected index pointer and one
  content callback per tab, following the overlay callback style.
- Accept: only the selected callback executes in a frame; there is no retained
  widget tree or tab-manager allocation.
- Verify: callbacks increment separate counters in the demo.

## Subtask 06-B — Draw themed RCT2-style tabs

Status: done (#57, `tests/tabs_draw.c`)

- Done: `GUI_DrawTab`. Every tab is as tall as the strip (at the user's
  request, the height does not change with the selection). The active tab is
  filled with the panel color (`bg_color_1`) and open towards the panel;
  inactive tabs are darker, lighter on hover. Bevels use `GUI_DrawBorders` with
  the window's colors; at the user's request the top corner pixels stay
  empty, as windows, and the panel's bottom ones too. Where a tab meets the
  panel: the active tab's light left border and dark right border run down
  into the panel's top border; the panel's light top border runs under the
  inactive tabs, so the strip line is light up to the active tab and after
  it (an inactive tab's dark right border stops above it, at the user's request). Icon, label or both; an icon-only tab is square and its icon fills it inside the borders, as a button's. The tab
  view takes its theme from `box.opt.colors`, as every control; the smoke's
  Tabs window shows one per built-in theme (its Themes tab). Checked under every built-in
  theme at scale 1 and 2.

- Depends on: 06-A.
- Scope: add compact pixel-aligned bevels, active/inactive states, icons and
  optional labels using existing theme/font/icon primitives.
- Accept: tabs remain legible at supported GUI scales and theme colors.
- Verify: capture active/inactive states under every built-in theme.

## Subtask 06-C — Handle tab layout, clipping and overflow

Status: done (#57, `tests/tabs_overflow.c`)

- Done: tabs laid out left to right, clipped to the strip and the window
  workspace. When they do not fit, the wheel over the strip scrolls them
  (`GUI_Tabs.scroll`; the window does not scroll, `window_wheel_child`), a
  horizontal scrollbar over the top of the tabs (at the user's request, in
  the window scrollbar's style: dark track, light thumb) shows where they
  are, and a newly
  selected tab scrolls into view. The contents run on a grid reset
  to the panel; the caller's grid and style (`GUI_Temp.opt`) are restored,
  and contents taller than the panel grow the caller's grid, so a window
  scrolls them. The tab icon is drawn without `GUI_DrawIcon`, whose scissor
  would end the strip's.

- Depends on: 06-B.
- Scope: lay out horizontal tabs, clip them to their strip and allow simple
  scrolling when they exceed available width.
- Accept: switching tabs does not leak grid, scissor or scroll state.
- Verify: resize a window containing more tabs than fit.

## Subtask 06-D — Integrate tabs with focus and scroll state

Status: done (#57, `tests/tabs_focus.c`)

- Done: when the selection changes (a click or the caller; `GUI_Tabs.shown`
  keeps the last shown tab), the open overlay closes, the focus drops and the
  window scrolls back up to the strip if it was scrolled past it (at the
  user's request, a tab view lower in a window, like the smoke's themed
  ones, keeps the window's scroll). Hidden tab contents do not run, so their
  controls take no input and open no overlay. Scroll offsets are not kept
  per tab: the contents share the window's scroll.

- Depends on: 05-A, 06-C.
- Scope: clear or restore focus safely when selected content changes and keep
  independent content scroll offsets where the API promises it.
- Accept: hidden tab controls cannot receive input or draw overlays.
- Verify: switch tabs while editing, scrolling and while a dropdown is open.

## Follow-up — Get and set the style and grid with one helper

Status: done (#58, `tests/draw_state.c`, `tests/overlay_style.c`)

- Depends on: #57 merged.
- Scope: `GUI_DrawState` (the style `GUI_Temp.opt` and the grid
  `GUI_Temp.grid`), `GUI_GetDrawState()` and `GUI_SetDrawState()`. Get and
  set, not save and restore: whoever needs the caller's back gets them before
  changing them and sets them when done. `GUI_TabView` does so around its
  contents; the overlay gets them when queued (`GUI_OverlaySetDrawCall`) and
  sets them in `GUI_BeginOverlay`, so its contents now take the style where it
  was opened, with or without `restore_grid`.
- Accept: the caller's style and grid come back after a tab view, as before.
- Verify: `tabs_overflow.c` passes unchanged; `draw_state.c` tests the helper
  and `overlay_style.c` the overlay's style.
