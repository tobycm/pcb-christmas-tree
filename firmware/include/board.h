#ifndef _BOARD_H
#define _BOARD_H

#include "ch32fun.h"

// ============================================================================
// PCB Christmas Tree (base.kicad_sch + leaf.kicad_sch)
// MCU: CH32V203F8U6 (QFN20, 64 KB Flash, 20 KB SRAM, 144 MHz HSI+PLL)
// ============================================================================

// LED Chain: PA8 (TIM1_CH1) -> 74AHCT1G125 -> 470R -> J5..J12 daisy-chained
// 4 leaves x 2 sides x 13 SK6812MINI-E = 104 LEDs total
#define LED_PIN                 PA8
#define LED_STRIPS              8
#define LED_PER_STRIP           13
#define LED_COUNT               (LED_STRIPS * LED_PER_STRIP)

// Conservative brightness cap (0-255) to stay comfortably within CH217A current limit
#define LED_MAX_BRIGHTNESS      140
#define LED_DEFAULT_BRIGHTNESS  64

// Capacitive Touch Slider (TS1..TS7 -> TKey / ADC1 channels)
// Physical order TS1 -> TS7 mapped to CH32V203 ADC_IN channels:
#define TKEY_TS1_CH             6   // PA6 (U1.20)
#define TKEY_TS2_CH             0   // PA0 (U1.1)
#define TKEY_TS3_CH             1   // PA1 (U1.2)
#define TKEY_TS4_CH             2   // PA2 (U1.3)
#define TKEY_TS5_CH             3   // PA3 (U1.4)
#define TKEY_TS6_CH             4   // PA4 (U1.5)
#define TKEY_TS7_CH             5   // PA5 (U1.6)

// Capacitive Touch Keys (TP1..TP3 -> TKey / ADC1 channels)
#define TKEY_TP1_CH             7   // PA7 (U1.7)
#define TKEY_TP2_CH             8   // PB0 (U1.8)
#define TKEY_TP3_CH             9   // PB1 (U1.9)

#define TOUCH_SLIDER_COUNT      7
#define TOUCH_KEY_COUNT         3
#define TOUCH_TOTAL_CHANNELS    10

// Expansion headers (for reference)
// J1: SWD / USB (PA13/UDP, PA14/UDM)
// J2: USART1 (PA9 TX, PA10 RX)
// J3: I2C2   (PB10 SCL, PB11 SDA)

#endif
