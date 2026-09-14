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
#define IWDG_SR_PVU (1UL << 0)
#define IWDG_SR_RVU (1UL << 1)

#define IWDG_KR_UNLOCK  0x5555UL
#define IWDG_KR_RELOAD  0xAAAAUL
#define IWDG_KR_START   0xCCCCUL

void iwdg_init(void)
{
    /* Optional but nice: bring LSI up before starting IWDG. */
    RCC_CSR |= RCC_CSR_LSION;
    while ((RCC_CSR & RCC_CSR_LSIRDY) == 0) {
    }

    /*
     * On STM32F411, PR/RLR updates (and PVU/RVU clearing) need the IWDG
     * running. Writing those registers before KR=0xCCCC can leave PVU/RVU
     * stuck forever — classic hang. Match the HAL sequence:
     *   1) start  2) unlock  3) write PR/RLR  4) wait  5) reload
     *
     * Until reload, the counter runs from the reset value 0xFFF with the
     * reset prescaler (/4) ≈ 0.5 s @ 32 kHz — plenty for this init path.
     */
    IWDG_KR = IWDG_KR_START;

    IWDG_KR = IWDG_KR_UNLOCK;
    IWDG_PR = 4;          /* /64  → 32 kHz/64 = 500 Hz */
    IWDG_RLR = 1999;      /* 2000 / 500 Hz ≈ 4 s */

    while (IWDG_SR & (IWDG_SR_PVU | IWDG_SR_RVU)) {
    }

    /* Apply the new reload value immediately. */
    IWDG_KR = IWDG_KR_RELOAD;
}

void iwdg_kick(void)
{
    IWDG_KR = IWDG_KR_RELOAD;
}
