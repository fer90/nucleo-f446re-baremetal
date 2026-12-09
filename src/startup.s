.syntax unified
.cpu cortex-m4
.thumb

/* Reset path and vector table for this STM32F446RE image.
 *
 * On reset the core loads SP from the first word and the PC from the
 * second, so Reset_Handler does not touch the stack pointer. The table
 * is the first section in flash. VTOR is left at its reset value, 0,
 * which aliases the flash base 0x08000000. BOOT0 is low on the Nucleo.
 *
 * External entries stop at USART2 (IRQ 38). This image enables only
 * SysTick, TIM2, and USART2. Any other IRQ, and every fault handler,
 * aliases Default_Handler and spins. The main loop then stops kicking
 * the IWDG, and the watchdog resets the chip.
 *
 * The build uses -mfloat-abi=soft and never enables the FPU. CP10 and
 * CP11 stay disabled. Linking a hard-float object would HardFault.
 *
 * .data / .bss walks below are word stores. linker.ld aligns both ends.
 */

.global Reset_Handler
.global Default_Handler

.section .isr_vector, "a", %progbits
.align 8

.word _estack
.word Reset_Handler
.word NMI_Handler
.word HardFault_Handler
.word MemManage_Handler
.word BusFault_Handler
.word UsageFault_Handler
.word 0
.word 0
.word 0
.word 0
.word SVC_Handler
.word DebugMon_Handler
.word 0
.word PendSV_Handler
.word SysTick_Handler
.word Default_Handler   /* IRQ 0  WWDG */
.word Default_Handler   /* 1  PVD */
.word Default_Handler   /* 2  TAMP_STAMP */
.word Default_Handler   /* 3  RTC_WKUP */
.word Default_Handler   /* 4  FLASH */
.word Default_Handler   /* 5  RCC */
.word Default_Handler   /* 6  EXTI0 */
.word Default_Handler   /* 7  EXTI1 */
.word Default_Handler   /* 8  EXTI2 */
.word Default_Handler   /* 9  EXTI3 */
.word Default_Handler   /* 10 EXTI4 */
.word Default_Handler   /* 11 DMA1_Stream0 */
.word Default_Handler   /* 12 DMA1_Stream1 */
.word Default_Handler   /* 13 DMA1_Stream2 */
.word Default_Handler   /* 14 DMA1_Stream3 */
.word Default_Handler   /* 15 DMA1_Stream4 */
.word Default_Handler   /* 16 DMA1_Stream5 */
.word Default_Handler   /* 17 DMA1_Stream6 */
.word Default_Handler   /* 18 ADC */
.word Default_Handler   /* 19 CAN1_TX */
.word Default_Handler   /* 20 CAN1_RX0 */
.word Default_Handler   /* 21 CAN1_RX1 */
.word Default_Handler   /* 22 CAN1_SCE */
.word Default_Handler   /* 23 EXTI9_5 */
.word Default_Handler   /* 24 TIM1_BRK_TIM9 */
.word Default_Handler   /* 25 TIM1_UP_TIM10 */
.word Default_Handler   /* 26 TIM1_TRG_COM_TIM11 */
.word Default_Handler   /* 27 TIM1_CC */
.word TIM2_IRQHandler   /* 28 TIM2 */
.word Default_Handler   /* 29 TIM3 */
.word Default_Handler   /* 30 TIM4 */
.word Default_Handler   /* 31 I2C1_EV */
.word Default_Handler   /* 32 I2C1_ER */
.word Default_Handler   /* 33 I2C2_EV */
.word Default_Handler   /* 34 I2C2_ER */
.word Default_Handler   /* 35 SPI1 */
.word Default_Handler   /* 36 SPI2 */
.word Default_Handler   /* 37 USART1 */
.word USART2_IRQHandler /* 38 USART2 */

.weak NMI_Handler
.thumb_set NMI_Handler, Default_Handler
.weak HardFault_Handler
.thumb_set HardFault_Handler, Default_Handler
.weak MemManage_Handler
.thumb_set MemManage_Handler, Default_Handler
.weak BusFault_Handler
.thumb_set BusFault_Handler, Default_Handler
.weak UsageFault_Handler
.thumb_set UsageFault_Handler, Default_Handler
.weak SVC_Handler
.thumb_set SVC_Handler, Default_Handler
.weak DebugMon_Handler
.thumb_set DebugMon_Handler, Default_Handler
.weak PendSV_Handler
.thumb_set PendSV_Handler, Default_Handler
.weak SysTick_Handler
.thumb_set SysTick_Handler, Default_Handler
.weak TIM2_IRQHandler
.thumb_set TIM2_IRQHandler, Default_Handler
.weak USART2_IRQHandler
.thumb_set USART2_IRQHandler, Default_Handler

.section .text.Reset_Handler, "ax", %progbits
.thumb_func
Reset_Handler:
    /* Copy .data from its LMA in flash (_sidata) to SRAM. Empty .data
     * ( _sdata == _edata ) skips the loop. */
    ldr r0, =_sidata
    ldr r1, =_sdata
    ldr r2, =_edata
copy_data:
    cmp r1, r2
    bcs copy_data_done
    ldr r3, [r0], #4
    str r3, [r1], #4
    b copy_data
copy_data_done:

    ldr r0, =_sbss
    ldr r1, =_ebss
    movs r2, #0
zero_bss:
    cmp r0, r1
    bcs zero_bss_done
    str r2, [r0], #4
    b zero_bss
zero_bss_done:

    bl main

hang:
    b hang

.section .text.Default_Handler, "ax", %progbits
.thumb_func
Default_Handler:
    b Default_Handler
