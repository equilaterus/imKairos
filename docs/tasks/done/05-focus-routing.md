# Task 05 — Focus and input routing

Status: done

---

## Subtask 05-A — Input precedence and the wheel

Status: done (#72)

- Note: at the user's request, #49 routes the mouse by window in
  `GUI_CheckCollisionCursorControl`: a control outside the windows does not
  take it while a window is under the mouse, and a window's frame (title,
  panel) is drawn as its current window, so its buttons follow the rule of
  its contents: only on the target window, with hover once it has the
  focus (the focusing click presses them). Tests:
  `window_covers_controls.c`, `window_target_controls.c`,
  `window_workspace_controls.c`, `overlay_covers_controls.c`.

- Depends on: 03-B, 04-F. Does not wait for scrolling (14), multiline
  wrapping (15) nor keyboard and gamepad navigation (18), all low priority.
- Scope: write down which target takes each kind of event (mouse buttons,
  wheel, keyboard) among overlay, active drag, focused control, target
  window and the controls outside the windows
  ([current-behavior.md](../current-behavior.md#working-behavior)); fix
  the wheel where two targets take it.
- Accept: only one eligible target handles a keyboard or pointer event.
  The wheel over an open dropdown list does not scroll the window under it
  (also in the frame when the wheel closes the list).
- Verify: overlapping windows, dropdowns over windows, inputs, and the
  scrolling that exists (windows, multiline inputs, tab strips); nested
  scroll regions are task 14. Test: `window_wheel_under_overlay.c`.

---

## Subtask 05-B — Drop the focus and the overlay of controls no longer drawn

Status: done

- Note: the owners of an overlay (`GUI_ButtonMenu`, the window panel menu
  and the window bar menu) all call `GUI_OverlaySetDrawCall` every frame
  while it is open, so that call marks the owner as drawn. The focused
  control marks itself in `GUI_BASE_CONTROL_FOCUSED` (and where the wheel
  focuses a multiline input), and the next `GUI_BeginDraw` drops the focus
  when it was not: the overlay can be drawn after each window, at the end
  or between the application's layers, so the check does not depend on
  where it is drawn. The manual clean-ups in
  `GUI_TabView` and `GUI_ForgetWindow` stay: they act in the frame of the
  change.

- Depends on: 05-A.
- Scope: the focused control and the owner of the open overlay mark that
  they were drawn in the frame; `GUI_EndDraw` drops the focus or closes
  the overlay of an owner that was not (an overlay opened in this frame
  stays).
- Accept: when the application stops drawing a focused input, the focus is
  dropped; when it stops drawing the button of an open dropdown, the list
  closes and is no longer drawn.
- Verify: `input_focus_owner_gone.c`, `dropdown_owner_gone.c`.

---

## Subtask 05-C — Modal layer

Status: done (#92, `tests/modal_blocks_below.c`, `tests/modal_dropdown.c`; an Open modal button in the smoke demo's Buttons window)

- Note: `simpler` (an application on the library) blocks what is under its
  dialogs by moving the GUI cursor off the screen and emptying `z_index`
  while it draws them; a modal layer replaces both.
- Depends on: 05-A.
- Scope: additive `GUI_Modal(owner, contents)`, a wrapper on the overlay
  as `GUI_ButtonMenu` (the user's design): the overlay holds several open
  at once (`GUI_Temp.overlays`, one owner each, drawn in order), with
  `EGUI_Overlay_Modal` under `EGUI_Overlay_ButtonMenu`, so a dropdown in the modal
  is over it; `GUI_EndOverlay` takes `close_on_click` (the modal: false,
  its contents close it with `GUI_ModalClose`). The application opens it
  with `GUI_ModalOpen` in the `if` of a control and calls `GUI_Modal` after
  `GUI_UpdateAndDrawWindows`, so it is over every window; it dims the
  screen with a translucent backdrop, and its final shape (the screen)
  blocks everything that already yields to an overlay (controls, window
  move, focus, z order, resize, the wheel, dock edges).
- Accept: a click, the wheel or a key under an open modal reach nothing
  but the modal; windows do not move, focus nor scroll under it; a
  dropdown in the modal opens over it and picks an item.
- Verify: `modal_blocks_below.c`, `modal_dropdown.c`, and the smoke demo.
