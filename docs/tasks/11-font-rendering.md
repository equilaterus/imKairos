# Task 11 — Font rendering

Status: in progress (1/4 done)

The optional gamma (24-A) and FreeType (24-B) moved to low priority task
[24](low-priority/24-font-rendering-optional.md) at the user's request.

Added at the user's request: improve how text is drawn. Today there are two
paths (`_font.h`, `_setup.h`):

- ShareTech uses an stb_truetype atlas of `GUI_FONT_ATLAS_GLYPHS` (128,
  ASCII) packed with 2x oversampling and drawn with `SnapFloat` positions;
  other codepoints draw as `?`;
- the other fonts load through raylib (`GUI_LoadFontLatin1`, printable
  Latin-1 plus €, at a fixed size of 16 and scaled), with the setup's texture
  filter. Unifont and raylib's built-in font are pixel fonts
  (`GUI_FontSetup.pixel_font`, since 11-D): point filter and whole multiples
  of their size.

Since the tabs pull request, at the user's request, the whole GUI uses one
font, `GUI_Setup.font` (Unifont by default); before, windows used raylib's
built-in font (`EGUI_Font_GUI`) and the rest Unifont.

Text is scaled by `GUI_State.scale`, so it blurs or loses detail at sizes far
from the one it was rasterized at.

Why text looks soft (review of December 2026):

- the pixel fonts were stretched with the bilinear filter to sizes that are
  not whole multiples of their pixel size (fixed by 11-D);
- stb_truetype does no hinting: stems do not land on whole pixels, which
  softens small sizes (24-B);
- ShareTech's glyph quads have fractional sizes (2x oversampling) and the
  atlas is scaled instead of rasterized at the drawn size (11-B);
- coverage is blended without gamma correction, so light text on dark
  backgrounds looks thin (24-A).

Discarded: upscalers such as FSR. They rebuild a 3D frame rendered at a lower
resolution; text can be rasterized at its final size for less cost, and their
sharpening adds halos around glyphs. SDF/MSDF fonts stay sharp when zoomed
but are softer than hinted bitmaps at UI sizes (11 to 16 px).

Order: 11-D was done first, before tasks 05 to 10, at the user's request;
then 11-A, 11-B and 11-C. The optional 11-E and 11-F are now 24-A and 24-B.

---

## Subtask 11-A — One glyph source for every font

Status: pending

- Depends on: none.
- Scope: draw and measure every font through one atlas path, covering at
  least printable Latin-1 plus € (as `font_latin1.c` expects), with the same
  fallback glyph for missing codepoints.
- Accept: drawing and measuring a string give the same width in every font;
  existing text tests pass unchanged.
- Verify: `font_latin1.c` and the input tests, plus a test that measures the
  same string through draw and measure.

## Subtask 11-B — Rasterize at the drawn size

Status: pending

- Depends on: 11-A.
- Scope: rebuild the atlas when the effective pixel size changes (scale,
  DPI) instead of scaling the texture, and snap glyph origins to whole
  pixels. Then drop the 2x oversampling: at one texel per pixel it only
  gives glyph quads fractional sizes. (Dropping it while the atlas is still
  scaled, tried in 11-D, makes ShareTech blurrier at scales 1.5 and 2.)
- Accept: text at scale 1, 1.5 and 2 is as sharp as text loaded at that size.
- Verify: compare drawn glyph pixels at each scale against an atlas built at
  that size.

## Subtask 11-C — Kerning and extended coverage

Status: pending

- Depends on: 11-A.
- Scope: apply the font's kerning pairs, and add glyphs on demand for
  codepoints beyond the preloaded set (or a configurable range list).
- Accept: kerned pairs (e.g. `AV`, `To`) are tighter than unkerned ones;
  a codepoint outside Latin-1 that the font has draws its own glyph.
- Verify: tests measure kerned pairs and draw a Greek or Cyrillic string.

## Subtask 11-D — Pixel fonts at whole multiples

Status: done (#71, `tests/font_sharp.c`)

- Depends on: none (done first, at the user's request).
- Scope: Unifont and raylib's built-in font are pixel fonts: they draw with
  the point filter, at the nearest whole multiple of their size (at least
  1x), and measure at that same size. Vector fonts (ShareTech) do not change.
- Accept: at GUI scale 1.5 Unifont draws at 32 px and at 1.25 at 16 px
  (raylib's font, 10 px at 2x, at 30 px); drawn white on black, their pixels
  are only black or white; scale 1 does not change.
- Verify: `tests/font_sharp.c`, plus the existing text tests.
