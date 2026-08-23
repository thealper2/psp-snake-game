# Font assets

The game does not load a font at runtime. `src/font_data.h` contains a
pre-rendered **8-bit alpha atlas** for ASCII 32..127, compiled into the binary
and expanded into a single RGBA texture at start-up (`src/font.c`). Text is then
drawn as colour-modulated sprites, one batched draw call per string.

This keeps the game working from a bare `EBOOT.PBP` with no asset directory.

## Current atlas

| | |
|---|---|
| Source font | Consolas Bold |
| Cell size | 12 x 16 px |
| Layout | 16 columns x 6 rows, row-major from ASCII 32 |
| Atlas size | 192 x 96, uploaded into a 256 x 128 texture |

Because the font is monospaced, glyph advance is simply the cell width, which is
what `Font_TextWidth()` assumes.

## Regenerating

```powershell
powershell -ExecutionPolicy Bypass -File tools/gen_font.ps1
```

Options: `-FontName`, `-CellW`, `-CellH`, `-FontPx`. The script writes
`src/font_data.h` and a preview PNG so the glyphs can be eyeballed before
committing.

Any monospaced font installed on the system works. If you change the cell size,
check that the atlas still fits the 256 x 128 texture — `src/font.c` has a
`#error` guard that will fail the build if it does not.

## Sizing text

Prefer whole-number scales (`1.0`, `2.0`). The atlas is magnified with linear
filtering, so fractional scales look soft at PSP resolution. At scale 1.0 the
480 px screen fits exactly 40 characters — single-line strings are kept under
that so nothing clips at the edges.
