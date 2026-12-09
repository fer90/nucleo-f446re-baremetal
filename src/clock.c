#include "clock.h"
#include "stm32f446.h"

int clock_hse_ok = 0;

/* Nucleo-F446RE has no HSE crystal (X3 is not fitted). PH0/OSC_IN is the
 * ST-Link MCO, a fixed 8 MHz clock (UM1724). HSEBYP selects that clock.
 * RM0390 RCC_CR: HSEBYP can be written only while HSEON is clear.
 *
 * The spin below runs before the PLL switch, so SYSCLK is still the
 * reset clock (HSI, 16 MHz). The bound is an iteration count, not
 * milliseconds. On timeout the HSE is shut back off and the caller
 * builds the same 168 MHz PLL from HSI. That path also covers a board
 * whose ST-Link is unpowered: the MCO is absent and HSERDY never sets.
 */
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

/* HSI is 16 MHz and is already the system clock out of reset. We never
 * clear HSION. M = 8 puts the VCO input at 2 MHz, the same point the
 * HSE path uses. PLLCFGR is written only while the PLL is stopped.
 *
 *   16 MHz / 8 * 168 / 2 = 168 MHz
 *   VCO = 336 MHz          DS10693 Table 43: 100 to 432 MHz
 *   PLL input = 2.00 MHz   same table: 0.95 to 2.10 MHz
 *   PLLQ = 7 → 48 MHz      unused; table allows up to 75 MHz
 */
static void pll_from_hsi(void)
{
    RCC_CR &= ~RCC_CR_PLLON;
    while (RCC_CR & RCC_CR_PLLRDY) { }

    RCC_PLLCFGR =
        (8UL   << 0)  |  /* PLLM */
        (168UL << 6)  |  /* PLLN */
        (0UL   << 16) |  /* PLLP = /2 (encoding 00) */
        (0UL   << 22) |  /* PLLSRC = HSI */
        (7UL   << 24);   /* PLLQ */

    RCC_CR |= RCC_CR_PLLON;
    while ((RCC_CR & RCC_CR_PLLRDY) == 0) { }
}

/* 8 MHz MCO / 4 * 168 / 2 = 168 MHz. Same VCO and PLLQ as pll_from_hsi. */
static void pll_from_hse(void)
{
    RCC_CR &= ~RCC_CR_PLLON;
    while (RCC_CR & RCC_CR_PLLRDY) { }

    RCC_PLLCFGR =
        (4UL   << 0)  |  /* PLLM */
        (168UL << 6)  |  /* PLLN */
        (0UL   << 16) |  /* PLLP = /2 */
        (1UL   << 22) |  /* PLLSRC = HSE */
        (7UL   << 24);   /* PLLQ */

    RCC_CR |= RCC_CR_PLLON;
    while ((RCC_CR & RCC_CR_PLLRDY) == 0) { }
}

void clock_init(void)
{
    /* Program flash latency before raising SYSCLK, then read it back.
     * RM0390 Table 5, 2.7–3.6 V column: 150 < HCLK ≤ 180 MHz needs 5 WS.
     * The Nucleo rail is 3.3 V. ART (prefetch + I-cache + D-cache) hides
     * those waits on a hit. It does not change the LATENCY the table
     * requires. The full table and the voltage assumptions are in
     * NUCLEO_F446_CONTEXT.md.
     *
     * PWR_CR.VOS is left at its reset value, Scale 1 (RM0390 PWR_CR:
     * 0b11). Scale 1 allows 168 MHz with over-drive off. This image
     * does not enable over-drive, so 180 MHz would be out of spec.
     */
    FLASH_ACR = FLASH_ACR_LATENCY_5WS
              | FLASH_ACR_PRFTEN
              | FLASH_ACR_ICEN
              | FLASH_ACR_DCEN;
    while ((FLASH_ACR & 0xFU) != FLASH_ACR_LATENCY_5WS) {
    }

    /* Prescalers go in before the switch, so APB never sees 168 MHz.
     * AHB  /1 → 168 MHz (max 180)
     * APB1 /4 →  42 MHz (max 45). APB prescaler ≠ 1, so TIM2 clocks at 84.
     * APB2 /2 →  84 MHz (max 90).
     */
    RCC_CFGR &= ~((0xFUL << 4) | (0x7UL << 10) | (0x7UL << 13));
    RCC_CFGR |= RCC_CFGR_PPRE1_DIV4 | RCC_CFGR_PPRE2_DIV2;

    clock_hse_ok = hse_start_bypass();
    if (clock_hse_ok) {
        pll_from_hse();
    } else {
        pll_from_hsi();
    }

    /* Write SW, then wait until SWS reports the PLL. SW alone is the request. */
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
