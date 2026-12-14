# Task 10 — Modern dark and retro themes

Status: pending

Added at the user's request: two complete themes built with task
[09](09-theme-construction.md). The current palettes (Gray, Red, Green,
Abstractica) stay as they are. Pastel (Purple, Orange, Sky) and Kairos
palettes (from the ImKairos art) were added at the user's request before task
09 (see [`docs/themes.md`](../themes.md)).

---

## Subtask 10-A — Add a modern dark theme

Status: pending

- Depends on: 09-C, 09-D.
- Scope: a dark theme with flat surfaces, thin borders, a single accent
  color for focus and selection, and readable text contrast.
- Accept: every control, window, overlay and cursor of the smoke demo is
  readable; text contrast is at least 4.5:1 against its background.
- Verify: screenshots of the smoke demo; a test checks the contrast of the
  text roles.

## Subtask 10-B — Add a retro theme

Status: pending

- Depends on: 09-C, 09-D.
- Scope: a retro theme with raised and sunken bevels and a limited palette,
  in the spirit of the current beveled look, using Broky's default art.
- Accept: the same coverage and contrast as 10-A.
- Verify: screenshots of the smoke demo.

## Subtask 10-C — Switch themes in the demo

Status: pending

- Depends on: 10-A, 10-B.
- Scope: a dropdown in the smoke demo switches between the existing palettes
  and the new themes while it runs.
- Accept: switching never leaves a control drawn with the old theme.
- Verify: switch through every theme with windows and a dropdown open.
