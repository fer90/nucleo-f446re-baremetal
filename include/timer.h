#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>

void tim2_init(void);
uint32_t tim2_ms(void);
void tim2_reset(void);

#endif