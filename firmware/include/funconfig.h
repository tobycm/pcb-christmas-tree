#ifndef _FUNCONFIG_H
#define _FUNCONFIG_H

// CH32V203F8U6 runs from internal 8 MHz HSI * 18 PLL = 144 MHz (no external crystal on base PCB)
#define FUNCONF_USE_HSI           1
#define FUNCONF_USE_PLL           1
#define FUNCONF_PLL_MULTIPLIER    18
#define FUNCONF_USE_DEBUGPRINTF   1

#endif
