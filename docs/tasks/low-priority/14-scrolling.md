# Task 14 — Scrolling

Status: done (not needed, at the user's request after #107: the windows, the
multiline inputs and `GUI_FileEditor` already scroll, and they share one
draggable scrollbar since 16-D; no reusable scroll region)

---

## Subtask 14-A — Define explicit scroll-region state

Status: not needed (user decision: no scroll region; see the task's status)

- Note: at the user's request, the region does not replace the window and
  multiline input scrolls; moving them onto it is
  task [16](16-enhance-scrolls.md).

- Depends on: 01-J.
- Scope: introduce a small reusable state with content extent, viewport,
  x/y offsets and active scrollbar capture.
- Accept: a region can exist inside or outside a window without global statics.
- Verify: instantiate two independent regions with different offsets.

## Subtask 14-B — Implement vertical wheel scrolling and clamping

Status: not needed (user decision: no scroll region; see the task's status)

- Note: at the user's request, #49 makes the wheel scroll only the target
  window (the top one under the mouse), not a window covered by another
  one, also over its buttons (`tests/window_wheel_target.c`). Windows
  already clamp their offset to the content. Pending: the reusable region
  (14-A).

- Depends on: 14-A.
- Scope: calculate content/viewport limits, clamp y offset and consume wheel
  input only for the topmost eligible region.
- Accept: a short region does not scroll and long content reaches exact ends.
- Verify: test regions with content smaller, equal to and larger than viewport.

## Subtask 14-C — Implement vertical scrollbar interaction

Status: not needed (user decision: no scroll region; see the task's status)

- Depends on: 14-B.
- Scope: derive thumb size/position, drag the thumb and support track clicks.
- Accept: minimum thumb size and offset conversion remain stable at extremes.
- Verify: drag slowly/quickly, resize viewport and click above/below the thumb.
- Review first: `GUI_FileEditor` (`src/_file_editor.h`, task 20-F) already
  drags its vertical and horizontal scrollbars (`EGUI_DocDrag_VBar`/`HBar`),
  while windows and the multiline input only draw theirs. Either build this
  scrollbar from the editor's or move the editor onto this one: in the end
  every scrollbar looks and drags the same (see 16-D).

## Subtask 14-D — Add horizontal scrolling

Status: not needed (user decision: no scroll region; see the task's status)

- Depends on: 14-A, 14-C.
- Scope: mirror the vertical calculations and interaction on the x axis,
  keeping horizontal and vertical offsets independent.
- Accept: either or both bars can appear without obscuring content corners.
- Verify: exercise wide, tall and wide+tall content.

## Subtask 14-E — Support nested scroll clipping and input

Status: not needed (user decision: no scroll region; see the task's status)

- Note: #49 adds `GUI_Temp.window_wheel_child`: a child of the window
  under the mouse that takes the wheel (today only a multiline input whose
  text is taller than it, see [15](../done/15-multiline-wrap.md)) makes the
  window skip it, set before the window reads the wheel. Set it from the
  regions too. Pending: hand the wheel to the parent when the child is at
  its end (today the child keeps it).

- Depends on: 14-B, 14-D.
- Scope: intersect scissor rectangles and route wheel/drag input to the deepest
  hovered region that can move in the requested direction.
- Accept: an exhausted child may hand wheel input to its parent predictably.
- Verify: use an inner region at each edge of an outer scrolling window.
