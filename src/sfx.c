#include <gb/gb.h>
#include "sfx.h"

void sfx_init(void) {
    /* Master sound enable, route all channels L+R at full volume */
    NR52_REG = 0x80;
    NR50_REG = 0x77;
    NR51_REG = 0xFF;
}

/* Crisp high blip when auto-shooting a medical bolt (Channel 1) */
void sfx_shoot(void) {
    NR10_REG = 0x1E; /* Slight downward pitch sweep */
    NR11_REG = 0x80; /* 50% duty cycle */
    NR12_REG = 0x61; /* Quick decay envelope */
    NR13_REG = 0x40;
    NR14_REG = 0x86; /* Trigger */
}

/* Short crunch pop when an enemy dies (Channel 4 noise) */
void sfx_enemy_die(void) {
    NR41_REG = 0x04;
    NR42_REG = 0x81;
    NR43_REG = 0x52;
    NR44_REG = 0xC0;
}

/* Low buzz when player takes contact damage (Channel 2) */
void sfx_player_hit(void) {
    NR21_REG = 0xC0;
    NR22_REG = 0xF2;
    NR23_REG = 0x60;
    NR24_REG = 0x81;
}

/* Chunky mass-bomb boom (Channel 4 long decaying noise) */
void sfx_bomb(void) {
    NR41_REG = 0x00;
    NR42_REG = 0xF4; /* Loud, slower decay */
    NR43_REG = 0x75;
    NR44_REG = 0x80;
}

/* Quick rising chime when bomb cooldown finishes (Channel 1) */
void sfx_bomb_ready(void) {
    NR10_REG = 0x14; /* Upward chirp */
    NR11_REG = 0x80;
    NR12_REG = 0x92;
    NR13_REG = 0x80;
    NR14_REG = 0x85;
}
