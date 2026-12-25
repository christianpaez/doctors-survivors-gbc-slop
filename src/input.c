#include <gb/gb.h>
#include "input.h"

uint8_t input_held;
uint8_t input_pressed;
static uint8_t prev_held;

void input_init(void) {
    input_held = 0;
    input_pressed = 0;
    prev_held = 0;
}

void input_update(void) {
    input_held = joypad();
    input_pressed = (uint8_t)(input_held & (uint8_t)(~prev_held));
    prev_held = input_held;
}
