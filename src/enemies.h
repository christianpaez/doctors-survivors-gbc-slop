#ifndef _ENEMIES_H_
#define _ENEMIES_H_

#include <stdint.h>

/* Hardware budget: 20 enemy sprites in OAM slots 12..31 */
#define MAX_ENEMIES       20
#define ENEMY_OAM_BASE    12

#define ENEMY_TYPE_VIRUS  0
#define ENEMY_TYPE_SLIME  1
#define ENEMY_TYPE_BOSS   2

/* Struct-of-Arrays (SoA) layout for fast SM83/SDCC indexing */
extern uint8_t enemy_active[MAX_ENEMIES];
extern int16_t enemy_x[MAX_ENEMIES];       /* Q12.4 world position */
extern int16_t enemy_y[MAX_ENEMIES];       /* Q12.4 world position */
extern int16_t enemy_px[MAX_ENEMIES];      /* Cached integer pixel X */
extern int16_t enemy_py[MAX_ENEMIES];      /* Cached integer pixel Y */
extern int8_t  enemy_hp[MAX_ENEMIES];
extern uint8_t enemy_type[MAX_ENEMIES];
extern uint8_t enemy_flash[MAX_ENEMIES];   /* Hit flash frames */

extern uint8_t stage_level;
extern uint8_t stage_cleared;

void enemies_next_stage(void);

void enemies_init(void);
void enemies_update(int16_t cam_x, int16_t cam_y);
void enemies_render(int16_t cam_x, int16_t cam_y);

/* Damage helper (returns 1 if enemy was killed) */
uint8_t enemies_damage(uint8_t idx, int8_t dmg, int16_t from_x, int16_t from_y);

/* Kill all active enemies inside the visible screen (used by Mass Bomb) */
uint8_t enemies_bomb_screen(int16_t cam_x, int16_t cam_y);

/* Returns index of nearest active enemy within screen range, or 0xFF if none */
uint8_t enemies_find_nearest(int16_t target_x, int16_t target_y, uint16_t max_dist_px);

#endif /* _ENEMIES_H_ */
