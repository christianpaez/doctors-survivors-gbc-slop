#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include "weapons.h"
#include "enemies.h"
#include "player.h"
#include "assets.h"
#include "sfx.h"
#include "powerups.h"

static uint8_t proj_active[MAX_PROJECTILES];
static int16_t proj_x[MAX_PROJECTILES];
static int16_t proj_y[MAX_PROJECTILES];
static int8_t  proj_vx[MAX_PROJECTILES];
static int8_t  proj_vy[MAX_PROJECTILES];
static uint8_t proj_life[MAX_PROJECTILES];

static uint8_t fire_timer;
static uint8_t orbit_step;

/* 16-step circle (~22px radius) for Orbiting Scalpel power-up */
static const int8_t orbit_dx[16] = { 22, 20, 16,  8,  0, -8, -16, -20, -22, -20, -16, -8,  0,  8, 16, 20 };
static const int8_t orbit_dy[16] = {  0,  8, 16, 20, 22, 20,  16,   8,   0,  -8, -16, -20, -22, -20, -16, -8 };

uint16_t bomb_cooldown;
uint8_t  screen_shake;
uint8_t  flash_timer;
static uint8_t spark_timer;
static int16_t bomb_cx;
static int16_t bomb_cy;

/* 8 radial unit vectors for bomb burst sparks (scaled ~1 px/step) */
static const int8_t spark_dx[BOMB_SPARK_COUNT] = {  4,  3,  0, -3, -4, -3,  0,  3 };
static const int8_t spark_dy[BOMB_SPARK_COUNT] = {  0,  3,  4,  3,  0, -3, -4, -3 };

void weapons_init(void) {
    uint8_t i;
    for (i = 0; i < MAX_PROJECTILES; i++) {
        proj_active[i] = 0;
        move_sprite((uint8_t)(PROJ_OAM_BASE + i), 0, 0);
    }
    for (i = 0; i < BOMB_SPARK_COUNT; i++) {
        move_sprite((uint8_t)(BOMB_OAM_BASE + i), 0, 0);
    }
    fire_timer = 18;
    bomb_cooldown = 0; /* Bomb starts READY so player can test immediately! */
    screen_shake = 0;
    flash_timer = 0;
    spark_timer = 0;
}

static void fire_auto_bolt(void) {
    uint8_t slot;
    uint8_t target;
    int16_t dx, dy;
    int16_t adx, ady, maxd;
    int8_t vx, vy;

    target = enemies_find_nearest(player_x, player_y, 130);
    if (target == 0xFF) {
        return; /* Wait until an enemy is on screen */
    }

    for (slot = 0; slot < MAX_PROJECTILES; slot++) {
        if (!proj_active[slot]) {
            break;
        }
    }
    if (slot >= MAX_PROJECTILES) {
        return;
    }

    /* Fast approximate direction using 8-way quantization + linear scaling */
    dx = (int16_t)((enemy_x[target] - player_x) >> 4);
    dy = (int16_t)((enemy_y[target] - player_y) >> 4);
    adx = (dx < 0) ? -dx : dx;
    ady = (dy < 0) ? -dy : dy;
    maxd = (adx > ady) ? adx : ady;
    if (maxd == 0) {
        maxd = 1;
    }

    /* Bolt speed = ~3.0 px/frame (48 subpixels/frame) */
    vx = (int8_t)((dx * 44) / maxd);
    vy = (int8_t)((dy * 44) / maxd);

    proj_active[slot] = 1;
    proj_x[slot] = player_x;
    proj_y[slot] = player_y;
    proj_vx[slot] = vx;
    proj_vy[slot] = vy;
    proj_life[slot] = 55;

    if (powerup_active_type == POWERUP_SPREAD) {
        int8_t s_vx[2], s_vy[2];
        uint8_t k;
        s_vx[0] = (int8_t)(vx - (vy >> 2));
        s_vy[0] = (int8_t)(vy + (vx >> 2));
        s_vx[1] = (int8_t)(vx + (vy >> 2));
        s_vy[1] = (int8_t)(vy - (vx >> 2));
        for (k = 0; k < 2; k++) {
            uint8_t s2;
            for (s2 = 0; s2 < MAX_PROJECTILES; s2++) {
                if (!proj_active[s2]) {
                    proj_active[s2] = 1;
                    proj_x[s2] = player_x;
                    proj_y[s2] = player_y;
                    proj_vx[s2] = s_vx[k];
                    proj_vy[s2] = s_vy[k];
                    proj_life[s2] = 55;
                    break;
                }
            }
        }
    }

    fire_timer = 30; /* ~2.0 shots/sec */
    sfx_shoot();
}

void weapons_try_bomb(int16_t cam_x, int16_t cam_y) {
    if (bomb_cooldown > 0) {
        return;
    }
    bomb_cooldown = BOMB_COOLDOWN_FRAMES;
    flash_timer = 6;
    screen_shake = 8;
    spark_timer = 18;
    bomb_cx = player_x;
    bomb_cy = player_y;

    if (enemies_bomb_screen(cam_x, cam_y) >= 5u && player_hp < PLAYER_MAX_HP) {
        player_hp++;
        sfx_bomb_ready();
    }
    sfx_bomb();
}

