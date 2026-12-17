#include "patterns.h"
#include "leds.h"

static uint8_t solid_hue = 85; // Default festive green
static uint32_t rng_state = 0x12345678u;
static uint8_t sparkle_val[LED_COUNT];

static uint32_t xorshift32(void)
{
    uint32_t x = rng_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng_state = x;
    return x;
}

void patterns_init(void)
{
    for (uint16_t i = 0; i < LED_COUNT; i++) {
        sparkle_val[i] = (uint8_t)(xorshift32() & 0xFF);
    }
}

void patterns_set_hue(uint8_t hue)
{
    solid_hue = hue;
}

// 0: Classic red / green / warm gold twinkle
static void render_festive_twinkle(uint32_t frame)
{
    for (uint16_t i = 0; i < LED_COUNT; i++) {
        if ((frame & 3u) == 0 && (xorshift32() & 0x1Fu) == 0) {
            sparkle_val[i] = 255;
        } else if (sparkle_val[i] > 50) {
            sparkle_val[i] -= 4;
        }

        uint8_t v = sparkle_val[i];
        switch (i % 3) {
            case 0: leds_set_pixel(i, v, v >> 4, 0); break;           // Red
            case 1: leds_set_pixel(i, 0, v, v >> 4); break;           // Green
            default: leds_set_pixel(i, v, (uint8_t)((v * 3) >> 2), v >> 3); break; // Warm gold
        }
    }
}

// 1: Rotating red & white candy cane spiral around the 8 strips
static void render_candy_cane(uint32_t frame)
{
    uint8_t shift = (uint8_t)(frame >> 2);
    for (uint8_t s = 0; s < LED_STRIPS; s++) {
        for (uint8_t p = 0; p < LED_PER_STRIP; p++) {
            uint8_t stripe = (uint8_t)(p + s + shift) & 3u;
            if (stripe < 2) {
                leds_set_strip_pixel(s, p, 255, 16, 16);
            } else {
                leds_set_strip_pixel(s, p, 255, 220, 180);
            }
        }
    }
}

// 2: Cozy warm-white breathing shimmer
static void render_warm_shimmer(uint32_t frame)
{
    for (uint16_t i = 0; i < LED_COUNT; i++) {
        uint8_t phase = (uint8_t)((frame * 2u) + (i * 19u));
        uint8_t tri = (phase < 128) ? (uint8_t)(phase * 2) : (uint8_t)((255 - phase) * 2);
        uint8_t v = (uint8_t)(80 + ((uint16_t)tri * 175u >> 8));
        leds_set_pixel(i, v, (uint8_t)((v * 185u) >> 8), (uint8_t)((v * 65u) >> 8));
    }
}

// 3: Smooth rainbow spiral around the tree
static void render_rainbow_spiral(uint32_t frame)
{
    for (uint8_t s = 0; s < LED_STRIPS; s++) {
        for (uint8_t p = 0; p < LED_PER_STRIP; p++) {
            uint8_t hue = (uint8_t)((frame * 2u) + (s * 32u) + (p * 12u));
            rgb_t c = leds_hsv_to_rgb(hue, 255, 255);
            leds_set_strip_pixel(s, p, c.r, c.g, c.b);
        }
    }
}

// 4: Icy blue backdrop with falling white snow sparkles
static void render_snowfall(uint32_t frame)
{
    for (uint16_t i = 0; i < LED_COUNT; i++) {
        if ((frame & 1u) == 0 && (xorshift32() & 0x3Fu) == 0) {
            sparkle_val[i] = 255;
        } else if (sparkle_val[i] > 6) {
            sparkle_val[i] -= 6;
        } else {
            sparkle_val[i] = 0;
        }

        uint8_t s = sparkle_val[i];
        uint8_t r = s;
        uint8_t g = (uint8_t)(20 + ((uint16_t)s * 235u >> 8));
        uint8_t b = (uint8_t)(80 + ((uint16_t)s * 175u >> 8));
        leds_set_pixel(i, r, g, b);
    }
}

// 5: Solid color controlled by hue (slider in hue mode)
static void render_solid_hue(void)
{
    rgb_t c = leds_hsv_to_rgb(solid_hue, 255, 255);
    leds_fill(c.r, c.g, c.b);
}

void patterns_render(pattern_id_t id, uint32_t frame)
{
    switch (id) {
        case PATTERN_FESTIVE_TWINKLE: render_festive_twinkle(frame); break;
        case PATTERN_CANDY_CANE:      render_candy_cane(frame);      break;
        case PATTERN_WARM_SHIMMER:    render_warm_shimmer(frame);    break;
        case PATTERN_RAINBOW_SPIRAL:  render_rainbow_spiral(frame);  break;
        case PATTERN_SNOWFALL:        render_snowfall(frame);        break;
        case PATTERN_SOLID_HUE:       render_solid_hue();            break;
        default:                      leds_clear();                  break;
    }
}
