#include "tick.h"
#include "stm32f446.h"
#include "clock.h"

#define TICK_HZ    1000UL

static volatile uint32_t system_ticks;
static volatile uint32_t tick_hold;

void SysTick_Handler(void)
{
    if (tick_hold == 0U) {
        system_ticks++;
    }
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

void tick_set_frozen(int frozen)
{
    tick_hold = frozen ? 1U : 0U;
}

int tick_is_frozen(void)
{
    return tick_hold != 0U;
}