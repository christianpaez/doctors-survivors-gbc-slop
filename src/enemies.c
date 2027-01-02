#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include "enemies.h"
#include "player.h"
#include "assets.h"
#include "sfx.h"
#include "powerups.h"

uint8_t enemy_active[MAX_ENEMIES];
int16_t enemy_x[MAX_ENEMIES];
int16_t enemy_y[MAX_ENEMIES];
int16_t enemy_px[MAX_ENEMIES];
int16_t enemy_py[MAX_ENEMIES];
int8_t  enemy_hp[MAX_ENEMIES];
uint8_t enemy_type[MAX_ENEMIES];
uint8_t enemy_flash[MAX_ENEMIES];
static uint8_t enemy_ai_timer[MAX_ENEMIES];

/* 16-step sine wobble in Q12.4 subpixels for floating Virus zig-zag AI */
static const int8_t virus_wobble[16] = {
    0, 3, 5, 6, 6, 5, 3, 0,
    0, -3, -5, -6, -6, -5, -3, 0
};

uint8_t stage_level;
uint8_t stage_cleared;
static uint8_t stage_kills;
static uint8_t boss_spawned;
static uint16_t horde_timer;

static uint8_t rng_state;
static uint8_t spawn_timer;
static uint8_t anim_tick;
static uint8_t oam_rotate;

/* Tiny fast 8-bit LFSR RNG (zero multiplication or stdlib overhead) */
static uint8_t fast_rand(void) {
    uint8_t bit = (uint8_t)(((rng_state >> 7) ^ (rng_state >> 5) ^ (rng_state >> 4) ^ (rng_state >> 3)) & 1u);
    rng_state = (uint8_t)((rng_state << 1) | bit);
    return rng_state;
}

static uint16_t abs16(int16_t v) {
    return (v < 0) ? (uint16_t)(-v) : (uint16_t)v;
}

void enemies_next_stage(void) {
    stage_level++;
    stage_kills = 0;
    boss_spawned = 0;
    stage_cleared = 0;
    horde_timer = 0;
}

void enemies_init(void) {
    uint8_t i;
    for (i = 0; i < MAX_ENEMIES; i++) {
        enemy_active[i] = 0;
        move_sprite((uint8_t)(ENEMY_OAM_BASE + i), 0, 0);
    }
    stage_level = 1;
    stage_kills = 0;
    boss_spawned = 0;
    stage_cleared = 0;
    horde_timer = 0;
    rng_state = 0x5A;
    spawn_timer = 15; /* First enemy arrives quickly */
    anim_tick = 0;
    oam_rotate = 0;
}

static void spawn_one(int16_t cam_x, int16_t cam_y) {
    uint8_t i;
    uint8_t edge;
    uint8_t r;
    int16_t sx, sy;

    for (i = 0; i < MAX_ENEMIES; i++) {
        if (!enemy_active[i]) {
            break;
        }
    }
    if (i >= MAX_ENEMIES) {
        return;
    }

    edge = (uint8_t)(fast_rand() & 3u);
    r = fast_rand();
    if (edge == 0) {
        /* Top edge */
        sx = (int16_t)(r % 160);
        sy = -12;
    } else if (edge == 1) {
        /* Bottom edge (above HUD) */
        sx = (int16_t)(r % 160);
        sy = 140;
    } else if (edge == 2) {
        /* Left edge */
        sx = -10;
        sy = (int16_t)(r % 132);
    } else {
        /* Right edge */
        sx = 170;
        sy = (int16_t)(r % 132);
    }

    enemy_active[i] = 1;
    enemy_x[i] = (int16_t)((cam_x + sx) << 4);
    enemy_y[i] = (int16_t)((cam_y + sy) << 4);
    enemy_flash[i] = 0;
    enemy_ai_timer[i] = (uint8_t)(fast_rand() & 0x2Fu);

    if (fast_rand() & 1u) {
        enemy_type[i] = ENEMY_TYPE_VIRUS;
        enemy_hp[i] = 1; /* Fast, erratic, fragile */
    } else {
        enemy_type[i] = ENEMY_TYPE_SLIME;
        enemy_hp[i] = 2; /* Tougher, hop-and-pause */
    }
}

