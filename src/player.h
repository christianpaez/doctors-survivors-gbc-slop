#ifndef _PLAYER_H_
#define _PLAYER_H_

#include <stdint.h>

/* Facing directions */
#define DIR_DOWN  0
#define DIR_UP    1
#define DIR_RIGHT 2
#define DIR_LEFT  3

/* Skins */
#define SKIN_CLASSIC 0
#define SKIN_PLAGUE  1

#define PLAYER_MAX_HP      5
#define PLAYER_MAX_STAMINA 120

/* Screen anchor where player stays centered (adjusted for 8px bottom HUD) */
#define PLAYER_SCREEN_X 80
#define PLAYER_SCREEN_Y 68

/* World position in Q12.4 fixed-point subpixels (16 subpixels = 1 pixel) */
extern int16_t  player_x;
extern int16_t  player_y;
extern uint8_t  player_facing;
extern uint8_t  player_moving;
extern uint8_t  player_skin;
extern uint8_t  player_sprinting;
extern uint8_t  player_stamina;
extern int8_t   player_hp;
extern uint8_t  player_invuln;
extern uint16_t player_kills;

void player_init(void);
void player_reset(void);
void player_update(uint8_t joy, uint8_t pressed);
void player_take_damage(void);
void player_render(void);

/* Integer pixel coordinates for camera scrolling */
int16_t player_px(void);
int16_t player_py(void);

#endif /* _PLAYER_H_ */
