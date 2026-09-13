.syntax unified
.cpu cortex-m4
.thumb

.global Reset_Handler
.global Default_Handler

.section .isr_vector, "a", %progbits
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
.word Default_Handler /* IRQ0  WWDG */
.word Default_Handler /* 1 */
.word Default_Handler /* 2 */
.word Default_Handler /* 3 */
.word Default_Handler /* 4 */
.word Default_Handler /* 5 */
.word Default_Handler /* 6 */
.word Default_Handler /* 7 */
.word Default_Handler /* 8 */
.word Default_Handler /* 9 */
.word Default_Handler /* 10 */
.word Default_Handler /* 11 */
.word Default_Handler /* 12 */
.word Default_Handler /* 13 */
.word Default_Handler /* 14 */
.word Default_Handler /* 15 */
.word Default_Handler /* 16 */
.word Default_Handler /* 17 */
.word Default_Handler /* 18 */
.word Default_Handler /* 19 */
.word Default_Handler /* 20 */
.word Default_Handler /* 21 */
.word Default_Handler /* 22 */
.word Default_Handler /* 23 */
.word Default_Handler /* 24 */
.word Default_Handler /* 25 */
.word Default_Handler /* 26 */
.word Default_Handler /* 27 */
.word TIM2_IRQHandler /* 28 TIM2 */
.word Default_Handler /* 29 TIM3 */
.word Default_Handler /* 30 TIM4 */
.word Default_Handler /* 31 I2C1_EV */
.word Default_Handler /* 32 I2C1_ER */
.word Default_Handler /* 33 I2C2_EV */
.word Default_Handler /* 34 I2C2_ER */
.word Default_Handler /* 35 SPI1 */
.word Default_Handler /* 36 SPI2 */
.word Default_Handler /* 37 USART1 */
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
