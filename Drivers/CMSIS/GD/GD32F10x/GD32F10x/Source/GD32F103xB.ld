/*!
    \file    GD32F103xB.ld
    \brief   Linker script for GD32F103xB (Medium Density) devices
             Flash: 64KB (0x08000000 - 0x0000FFFF)
             SRAM:  20KB (0x20000000 - 0x20004FFF)

    This linker script is designed for use with GCC (arm-none-eabi-gcc)
    and matches the startup_gd32f10x_gcc.s startup file.
*/

ENTRY(Reset_Handler)

/* Memory Regions */
MEMORY
{
    FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 64K
    RAM (rwx)   : ORIGIN = 0x20000000, LENGTH = 20K
}

/* Stack and Heap sizes */
_stack_size = 0x400;     /* 1KB Stack */
_heap_size = 0x200;      /* 512B Heap */

/* Initial stack pointer */
_estack = ORIGIN(RAM) + LENGTH(RAM);

/* Sections */
SECTIONS
{
    /* Vector table - must be at the beginning of Flash */
    .isr_vector :
    {
        . = ALIGN(4);
        _sidata = .;
        KEEP(*(.vector))
        . = ALIGN(4);
    } > FLASH

    /* Code section */
    .text :
    {
        . = ALIGN(4);
        *(.text)
        *(.text*)
        *(.rodata)
        *(.rodata*)
        . = ALIGN(4);
        _etext = .;
    } > FLASH

    /* Read-only data section - stored in flash, copied to RAM at startup */
    .data :
    {
        . = ALIGN(4);
        _sdata = .;
        *(.data)
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } > RAM AT > FLASH

    /* BSS section - zero initialized */
    .bss :
    {
        . = ALIGN(4);
        _sbss = .;
        __bss_start__ = _sbss;
        *(.bss)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
        __bss_end__ = _ebss;
        end = .;
    } > RAM

    /* ARM exception tables */
    .ARM.attributes 0 : { *(.ARM.attributes) }
    .ARM.exidx : { *(.ARM.exidx) }

    /* Heap and stack sections */
    .heap :
    {
        . = ALIGN(4);
        _heap_start = .;
        . = . + _heap_size;
        _heap_end = .;
    } > RAM

    .stack :
    {
        . = ALIGN(4);
        _stack_end = .;
        . = . + _stack_size;
        . = ALIGN(4);
    } > RAM

    /DISCARD/ :
    {
        libc.a (*)
        libm.a (*)
        libgcc.a (*)
    }
}
