#ifndef STM32F411_H
#define STM32F411_H

#include <stdint.h>

#define PERIPH_BASE   0x40000000UL
#define APB1PERIPH    (PERIPH_BASE + 0x00000000UL)
#define AHB1PERIPH    (PERIPH_BASE + 0x00020000UL)

#define GPIOA_BASE    (AHB1PERIPH + 0x0000UL)
#define RCC_BASE      (AHB1PERIPH + 0x3800UL)
#define USART2_BASE   (APB1PERIPH + 0x4400UL)

#define RCC_AHB1ENR   (*(volatile uint32_t *)(RCC_BASE + 0x30))
#define RCC_APB1ENR   (*(volatile uint32_t *)(RCC_BASE + 0x40))

#define GPIOA_MODER   (*(volatile uint32_t *)(GPIOA_BASE + 0x00))
#define GPIOA_ODR     (*(volatile uint32_t *)(GPIOA_BASE + 0x14))
#define GPIOA_BSRR    (*(volatile uint32_t *)(GPIOA_BASE + 0x18))
#define GPIOA_AFRL    (*(volatile uint32_t *)(GPIOA_BASE + 0x20))

#define USART2_SR     (*(volatile uint32_t *)(USART2_BASE + 0x00))
#define USART2_DR     (*(volatile uint32_t *)(USART2_BASE + 0x04))
#define USART2_BRR    (*(volatile uint32_t *)(USART2_BASE + 0x08))
#define USART2_CR1    (*(volatile uint32_t *)(USART2_BASE + 0x0C))

#define RCC_AHB1ENR_GPIOAEN  (1UL << 0)
#define RCC_APB1ENR_USART2EN (1UL << 17)

#define USART_SR_TXE  (1UL << 7)
#define USART_SR_RXNE (1UL << 5)
#define USART_CR1_RE  (1UL << 2)
#define USART_CR1_TE  (1UL << 3)
#define USART_CR1_UE  (1UL << 13)

#define NVIC_ISER1        (*(volatile uint32_t *)(0xE000E104UL))
#define USART_CR1_RXNEIE  (1UL << 5)
#define USART_SR_ORE      (1UL << 3)

#define LED_PIN 5U  /* PA5 = LD2 */

/* Cortex-M SysTick (ARM PPB, not ST) */
#define SYST_CSR   (*(volatile uint32_t *)(0xE000E010UL))
#define SYST_RVR   (*(volatile uint32_t *)(0xE000E014UL))
#define SYST_CVR   (*(volatile uint32_t *)(0xE000E018UL))

#define SYST_CSR_ENABLE    (1UL << 0)
#define SYST_CSR_TICKINT   (1UL << 1)
#define SYST_CSR_CLKSOURCE (1UL << 2)

#define RCC_CR      (*(volatile uint32_t *)(RCC_BASE + 0x00))
#define RCC_PLLCFGR (*(volatile uint32_t *)(RCC_BASE + 0x04))
#define RCC_CFGR    (*(volatile uint32_t *)(RCC_BASE + 0x08))

#define FLASH_BASE_R  0x40023C00UL
#define FLASH_ACR     (*(volatile uint32_t *)(FLASH_BASE_R + 0x00))

#define FLASH_ACR_LATENCY_5WS (5UL)
#define FLASH_ACR_PRFTEN      (1UL << 8)
#define FLASH_ACR_ICEN        (1UL << 9)
#define FLASH_ACR_DCEN        (1UL << 10)

// HSI Clock
#define RCC_CR_HSION   (1UL << 0)
#define RCC_CR_HSIRDY  (1UL << 1)
#define RCC_CR_PLLON   (1UL << 24)
#define RCC_CR_PLLRDY  (1UL << 25)

// HSE Clock
#define RCC_CR_HSEON   (1UL << 16)
#define RCC_CR_HSERDY  (1UL << 17)
#define RCC_CR_HSEBYP  (1UL << 18)
#define RCC_PLLCFGR_PLLSRC_HSE (1UL << 22)

#define RCC_CFGR_SW_PLL   (2UL << 0)
#define RCC_CFGR_SWS_PLL  (2UL << 2)
#define RCC_CFGR_SWS_MSK  (3UL << 2)
#define RCC_CFGR_PPRE1_DIV4 (5UL << 10) /* APB1 /4 */
#define RCC_CFGR_PPRE2_DIV2 (4UL << 13) /* APB2 /2 */

#define TIM2_BASE  0x40000000UL
#define TIM2_CR1   (*(volatile uint32_t *)(TIM2_BASE + 0x00))
#define TIM2_PSC   (*(volatile uint32_t *)(TIM2_BASE + 0x28))
#define TIM2_ARR   (*(volatile uint32_t *)(TIM2_BASE + 0x2C))
#define TIM2_CNT   (*(volatile uint32_t *)(TIM2_BASE + 0x24))
#define TIM2_SR    (*(volatile uint32_t *)(TIM2_BASE + 0x10))
#define TIM2_DIER  (*(volatile uint32_t *)(TIM2_BASE + 0x0C))

#define RCC_APB1ENR_TIM2EN (1UL << 0)
#define TIM_CR1_CEN        (1UL << 0)
#define TIM_DIER_UIE       (1UL << 0)
#define TIM_SR_UIF         (1UL << 0)

#endif