uint8_t enemies_damage(uint8_t idx, int8_t dmg, int16_t from_x, int16_t from_y) {
    if (!enemy_active[idx]) {
        return 0;
    }
    enemy_hp[idx] = (int8_t)(enemy_hp[idx] - dmg);
    enemy_flash[idx] = 4;

    /* Small crisp knockback away from hit source */
    if (enemy_x[idx] > from_x) enemy_x[idx] += 48;
    else if (enemy_x[idx] < from_x) enemy_x[idx] -= 48;
    if (enemy_y[idx] > from_y) enemy_y[idx] += 48;
    else if (enemy_y[idx] < from_y) enemy_y[idx] -= 48;

    if (enemy_hp[idx] <= 0) {
        enemy_active[idx] = 0;
        player_kills++;
        stage_kills++;
        if (enemy_type[idx] == ENEMY_TYPE_BOSS) {
            stage_cleared = 1;
        }
        powerups_try_spawn(enemy_x[idx], enemy_y[idx]);
        sfx_enemy_die();
        return 1;
    }
    return 0;
}

uint8_t enemies_bomb_screen(int16_t cam_x, int16_t cam_y) {
    uint8_t i;
    uint8_t killed = 0;
    for (i = 0; i < MAX_ENEMIES; i++) {
        if (!enemy_active[i]) {
            continue;
        }
        int16_t sx = (int16_t)(enemy_x[i] >> 4) - cam_x;
        int16_t sy = (int16_t)(enemy_y[i] >> 4) - cam_y;
        if (sx >= -12 && sx <= 172 && sy >= -16 && sy <= 144) {
            if (enemy_type[i] == ENEMY_TYPE_BOSS) {
                enemies_damage(i, 4, player_x, player_y);
            } else {
                enemy_active[i] = 0;
                killed++;
            }
        }
    }
    player_kills = (uint16_t)(player_kills + killed);
    stage_kills = (uint8_t)(stage_kills + killed);
    return killed;
}

uint8_t enemies_find_nearest(int16_t target_x, int16_t target_y, uint16_t max_dist_px) {
    uint8_t i;
    uint8_t best = 0xFF;
    uint16_t best_dist = max_dist_px;

    for (i = 0; i < MAX_ENEMIES; i++) {
        if (!enemy_active[i]) {
            continue;
        }
        uint16_t dx = abs16((int16_t)((enemy_x[i] - target_x) >> 4));
        uint16_t dy = abs16((int16_t)((enemy_y[i] - target_y) >> 4));
        uint16_t dist = (uint16_t)(dx + dy); /* Fast Manhattan distance */
        if (dist < best_dist) {
            best_dist = dist;
            best = i;
        }
    }
    return best;
}

void enemies_update(int16_t cam_x, int16_t cam_y) {
    uint8_t i;
    uint8_t spawn_interval;

    anim_tick++;

    /* Horde spike every ~18s (1080 frames) for 3s (180 frames) */
    horde_timer++;
    if (horde_timer >= 1080u) {
        horde_timer = 0;
    }

    /* Spawn Super Virus Boss once per stage at 15 kills */
    if (!boss_spawned && stage_kills >= 15u) {
        uint8_t b;
        for (b = 0; b < MAX_ENEMIES; b++) {
            if (!enemy_active[b]) {
                enemy_active[b] = 1;
                enemy_type[b] = ENEMY_TYPE_BOSS;
                enemy_hp[b] = (int8_t)(8 + (stage_level << 1));
                enemy_x[b] = (int16_t)((cam_x + 170) << 4);
                enemy_y[b] = (int16_t)((cam_y + 68) << 4);
                enemy_flash[b] = 0;
                enemy_ai_timer[b] = 0;
                boss_spawned = 1;
                sfx_bomb_ready();
                break;
            }
        }
    }

    /* Escalate spawn speed as kills rise + Horde Spikes */
    if (horde_timer >= 900u)      spawn_interval = 7;
    else if (player_kills < 15) spawn_interval = 24;
    else if (player_kills < 40) spawn_interval = 16;
    else                        spawn_interval = 10;

    if (spawn_timer > 0) {
        spawn_timer--;
    } else {
        spawn_one(cam_x, cam_y);
        if (player_kills >= 10) {
            spawn_one(cam_x, cam_y);
        }
        spawn_timer = spawn_interval;
    }

    int16_t ppx = player_px();
    int16_t ppy = player_py();

    for (i = 0; i < MAX_ENEMIES; i++) {
        uint8_t spd;
        int16_t dx, dy;
        int16_t pdx, pdy;
        uint8_t t;

        if (!enemy_active[i]) {
            continue;
        }
        if (enemy_flash[i] > 0) {
            enemy_flash[i]--;
        }

        t = (uint8_t)(enemy_ai_timer[i] + 1u);
        if (t >= 48u) {
            t = 0;
        }
        enemy_ai_timer[i] = t;

        dx = (int16_t)(player_x - enemy_x[i]);
        dy = (int16_t)(player_y - enemy_y[i]);

        if (enemy_type[i] == ENEMY_TYPE_BOSS) {
            /* Super Virus Boss: fast, relentless chase */
            spd = 12;
            if (dx > 16)       enemy_x[i] += spd;
            else if (dx < -16) enemy_x[i] -= spd;
            if (dy > 16)       enemy_y[i] += spd;
            else if (dy < -16) enemy_y[i] -= spd;
        } else if (enemy_type[i] == ENEMY_TYPE_VIRUS) {
            /* Virus AI: steady float + sine-wave zig-zag weave */
            spd = 10;
            if (dx > 16)       enemy_x[i] += spd;
            else if (dx < -16) enemy_x[i] -= spd;
            if (dy > 16)       enemy_y[i] += spd;
            else if (dy < -16) enemy_y[i] -= spd;

            enemy_x[i] += virus_wobble[(uint8_t)((t >> 1) & 0x0Fu)];
            enemy_y[i] += virus_wobble[(uint8_t)(((t >> 1) + 4u) & 0x0Fu)];
        } else {
            /* Slime AI: squish/charge for 24 frames, then hop-lunge for 24 frames */
            if (t >= 24u) {
                spd = 14;
                if (dx > 16)       enemy_x[i] += spd;
                else if (dx < -16) enemy_x[i] -= spd;
                if (dy > 16)       enemy_y[i] += spd;
                else if (dy < -16) enemy_y[i] -= spd;
            }
        }

        /* Cache integer pixel coords once per frame for render & collision */
        enemy_px[i] = (int16_t)(enemy_x[i] >> 4);
        enemy_py[i] = (int16_t)(enemy_y[i] >> 4);

        /* Contact damage check (tight 8px hitbox feels fair) */
        pdx = (int16_t)(enemy_px[i] - ppx);
        pdy = (int16_t)(enemy_py[i] - ppy);
        if (pdx >= -8 && pdx <= 8 && pdy >= -9 && pdy <= 9) {
            player_take_damage();
        }
    }
}

