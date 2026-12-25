#ifndef _INPUT_H_
#define _INPUT_H_

#include <stdint.h>

/* Held buttons this frame (GBDK J_* bitmask) */
extern uint8_t input_held;

/* Buttons newly pressed on this exact frame */
extern uint8_t input_pressed;

void input_init(void);
void input_update(void);

#endif /* _INPUT_H_ */
