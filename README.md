# Doctor Survivors (GBC / GBDK-2020)

A modular 60 FPS *Vampire Survivors*-style prototype built for Game Boy Color with **GBDK-2020**.
Every system lives in its own small `.h`/`.c` file so it is easy to read, tweak, and take over.

## Controls
- **D-Pad:** Move (8-way scrolling, normalized diagonals)
- **A (hold):** Sprint (`1.5×` speed)
- **B (tap):** **Mass Bomb** — flashes the screen, shakes the camera, spawns 8 radial sparks, and wipes all on-screen enemies (`5s` cooldown)
- **Select:** Toggle skin (`DOC` Classic Doctor ↔ `PLG` Plague Doctor)
- **Start:** Pause / retry on Game Over

## Sprite Budget (`40` Hardware OAM Slots, `8×16` mode)
| Slots | Count | Owner |
|---|---|---|
| `0..1` | 2 | Player (`16×16` hero) |
| `2..11` | 10 | Auto-aimed bolt projectiles (`weapons.c`) |
| `12..31` | 20 | Enemies: Bats & Skeletons (`enemies.c`, rotated each frame for scanline fairness) |
| `32..39` | 8 | Mass Bomb radial spark burst (`weapons.c`) |
| Window | 0 | Bottom HUD bar (`hud.c`) |

## Project Layout
```text
survivors-gbc/
├── Makefile          # One-command build -> build/doctor_survivors.gbc
├── gen_assets.py     # ASCII pixel art -> src/assets.h & src/assets.c
└── src/
    ├── main.c        # Boot, hardware setup & 60 FPS state loop
    ├── input.h/.c    # joypad() held & edge-triggered pressed masks
    ├── player.h/.c   # Q12.4 movement, sprint, HP, i-frames, hero sprite
    ├── enemies.h/.c  # SoA pool (20 enemies), spawner, chase AI, bomb wipe
    ├── weapons.h/.c  # Auto-aim bolt (10 slots) & Mass Bomb VFX/cooldown
    ├── map.h/.c      # Infinite wrapping gothic grass & cobblestone arena
    ├── hud.h/.c      # Bottom Window bar (HP, bomb status, kills, skin)
    ├── sfx.h/.c      # Register-based Game Boy sound effects
    └── assets.h/.c   # Generated 2bpp tiles, font & CGB palettes
```

## Build
```bash
make        # generates assets if needed and builds build/doctor_survivors.gbc
make clean  # removes build/
```
