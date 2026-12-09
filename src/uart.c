#include "uart.h"
#include "stm32f446.h"
#include "clock.h"

#define RX_CAP 16
static volatile uint8_t rx_buf[RX_CAP];
/* head: IRQ producer; tail: main consumer. Single-byte indices are atomic
 * on Cortex-M4 — no critical section yet (deliberate, keep it simple). */
static volatile uint8_t rx_head;
static volatile uint8_t rx_tail;

void USART2_IRQHandler(void)
{
    uint32_t sr = USART2_SR;

    if (sr & USART_SR_RXNE) {
        uint8_t b = (uint8_t)USART2_DR;
        uint8_t next = (uint8_t)((rx_head + 1U) % RX_CAP);
        if (next != rx_tail) {
            rx_buf[rx_head] = b;
            rx_head = next;
        }
        /* else drop (queue full) */
    } else if (sr & USART_SR_ORE) {
        (void)USART2_DR; /* clear overrun */
    }
}

void uart_init(void)
{
    RCC_AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC_APB1ENR |= RCC_APB1ENR_USART2EN;

    /* PA2, PA3 = AF Function Mode */
    GPIOA_MODER &= ~((3U << (2 * 2)) | (3U << (3 * 2)));
    GPIOA_MODER |=  ((2U << (2 * 2)) | (2U << (3 * 2)));

    /* AF7 = USART2 */
    GPIOA_AFRL &= ~((0xFU << (2 * 4)) | (0xFU << (3 * 4)));
    GPIOA_AFRL |=  ((7U   << (2 * 4)) | (7U   << (3 * 4)));

    /* 115200 at APB1=42 MHz, OVER16 */
    USART2_BRR = 365;
    USART2_CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE;
}

void uart_putc(char c)
{
    while ((USART2_SR & USART_SR_TXE) == 0) {
    }
    USART2_DR = (uint32_t)c;
}

void uart_puts(const char *s)
{
    while (*s) {
        if (*s == '\n') {
            uart_putc('\r');
        }
        uart_putc(*s++);
    }
}

void uart_put_u32(uint32_t n)
{
    char buf[10];
    int i = 0;

    if (n == 0) {
        uart_putc('0');
        return;
    }
    while (n > 0) {
        buf[i++] = (char)('0' + (n % 10));
        n /= 10;
    }
    while (i--) {
        uart_putc(buf[i]);
    }
}

void uart_put_i32(int32_t n)
{
    if (n < 0) {
        uart_putc('-');
        /* INT32_MIN cannot be negated. */
        uart_put_u32((uint32_t)(-(n + 1)) + 1U);
        return;
    }
    uart_put_u32((uint32_t)n);
}

int uart_getc_nb(void)
{
    if (rx_head == rx_tail) {
        return -1;
    }
    int c = rx_buf[rx_tail];
    rx_tail = (uint8_t)((rx_tail + 1U) % RX_CAP);
    return c;
}

void uart_rx_irq_init(void)
{
    rx_head = 0;
    rx_tail = 0;
    USART2_CR1 |= USART_CR1_RXNEIE;
    NVIC_ISER1 = (1UL << 6);
}