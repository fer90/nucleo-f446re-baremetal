/* src/iwdg.c */
#include "iwdg.h"
#include "stm32f411.h"

#define IWDG_BASE  0x40003000UL
#define IWDG_KR    (*(volatile uint32_t *)(IWDG_BASE + 0x00))
#define IWDG_PR    (*(volatile uint32_t *)(IWDG_BASE + 0x04))
#define IWDG_RLR   (*(volatile uint32_t *)(IWDG_BASE + 0x08))
#define IWDG_SR    (*(volatile uint32_t *)(IWDG_BASE + 0x0C))

#define RCC_CSR    (*(volatile uint32_t *)(RCC_BASE + 0x74))
#define RCC_CSR_LSION  (1UL << 0)
#define RCC_CSR_LSIRDY (1UL << 1)

#define IWDG_KR_UNLOCK  0x5555UL
#define IWDG_KR_RELOAD  0xAAAAUL
#define IWDG_KR_START   0xCCCCUL

void iwdg_init(void)
{
    RCC_CSR |= RCC_CSR_LSION;
    while ((RCC_CSR & RCC_CSR_LSIRDY) == 0) {
    }

    IWDG_KR = IWDG_KR_UNLOCK;
    IWDG_PR = 4;          /* /64  → 32 kHz/64 = 500 Hz */
    IWDG_RLR = 1999;      /* 2000 / 500 Hz ≈ 4 s */
    while (IWDG_SR != 0) {
    }
    IWDG_KR = IWDG_KR_START;
}

void iwdg_kick(void)
{
    IWDG_KR = IWDG_KR_RELOAD;
}