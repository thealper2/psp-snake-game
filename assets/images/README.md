# Image assets

## ICON0.PNG

The 144x80 icon the PSP XMB and PPSSPP show for the game. It is packed into
`EBOOT.PBP` by the Makefile (`PSP_EBOOT_ICON`), so it must exist at build time.

Regenerate it with:

```powershell
powershell -ExecutionPolicy Bypass -File tools/gen_icon.ps1
```

Replacing it with your own artwork is fine — keep it 144x80 PNG.

## Optional PBP slots

The PSP PBP format has further optional images the Makefile can pack. To use
them, add the matching variable to the `Makefile` and drop the file here:

| Variable | File | Size | Purpose |
|---|---|---|---|
| `PSP_EBOOT_ICON1` | `ICON1.PMF` | - | Animated icon |
| `PSP_EBOOT_PIC0`  | `PIC0.PNG`  | 310x180 | Overlay shown beside the icon |
| `PSP_EBOOT_PIC1`  | `PIC1.PNG`  | 480x272 | Full-screen background |
| `PSP_EBOOT_SND0`  | `SND0.AT3`  | - | Sound played on the XMB entry |

## In-game graphics

The game draws everything procedurally through `libpspgu` (see
`src/graphics.c`), so no sprite sheets are needed. Text comes from a glyph atlas
compiled into the binary — see `assets/fonts/README.md`.
