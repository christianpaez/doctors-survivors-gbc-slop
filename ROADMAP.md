# Doctor Survivors — Feature Roadmap

Design notes for upcoming mechanics, organized by where they live in `src/`.

## 1. Movement & Survival (`player.c`, `hud.c`)
- **Sprint Stamina Bar:** Holding `A` drains a `sprint_energy` bar shown in the bottom HUD (`hud.c`); walking/standing recharges it.
- **Mass Bomb Combo Heal (`weapons.c`, `enemies.c`):** If `enemies_bomb_screen()` kills `5+` enemies in a single `B` blast, heal `+1` HP (up to `PLAYER_MAX_HP`).

## 2. Occasional Power-Up Drops (new `powerups.h/.c` or in `weapons.c`)
Power-ups spawn occasionally on the map (or drop from enemies) and last ~10 seconds:
- **Spread Shot:** Auto-fire shoots a 3-bolt fan instead of a single bolt.
- **Sanitizer Aura (0 sprites):** Every ~15 frames, damage and knock back any enemy within `24px` Manhattan distance of the player.
- **Orbiting Scalpel / Shield (2–3 spare OAM slots `32..39`):** Circle 1–2 sprites around `(player_x, player_y)` using a 16-entry `(dx, dy)` lookup table (toggling `S_FLIPX`/`S_FLIPY` for spin).

## 3. Pacing, Bosses & Progression (`enemies.c`, `hud.c`, `main.c`)
- **Horde Spikes:** Occasionally drop `spawn_interval` for a few seconds to flood the screen, rewarding Mass Bomb timing.
- **Mini-Boss Waves:** Spawn a **Super Virus** (`10 HP`, faster chase, gold palette `OAMF_CGB_PAL5`) at the end of a stage or every 50 kills.
- **Between-Level Upgrades:** After clearing a stage/boss, pause play and show 3 upgrade choices on the Window layer (`D-Pad` + `A`) before starting the next stage.
