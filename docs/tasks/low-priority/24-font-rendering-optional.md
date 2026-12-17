# Task 24 — Optional font rendering

Status: pending (low priority: optional)

Moved from task 11 (they were 11-E and 11-F) at the user's request, so that
task 11 can close. See [task 11](../11-font-rendering.md) for why text looks
soft.

---

## Subtask 24-A — Gamma-correct text coverage

Status: pending (low priority: optional)

- Depends on: 11-A.
- Scope: apply a gamma or contrast curve to glyph coverage when the atlas is
  built (or blend in linear space), so light text on dark backgrounds keeps
  its weight. Configurable per font, off for pixel fonts.
- Accept: a light glyph's stem on a dark background is as wide and as
  bright as the same glyph's dark stem on a light background.
- Verify: a test that draws a stem both ways and compares its pixels.

## Subtask 24-B — Hinted rasterizer (FreeType)

Status: pending (low priority: optional, only if 11-B is not sharp enough)

- Depends on: 11-B.
- Scope: an optional build flag that fills the same atlas with FreeType
  (light autohinting, stem darkening) instead of stb_truetype; stb_truetype
  stays the default and the only required dependency. Document the
  dependency and its license (FTL or GPLv2) in `docs/dependencies.md`.
- Accept: with the flag, the stems of `H`, `l` and `m` at 12 and 16 px land
  on whole pixels; without it, nothing changes.
- Verify: a test built with the flag that checks those stems' pixels.
