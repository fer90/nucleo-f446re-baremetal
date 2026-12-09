#ifndef CLOCK_H
#define CLOCK_H

#include <stdint.h>

/* Both the HSE-bypass path and the HSI fallback produce this tree.
 * NUCLEO_F446_CONTEXT.md has the diagram and the wait-state reasoning.
 */
#define SYSCLK_HZ 168000000UL
#define APB1_HZ    42000000UL
#define APB2_HZ    84000000UL

void clock_init(void);

/* Snapshot RCC_CSR reset flags, then clear them (RMVF). Call once at boot. */
uint32_t clock_take_reset_flags(void);

extern int clock_hse_ok;  /* 1 if PLL input is HSE */

#endif