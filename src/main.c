#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include "assets.h"
#include "input.h"
#include "player.h"
#include "enemies.h"
#include "weapons.h"
#include "map.h"
#include "hud.h"
#include "sfx.h"
#include "powerups.h"

/*
 * Doctor Survivors (GBDK-2020)
 * Modular 60 FPS GBC survivor prototype:
 *   - 20 simultaneous enemies (Viruses & Slimes) with OAM flicker rotation
 *   - 10 auto-aimed medical bolt projectiles
 *   - Mass Bomb on B with flash, shake, radial sparks & cooldown
 *   - Occasional power-ups: Spread Shot, Sanitizer Aura, Orbiting Scalpel
 *
 * Controls:
 *   D-Pad  : Move (8-way, normalized diagonals)
 *   A      : Hold to sprint (1.5x speed)
 *   B      : Detonate Mass Bomb (clears on-screen enemies)
 *   Select : Swap skin (Classic Doctor / Plague Doctor)
 *   Start  : Pause / Retry on Game Over
 */

#define STATE_PLAY     0
#define STATE_PAUSE    1
#define STATE_GAMEOVER 2
#define STATE_LEVELUP  3

uint8_t levelup_choice = 0;
uint8_t current_fps = 60;
static uint8_t game_state;
static uint8_t is_cgb;

static void reset_game(void) {
    player_reset();
    enemies_init();
    weapons_init();
    powerups_init();
    game_state = STATE_PLAY;
    if (is_cgb) {
        set_bkg_palette(0, 4, bg_palettes);
    }
}

void main(void) {
    uint8_t prev_flash = 0;
    uint8_t fps_frames = 0;
    uint16_t fps_last_tick = sys_time;

    is_cgb = (_cpu == CGB_TYPE) ? 1 : 0;
    if (is_cgb) {
        cpu_fast();
    }

    DISPLAY_OFF;

    set_sprite_data(0, SPRITE_TILE_COUNT, doctor_sprite_tiles);
    set_bkg_data(0, BG_TILE_COUNT, arena_bg_tiles);
    set_bkg_data(FONT_TILE_BASE, FONT_TILE_COUNT, hud_font_tiles);

    if (is_cgb) {
        set_sprite_palette(0, 6, sprite_palettes);
        set_bkg_palette(0, 4, bg_palettes);
    } else {
        BGP_REG = 0xE4;
        OBP0_REG = 0xE4;
        OBP1_REG = 0xE4;
    }

    SPRITES_8x16;

    input_init();
    sfx_init();
    player_init();
    map_init(is_cgb);
    hud_init(is_cgb);
    reset_game();

    SHOW_BKG;
    SHOW_SPRITES;
    SHOW_WIN;
    DISPLAY_ON;

    while (1) {
        int16_t cam_x;
        int16_t cam_y;
        int8_t  shake_x = 0;
        int8_t  shake_y = 0;

        vsync();

        fps_frames++;
        if ((uint16_t)(sys_time - fps_last_tick) >= 60u) {
            current_fps = (fps_frames > 60u) ? 60u : fps_frames;
            fps_frames = 0;
            fps_last_tick = sys_time;
        }

        /* Commit background palette flash at very start of VBlank (before row 0) */
        if (is_cgb) {
            if (flash_timer > 0 && prev_flash == 0) {
                set_bkg_palette(0, 4, flash_palettes);
            } else if (flash_timer == 0 && prev_flash > 0) {
                set_bkg_palette(0, 4, bg_palettes);
            }
            prev_flash = flash_timer;
        }

        input_update();

        if (game_state == STATE_PLAY) {
            if (input_pressed & J_START) {
                game_state = STATE_PAUSE;
            } else {
                player_update(input_held, input_pressed);

                cam_x = (int16_t)(player_px() - PLAYER_SCREEN_X);
                cam_y = (int16_t)(player_py() - PLAYER_SCREEN_Y);

                if (input_pressed & J_B) {
                    weapons_try_bomb(cam_x, cam_y);
                }

                enemies_update(cam_x, cam_y);
                weapons_update();
                powerups_update(cam_x, cam_y);

                if (player_hp <= 0) {
                    game_state = STATE_GAMEOVER;
                } else if (stage_cleared) {
                    levelup_choice = 0;
                    game_state = STATE_LEVELUP;
                    sfx_bomb_ready();
                }
            }
        } else if (game_state == STATE_PAUSE) {
            if (input_pressed & J_START) {
                game_state = STATE_PLAY;
            }
        } else if (game_state == STATE_LEVELUP) {
            if (input_pressed & J_LEFT) {
                levelup_choice = (uint8_t)((levelup_choice + 2u) % 3u);
            }
            if (input_pressed & J_RIGHT) {
                levelup_choice = (uint8_t)((levelup_choice + 1u) % 3u);
            }
            if (input_pressed & J_A) {
                if (levelup_choice == 2u) {
                    player_hp = PLAYER_MAX_HP;
                } else if (levelup_choice == 1u) {
                    bomb_cooldown = 0;
                } else {
                    player_stamina = PLAYER_MAX_STAMINA;
                }
                enemies_next_stage();
                game_state = STATE_PLAY;
                sfx_shoot();
            }
        } else {
            if (input_pressed & J_START) {
                reset_game();
            }
        }

        /* Compute camera + optional bomb screen shake */
        cam_x = (int16_t)(player_px() - PLAYER_SCREEN_X);
        cam_y = (int16_t)(player_py() - PLAYER_SCREEN_Y);
        if (screen_shake > 0) {
            shake_x = (screen_shake & 1u) ? 2 : -2;
            shake_y = (screen_shake & 2u) ? 2 : -2;
        }

        /* Render everything cleanly */
        map_scroll_to((int16_t)(cam_x + shake_x), (int16_t)(cam_y + shake_y));
        player_render();
        enemies_render(cam_x, cam_y);
        weapons_render(cam_x, cam_y);
        powerups_render(cam_x, cam_y);
        hud_update(game_state);
    }
}
