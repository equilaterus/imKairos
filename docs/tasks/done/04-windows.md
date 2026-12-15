# Task 04 — Window lifecycle

Status: done

At the user's request (after #58) the task also gives the windows a place to
minimize to and a way to reorder them, after the window manager of `simpler`
(`DrawWindowManager`, the Windows menu and `Win_SetZ` in its `src/gui.c`):

- a window bar (`GUI_WindowBar`), a `GUI_TabStrip` with one tab per open
  window in opening order, where minimized windows stay (04-D, 04-G);
- a window manager (`GUI_WindowManager`), a library control that lists the
  windows front to back to reorder and edit them (04-H);
- in `examples/smoke.c`, a Windows menu built from the z-order, with a
  "Reorder and edit windows..." item that opens the manager in a window.

Everything stays immediate-mode. Both controls are drawn in a box the caller
gives (`GUI_WindowBar(box)`, `GUI_WindowManager(box)`): the bar is not tied
to the bottom of the screen. What they keep between frames is in `GUI_Temp`
(`window_bar_tabs`; `window_manager_tabs`, `window_manager_tab`,
`window_manager_window`), not in a struct of the app.

Decisions taken at the user's request while building it:

- A minimized window goes to the back, so the next window takes the focus;
  restored, it comes back in front.
- The opening order is a list of ids in `GUI_State.open_list` (zero as
  empty, as `z_index`), not a counter that keeps growing.
- The title panel keeps close and its arrow; the arrow opens the window
  menu (Minimize, Maximize/Unmaximize). There is no maximize button and no
  new icon.
- The menus act on the front window (`GUI_GetWindowByZindex(0)`): a click
  on the arrow, or a right click on the bar, brings the window to the front
  first, so no window id is stored for them.
- `GUI_Tabs` reports `clicked` and `right_clicked` (the tab index, -1 for
  none) and a `GUI_Tab` can be `dimmed`: darker, its text still readable.
- The actions shared by the bar's menu and the manager are an enum
  (`EGUI_WindowDo`, with a label and an action each), called in the `if` of
  their button (see [conventions](../../conventions.md)).
- The manager does not list its own window: a click on it would raise its
  window and move the rows under the mouse.