void enemies_render(int16_t cam_x, int16_t cam_y) {
    uint8_t i;
    uint8_t pulse = (uint8_t)((anim_tick >> 3) & 1u);
    uint8_t idx;

    /* Rotate OAM write order each frame without software division (%) */
    oam_rotate += 7u;
    if (oam_rotate >= MAX_ENEMIES) {
        oam_rotate -= MAX_ENEMIES;
    }
    idx = oam_rotate;

    for (i = 0; i < MAX_ENEMIES; i++) {
        uint8_t slot = (uint8_t)(ENEMY_OAM_BASE + i);
        if (idx >= MAX_ENEMIES) {
            idx = 0;
        }

        if (!enemy_active[idx]) {
            shadow_OAM[slot].y = 0;
            idx++;
            continue;
        }

        int16_t sx = enemy_px[idx] - cam_x;
        int16_t sy = enemy_py[idx] - cam_y;

        /* Hide off-screen enemies or those overlapping bottom HUD row */
        if (sx < -8 || sx > 168 || sy < -16 || sy > 136) {
            shadow_OAM[slot].y = 0;
            idx++;
            continue;
        }

        uint8_t tile;
        uint8_t props;
        if (enemy_type[idx] == ENEMY_TYPE_BOSS) {
            tile = pulse ? TILE_VIRUS_F2 : TILE_VIRUS_F1;
            props = OAMF_CGB_PAL5; /* Gold Super Virus */
        } else if (enemy_type[idx] == ENEMY_TYPE_VIRUS) {
            tile = pulse ? TILE_VIRUS_F2 : TILE_VIRUS_F1;
            props = OAMF_CGB_PAL2;
        } else {
            /* Slime shows squished F1 while charging, stretched F2 while hopping */
            tile = (enemy_ai_timer[idx] >= 24u) ? TILE_SLIME_F2 : TILE_SLIME_F1;
            props = OAMF_CGB_PAL3;
        }

        /* Hit-flash swaps briefly to bright gold spark palette */
        if (enemy_flash[idx] > 0) {
            props = OAMF_CGB_PAL5;
        }
        if (enemy_x[idx] > player_x) {
            props |= S_FLIPX;
        }

        shadow_OAM[slot].tile = tile;
        shadow_OAM[slot].prop = props;
        shadow_OAM[slot].x = (uint8_t)(sx + 4);
        shadow_OAM[slot].y = (uint8_t)(sy + 8);
        idx++;
    }
}
