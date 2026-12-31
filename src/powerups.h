#ifndef _POWERUPS_H_
#define _POWERUPS_H_

#include <stdint.h>

#define POWERUP_NONE   0
#define POWERUP_SPREAD 1
#define POWERUP_AURA   2
#define POWERUP_ORBIT  3

#define POWERUP_DURATION 600 /* 10 seconds at 60 FPS */

extern uint8_t  powerup_active_type;
extern uint16_t powerup_timer;

void powerups_init(void);
void powerups_try_spawn(int16_t wx, int16_t wy);
void powerups_update(int16_t cam_x, int16_t cam_y);
void powerups_render(int16_t cam_x, int16_t cam_y);

#endif /* _POWERUPS_H_ */
