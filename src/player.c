#include <gb/gb.h>
#include <gb/cgb.h>
#include "player.h"
#include "assets.h"
#include "sfx.h"

int16_t  player_x;
int16_t  player_y;
uint8_t  player_facing;
uint8_t  player_moving;
uint8_t  player_skin;
uint8_t  player_sprinting;
uint8_t  player_stamina;
int8_t   player_hp;
uint8_t  player_invuln;
uint16_t player_kills;

static uint8_t anim_timer;
static uint8_t anim_frame;

/* Base walk speed in Q12.4 subpixels per frame (20 = 1.25 px/frame = 75 px/sec).
 * Normalized diagonal = round(20 * 0.7071) = 14.
 */
#define WALK_SPEED 20
#define WALK_DIAG  14

void player_reset(void) {
    player_x = 0;
    player_y = 0;
    player_facing = DIR_DOWN;
    player_moving = 0;
    player_sprinting = 0;
    player_stamina = PLAYER_MAX_STAMINA;
    player_hp = PLAYER_MAX_HP;
    player_invuln = 0;
    player_kills = 0;
    anim_timer = 0;
    anim_frame = 0;
}

void player_init(void) {
    player_skin = SKIN_CLASSIC;
    player_reset();
}

void player_take_damage(void) {
    if (player_invuln > 0 || player_hp <= 0) {
        return;
    }
    player_hp--;
    player_invuln = 55; /* ~0.9s invincibility frames */
    sfx_player_hit();
}

void player_update(uint8_t joy, uint8_t pressed) {
    int8_t dx = 0;
    int8_t dy = 0;
    uint8_t spd = WALK_SPEED;
    uint8_t diag = WALK_DIAG;
    uint8_t step;

    if (player_invuln > 0) {
        player_invuln--;
    }

    /* Select toggles bonus skin (B is now dedicated to Mass Bomb) */
    if (pressed & J_SELECT) {
        player_skin = (player_skin == SKIN_CLASSIC) ? SKIN_PLAGUE : SKIN_CLASSIC;
    }

    if ((joy & J_A) && player_stamina > 0) {
        player_sprinting = 1;
        player_stamina--;
        /* 1.5x sprint boost */
        spd = (uint8_t)(spd + (spd >> 1));
        diag = (uint8_t)(diag + (diag >> 1));
    } else {
        player_sprinting = 0;
        if (player_stamina < PLAYER_MAX_STAMINA) {
            player_stamina++;
        }
    }

    if (joy & J_LEFT)  dx -= 1;
    if (joy & J_RIGHT) dx += 1;
    if (joy & J_UP)    dy -= 1;
    if (joy & J_DOWN)  dy += 1;

    if (dx != 0 || dy != 0) {
        player_moving = 1;
        step = (dx != 0 && dy != 0) ? diag : spd;

        if (dx < 0) player_x -= step;
        if (dx > 0) player_x += step;
        if (dy < 0) player_y -= step;
        if (dy > 0) player_y += step;

        if (dx < 0)      player_facing = DIR_LEFT;
        else if (dx > 0) player_facing = DIR_RIGHT;
        else if (dy < 0) player_facing = DIR_UP;
        else             player_facing = DIR_DOWN;

        anim_timer = (uint8_t)(anim_timer + (player_sprinting ? 2 : 1));
        if (anim_timer >= 10) {
            anim_timer = 0;
            anim_frame = (uint8_t)((anim_frame + 1) & 1);
        }
    } else {
        player_moving = 0;
        anim_timer = 0;
        anim_frame = 0;
    }
}

void player_render(void) {
    uint8_t base = (player_skin == SKIN_PLAGUE) ? SKIN_PLAGUE_BASE : 0;
    uint8_t pose;
    uint8_t tile_l;
    uint8_t tile_r;
    uint8_t props = (player_skin == SKIN_PLAGUE) ? OAMF_CGB_PAL1 : OAMF_CGB_PAL0;

    /* Brief blink during invincibility frames */
    if (player_invuln > 0 && ((player_invuln >> 2) & 1u)) {
        move_sprite(0, 0, 0);
        move_sprite(1, 0, 0);
        return;
    }

    if (player_facing == DIR_DOWN) {
        pose = player_moving ? (anim_frame ? POSE_FRONT_WALK2 : POSE_FRONT_WALK1) : POSE_FRONT_IDLE;
    } else if (player_facing == DIR_UP) {
        pose = player_moving ? (anim_frame ? POSE_BACK_WALK2 : POSE_BACK_WALK1) : POSE_BACK_IDLE;
    } else {
        pose = player_moving ? (anim_frame ? POSE_SIDE_WALK2 : POSE_SIDE_WALK1) : POSE_SIDE_IDLE;
    }

    tile_l = (uint8_t)(base + pose);
    tile_r = (uint8_t)(tile_l + 2);

    if (player_facing == DIR_LEFT) {
        uint8_t tmp = tile_l;
        tile_l = tile_r;
        tile_r = tmp;
        props |= S_FLIPX;
    }

    set_sprite_tile(0, tile_l);
    set_sprite_prop(0, props);
    move_sprite(0, (uint8_t)(PLAYER_SCREEN_X), (uint8_t)(PLAYER_SCREEN_Y + 8));

    set_sprite_tile(1, tile_r);
    set_sprite_prop(1, props);
    move_sprite(1, (uint8_t)(PLAYER_SCREEN_X + 8), (uint8_t)(PLAYER_SCREEN_Y + 8));
}

int16_t player_px(void) {
    return (int16_t)(player_x >> 4);
}

int16_t player_py(void) {
    return (int16_t)(player_y >> 4);
}
