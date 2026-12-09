/* SysTick counts HCLK. TIM2 counts the APB1 timer clock.
 * They are independent interrupt sources. A stuck one is a fault. */
#include "timebase.h"

static int skew_over_limit(int32_t skew)
{
    if (skew < 0) {
        if (skew == (int32_t)0x80000000) {
            return 1;
        }
        skew = -skew;
    }
    return skew > (int32_t)TIMEBASE_SKEW_LIMIT_MS;
}

void timebase_init(timebase_t *t)
{
    t->streak = 0;
    t->faults = 0;
    t->skew_ms = 0;
    t->latched = 0;
}

int timebase_sample(timebase_t *t, uint32_t systick_ms, uint32_t tim2_ms)
{
    t->skew_ms = (int32_t)(systick_ms - tim2_ms);

    if (skew_over_limit(t->skew_ms)) {
        if (t->streak < 0xFFFFFFFFU) {
            t->streak++;
        }
    } else {
        t->streak = 0;
    }

    if (!t->latched && t->streak >= TIMEBASE_FAULT_STREAK) {
        t->latched = 1;
        if (t->faults < 0xFFFFFFFFU) {
            t->faults++;
        }
        return 1;
    }
    return 0;
}

void timebase_clear(timebase_t *t)
{
    t->streak = 0;
    t->latched = 0;
}