void weapons_update(void) {
    uint8_t i, e;

    /* Bomb recharge countdown */
    if (bomb_cooldown > 0) {
        bomb_cooldown--;
        if (bomb_cooldown == 0) {
            sfx_bomb_ready();
        }
    }
    if (screen_shake > 0) screen_shake--;
    if (flash_timer > 0)  flash_timer--;
    if (spark_timer > 0)  spark_timer--;

    /* Auto-shooting timer */
    if (fire_timer > 0) {
        fire_timer--;
    } else {
        fire_auto_bolt();
    }

    /* Move projectiles & check collisions against 20 enemies */
    for (i = 0; i < MAX_PROJECTILES; i++) {
        if (!proj_active[i]) {
            continue;
        }
        proj_x[i] += proj_vx[i];
        proj_y[i] += proj_vy[i];
        proj_life[i]--;

        if (proj_life[i] == 0) {
            proj_active[i] = 0;
            continue;
        }

        /* Fast AABB collision (integer pixel delta, early out on X miss) */
        int16_t px = (int16_t)(proj_x[i] >> 4);
        int16_t py = (int16_t)(proj_y[i] >> 4);

        for (e = 0; e < MAX_ENEMIES; e++) {
            if (!enemy_active[e]) {
                continue;
            }
            int16_t ex = (int16_t)(enemy_x[e] >> 4);
            int16_t dx = (int16_t)(ex - px);
            if (dx < -7 || dx > 7) {
                continue;
            }
            int16_t ey = (int16_t)(enemy_y[e] >> 4);
            int16_t dy = (int16_t)(ey - py);
            if (dy < -9 || dy > 9) {
                continue;
            }

            enemies_damage(e, 1, proj_x[i], proj_y[i]);
            proj_active[i] = 0;
            break;
        }
    }
    /* Orbiting Scalpel collision (2 opposite blades) */
    if (powerup_active_type == POWERUP_ORBIT) {
        static uint8_t orbit_tick = 0;
        uint8_t b;
        orbit_tick++;
        if ((orbit_tick & 1u) == 0u) {
            orbit_step = (uint8_t)((orbit_step + 1u) & 15u);
        }
        for (b = 0; b < 2; b++) {
            uint8_t idx = (uint8_t)((orbit_step + (b ? 8u : 0u)) & 15u);
            int16_t bx = (int16_t)(player_px() + orbit_dx[idx]);
            int16_t by = (int16_t)(player_py() + orbit_dy[idx]);
            for (e = 0; e < MAX_ENEMIES; e++) {
                int16_t ex, ey, dx, dy;
                if (!enemy_active[e]) continue;
                ex = (int16_t)(enemy_x[e] >> 4);
                dx = (int16_t)(ex - bx);
                if (dx < -9 || dx > 9) continue;
                ey = (int16_t)(enemy_y[e] >> 4);
                dy = (int16_t)(ey - by);
                if (dy < -11 || dy > 11) continue;
                enemies_damage(e, 1, player_x, player_y);
            }
        }
    }
}

void weapons_render(int16_t cam_x, int16_t cam_y) {
    uint8_t i;

    for (i = 0; i < MAX_PROJECTILES; i++) {
        uint8_t slot = (uint8_t)(PROJ_OAM_BASE + i);
        if (!proj_active[i]) {
            move_sprite(slot, 0, 0);
            continue;
        }
        int16_t sx = (int16_t)(proj_x[i] >> 4) - cam_x;
        int16_t sy = (int16_t)(proj_y[i] >> 4) - cam_y;
        if (sx < -8 || sx > 168 || sy < -16 || sy > 136) {
            move_sprite(slot, 0, 0);
            continue;
        }
        set_sprite_tile(slot, TILE_BOLT);
        set_sprite_prop(slot, OAMF_CGB_PAL4);
        move_sprite(slot, (uint8_t)(sx + 4), (uint8_t)(sy + 8));
    }

    /* Render 8 expanding radial sparks during Mass Bomb blast */
    if (spark_timer > 0) {
        int16_t dist = (int16_t)(19 - spark_timer);
        int16_t bx = (int16_t)(bomb_cx >> 4) - cam_x;
        int16_t by = (int16_t)(bomb_cy >> 4) - cam_y;
        for (i = 0; i < BOMB_SPARK_COUNT; i++) {
            uint8_t slot = (uint8_t)(BOMB_OAM_BASE + i);
            int16_t sx = (int16_t)(bx + spark_dx[i] * dist);
            int16_t sy = (int16_t)(by + spark_dy[i] * dist);
            if (sx < -8 || sx > 168 || sy < -16 || sy > 136) {
                move_sprite(slot, 0, 0);
            } else {
                set_sprite_tile(slot, TILE_SPARK);
                set_sprite_prop(slot, OAMF_CGB_PAL5);
                move_sprite(slot, (uint8_t)(sx + 4), (uint8_t)(sy + 8));
            }
        }
    } else if (powerup_active_type == POWERUP_ORBIT) {
        for (i = 0; i < 2; i++) {
            uint8_t idx = (uint8_t)((orbit_step + (i ? 8u : 0u)) & 15u);
            int16_t sx = (int16_t)(player_px() + orbit_dx[idx]) - cam_x;
            int16_t sy = (int16_t)(player_py() + orbit_dy[idx]) - cam_y;
            uint8_t slot = (uint8_t)(BOMB_OAM_BASE + i);
            set_sprite_tile(slot, TILE_BOLT);
            set_sprite_prop(slot, (uint8_t)(OAMF_CGB_PAL5 | ((orbit_step & 2u) ? S_FLIPX : 0u)));
            move_sprite(slot, (uint8_t)(sx + 4), (uint8_t)(sy + 8));
        }
        for (i = 2; i < BOMB_SPARK_COUNT - 1; i++) {
            move_sprite((uint8_t)(BOMB_OAM_BASE + i), 0, 0);
        }
    } else {
        for (i = 0; i < BOMB_SPARK_COUNT - 1; i++) {
            move_sprite((uint8_t)(BOMB_OAM_BASE + i), 0, 0);
        }
    }
}
