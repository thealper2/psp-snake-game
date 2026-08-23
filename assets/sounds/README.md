# Sound assets

The game synthesises every sound effect at runtime (see `src/audio.c`), so it
ships with working audio and no binary assets. These files are **optional
overrides**: if one is present at start-up it replaces the synthesised effect,
and anything missing or unreadable keeps the placeholder.

## Where the files go

`Audio_Init()` looks for a `sounds/` directory next to the running `EBOOT.PBP`:

```
ms0:/PSP/GAME/PSPSNAKE/
├── EBOOT.PBP
└── sounds/
    ├── eat.wav
    └── ...
```

The files in this directory are **not** packed into the EBOOT — copy them
alongside it when installing.

## File names

| File | Played when |
|---|---|
| `menu_move.wav`   | Menu selection moves |
| `menu_select.wav` | Menu item confirmed |
| `menu_back.wav`   | Backing out of a screen |
| `eat.wav`         | Normal food eaten |
| `bonus.wav`       | Special food eaten |
| `pause.wav`       | Game paused |
| `game_over.wav`   | Run ends |
| `high_score.wav`  | A new high score is revealed |

## Format

The loader is deliberately strict; anything else falls back to the placeholder.

- RIFF/WAVE container
- **16-bit signed PCM** (uncompressed, format tag 1)
- Mono or stereo — mono is duplicated to both channels
- Any sample rate; clips are resampled to the PSP's 44100 Hz output by stepping
  through them at the rate ratio, so recording at 44100 Hz avoids any resampling
- All loaded clips share a 512 KB pool. Once it is full, later files are skipped
  and keep their synthesised versions, so prefer short effects

Keep effects under about half a second. They are mixed into a shared voice pool
(6 voices) with headroom applied, so several can overlap without clipping.

## Music

`musicVolume` exists in the settings and is stored, but no music track is played
yet — background music is listed under Future Improvements in the main README.
