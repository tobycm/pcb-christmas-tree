#include "leds.h"
#include <string.h>

// SK6812MINI-E timing at 144 MHz (APB2 / TIM1 = 144 MHz):
// Period = 1.25 us = 180 ticks (ATRLR = 179)
// T0H    = 0.30 us = 43 ticks (~299 ns)
// T1H    = 0.60 us = 86 ticks (~597 ns)
// Reset  > 80 us   = 80 zero-slots (100 us)
#define TIM1_PERIOD_TICKS  180
#define SK6812_T0H_TICKS   43
#define SK6812_T1H_TICKS   86
#define SK6812_LEAD_ZEROS  2
#define SK6812_RESET_SLOTS 80
#define DMA_BUF_LEN        (SK6812_LEAD_ZEROS + (LED_COUNT * 24) + SK6812_RESET_SLOTS)

static rgb_t framebuffer[LED_COUNT];
static uint8_t dma_buf[DMA_BUF_LEN];
static uint8_t global_brightness = LED_DEFAULT_BRIGHTNESS;
static uint8_t dma_busy = 0;

static void leds_wait_dma(void)
{
    if (!dma_busy) return;
    while (!(DMA1->INTFR & DMA_TCIF5)) {
        // Wait for DMA transfer complete
    }
    TIM1->CTLR1 &= ~TIM_CEN;
    TIM1->DMAINTENR &= ~TIM_UDE;
    DMA1_Channel5->CFGR &= ~DMA_CFGR1_EN;
    DMA1->INTFCR = DMA_CGIF5;
    TIM1->CH1CVR = 0;
    dma_busy = 0;
}

void leds_init(void)
{
    RCC->AHBPCENR |= RCC_AHBPeriph_DMA1;
    RCC->APB2PCENR |= RCC_APB2Periph_GPIOA | RCC_APB2Periph_TIM1;

    // PA8 = TIM1_CH1 alternate function push-pull
    funPinMode(LED_PIN, GPIO_Speed_50MHz | GPIO_CNF_OUT_PP_AF);

    // Reset TIM1
    RCC->APB2PRSTR |= RCC_APB2Periph_TIM1;
    RCC->APB2PRSTR &= ~RCC_APB2Periph_TIM1;

    // Configure TIM1_CH1 for 800 kHz PWM (144 MHz / 180)
    TIM1->PSC = 0;
    TIM1->ATRLR = TIM1_PERIOD_TICKS - 1;
    TIM1->CHCTLR1 = TIM_OC1M_2 | TIM_OC1M_1 | TIM_OC1PE;
    TIM1->CCER = TIM_CC1E;
    TIM1->BDTR = TIM_MOE;
    TIM1->CTLR1 = TIM_ARPE;
    TIM1->CH1CVR = 0;
    TIM1->SWEVGR = TIM_UG;

    memset(framebuffer, 0, sizeof(framebuffer));
    memset(dma_buf, 0, sizeof(dma_buf));
}

void leds_set_brightness(uint8_t brightness)
{
    if (brightness > LED_MAX_BRIGHTNESS) {
        brightness = LED_MAX_BRIGHTNESS;
    }
    global_brightness = brightness;
}

uint8_t leds_get_brightness(void)
{
    return global_brightness;
}

void leds_clear(void)
{
    memset(framebuffer, 0, sizeof(framebuffer));
}

void leds_set_pixel(uint16_t index, uint8_t r, uint8_t g, uint8_t b)
{
    if (index >= LED_COUNT) return;
    framebuffer[index].r = r;
    framebuffer[index].g = g;
    framebuffer[index].b = b;
}

void leds_set_strip_pixel(uint8_t strip, uint8_t pos, uint8_t r, uint8_t g, uint8_t b)
{
    if (strip >= LED_STRIPS || pos >= LED_PER_STRIP) return;
    leds_set_pixel((uint16_t)strip * LED_PER_STRIP + pos, r, g, b);
}

void leds_fill(uint8_t r, uint8_t g, uint8_t b)
{
    for (uint16_t i = 0; i < LED_COUNT; i++) {
        framebuffer[i].r = r;
        framebuffer[i].g = g;
        framebuffer[i].b = b;
    }
}

static inline uint8_t scale8(uint8_t val, uint8_t scale)
{
    return (uint8_t)(((uint16_t)val * ((uint16_t)scale + 1)) >> 8);
}

void leds_show(void)
{
    leds_wait_dma();

    uint8_t *p = &dma_buf[SK6812_LEAD_ZEROS];
    uint8_t bri = global_brightness;

    // SK6812MINI-E expects GRB byte order, MSB first
    for (uint16_t i = 0; i < LED_COUNT; i++) {
        uint8_t bytes[3] = {
            scale8(framebuffer[i].g, bri),
            scale8(framebuffer[i].r, bri),
            scale8(framebuffer[i].b, bri),
        };
        for (uint8_t c = 0; c < 3; c++) {
            uint8_t v = bytes[c];
            for (int8_t bit = 7; bit >= 0; bit--) {
                *p++ = (v & (1u << bit)) ? SK6812_T1H_TICKS : SK6812_T0H_TICKS;
            }
        }
    }

    // Leading and trailing zeros stay 0 from initialization
    DMA1->INTFCR = DMA_CGIF5;
    DMA1_Channel5->CFGR = 0;
    DMA1_Channel5->PADDR = (uint32_t)&TIM1->CH1CVR;
    DMA1_Channel5->MADDR = (uint32_t)dma_buf;
    DMA1_Channel5->CNTR = DMA_BUF_LEN;
    DMA1_Channel5->CFGR =
        DMA_CFGR1_DIR |       // Memory -> Peripheral
        DMA_CFGR1_MINC |      // Increment memory pointer
        DMA_CFGR1_PSIZE_0 |   // 16-bit peripheral (TIM1->CH1CVR), 8-bit memory
        DMA_CFGR1_PL_1 |      // High priority
        DMA_CFGR1_EN;

    TIM1->CNT = 0;
    TIM1->CH1CVR = 0;
    TIM1->SWEVGR = TIM_UG;
    TIM1->DMAINTENR |= TIM_UDE;
    TIM1->CTLR1 |= TIM_CEN;
    dma_busy = 1;
}

rgb_t leds_hsv_to_rgb(uint8_t h, uint8_t s, uint8_t v)
{
    rgb_t out = { v, v, v };
    if (s == 0) return out;

    uint8_t region = h / 43;
    uint8_t rem = (uint8_t)((h - (region * 43)) * 6);

    uint8_t p = (uint8_t)(((uint16_t)v * (255 - s)) >> 8);
    uint8_t q = (uint8_t)(((uint16_t)v * (255 - (((uint16_t)s * rem) >> 8))) >> 8);
    uint8_t t = (uint8_t)(((uint16_t)v * (255 - (((uint16_t)s * (255 - rem)) >> 8))) >> 8);

    switch (region) {
        case 0:  out.r = v; out.g = t; out.b = p; break;
        case 1:  out.r = q; out.g = v; out.b = p; break;
        case 2:  out.r = p; out.g = v; out.b = t; break;
        case 3:  out.r = p; out.g = q; out.b = v; break;
        case 4:  out.r = t; out.g = p; out.b = v; break;
        default: out.r = v; out.g = p; out.b = q; break;
    }
    return out;
}
