#ifndef _PATTERNS_H
#define _PATTERNS_H

#include <stdint.h>

typedef enum {
    PATTERN_FESTIVE_TWINKLE = 0,
    PATTERN_CANDY_CANE,
    PATTERN_WARM_SHIMMER,
    PATTERN_RAINBOW_SPIRAL,
    PATTERN_SNOWFALL,
    PATTERN_SOLID_HUE,
    PATTERN_COUNT
} pattern_id_t;

void patterns_init(void);
void patterns_set_hue(uint8_t hue);
void patterns_render(pattern_id_t id, uint32_t frame);

#endif
