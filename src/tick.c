#include "tick.h"
#include "stm32f446.h"
#include "clock.h"

#define TICK_HZ    1000UL

static volatile uint32_t system_ticks;

void SysTick_Handler(void)
{
    system_ticks++;
}

void tick_init(void)
{
    system_ticks = 0;

    SYST_RVR = (SYSCLK_HZ / TICK_HZ) - 1UL; /* 168 MHz / 1 kHz - 1 = 167999 */
    SYST_CVR = 0;
    SYST_CSR = SYST_CSR_ENABLE | SYST_CSR_TICKINT | SYST_CSR_CLKSOURCE;
}

void tick_reset(void)
{
    system_ticks = 0;
}

uint32_t tick_get(void)
{
    return system_ticks;
}

void delay_ms(uint32_t ms)
{
    uint32_t start = tick_get();
    while ((tick_get() - start) < ms) {
    }
}