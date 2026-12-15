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
- Scope: additive `GUI_BeginModal` / `GUI_EndModal`, a full-screen modal
  on the overlay's blocking (the user's design): the application draws it
  after `GUI_UpdateAndDrawWindows`, so it is over every window (they are
  drawn in z order before it). It dims the screen with a translucent
  backdrop and lays out on the screen's grid. While it is open,
  `GUI_IsCursorOverOverlayOrModal()` is true but while the modal draws, so
  all that yields to an overlay (controls, window move, focus, z order,
  resize, the wheel, dock edges) yields to the modal; its own controls take
  the mouse.
  Opening it drops the keyboard focus and closes an overlay opened under it.
  The modal follows the overlay's structure: an overlay of its own
  (`GUI_Temp.modal`) opened for an owner (`GUI_ModalOpenFor`,
  `GUI_ModalOpenedBy`), closed by `GUI_EndModal(close)` as `GUI_EndOverlay`
  closes a dropdown, or by `GUI_EndDraw` when its owner was not drawn. A
  dropdown in the modal uses the dropdown overlay as anywhere else;
  `GUI_EndDraw` draws it over the modal.
- Accept: a click, the wheel or a key under an open modal reach nothing
  but the modal; windows do not move, focus nor scroll under it; a
  dropdown in the modal opens over it and picks an item.
- Verify: `modal_blocks_below.c`, `modal_dropdown.c`, and the smoke demo.
