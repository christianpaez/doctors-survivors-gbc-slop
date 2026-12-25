#include <gb/gb.h>
#include <gb/cgb.h>
#include "hud.h"
#include "assets.h"
#include "player.h"
#include "weapons.h"

/* State values shared with main.c */
#define HUD_STATE_PLAY     0
#define HUD_STATE_PAUSE    1
#define HUD_STATE_GAMEOVER 2

/* Matches FONT_CHARS in gen_assets.py:
 * " 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ:.-"
 */
static uint8_t char_to_tile(char c) {
    if (c == ' ') return FONT_TILE_BASE + 0;
    if (c >= '0' && c <= '9') return (uint8_t)(FONT_TILE_BASE + 1 + (c - '0'));
    if (c >= 'A' && c <= 'Z') return (uint8_t)(FONT_TILE_BASE + 11 + (c - 'A'));
    if (c == ':') return FONT_TILE_BASE + 37;
    if (c == '.') return FONT_TILE_BASE + 38;
    if (c == '-') return FONT_TILE_BASE + 39;
    return FONT_TILE_BASE + 0;
}

static uint8_t hud_row[20];
static uint8_t hud_attrs[20];

static void put_str(uint8_t pos, const char *s) {
    while (*s && pos < 20) {
        hud_row[pos++] = char_to_tile(*s++);
    }
}

static void put_u3(uint8_t pos, uint16_t val) {
    if (val > 999) {
        val = 999;
    }
    hud_row[pos]     = char_to_tile((char)('0' + (val / 100)));
    hud_row[pos + 1] = char_to_tile((char)('0' + ((val / 10) % 10)));
    hud_row[pos + 2] = char_to_tile((char)('0' + (val % 10)));
}

void hud_init(uint8_t is_cgb) {
    uint8_t i;
    for (i = 0; i < 20; i++) {
        hud_row[i] = char_to_tile(' ');
        hud_attrs[i] = 3;
    }
    if (is_cgb) {
        VBK_REG = 1;
        set_win_tiles(0, 0, 20, 1, hud_attrs);
        VBK_REG = 0;
    }
    set_win_tiles(0, 0, 20, 1, hud_row);
    move_win(7, 136);
    SHOW_WIN;
}

void hud_update(uint8_t game_state) {
    uint8_t i;
    for (i = 0; i < 20; i++) {
        hud_row[i] = char_to_tile(' ');
    }

    if (game_state == HUD_STATE_PAUSE) {
        put_str(1, "PAUSED  PRESS START");
    } else if (game_state == HUD_STATE_GAMEOVER) {
        put_str(0, "KO K:");
        put_u3(5, player_kills);
        put_str(9, " START:RETRY");
    } else {
        /* 20 cols: "H:5 B:RDY K:000 DOC " */
        put_str(0, "H:");
        hud_row[2] = char_to_tile((char)('0' + (player_hp > 0 ? player_hp : 0)));

        put_str(4, "B:");
        if (bomb_cooldown == 0) {
            put_str(6, "RDY");
        } else {
            uint8_t secs = (uint8_t)((bomb_cooldown + 59u) / 60u);
            hud_row[6] = char_to_tile('0');
            hud_row[7] = char_to_tile((char)('0' + secs));
            hud_row[8] = char_to_tile('S');
        }

        put_str(10, "K:");
        put_u3(12, player_kills);

        put_str(16, (player_skin == SKIN_PLAGUE) ? "PLG" : "DOC");
    }

    set_win_tiles(0, 0, 20, 1, hud_row);
}
