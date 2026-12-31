#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include "powerups.h"
#include "player.h"
#include "enemies.h"
#include "weapons.h"
#include "assets.h"
#include "sfx.h"

/* Uses OAM slot 39 when no bomb spark is active */
#define POWERUP_OAM_SLOT 39

uint8_t  powerup_active_type;
uint16_t powerup_timer;

static uint8_t  drop_active;
static uint8_t  drop_type;
static int16_t  drop_x;
static int16_t  drop_y;
static uint8_t  aura_tick;
static uint8_t  drop_rng;

void powerups_init(void) {
    powerup_active_type = POWERUP_NONE;
    powerup_timer = 0;
    drop_active = 0;
    drop_type = POWERUP_NONE;
    aura_tick = 0;
    drop_rng = 0x37;
    move_sprite(POWERUP_OAM_SLOT, 0, 0);
}

void powerups_try_spawn(int16_t wx, int16_t wy) {
    if (drop_active) {
        return;
    }
    drop_rng = (uint8_t)((drop_rng * 5u) + 17u);
    /* ~25% drop chance when an enemy dies */
    if ((drop_rng & 0x03u) != 0u) {
        return;
    }
    drop_active = 1;
    drop_x = wx;
    drop_y = wy;
    drop_type = (uint8_t)(1u + (drop_rng % 3u)); /* 1=Spread, 2=Aura, 3=Orbit */
}

void powerups_update(int16_t cam_x, int16_t cam_y) {
    (void)cam_x;
    (void)cam_y;

    if (powerup_timer > 0) {
        powerup_timer--;
        if (powerup_timer == 0) {
            powerup_active_type = POWERUP_NONE;
        }
    }

    /* Sanitizer Aura: 0-sprite 24px damage ring every 15 frames */
    if (powerup_active_type == POWERUP_AURA) {
        aura_tick++;
        if (aura_tick >= 15u) {
            uint8_t i;
            aura_tick = 0;
            for (i = 0; i < MAX_ENEMIES; i++) {
                int16_t dx, dy;
                uint16_t dist;
                if (!enemy_active[i]) {
                    continue;
                }
                dx = (int16_t)((enemy_x[i] - player_x) >> 4);
                dy = (int16_t)((enemy_y[i] - player_y) >> 4);
                dist = (uint16_t)((dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy));
                if (dist < 26u) {
                    enemies_damage(i, 1, player_x, player_y);
                }
            }
        }
    }

    /* Pickup check */
    if (drop_active) {
        int16_t dx = (int16_t)((drop_x - player_x) >> 4);
        int16_t dy = (int16_t)((drop_y - player_y) >> 4);
        if (dx >= -10 && dx <= 10 && dy >= -12 && dy <= 12) {
            powerup_active_type = drop_type;
            powerup_timer = POWERUP_DURATION;
            drop_active = 0;
            sfx_bomb_ready();
        }
    }
}

void powerups_render(int16_t cam_x, int16_t cam_y) {
    if (!drop_active || flash_timer > 0) {
        move_sprite(POWERUP_OAM_SLOT, 0, 0);
        return;
    }
    int16_t sx = (int16_t)(drop_x >> 4) - cam_x;
    int16_t sy = (int16_t)(drop_y >> 4) - cam_y;
    if (sx < -8 || sx > 168 || sy < -16 || sy > 136) {
        move_sprite(POWERUP_OAM_SLOT, 0, 0);
        return;
    }
    set_sprite_tile(POWERUP_OAM_SLOT, TILE_SPARK);
    set_sprite_prop(POWERUP_OAM_SLOT, (drop_type == POWERUP_SPREAD) ? OAMF_CGB_PAL4 : OAMF_CGB_PAL5);
    move_sprite(POWERUP_OAM_SLOT, (uint8_t)(sx + 4), (uint8_t)(sy + 8));
}
