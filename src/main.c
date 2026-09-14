#include "stm32f411.h"
#include "uart.h"
#include "tick.h"
#include "clock.h"
#include "timer.h"
#include "iwdg.h"

typedef enum {
    MODE_RUN = 0,
    MODE_SAFE
} mode_t;

static mode_t mode = MODE_RUN;

static void led_init(void)
{
    RCC_AHB1ENR |= RCC_AHB1ENR_GPIOAEN;

    GPIOA_MODER &= ~(3U << (LED_PIN * 2));
    GPIOA_MODER |=  (1U << (LED_PIN * 2)); /* output */
}

int main(void)
{
    uint32_t last = 0;

    clock_init();
    tim2_init();
    led_init();
    uart_init();
    uart_rx_irq_init();
    tick_init();
    tick_reset();
    tim2_reset();
    iwdg_init();

    if (clock_hse_ok) {
        uart_puts("clk=HSE+PLL168\n");
    } else {
        uart_puts("clk=HSI+PLL168 (HSE fail)\n");
    }

    uart_puts("cmds: h=heartbeat r=reset s=safe g=go\n");

    for (;;) {
        int c = uart_getc_nb();
        if (c >= 0) {
            switch (c) {
            case 'h':
            case 'H':
                uart_puts("hb systick=");
                uart_put_u32(tick_get());
                uart_puts(" tim2=");
                uart_put_u32(tim2_ms());
                uart_puts("\n");
                if (mode == MODE_RUN) {
                    iwdg_kick();
                }
                break;
            case 's':
            case 'S':
                mode = MODE_SAFE;
                uart_puts("SAFE: IWDG kick stopped\n");
                break;
            case 'g':
            case 'G':
                mode = MODE_RUN;
                iwdg_kick();
                uart_puts("RUN: IWDG kick on\n");
                break;
            case 'r':
            case 'R':
                tick_reset();
                tim2_reset();
                uart_puts("counts reset\n");
                break;
            case '\r':
            case '\n':
                break;
            default:
                uart_puts("?\n");
                break;
            }
        }
    
        uint32_t now = tick_get();
        if ((now - last) >= 1000U) {
            last = now;
            GPIOA_ODR ^= (1UL << LED_PIN);
            uart_puts(mode == MODE_RUN ? "RUN " : "SAFE ");
            uart_puts("systick=");
            uart_put_u32(now);
            uart_puts(" tim2=");
            uart_put_u32(tim2_ms());
            uart_puts("\n");
            if (mode == MODE_RUN) {
                iwdg_kick();
            }
        }
    }
}
