#ifndef TICK_H
#define TICK_H

#include <stdint.h>

void tick_init(void);
uint32_t tick_get(void);
void tick_reset(void);
void delay_ms(uint32_t ms);

/* Hold the millisecond count. The SysTick interrupt still runs. */
void tick_set_frozen(int frozen);
int tick_is_frozen(void);

#endif