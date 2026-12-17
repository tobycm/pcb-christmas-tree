#ifndef _LEDS_H
#define _LEDS_H

#include <stdint.h>
#include "board.h"

typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
} rgb_t;

void leds_init(void);
void leds_set_brightness(uint8_t brightness);
uint8_t leds_get_brightness(void);

void leds_clear(void);
void leds_set_pixel(uint16_t index, uint8_t r, uint8_t g, uint8_t b);
void leds_set_strip_pixel(uint8_t strip, uint8_t pos, uint8_t r, uint8_t g, uint8_t b);
void leds_fill(uint8_t r, uint8_t g, uint8_t b);
void leds_show(void);

rgb_t leds_hsv_to_rgb(uint8_t h, uint8_t s, uint8_t v);

#endif
