#ifndef _TOUCH_H
#define _TOUCH_H

#include <stdint.h>
#include "board.h"

typedef struct {
    uint8_t slider_active;               // 1 if finger is on TS1..TS7
    uint8_t slider_pos;                  // Interpolated 0..255 (TS1=0, TS7=255)
    uint8_t key_down[TOUCH_KEY_COUNT];   // Current held state of TP1..TP3
    uint8_t key_pressed[TOUCH_KEY_COUNT];// 1 on rising edge (tap) of TP1..TP3
} touch_state_t;

void touch_init(void);
void touch_update(touch_state_t *state);
uint16_t touch_read_raw(uint8_t adc_ch);

#endif
