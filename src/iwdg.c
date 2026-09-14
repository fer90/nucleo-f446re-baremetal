/* src/iwdg.c — Independent Watchdog (LSI), RM0390 */
#include "iwdg.h"
#include "stm32f446.h"

#define IWDG_KR    (*(volatile uint32_t *)(IWDG_BASE + 0x00))
#define IWDG_PR    (*(volatile uint32_t *)(IWDG_BASE + 0x04))
#define IWDG_RLR   (*(volatile uint32_t *)(IWDG_BASE + 0x08))
#define IWDG_SR    (*(volatile uint32_t *)(IWDG_BASE + 0x0C))

#define IWDG_SR_PVU (1UL << 0)
#define IWDG_SR_RVU (1UL << 1)

#define IWDG_KR_UNLOCK  0x5555UL
#define IWDG_KR_RELOAD  0xAAAAUL
#define IWDG_KR_START   0xCCCCUL

void iwdg_init(void)
{
    /* Optional: bring LSI up before start (start also forces LSI on). */
    RCC_CSR |= RCC_CSR_LSION;
    while ((RCC_CSR & RCC_CSR_LSIRDY) == 0) {
    }

    /*
     * PR/RLR updates need the IWDG running on this silicon. Writing those
     * registers before KR=0xCCCC can leave PVU/RVU stuck forever.
     * Sequence (same idea as ST HAL): start → unlock → PR/RLR → wait → reload.
     *
     * Until reload, the counter runs from reset value 0xFFF with reset
     * prescaler (/4) ≈ 0.5 s @ 32 kHz — enough for this init path.
     * After config: PR=/64, RLR=1999 → ~4 s @ LSI.
     */
    IWDG_KR = IWDG_KR_START;

    IWDG_KR = IWDG_KR_UNLOCK;
    IWDG_PR = 4;          /* /64  → 32 kHz/64 = 500 Hz */
    IWDG_RLR = 1999;      /* 2000 / 500 Hz ≈ 4 s */

    while (IWDG_SR & (IWDG_SR_PVU | IWDG_SR_RVU)) {
    }

    IWDG_KR = IWDG_KR_RELOAD;
}

void iwdg_kick(void)
{
    IWDG_KR = IWDG_KR_RELOAD;
}
