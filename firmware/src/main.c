#include "ch32fun.h"
#include <stdio.h>
#include "board.h"
#include "leds.h"
#include "touch.h"
#include "patterns.h"

int main(void)
{
    SystemInit();

    leds_init();
    touch_init();
    patterns_init();

    pattern_id_t pattern = PATTERN_FESTIVE_TWINKLE;
    uint8_t power_on = 1;
    uint8_t slider_hue_mode = 0; // 0 = brightness, 1 = hue (switches to solid hue)
    uint32_t frame = 0;
    touch_state_t touch = {0};

    printf("PCB Christmas Tree ready (%d LEDs)\r\n", LED_COUNT);

    while (1) {
        touch_update(&touch);

        // TP1: cycle pattern
        if (touch.key_pressed[0]) {
            power_on = 1;
            pattern = (pattern_id_t)((pattern + 1) % PATTERN_COUNT);
            slider_hue_mode = (pattern == PATTERN_SOLID_HUE) ? 1 : 0;
            printf("Pattern -> %d\r\n", (int)pattern);
        }

        // TP2: toggle power on/off
        if (touch.key_pressed[1]) {
            power_on = !power_on;
            printf("Power -> %d\r\n", (int)power_on);
        }

        // TP3: toggle slider between brightness and solid-color hue
        if (touch.key_pressed[2]) {
            power_on = 1;
            slider_hue_mode = !slider_hue_mode;
            if (slider_hue_mode) {
                pattern = PATTERN_SOLID_HUE;
            }
            printf("Slider mode -> %s\r\n", slider_hue_mode ? "hue" : "brightness");
        }

        // TS1..TS7 slider
        if (touch.slider_active && power_on) {
            if (slider_hue_mode) {
                patterns_set_hue(touch.slider_pos);
            } else {
                uint8_t bri = (uint8_t)(8u + (((uint16_t)touch.slider_pos * (LED_MAX_BRIGHTNESS - 8u)) >> 8));
                leds_set_brightness(bri);
            }
        }

        if (power_on) {
            patterns_render(pattern, frame++);
        } else {
            leds_clear();
        }
        leds_show();

        // ~50 FPS frame pacing
        Delay_Ms(20);
    }
}
