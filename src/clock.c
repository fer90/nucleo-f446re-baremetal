#include "clock.h"
#include "stm32f446.h"

int clock_hse_ok = 0;

static int hse_start_bypass(void)
{
    RCC_CR &= ~(RCC_CR_HSEON | RCC_CR_HSEBYP);
    while (RCC_CR & RCC_CR_HSERDY) { }

    RCC_CR |= RCC_CR_HSEBYP;
    RCC_CR |= RCC_CR_HSEON;

    for (uint32_t i = 0; i < 1000000UL; i++) {
        if (RCC_CR & RCC_CR_HSERDY) {
            return 1;
        }
    }
    RCC_CR &= ~(RCC_CR_HSEON | RCC_CR_HSEBYP);
    return 0;
}

static void pll_from_hsi(void)
{
    RCC_CR &= ~RCC_CR_PLLON;
    while (RCC_CR & RCC_CR_PLLRDY) { }

    RCC_PLLCFGR =
        (8UL  << 0)  |   /* M: 16/8 = 2 MHz */
        (168UL << 6) |
        (0UL  << 16) |
        (0UL  << 22) |   /* PLLSRC = HSI */
        (7UL  << 24);

    RCC_CR |= RCC_CR_PLLON;
    while ((RCC_CR & RCC_CR_PLLRDY) == 0) { }
}

static void pll_from_hse(void)
{
    RCC_CR &= ~RCC_CR_PLLON;
    while (RCC_CR & RCC_CR_PLLRDY) { }

    RCC_PLLCFGR =
        (4UL   << 0)  |  /* M: 8/4 = 2 MHz */
        (168UL << 6)  |
        (0UL   << 16) |
        (1UL   << 22) |  /* PLLSRC = HSE */
        (7UL   << 24);

    RCC_CR |= RCC_CR_PLLON;
    while ((RCC_CR & RCC_CR_PLLRDY) == 0) { }
}

void clock_init(void)
{
    /* 1. Flash wait states for 168 MHz @ 3.3 V (need 5 WS) */
    FLASH_ACR = FLASH_ACR_LATENCY_5WS
              | FLASH_ACR_PRFTEN
              | FLASH_ACR_ICEN
              | FLASH_ACR_DCEN;
    while ((FLASH_ACR & 0xFU) != FLASH_ACR_LATENCY_5WS) {
    }

    /* 2. Prescalers BEFORE switching to PLL
     *    AHB  /1 → 168 MHz
     *    APB1 /4 →  42 MHz  (max 45)
     *    APB2 /2 →  84 MHz  (max 90)
     */
    RCC_CFGR &= ~((0xFUL << 4) | (0x7UL << 10) | (0x7UL << 13));
    RCC_CFGR |= RCC_CFGR_PPRE1_DIV4 | RCC_CFGR_PPRE2_DIV2;

    /* 3. PLL: HSI 16 MHz / M=8 * N=168 / P=2 = 168 MHz
     *    VCO = 2 MHz * 168 = 336 MHz (legal)
     *    PLLQ = 7 → 48 MHz (unused now, legal)
     */
    clock_hse_ok = hse_start_bypass();
    if (clock_hse_ok) {
        pll_from_hse();
    } else {
        pll_from_hsi();
    }

    /* 4. SYSCLK = PLL */
    RCC_CFGR = (RCC_CFGR & ~3UL) | RCC_CFGR_SW_PLL;
    while ((RCC_CFGR & RCC_CFGR_SWS_MSK) != RCC_CFGR_SWS_PLL) {
    }
}

uint32_t clock_take_reset_flags(void)
{
    uint32_t flags = RCC_CSR & RCC_CSR_RSTF_MSK;
    RCC_CSR |= RCC_CSR_RMVF;
    return flags;
}