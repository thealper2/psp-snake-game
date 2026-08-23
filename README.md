# PSP Snake

A modern take on classic Snake for the Sony PSP, written in C against the
PSPSDK. It builds to a standard `EBOOT.PBP` that runs on real hardware and in
the PPSSPP emulator.

The game renders through the PSP's GE (`libpspgu`) at a steady 60 FPS, while the
snake advances on a fixed grid step derived from the difficulty — so movement
speed is independent of frame rate, and the renderer interpolates between grid
positions for smooth motion.

| | |
|---|---|
| ![Main menu](docs/screenshots/menu.png) | ![Wrap mode](docs/screenshots/gameplay.png) |
| Main menu | Wrap mode |
| ![Time Attack](docs/screenshots/timeattack.png) | ![Game over](docs/screenshots/gameover.png) |
| Time Attack | Game over |
| ![Settings](docs/screenshots/settings.png) | ![High scores](docs/screenshots/highscores.png) |
| Settings | High scores |

---

## Features

**Gameplay**

- Three game modes: **Classic** (lethal walls), **Wrap** (edges wrap around) and
  **Time Attack** (90 seconds to score as much as possible)
- Four difficulties — Easy, Normal, Hard, Insane — controlling starting speed,
  the rate of acceleration and the speed ceiling
- The snake accelerates as it eats, down to a per-difficulty floor
- Four food types: **Food** (+10), **Bonus** (+50), **Speed** (temporary boost)
  and **Multiplier** (temporary 2x score). Specials appear on a random timer and
  expire if left alone
- Reverse-into-yourself moves are rejected, including the "two fast turns in one
  step" case that would otherwise fold the snake into its own neck

**Presentation**

- Dark, neon-accented UI designed for the 480x272 panel
- Four themes: Neon, Classic, Monochrome, Retro Green — switchable live
- Interpolated snake movement, particle bursts, screen shake, food pulsing and
  a glow pass built from rounded additive layers
- Animated menu backdrop with a drifting grid and a roaming snake motif
- Antialiased bitmap text from a font atlas compiled into the binary

**Structure**

- Splash → main menu → mode select → play → pause → game over, driven by an
  explicit state machine
- Pause menu with Resume / Restart / Settings / Quit to Menu
- Top 10 high score table, persisted with a magic number, version and checksum
- Settings (difficulty, volumes, control mode, theme, grid) persisted to disk
- Synthesised sound effects, with optional WAV files to replace them

---

## Requirements