- Separate PRs on the way: buttons and tabs center one line of text and the
  tab strip is as tall as a line (#62); up to 256 open windows (#60);
  `GUI_GridNextXn`/`GUI_GridNextYn` take every cell (#68).

### The smoke demo when the task is done

Each subtask adds its part to `examples/smoke.c` (its "Smoke" line):

```
+--------------------------------------------------------------------------+
| [GUI smoke] [Windows v] [Open Buttons] [Open Inputs] [Open Tabs]         |  top bar
+--------------------------------------------------------------------------+
| [Home] [Counters] [About]                       (global tabs: desktop)   |
|                                                                          |
|        +-[icon] Tabs -------------[x]+                                   |
|        | ...                    [v] |   +- Scroll ---------[x]+        |
|        +--------------------------------+   | ...                    |   |
|                                             +------------------------+   |
+--------------------------------------------------------------------------+
| [Tabs][Inputs][Scroll][(Buttons)] <>        [#] GUI 120,300 rgb 1,2,3    |  bottom bar
+--------------------------------------------------------------------------+
```

- Title panel of each window: close `[x]` and, under it, the arrow `[v]`
  (the existing "minimize" icon), which opens the window menu: Minimize
  (04-D) and Maximize/Unmaximize (04-E), for now. No new icon is needed.
- Bottom bar: the window bar on the left, in opening order; `(Buttons)` is a
  minimized window, dimmed. A right click brings its window to the front
  and opens its menu above (04-G). It replaces the "Opens above" dropdown,
  which only showed a list opening above; the pixel probe stays on the
  right.
- Top bar: the Windows menu replaces the "Opens below" dropdown (04-H): the
  open windows front to back (`1  Tabs`, `2  Scroll`...; the front one in
  green, a click brings it to the front), then "Reorder and edit
  windows...", which opens the Window manager window with its Order and
  Properties tabs. The Open buttons stay.
- The Tabs window draws its tabs in another theme (Abstractica), as its
  first element.

---

## Subtask 04-A — Add an options-based window constructor

Status: done (#54, `tests/window_open_options.c`)

- Done: `GUI_WindowOpt` (`__core.h`), `GUI_MakeWindowOpt(id, contents)` for
  the defaults and `GUI_OpenWindowOpt(opt)`, following
  `GUI_MakeBox`/`GUI_MakeBoxEx`. The initial `shape` applies only when the
  window is created; an id already open returns its window unchanged (raising
  it is 04-B). `GUI_OpenWindow` keeps its signature as a wrapper.

- Depends on: 01-J. Can run in parallel with tasks 14 and 03.
- Scope: define defaults for ID, title, colors, icon, initial geometry and
  callback; keep `GUI_OpenWindow()` as a compatible wrapper.
- Accept: old callers compile unchanged and new callers can omit optional data.
- Verify: open equivalent windows through old and new APIs.

## Subtask 04-B — Focus an existing stable-ID window

Status: done (#56, `tests/window_open_raise.c`; "Open Buttons window" in
`examples/smoke.c`)

- Done: `GUI_OpenWindowOpt` (and `GUI_OpenWindow` through it) raises the
  window with `GUI_ForceZindex`, so it takes the z-priority, the focus and
  the target where windows overlap, in the next `GUI_UpdateAndDrawWindows`.
  An id already open is returned unchanged (shape, scroll, contents). At the
  user's request a new window also opens in front: before, it took the first
  free z-index slot, behind the open windows. Of several windows opened
  before the same `GUI_UpdateAndDrawWindows`, the last one is in front, so
  the smoke demo opens its splash last.

- Depends on: 04-A.
- Scope: make open-by-ID return and raise/focus the existing window without
  resetting geometry or content state.
- Accept: duplicate IDs never create duplicate window slots.
- Verify: invoke open repeatedly from a menu after moving/resizing the window.

## Subtask 04-C — Make window lifecycle transitions explicit

Status: done (#61, `tests/window_lifecycle.c`)

- Done: `GUI_Window.minimized`, `maximized` and `restore_shape`;
  `GUI_MinimizeWindow`, `GUI_RestoreWindow`, `GUI_MaximizeWindow`,
  `GUI_UnmaximizeWindow`, `GUI_SetWindowZ`, `GUI_GetWindowZ`,
  `GUI_RaiseWindow` and `GUI_CountWindows` (`_window.h`). A minimized window
  is not drawn, runs no contents, takes no input and goes to the back; a
  maximized one fills the limits and does not move nor resize. Closing or
  minimizing the front window clears the focus and the overlay (only the
  front window's controls hold them). Ids that are not open are ignored.

- Note: at the user's request, `GUI_RemoveWindow` already clears the window
  action, z-order slot, target and forced z-index, and a window closed from
  its own panel does not run its contents (#37).

- Depends on: 04-B.
- Scope: represent open, normal, minimized, maximized and closed transitions
  with small named functions and documented invariants: a window state
  (normal, minimized, maximized) and its floating shape to restore, plus
  `GUI_SetWindowZ(id, pos)` (0 is the front, after `Win_SetZ` in `simpler`),
  `GUI_GetWindowZ(id)` and the count of open windows. At the user's request
  a minimized window goes to the back, so the next window takes the focus
  (as in `simpler`); restored, it comes back in front.
- Smoke: no visible change yet (the transitions are reached by the buttons
  of 04-D and 04-E); the tests drive them.
- Accept: close frees the slot and invalid focus/overlay references are cleared.
- Verify: trace every legal transition and reject invalid ones harmlessly.

## Subtask 04-D — Implement minimize and restore

Status: done (#63, `tests/window_buttons.c`, `tests/window_bar.c`)

- Done: the arrow of the title panel opens the window menu with Minimize.
  `GUI_WindowBar(box)` (`_window_manager.h`) draws a tab per window in
  opening order (`GUI_State.open_list`, not a counter); a click restores a
  minimized window, raises a back one or minimizes the front one.

- Depends on: 04-C.
- Scope: make the existing arrow icon of the title panel open the window
  menu (an overlay under it) with Minimize, skip minimized content
  callbacks and add the window bar (`GUI_WindowBar`): a `GUI_TabStrip` with
  one tab per open window, in opening order (each window keeps an opening
  counter: slots in `window_s` are reused). A minimized window's tab is
  dimmed (a flag in `GUI_Tab`). A click on a tab restores the window or
  brings it to the front; on the front window it minimizes it.
- Smoke: Minimize in every window's menu; the window bar fills the
  left of the bottom bar, after the "Opens above" dropdown until 04-G.
- Accept: restoring returns the prior geometry and raises the window.
- Verify: minimize focused/background windows and restore them in another order.

## Subtask 04-E — Implement maximize and unmaximize

Status: done (#64, `tests/window_buttons.c`)

- Done: Maximize/Unmaximize in the window menu and a double click on the
  title. The menu acts in the `if` of each button and is laid out with the
  grid ([conventions](../../conventions.md), written in this PR).

- Depends on: 04-C.
- Scope: maximize to the provided GUI limits, preserve floating geometry and
  restore it on unmaximize.
- Smoke: Maximize/Unmaximize in the window menu, under Minimize, and a
  double click on the title; a maximized window fills the area between the global tabs' strip and the
  bottom bar (the limits passed to `GUI_UpdateAndDrawWindows`).
- Accept: resizing the application while maximized recomputes valid geometry.
- Verify: maximize, resize the app, unmaximize and compare restored bounds.

## Subtask 04-G — Add the window bar menu

Status: done (#66, `tests/window_bar.c`)

- Done: `GUI_Tabs.right_clicked`. A right click on a tab brings its window
  to the front (restored if minimized) and opens the menu under that tab
  (above the bar at the bottom of the screen): Front, Minimize,
  Maximize/Unmaximize and Close, from `EGUI_WindowDo`. The menu acts on the
  front window, as the title panel's does (no `GUI_WINDOW_PANEL_MENU`). The
  bar keeps a `GUI_Tabs` in `GUI_Temp` (`GUI_Tab` and `GUI_Tabs` moved to
  `__core.h`). Different from the plan below: the right click does change
  the z-order, so the menu has no Restore.

- Depends on: 04-D, 04-E.
- Scope: a right click on a tab of `GUI_TabStrip` (reported to the caller,
  as a click is); the window bar opens on it a menu (overlay) with Front,
  Minimize/Restore, Maximize/Unmaximize and Close for that window.
- Smoke: the menu opens above the window bar; the "Opens above" dropdown
  goes away and the window bar takes its place.
- Accept: each item acts on the window of the clicked tab only; a left click
  keeps its 04-D behavior.
- Verify: right click the tabs of a front, a back and a minimized window and
  use every item.

## Subtask 04-H — Add the window manager

Status: done (#67, `tests/window_manager.c`)

- Done: `GUI_WindowManager(box)`, its state in `GUI_Temp`; each Order row is
  laid out with the grid (the name on `GUI_GridNextXn(2)` of six columns).
  Each window runs its contents once in the frame the manager reorders them
  (the click raises the manager's window, so it is processed last: no copy
  of the z-order is needed). In the smoke demo, `GUI_MakeManagerWindow()`
  builds the manager window's options and the Windows menu opens it.

- Depends on: 04-G.
- Scope: `GUI_WindowManager(box, &manager)`, a library control drawn where
  the caller wants (in the smoke, inside its own window). A `GUI_TabView`
  with two tabs: Order lists the windows front to back, each row with Front,
  Up, Down and Back (`GUI_SetWindowZ`) and a click on the name selects it;
  Properties shows the selected window with Minimize/Restore,
  Maximize/Unmaximize and Close. Docking and monitor properties come with
  tasks 07 and 12. In `examples/smoke.c`, a Windows menu lists the windows
  by z-order (a click brings one to the front) and ends with "Reorder and
  edit windows...", which opens the manager window or raises it.
- Smoke: the Windows menu replaces the "Opens below" dropdown of the top
  bar; the Window manager window opens on the right of the desktop.
- Accept: the order shown is the z-order after every move; minimized
  windows are listed and can be restored from Properties.
- Verify: move the back window to the front and back again, and move a
  middle window up and down, checking the z-order each time.

## Subtask 04-F — Harden window z-order and input handling

Status: done (`tests/window_input_frame.c`, no library change needed)

- Done: three overlapping windows and an overlay, with the z-order changing
  in the same frame as the input. Each click presses only the front window
  under the mouse, also in quick succession; a window minimized or closed
  just before a click does not take it, the window under it does;
  minimizing or maximizing a window while it is moved ends the move; a
  click on another window closes an open dropdown without selecting an item
  and raises that window.

- Note: a window covered by another one already takes no pointer, control
  or wheel input (#49, see the note under
  [05](05-focus-routing.md)); a minimized one takes none either (#61).

- Depends on: 04-D, 04-E, 04-G, 04-H (done last, after them).
- Scope: ensure raise, close, minimize, overlays and active drags update target
  and z-order consistently during the same frame.
- Accept: covered or minimized windows cannot consume pointer/control input.
- Verify: rapidly interact with three overlapping windows and overlays.
