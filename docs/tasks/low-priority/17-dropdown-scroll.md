# Task 17 — Dropdown scroll

Status: pending (low priority, at the user's request)

Split from subtask 03-B at the user's request. It waited for a reusable
scroll region (task 14), which is not needed: use the shared scrollbar
(`GUI_DrawScrollbar`, `GUI_ScrollbarDrag`, 16-D) and the wheel
(`GUI_GetWheel`). Today a `GUI_ButtonMenu` list
taller than the room above and below its button stays below and leaves the
screen (`GUI_OverlayFitOffset`), so its last items cannot be reached, and
`GUI_ButtonMenu` closes the list on any wheel move.

---

## Subtask 17-A — Scroll long dropdown lists

Status: pending

- Depends on: 16-D (the shared scrollbar and its drag).
- Scope: `GUI_ButtonMenuContents` counts the rows that fit on the screen and
  opens to the side (below or above its button) with more room; when the
  items do not fit, it shows only those rows and scrolls the rest.
  - State: the list offset lives in the overlay (`GUI_Overlay`, a first
    visible item) and resets when it opens, as
    `owner_shape` does in `GUI_OverlaySetDrawCall`.
  - Scroll by whole rows, so no item is cut and no scissor is needed.
  - The wheel over the list scrolls it; outside the list it still closes it.
  - A thin scrollbar shows the position (`GUI_DrawScrollbar`) and drags
    (`GUI_ScrollbarDrag`).
  - Keyboard and gamepad (18-B) move the offset to keep the highlighted
    item visible, if 18-B is done by then.
- Accept: every item of a list longer than the screen can be reached and
  selected; short lists open exactly as today.
- Verify: a 20-item list in a 450 px window: scroll to the end, select the
  last item, reopen and check the offset is back at the first item; the
  wheel outside the list closes it.