| | |
|---|---|
| Toolchain | [pspdev](https://github.com/pspdev/pspdev) (psp-gcc + PSPSDK) |
| Build | GNU `make` |
| Emulator | [PPSSPP](https://www.ppsspp.org/) 1.15 or newer |
| Optional | PowerShell + Windows, to regenerate the font atlas and icon |

The font atlas (`src/font_data.h`) and the icon (`assets/images/ICON0.PNG`) are
committed, so a normal build needs only the toolchain and `make`. Both are
generated from DejaVu Sans Mono; if you regenerate them with a different font,
read the note in [THIRD-PARTY.md](THIRD-PARTY.md) first.

### Installing the toolchain

The prebuilt releases are the quickest route. Pick the archive matching your
platform from <https://github.com/pspdev/pspdev/releases>:

```bash
curl -L -o pspdev.tar.gz https://github.com/pspdev/pspdev/releases/latest/download/pspdev-ubuntu-latest-x86_64.tar.gz
tar -xzf pspdev.tar.gz -C "$HOME"
export PSPDEV="$HOME/pspdev"
export PATH="$PSPDEV/bin:$PATH"
```

Verify it:

```bash
psp-config --pspsdk-path
```

Add the two `export` lines to your shell profile to make them permanent.

### Windows

The toolchain is not native to Windows; build inside **WSL**. Install a distro
(Ubuntu is fine), install the toolchain there as above, then use the wrapper in
this repo, which puts the toolchain on `PATH` and runs `make` for you:

```bash
wsl -d Ubuntu -- bash tools/wsl-make.sh
```

Any `make` target can be appended, e.g. `bash tools/wsl-make.sh clean`.

---

## Building

From the project root:

```bash
make
```

This compiles every `.c` under `src/` into `build/`, links `PSPSnake.elf`, and
packs `EBOOT.PBP` with `PARAM.SFO` and the icon.

`make help` lists everything:

| Target | Effect |
|---|---|
| `make` | Build `EBOOT.PBP` (default) |
| `make rebuild` | Clean, then build |
| `make package` | Stage `dist/PSP/GAME/PSPSNAKE/EBOOT.PBP` |
| `make run` | Build and launch in PPSSPP (auto-detected) |
| `make install-emu` | Install into PPSSPP's memory stick (auto-detected) |
| `make install PSP_DRIVE=<path>` | Copy onto a real PSP memory stick |
| `make clean` | Remove build output — **keeps** save files |
| `make clean-saves` | Remove high scores and settings |
| `make distclean` | `clean` + `clean-saves`, back to a pristine tree |
| `make info` | Show the resolved build configuration |
| `make size` | Section sizes and RAM totals of the built ELF |
| `make doctor` | Check the toolchain and report what is missing |
| `make help` | List all targets |

Options and overrides:

| Variable | Effect |
|---|---|
| `V=1` | Show full command lines instead of the short `CC` lines |
| `NO_COLOR=1` | Plain output, no ANSI colour |
| `PPSSPP=<exe>` | Emulator path, if auto-detection picks the wrong one |
| `PPSSPP_MEMSTICK=<dir>` | PPSSPP's `PSP` folder, if auto-detection fails |
| `PSP_DRIVE=<dir>` | Memory stick root for `make install` |

`clean` deliberately leaves `snake_scores.dat` and `snake_config.dat` alone —
those are player data, and losing a high score table to a routine rebuild would
be a nasty surprise. Use `distclean` when you want a genuinely empty tree.

If the toolchain is not on `PATH`, every build target fails with a short
explanation instead of a confusing include error; `make doctor` then tells you
exactly what is missing.

---

## Running in PPSSPP

**Either** load the standalone file directly. `make run` finds PPSSPP in the
usual install locations and launches it:

```bash
make run
```

**or** install it into PPSSPP's memory stick so it shows up in the games list:

```bash
make install-emu
```

Both auto-detect. If they pick the wrong thing, say so explicitly:

```bash
make run PPSSPP="/mnt/c/Program Files/PPSSPP/PPSSPPWindows64.exe"
```

> **Do not** point PPSSPP at `dist/PSP/GAME/PSPSNAKE/EBOOT.PBP`. When a PBP sits
> inside a `PSP/GAME` tree, PPSSPP resolves `ms0:` to its *own configured* memory
> stick rather than to that folder, and reports
> `Could not find executable ms0:/PSP/GAME/PSPSNAKE/EBOOT.PBP`. The `dist/` tree
> exists for copying to hardware, not for loading in place.

PPSSPP's memory stick location is shown under Settings → System → "Memory Stick
folder"; on Windows it defaults to `Documents\PPSSPP\PSP`.

## Running on a real PSP

The PSP must be able to run homebrew (custom firmware). Then:

```bash
make install PSP_DRIVE=/mnt/e      # e: is the memory stick
```

or copy `EBOOT.PBP` manually so the layout is:

```
ms0:/PSP/GAME/PSPSNAKE/EBOOT.PBP
```

The game appears under Game → Memory Stick in the XMB.

---

## Controls

| Button | In menus | In game |
|---|---|---|
| D-Pad / Analog stick | Move selection, change values | Steer the snake |
| **Cross (X)** | Select / confirm | — |
| **Circle (O)** | Back | — |
| **Start** | — | Pause |
| **Select** | — | reserved |

On the game over screen, **X** replays and **O** returns to the main menu.

The analog stick uses a dead zone plus a dominance margin between the axes, so a
stick resting near a diagonal never produces a stream of alternating turns. Which
inputs steer is configurable in Settings → Control Mode (D-Pad + Stick, D-Pad
only, or Stick only).

---

## Project structure

```
PSPSnake/
├── Makefile                 PSPSDK build, packaging and install targets
├── README.md
├── src/
│   ├── main.c               Entry point, exit callback thread
│   ├── app.c/.h             State machine, timing, main loop
│   ├── game.c/.h            Gameplay simulation and play-field rendering
│   ├── snake.c/.h           Body storage, grid movement, growth, collisions
│   ├── food.c/.h            Spawning, food type table, lifetimes
│   ├── input.c/.h           Controller sampling, edge detection, analog handling
│   ├── graphics.c/.h        GU setup and 2D primitives
│   ├── font.c/.h            Text rendering from the glyph atlas
│   ├── font_data.h          Generated glyph atlas (see tools/gen_font.ps1)
│   ├── menu.c/.h            Main menu, mode select, settings, high scores
│   ├── overlay.c/.h         Splash, pause and game over screens
│   ├── ui.c/.h              Shared widgets: panels, rows, titles, hint bar
│   ├── theme.c/.h           Colour palettes
│   ├── particles.c/.h       Fixed-size particle pool
│   ├── score.c/.h           High score table, load/save, validation
│   ├── settings.c/.h        User settings, load/save, validation
│   ├── storage.c/.h         Save path resolution relative to the EBOOT
│   ├── audio.c/.h           Mixer, synthesised effects, optional WAV loading
│   ├── config.h             All tunable constants
│   └── types.h / types.c    Shared enums, direction table, name strings
├── assets/
│   ├── images/ICON0.PNG     EBOOT icon
│   ├── sounds/              Optional WAV overrides (see its README)
│   └── fonts/               Font source notes
├── docs/screenshots/        Screenshots used by this README
├── tools/
│   ├── wsl-make.sh          Runs make inside WSL with the toolchain on PATH
│   ├── gen_font.ps1         Regenerates src/font_data.h
│   ├── gen_icon.ps1         Regenerates assets/images/ICON0.PNG
│   ├── ppsspp-shot.ps1      Launches PPSSPP, sends input, captures the screen
│   └── zoom.ps1             Magnifies a region of a screenshot
└── build/                   Object files (generated)
```

### How the pieces fit

`main.c` sets up the exit callback thread PSP homebrew requires and calls into
`app.c`, which owns every subsystem and the single `GameState`. Each frame it
computes a delta time from `sceRtcGetCurrentTick`, updates the active state, and
renders it.

Screens never change state themselves — they return an action (`MENU_ACTION_*`,
`PAUSE_ACTION_*`, `GAMEOVER_ACTION_*`) and `app.c` decides what it means. That
keeps all the flow in one place and makes new screens cheap to add.

`game.c` owns the simulation. It accumulates delta time and consumes whole grid
steps, so a long frame never teleports the snake, and the renderer interpolates
between `snake.previous[]` and `snake.segments[]` for the in-between frames.

### Design notes

- **No allocation in the game loop.** Every container is fixed size. Vertices are
  taken from the display list with `sceGuGetMemory()` each frame.
- **Data-driven tables.** Food types (`kFoodTypes`), difficulty pacing
  (`kTuning`) and palettes (`kThemes`) are tables — adding a new food type or
  theme means adding a row, not editing logic.
- **No runtime asset dependency.** The font atlas is compiled in and sound
  effects are synthesised, so the game runs correctly from a bare `EBOOT.PBP`.
- **Corruption-tolerant saves.** A missing, truncated, wrong-version or
  checksum-mismatched save falls back to defaults rather than failing; every
  loaded field is range-checked before use.

---

## Saved data

Two files are written next to the `EBOOT.PBP` (the directory is derived from
`argv[0]` at start-up):

| File | Contents |
|---|---|
| `snake_scores.dat` | Top 10 scores with name, mode and difficulty |
| `snake_config.dat` | Difficulty, mode, theme, volumes, control mode, grid |

Both start with a magic number and a version; the score file also carries a
checksum. Deleting either file resets that part of the game to defaults.

---

## Replacing the placeholder sounds

Sound effects are synthesised at runtime, so the game ships with working audio
and no binary assets. To use real audio instead, drop 16-bit PCM WAV files into
a `sounds/` directory next to the `EBOOT.PBP` — see
[`assets/sounds/README.md`](assets/sounds/README.md) for the file names. Any file
that is present replaces the corresponding synthesised effect; anything missing
or in an unsupported format keeps the placeholder.

---

## Development tools

`tools/ppsspp-shot.ps1` (Windows) launches PPSSPP with the built EBOOT, sends a
scripted sequence of PSP button presses, and captures the emulator window — which
is how the screens in this README were checked:

```powershell
powershell -File tools/ppsspp-shot.ps1 -Out shot.png -BootSeconds 14 `
    -Keys DOWN,CROSS,RIGHT,DOWN,DOWN,CROSS
```

Buttons are `CROSS`, `CIRCLE`, `SQUARE`, `TRIANGLE`, `START`, `SELECT`, `UP`,
`DOWN`, `LEFT`, `RIGHT`; `NAME:ms` holds a button, and `WAIT:ms` pauses without
input. `-ResetSaves` deletes the save files first for a deterministic run.

The script refuses to capture unless PPSSPP is verifiably the foreground window,
so it can never grab unrelated windows.

---

## Future improvements

- Achievements and per-mode statistics
- On-screen keyboard (`psputility` OSK) for entering a player name
- Obstacle layouts and a boss mode
- Local and ad-hoc multiplayer
- Richer particle effects and additional themes
- Streaming background music
- Swizzled textures and a VRAM-resident font atlas for extra headroom

---

## License

MIT — see [LICENSE](LICENSE).

Third-party components and the notices they require are listed in
[THIRD-PARTY.md](THIRD-PARTY.md). In short:

- **PSPSDK** (BSD 3-Clause) is statically linked into `EBOOT.PBP`. Its licence
  requires the notice to accompany binary distributions, so ship
  `THIRD-PARTY.md` next to the `EBOOT.PBP` in any release.
- **Font glyphs** are rasterised from DejaVu Sans Mono (Bitstream Vera licence,
  which permits redistributing rendered output). No font file is redistributed.
- **No audio assets exist** — every sound effect is synthesised at runtime.

"PSP" and "PlayStation Portable" are trademarks of Sony Interactive
Entertainment Inc. This is unofficial homebrew and is not affiliated with or
endorsed by Sony.
