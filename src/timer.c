#include "timer.h"
#include "stm32f446.h"
#include "clock.h"

#define TIM2_CLK_HZ  (APB1_HZ * 2UL)  /* 84 MHz: APB1 prescaler != 1 */
#define NVIC_ISER0 (*(volatile uint32_t *)(0xE000E100UL))

static volatile uint32_t tim2_ticks;

void TIM2_IRQHandler(void)
{
    if (TIM2_SR & TIM_SR_UIF) {
        TIM2_SR = ~TIM_SR_UIF;
        tim2_ticks++;
    }
}

void tim2_init(void)
{
    tim2_ticks = 0;

    RCC_APB1ENR |= RCC_APB1ENR_TIM2EN;

    /* 84 MHz / 84 = 1 MHz counter, ARR=999 → 1 kHz overflow */
    TIM2_PSC = (TIM2_CLK_HZ / 1000000UL) - 1UL; /* 83 */
    TIM2_ARR = 1000UL - 1UL;
    TIM2_CNT = 0;
    TIM2_SR  = 0;
    TIM2_DIER = TIM_DIER_UIE;
    TIM2_CR1 = TIM_CR1_CEN;

    NVIC_ISER0 = (1UL << 28);
}

void tim2_reset(void)
{
    tim2_ticks = 0;
    TIM2_CNT = 0;
}

uint32_t tim2_ms(void)
{
    return tim2_ticks;
}