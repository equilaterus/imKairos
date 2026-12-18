# Current GUI behavior

Record of what the GUI does today (task 01-A), before any extraction change.
Each claim links to the header that implements it. "Missing" lists what the
backlog still has to add; it is not a bug list.

## Public calls

`src/gui.h` is the include a program uses; it pulls in every module
([gui.h:9-17](../src/gui.h#L9-L17)). Functions are only emitted when
`IMPLEMENT_ALL` is defined ([gui.h:24](../src/gui.h#L24)).

| Group | Calls | Header |
|---|---|---|
| Context | `GUI_MakeStateDefault`, `GUI_UnloadState`, `GUI_MakeTempDefault`, `GUI_SetContext`, `GUI_GetState`, `GUI_GetSetup` | [gui.h:27-101](../src/gui.h#L27-L101) |
| Setup | `GUI_LoadSetupDefault`, `GUI_UnloadSetup` | [_setup.h:496-540](../src/_setup.h#L496-L540) |
| Frame | `GUI_BeginDraw`, `GUI_EndDraw`, `GUI_ResetStyleDefaults` | [gui.h:165-193](../src/gui.h#L165-L193) |
| Cursor queries | `GUI_IsCursorOverGui`, `GUI_IsCurrentWindowTarget`, `GUI_IsCursorOverOverlay` | [gui.h:140-161](../src/gui.h#L140-L161) |
| Focus | `GUI_IsFocused`, `GUI_SetFocus`: whether a control has the keyboard, and giving it | [gui.h](../src/gui.h) |
| Setup | `GUI_LoadSetupDefault`, fonts, theme colors, icons, cursors | [_setup.h](../src/_setup.h) |
| Grid layout | `GUI_GridReset*`, `GUI_GridFor*`, `GUI_GridAt`, `GUI_GridBetween`, `GUI_GridNext*` | [_grid.h:12-36](../src/_grid.h#L12-L36) |
| Overlay | `GUI_OverlayOpenFor`, `GUI_OverlaySetDrawCall`, `GUI_BeginOverlay`, `GUI_EndOverlay`, `GUI_Modal`, ... | [_overlay.h:9-20](../src/_overlay.h#L9-L20) |
| Controls | `GUI_Button`, `GUI_ButtonMenu`, `GUI_ButtonMenuContents`, `GUI_Text`, `GUI_Input`, `GUI_Float`, `GUI_Check`, `GUI_Icon`, `GUI_IconButton`, `GUI_Face`, `GUI_Image` | [_controls.h:16-47](../src/_controls.h#L16-L47) |
| Cursor drawing | `GUI_DrawCursor`, `GUI_DrawCursorFor`, `GUI_DrawCursorTrail` | [_controls.h:23-25](../src/_controls.h#L23-L25) |
| Code | `GUI_Editor` (a multiline input highlighted), `GUI_HighlightLine`, `GUI_SyntaxColor`, `GUI_LangForPath` | [_controls.h](../src/_controls.h), [_highlight.h](../src/_highlight.h) |
| Files | `GUI_Document` (`GUI_DocOpen`, `GUI_DocSave`, `GUI_DocPollDisk`, editing, undo, find) and `GUI_FileEditor`, a code editor of one (`doc->zoom` sizes its text alone), task 20 | [_document.h](../src/_document.h), [_file_editor.h](../src/_file_editor.h) |
| Tabs | `GUI_TabView`, `GUI_TabStrip`, `GUI_DrawTab`, `GUI_TabStripHeight` | [_tabs.h](../src/_tabs.h) |
| Windows | `GUI_OpenWindow`, `GUI_MakeWindowOpt`, `GUI_OpenWindowOpt`, `GUI_RemoveWindow`, `GUI_GetWindow`, `GUI_ForceZindex`, `GUI_UpdateAndDrawWindows` | [_window.h:12-39](../src/_window.h#L12-L39) |
| Font atlas | `GUI_LoadFontAtlasASCII`, `GUI_UnloadFontAtlas` | [_font.h:8-9](../src/_font.h#L8-L9) |

## State ownership

The caller owns three structs; the GUI keeps pointers to them in the static
`GUI_CTX` ([__core.h:408-412](../src/__core.h#L408-L412)).

- `GUI_State` (persistent): render buffer, scale, the 16 window slots and
  the z-order ([__core.h:395-404](../src/__core.h#L395-L404)).
  `GUI_MakeStateDefault` creates the buffer with point filtering and
  `GUI_UnloadState` unloads it ([gui.h:27-50](../src/gui.h#L27-L50)).
- `GUI_Setup` (assets and style): theme, icons, fonts, cursors and `font`, the
  one font of the whole GUI (Unifont, `EGUI_Font_Default`, by default): window
  contents, titles and the controls outside windows use it; a box can still
  pick another (`box.opt.font`) (`font_setup.c`).
  ([__core.h:185-190](../src/__core.h#L185-L190)). `GUI_LoadSetupDefault`
  loads all of them from the fixed `BROKY_FNT_ROOT` / `BROKY_ICO_ROOT` paths
  ([_setup.h:496-514](../src/_setup.h#L496-L514),
  [global.h:3-7](../src/global.h#L3-L7)).
- Asset ownership: the setup owns every texture and font it holds.
  `GUI_LoadSetupDefault` loads them and `GUI_UnloadSetup` unloads them,
  skipping empty slots ([_setup.h:516-540](../src/_setup.h#L516-L540)). A
  caller that puts its own asset in the setup (for example
  `setup.icons.icons.Dog = texture;`) hands it over: the setup unloads it, so
  the caller must not; the replaced asset is the caller's to unload.
  `GUI_ReloadFontSetupAsset` follows the same rule: it unloads the font the
  setup holds before loading the new one.
- `GUI_Temp` (per-context, between frames): status, focused control pointer,
  text editing state of the focused input (`GUI_FocusStatus`: caret,
  blink, last focused buffer), current style, grid, overlay, cursor and
  window interaction: the window being processed, the target window under
  the mouse and whether a child of the window takes the wheel
  (`window_wheel_child`) ([__core.h:380-405](../src/__core.h#L380-L405)).
- `GUI_SetContext` switches all three at once and marks the outgoing temp
  `Off` and the incoming one `Ready` ([gui.h:76-89](../src/gui.h#L76-L89)).
- Windows are stored by value in `GUI_State.window_s`; slot `id == 0` is
  free. `title`, `icon` and `contents` are caller-owned pointers
  ([__core.h:275-288](../src/__core.h#L275-L288),
  [_window.h:455-488](../src/_window.h#L455-L488)).
- Focus is one pointer, `GUI_Temp.control_focus_ptr`, set by
  `GUI_BASE_CONTROL_FOCUSED` and cleared on every left press in
  `GUI_BeginDraw`, and also there when the last frame did not draw the
  focused control (`GUI_Temp.control_focus_drawn`) ([_controls.h:72-89](../src/_controls.h#L72-L89),
  [gui.h:174-176](../src/gui.h#L174-L176)).

State that lives outside these structs:

- `GUI_Float` formats into two static 256-byte buffers shared by every
  float field ([_controls.h:781-782](../src/_controls.h#L781-L782)).
- The font and texture-filter menus return static item arrays
  ([_setup.h:208](../src/_setup.h#L208), [_setup.h:223](../src/_setup.h#L223)).

## Frame order

As used by [examples/smoke.c](../examples/smoke.c) and
[cursors.md](cursors.md):

1. Once: `InitWindow`, then `GUI_MakeStateDefault`, `GUI_LoadSetupDefault`,
   `GUI_MakeTempDefault`, `GUI_SetContext`
   ([smoke.c:22-25](../examples/smoke.c#L22-L25)). Setup needs a GL context
   because it loads textures.
2. `BeginTextureMode(state.buffer)`.
3. `GUI_BeginDraw(cursor)`: asserts `Ready`, sets `Drawing`, resets
   `cursor_over_gui`, samples the mouse and drops focus on a left press
   or when the last frame did not draw the focused control
   ([gui.h:165-177](../src/gui.h#L165-L177)).
4. `GUI_UpdateAndDrawWindows(limits)`, which cleans the z-index, raises the
   clicked or forced window, picks the window under the cursor as target,
   and draws windows back to front. For each window it calls
   `GUI_ProcessWindow`, `contents(window)` and `GUI_AfterWindowContents`,
   which draws a pending overlay: a dropdown opened in that window is drawn
   in its layer, and a window in front covers it
   ([_window.h:342-423](../src/_window.h#L342-L423),
   [gui.h:104-135](../src/gui.h#L104-L135)).
5. Then the controls outside the windows (a top bar), drawn over them; keep
   `limits` off their area, since a window over such a control takes its
   input. Controls drawn before step 4 are covered by the windows. A modal
   (`GUI_Modal`) goes last here, over the windows
   and the bars.
6. `GUI_EndDraw`: stores the last cursor position, closes the overlay whose
   owner was not drawn, draws the pending overlay (over everything) and
   returns to `Ready`
   ([gui.h:186-193](../src/gui.h#L186-L193)). The application can call
   `GUI_DrawOverlay` between its own layers for more of them (see its
   comment in `_overlay.h`).
7. `EndTextureMode`, then inside `BeginDrawing` draw the buffer flipped,
   then `GUI_DrawCursorTrail` (optional) and `GUI_DrawCursor` last
   ([smoke.c:34-40](../examples/smoke.c#L34-L40)).
8. Once, before `CloseWindow`: `GUI_UnloadSetup`, `GUI_UnloadState`
   ([smoke.c:43-44](../examples/smoke.c#L43-L44)).

## Working behavior

- Buttons report a click on the press frame and draw hover/pressed states
  ([_controls.h:411-424](../src/_controls.h#L411-L424)).
- Controls ignore input while a window is being moved or resized. Which
  control takes the mouse is decided in `GUI_CheckCollisionCursorControl`
  ([__core.h:462-501](../src/__core.h#L462-L501)):
  - while the mouse is over an open overlay, only the overlay's controls;
  - while a modal is open, only its controls (and a dropdown it opened);
  - outside the windows, none while a window is under the mouse (keep the
    window `limits` off them, see step 5 of the frame order);
  - in a window, only when it is the target (the top one under the mouse)
    and has the focus, and only inside its workspace (not the part
    scrolled under the title bar or out of the window). The click that
    focuses a window already presses the control under it.
  - The window frame (title, panel) is drawn as the current window with
    the grid in overflow, so its buttons follow the same rule
    ([gui.h:106-128](../src/gui.h#L106-L128)).
  Tests: `window_covers_controls.c`, `window_target_controls.c`,
  `window_workspace_controls.c`, `overlay_covers_controls.c`.
- Who takes an input event (task 05): the first that applies.
  - Mouse buttons and hover: an open overlay under the mouse; an open
    modal, anywhere on the screen; nothing
    while a window is moved or resized; the target window (rules above);
    the controls outside the windows where no window is under the mouse.
  - Wheel: an open overlay under the mouse or an open modal, also in the
    frame when the
    wheel closes a dropdown (its list still covers what is under it until
    `GUI_EndDraw`); a child of the target window that scrolls (a multiline
    input taller than its text area, a tab strip that overflows:
    `window_wheel_child`); the target window. The application reads the
    wheel after `GUI_EndDraw`, when `GUI_IsCursorOverGui` is false.
  - Keyboard: only the focused control (`control_focus_ptr`). A click gives
    it the focus (the wheel too, to a multiline input that scrolls); a left
    press elsewhere, changing tabs, closing, minimizing or sending back
    the front window, opening a modal, and a frame where the application
    does not draw the focused control drop it.
  Tests: `window_wheel_target.c`, `window_wheel_under_overlay.c`,
  `input_multiline_wheel.c`, `tabs_overflow.c`, `input_focus.c`,
  `input_focus_owner_gone.c`, `modal_blocks_below.c`.
- `GUI_Modal(owner, contents)` (`_overlay.h`): a full-screen modal on the
  overlay `EGUI_Overlay_Modal`. A control opens it in its `if` with
  `GUI_ModalOpen(&owner)`; the
  application calls `GUI_Modal` every frame after the windows, and while it
  is open it dims the screen with black at `GUI_MODAL_DIM` alpha and draws
  `contents` on the screen's grid, in the caller's style. Its final shape is
  the screen, so nothing under it takes the mouse or the wheel; the frame it
  opens drops the keyboard focus. It never closes on a click
  (`GUI_EndOverlay(..., false)`): its contents close it with
  `GUI_ModalClose()`, and `GUI_EndDraw` closes
  it when `GUI_Modal` was not called. A dropdown in it opens over it
  (`modal_blocks_below.c`, `modal_dropdown.c`). How an application uses it:
  [integration.md](integration.md#a-modal).
- `GUI_TabView` draws a tab strip and a panel, and runs only the contents
  callback of the selected tab, on a grid reset to the panel; the caller's
  grid and style are restored. The panel grows to contents taller than the box (their height from
  the last frame, `GUI_Tabs.height`). Tabs that do not fit scroll with the wheel
  over the strip. Changing tabs closes the open overlay, drops the focus and
  scrolls the window back up to the strip when it is scrolled past it; a
  tab view lower in a window keeps the scroll (`tabs_api.c`, `tabs_draw.c`,
  `tabs_overflow.c`, `tabs_focus.c`).
- Overlays (`GUI_Temp.overlays`, indexed by `EGUI_Overlay`): each open for one
  owner at a time, drawn in their order, so a later one is over an earlier
  one: `EGUI_Overlay_Modal` (0), then `EGUI_Overlay_ButtonMenu` (1, every dropdown
  and window menu); an application adds its own before `EGUI_Overlay_Count`. Opening,
  closing and queuing the draw take the overlay
  (`GUI_OverlayOpenFor(overlay, owner)`); what a draw function calls
  (`GUI_OverlayColors`, `GUI_OverlayFitOffset`, `GUI_BeginOverlay`,
  `GUI_EndOverlay`) works on the one being drawn (`overlay_drawing`).
  `GUI_IsCursorOverOverlay` is true over an open overlay drawn over what is
  drawn now. `GUI_EndOverlay(final_shape, close_on_click)`: a dropdown closes
  on a click. `GUI_ButtonMenu` opens and
  closes its overlay and closes it on mouse wheel (at the end of that frame, without
  drawing it: `GUI_Overlay.closing`); a click outside closes it and
  also presses the control under the mouse (`dropdown_outside_click.c`).
  The owner queues the draw call (`GUI_OverlaySetDrawCall`) every frame
  while it is open; when it does not (the application stopped drawing it),
  `GUI_EndDraw` closes the overlay, so it does not cover what is under it
  nor come back open (`GUI_Overlay.owner_drawn`, `dropdown_owner_gone.c`)
  ([_controls.h:437-469](../src/_controls.h#L437-L469),
  [_overlay.h:156-170](../src/_overlay.h#L156-L170)).
- `GUI_ButtonMenuContents` lists every item except the selected one and
  writes the chosen value ([_controls.h:471-517](../src/_controls.h#L471-L517)).
  The list goes below its button and stays on the screen: above the button
  when it overflows the bottom and fits there, shifted left or right when it
  overflows a side (`GUI_OverlayFitOffset`,
  [_overlay.h:106-135](../src/_overlay.h#L106-L135); `dropdown_placement.c`).
  A click on an item changes the value once and closes the list, also over
  a window (`dropdown_select_first_last.c`, `dropdown_over_window.c`).
- Windows: move by the title, resize from the bottom bar (minimum
  320x240), close button, click-to-front z-order, clamped to `limits`
  ([_window.h:191-291](../src/_window.h#L191-L291)).
- `GUI_OpenWindowOpt` opens a window from a `GUI_WindowOpt`;
  `GUI_MakeWindowOpt(id, contents)` fills the defaults (empty title, gray,
  no icon, face shown, `GUI_MIN_WIN_RECT`), so a caller sets only what it
  needs, including the initial shape. `GUI_OpenWindow` is a wrapper over it.
  An id already open returns its window unchanged
  (`window_open_options.c`).
- A window fixed for the user (`GUI_WindowOpt`, also `GUI_Window` fields,
  all `false` by default): `no_close` hides the close button, `no_menu` the
  menu arrow, `no_move` ignores a drag on the title (no undock either),
  `no_resize` the bottom bar and the double click that maximizes,
  `no_title` the title bar and its buttons (the workspace starts at the
  top; the window cannot be dragged). The
  program still sets `shape`, maximizes and closes it (`window_fixed_options.c`;
  the checks of the demo's Buttons window).
- Vertical wheel scrolling inside a window when content is taller than
  the workspace, with a scrollbar that drags (`GUI_DrawScrollbar`,
  `GUI_ScrollbarDrag`: the same for windows, multiline inputs and
  `GUI_FileEditor`, `scrollbar_drag.c`)
  ([_window.h:268-281](../src/_window.h#L268-L281),
  [_window.h:161-181](../src/_window.h#L161-L181)). Only the target
  window scrolls, also over its buttons
  ([gui.h:131-153](../src/gui.h#L131-L153), `window_wheel_target.c`).
- A multiline input whose text is taller than it takes the wheel before
  its window (`GUI_Temp.window_wheel_child`); without focus, the wheel
  gives it the focus as a click there does
  ([_controls.h:843-857](../src/_controls.h#L843-L857),
  `input_multiline_wheel.c`).
- The gamepad's left stick scrolls as the wheel (16-E, at the user's
  request for the Steam Deck; the Deck's left trackpad already arrives as
  the wheel): `GUI_GetWheel` is the wheel plus the stick, read wherever the
  wheel was, with the same rules (what is under the mouse).
  `GUI_Setup.gamepad_scroll` (`GUI_GAMEPAD_SCROLL`, `[scroll] gamepad`):
  wheel steps per second fully tilted, 0 turns it off (`gamepad_scroll.c`).
- `GUI_Input`: printable ASCII, integer or float filtering, sign toggle
  with `-`, Backspace, Delete, Left, Right, Home, End, click to place the
  caret ([_controls.h:604-777](../src/_controls.h#L604-L777)).
- `GUI_Check` toggles on click ([_controls.h:849-869](../src/_controls.h#L849-L869)).
- Context cursors: text over inputs, resize over the window bottom
  ([_controls.h:616-618](../src/_controls.h#L616-L618),
  [_window.h:221-223](../src/_window.h#L221-L223)).

## Missing behavior

- Asset paths are fixed at compile time ([global.h:3-7](../src/global.h#L3-L7)).
  Subtask 01-E (configurable paths) is not needed.
- Text editing (UTF-8, selection, clipboard, multiline by explicit lines)
  ships with task 02; wrapping long lines by the width ships with task 15
  (`EGUI_Input_Wrap`, also for `GUI_Editor`: it takes the input type;
  `EGUI_Input_Multi` does not wrap). `GUI_FileEditor` does not wrap, at the
  user's choice: it scrolls sideways.
- No reusable scroll region or nested scroll regions (task 14, not needed
  at the user's request); scrolling exists per window, per text input and
  in `GUI_FileEditor`, with one shared scrollbar.
- Dropdowns have no keyboard navigation (task 18) nor scroll for lists
  taller than the screen (task 17).
- Moving the focus with the keyboard or a gamepad is task 18.
- Docking has slot layouts on the grid, built-in or the application's
  (`src/_dock.h`, see [integration.md](integration.md#dock-layouts)); no
  dock or undock in the menus, no tab groups, no saved layouts. Task 07.
- Themes are a fixed enum of four palettes built in a `switch`; no dark or
  retro theme. Tasks 09 and 10.
- The `EGUI_Font_GUI` font is raylib's built-in ASCII font, ShareTech an
  ASCII atlas and Unifont a raylib Latin-1 font at a fixed size, scaled when
  drawn. Task 11.
- The GUI only knows its raylib window: no monitor regions or fullscreen
  modes (task 12) and no saved workspace (task 13).
- The whole GUI redraws into its buffer every frame, also when idle. Task 19.
- The smoke demo follows the frame order: Broky's Voronoi wallpaper
  (`examples/voronoi.h`) as the background, windows (File, Editor, Inputs,
  Themes, Tabs, Buttons, Scroll, placed side by side until the first click;
  the Editor is a `GUI_Editor` of C code in the dark editor theme, and File a
  `GUI_FileEditor` of `tmp/smoke-copy.c`, a copy of `examples/smoke.c`, with
  Save, Undo, Redo, a find bar and banners for changes on disk, task 20)
  between the bars, the ImKairos splash over everything at start (not a
  window: it fades out by itself, or at once with a click) (the Tabs window has a tab view per built-in theme), a top bar (dropdown opening below, buttons that open or
  raise the Buttons, Inputs and Tabs windows) and a bottom bar (dropdown
  opening above, and a pixel probe: the GUI pixel under the mouse with its
  color, as text on the right and a square on the left).
