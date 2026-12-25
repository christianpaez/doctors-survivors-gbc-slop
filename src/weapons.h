#ifndef _WEAPONS_H_
#define _WEAPONS_H_

#include <stdint.h>

/* Hardware budget:
 *   10 projectile sprites in OAM slots 2..11
 *    8 bomb spark sprites in OAM slots 32..39
 */
#define MAX_PROJECTILES    10
#define PROJ_OAM_BASE      2
#define BOMB_SPARK_COUNT   8
#define BOMB_OAM_BASE      32

#define BOMB_COOLDOWN_FRAMES 300  /* 5.0 seconds at 60 FPS */

extern uint16_t bomb_cooldown;
extern uint8_t  screen_shake;
extern uint8_t  flash_timer;

void weapons_init(void);
void weapons_try_bomb(int16_t cam_x, int16_t cam_y);
void weapons_update(void);
void weapons_render(int16_t cam_x, int16_t cam_y);

#endif /* _WEAPONS_H_ */
