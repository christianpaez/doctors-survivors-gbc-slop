#ifndef _MAP_H_
#define _MAP_H_

#include <stdint.h>

void map_init(uint8_t is_cgb);
void map_scroll_to(int16_t cam_x, int16_t cam_y);

#endif /* _MAP_H_ */
