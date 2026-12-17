#include "touch.h"
#include <string.h>

// Tune these on real hardware with `make monitor` if needed
#define TKEY_CHGOFFSET         0x10
#define TKEY_ACT_DCG           0x08
#define TOUCH_KEY_THRESHOLD    120
#define TOUCH_SLIDER_THRESHOLD 80
#define TOUCH_CALIB_SAMPLES    16

static const uint8_t slider_channels[TOUCH_SLIDER_COUNT] = {
    TKEY_TS1_CH, TKEY_TS2_CH, TKEY_TS3_CH, TKEY_TS4_CH,
    TKEY_TS5_CH, TKEY_TS6_CH, TKEY_TS7_CH
};

static const uint8_t key_channels[TOUCH_KEY_COUNT] = {
    TKEY_TP1_CH, TKEY_TP2_CH, TKEY_TP3_CH
};

static uint16_t slider_baseline[TOUCH_SLIDER_COUNT];
static uint16_t key_baseline[TOUCH_KEY_COUNT];
static uint8_t prev_key_down[TOUCH_KEY_COUNT];
static uint8_t drift_div = 0;

uint16_t touch_read_raw(uint8_t adc_ch)
{
    ADC1->RSQR3 = adc_ch;
    TKey1->IDATAR1 = TKEY_CHGOFFSET;
    TKey1->RDATAR = TKEY_ACT_DCG;
    while (!(ADC1->STATR & ADC_FLAG_EOC)) {
        // Wait for conversion
    }
    return (uint16_t)TKey1->RDATAR;
}

static uint16_t sample_avg(uint8_t adc_ch, uint8_t n)
{
    uint32_t sum = 0;
    for (uint8_t i = 0; i < n; i++) {
        sum += touch_read_raw(adc_ch);
    }
    return (uint16_t)(sum / n);
}

void touch_init(void)
{
    RCC->APB2PCENR |= RCC_APB2Periph_AFIO | RCC_APB2Periph_GPIOA |
                      RCC_APB2Periph_GPIOB | RCC_APB2Periph_ADC1;

    // ADC clock = PCLK2 / 8 (144 MHz / 8 = 18 MHz; max TKey divider)
    RCC->CFGR0 = (RCC->CFGR0 & ~(0b11u << 14)) | (0b11u << 14);

    // Configure all 10 touch pins (PA0..PA7, PB0, PB1) as analog inputs
    funPinMode(PA0, GPIO_CFGLR_IN_ANALOG);
    funPinMode(PA1, GPIO_CFGLR_IN_ANALOG);
    funPinMode(PA2, GPIO_CFGLR_IN_ANALOG);
    funPinMode(PA3, GPIO_CFGLR_IN_ANALOG);
    funPinMode(PA4, GPIO_CFGLR_IN_ANALOG);
    funPinMode(PA5, GPIO_CFGLR_IN_ANALOG);
    funPinMode(PA6, GPIO_CFGLR_IN_ANALOG);
    funPinMode(PA7, GPIO_CFGLR_IN_ANALOG);
    funPinMode(PB0, GPIO_CFGLR_IN_ANALOG);
    funPinMode(PB1, GPIO_CFGLR_IN_ANALOG);

    // Reset ADC1
    RCC->APB2PRSTR |= RCC_APB2Periph_ADC1;
    RCC->APB2PRSTR &= ~RCC_APB2Periph_ADC1;

    // 7.5 cycles sample time for channels 0..9
    uint32_t samptr2 = 0;
    for (uint8_t ch = 0; ch < 10; ch++) {
        samptr2 |= ((uint32_t)ADC_SampleTime_7Cycles5 << (3u * ch));
    }
    TKey1->SAMPTR2 = samptr2;

    ADC1->RSQR1 = 0;
    ADC1->RSQR2 = 0;
    ADC1->CTLR2 |= ADC_ADON;

    // Calibrate ADC
    ADC1->CTLR2 |= ADC_RSTCAL;
    while (ADC1->CTLR2 & ADC_RSTCAL) {}
    ADC1->CTLR2 |= ADC_CAL;
    while (ADC1->CTLR2 & ADC_CAL) {}

    // Enable TKey buffer & TouchKey mode
    TKey1->CTLR1 |= ADC_BUFEN | (1u << 24);

    // Discard first few dummy samples, then capture startup baselines
    Delay_Ms(10);
    for (uint8_t i = 0; i < TOUCH_SLIDER_COUNT; i++) {
        (void)touch_read_raw(slider_channels[i]);
        slider_baseline[i] = sample_avg(slider_channels[i], TOUCH_CALIB_SAMPLES);
    }
    for (uint8_t i = 0; i < TOUCH_KEY_COUNT; i++) {
        (void)touch_read_raw(key_channels[i]);
        key_baseline[i] = sample_avg(key_channels[i], TOUCH_CALIB_SAMPLES);
    }
    memset(prev_key_down, 0, sizeof(prev_key_down));
}

void touch_update(touch_state_t *state)
{
    uint8_t do_drift = (++drift_div >= 16);
    if (do_drift) drift_div = 0;

    // 1. Touch keys TP1..TP3
    for (uint8_t i = 0; i < TOUCH_KEY_COUNT; i++) {
        uint16_t raw = sample_avg(key_channels[i], 4);
        int32_t delta = (int32_t)key_baseline[i] - (int32_t)raw;
        uint8_t down = (delta > TOUCH_KEY_THRESHOLD) ? 1 : 0;

        state->key_down[i] = down;
        state->key_pressed[i] = (down && !prev_key_down[i]) ? 1 : 0;
        prev_key_down[i] = down;

        // Slow baseline tracking when idle
        if (do_drift && !down && delta < (TOUCH_KEY_THRESHOLD / 2)) {
            if (raw > key_baseline[i]) key_baseline[i]++;
            else if (raw < key_baseline[i]) key_baseline[i]--;
        }
    }

    // 2. Touch slider TS1..TS7 (weighted centroid -> 0..255)
    uint32_t weighted_sum = 0;
    uint32_t total_weight = 0;
    uint16_t max_delta = 0;

    for (uint8_t i = 0; i < TOUCH_SLIDER_COUNT; i++) {
        uint16_t raw = sample_avg(slider_channels[i], 4);
        int32_t delta = (int32_t)slider_baseline[i] - (int32_t)raw;

        if (delta > (TOUCH_SLIDER_THRESHOLD / 2)) {
            uint32_t w = (uint32_t)delta;
            weighted_sum += w * (uint32_t)i * 255u;
            total_weight += w;
            if ((uint16_t)delta > max_delta) {
                max_delta = (uint16_t)delta;
            }
        } else if (do_drift) {
            if (raw > slider_baseline[i]) slider_baseline[i]++;
            else if (raw < slider_baseline[i]) slider_baseline[i]--;
        }
    }

    if (max_delta >= TOUCH_SLIDER_THRESHOLD && total_weight > 0) {
        uint32_t pos = weighted_sum / (total_weight * (TOUCH_SLIDER_COUNT - 1));
        if (pos > 255) pos = 255;
        state->slider_active = 1;
        state->slider_pos = (uint8_t)pos;
    } else {
        state->slider_active = 0;
    }
}
