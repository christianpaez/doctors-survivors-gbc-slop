#include <gb/gb.h>
#include <gb/cgb.h>
#include "map.h"
#include "assets.h"

/* Deterministic hash for rich infinite-tiling courtyard pattern */
static uint8_t tile_hash(uint8_t x, uint8_t y) {
    uint8_t v = (uint8_t)((x * 37u) ^ (y * 91u) ^ (uint8_t)(x + y * 13u));
    return v;
}

void map_init(uint8_t is_cgb) {
    uint8_t x, y;
    uint8_t row_tiles[32];
    uint8_t row_attrs[32];

    for (y = 0; y < 32; y++) {
        for (x = 0; x < 32; x++) {
            /* Cobblestone cross-path intersections centered around world (0,0) */
            uint8_t on_path = (x <= 1 || x >= 30 || y <= 1 || y >= 30);
            uint8_t h = tile_hash(x, y);

            if (on_path) {
                row_tiles[x] = (h & 3) ? TILE_STONE_A : TILE_STONE_B;
                row_attrs[x] = 1;
            } else if ((x == 28 || x == 3) && (y == 28 || y == 3)) {
                /* Warm stone lantern markers flanking the central crossroads */
                row_tiles[x] = TILE_MARKER;
                row_attrs[x] = 2;
            } else if ((x == 16) && (y == 16)) {
                row_tiles[x] = TILE_MARKER;
                row_attrs[x] = 2;
            } else if ((h & 0x1F) == 0) {
                row_tiles[x] = TILE_GRASS_FLOWER;
                row_attrs[x] = 0;
            } else if ((h & 0x07) == 0) {
                row_tiles[x] = TILE_GRASS_B;
                row_attrs[x] = 0;
            } else {
                row_tiles[x] = TILE_GRASS_A;
                row_attrs[x] = 0;
            }
        }
        if (is_cgb) {
            VBK_REG = 1;
            set_bkg_tiles(0, y, 32, 1, row_attrs);
            VBK_REG = 0;
        }
        set_bkg_tiles(0, y, 32, 1, row_tiles);
    }
}

void map_scroll_to(int16_t cam_x, int16_t cam_y) {
    /* Hardware wraps 256x256 tilemap seamlessly using uint8_t scroll regs */
    SCX_REG = (uint8_t)cam_x;
    SCY_REG = (uint8_t)cam_y;
}
