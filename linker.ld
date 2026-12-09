/* STM32F446RE (DS10693): 512 KB flash at 0x08000000, 128 KB SRAM at
 * 0x20000000. No heap. The stack grows down from _estack toward .bss.
 *
 * startup.s copies .data and clears .bss one word at a time, so every
 * region ends on a 4-byte boundary.
 */

MEMORY
{
    FLASH (rx) : ORIGIN = 0x08000000, LENGTH = 512K
    SRAM (rwx) : ORIGIN = 0x20000000, LENGTH = 128K
}

ENTRY(Reset_Handler)

SECTIONS
{
    /* First section, so the vector table is at the flash base. */
    .isr_vector : {
        . = ALIGN(4);
        KEEP(*(.isr_vector))
    } > FLASH

    .text : {
        . = ALIGN(4);
        *(.text*)
        *(.rodata*)
        . = ALIGN(4);
        _etext = .;
    } > FLASH

    /* VMA in SRAM, LMA in flash. _sidata is where the word copy starts. */
    .data : {
        . = ALIGN(4);
        _sdata = .;
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } > SRAM AT > FLASH

    _sidata = LOADADDR(.data);

    .bss : {
        . = ALIGN(4);
        _sbss = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
    } > SRAM

    /* Initial MSP. The CPU reads it from the vector table, not by name. */
    _estack = ORIGIN(SRAM) + LENGTH(SRAM);
}
