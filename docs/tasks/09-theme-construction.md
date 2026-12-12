# Task 09 — Theme construction

Status: pending

Added at the user's request: improve how themes are built, before adding new
themes (task [10](10-themes.md)). Today a theme is fixed at compile time:

- `EGUI_ThemeColor` is a closed enum (Gray, Red, Green, Abstractica,
  Purple, Orange, Blue) and
  `GUI_Theme.colors` an array of `EGUI_ThemeColor_Count` palettes
  (`__core.h`).
- `GUI_LoadThemeColorsDefault` is a `switch` guarded by
  `StaticAssert(EGUI_ThemeColor_Count == 7, ...)` (`_setup.h`); a palette is
  six colors written by hand (`GUI_MakeThemeColors`)
  from the ImKairos art; `GUI_GenerateThemeColors` (one hue) is still public
  but no built-in palette uses it. Slot roles: [`docs/themes.md`](../themes.md).
- `GUI_Theme` holds only `bg_alpha` and `color_change`; borders, sizes and the
  font of each role come from the font setup, and controls pick colors by
  slot (`bg_color_0..3`, `tx_color_0..1`) with ad hoc brightness changes.

---

## Subtask 09-A — Name the color roles of a palette

Status: pending

- Depends on: none.
- Scope: document what each of the six palette slots is used for (border
  light/dark, panel, control, focus, text, dim text) as drawn today, and
  name them in comments or role helpers without changing any color.
- Accept: every draw call that reads a palette slot matches one named role.
- Verify: screenshots of the smoke demo are identical before and after.

## Subtask 09-B — Build palettes from a small description

Status: pending

- Depends on: 09-A.
- Scope: one function that builds a full palette from a few inputs (base
  hue or colors, light/dark, contrast), replacing the hand-written `switch`
  as the way to add a palette. The existing seven palettes are rebuilt through
  it with the same colors.
- Accept: adding a palette is one description, no `StaticAssert` to update.
- Verify: the seven existing palettes compare equal, color by color.

## Subtask 09-C — Register themes at runtime

Status: pending

- Depends on: 09-B.
- Scope: an application can add its own palettes and switch the active
  theme while running (setup data, not a new enum value), keeping
  `EGUI_ThemeColor` working for existing callers.
- Accept: a theme registered by the application draws every control and
  window; switching themes takes effect on the next frame.
- Verify: a test registers a palette, draws a button with it and switches
  back.

## Subtask 09-D — Theme style values beyond colors

Status: pending

- Depends on: 09-B.
- Scope: move into the theme the style values a theme needs to change the
  look (border width, corner style, shadow, title bar height, hover and
  press changes), with today's values as defaults.
- Accept: the default theme draws exactly as before.
- Verify: screenshot comparison of the smoke demo.
