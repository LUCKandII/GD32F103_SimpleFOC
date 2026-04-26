/*!
    \file    GD32F103xB.ld
    \brief   Linker script for GD32F103xB (Medium Density) devices
             Flash: 64KB (0x00000000 - 0x0000FFFF)
             SRAM:  20KB (0x20000000 - 0x20004FFF)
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

SECTIONS
{
    /* Code section */
    .text :
    {
        . = ALIGN(4);
        _stext = .;
        *(.vectors)
        *(.text)
        *(.text*)
        *(.rodata)
        *(.rodata*)
        . = ALIGN(4);
        _etext = .;
    } > FLASH

    /* Read-only data section */
    .data :
    {
        . = ALIGN(4);
        _sdata = .;
        *(.data)
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } > RAM AT > FLASH

    /* BSS section */
    .bss :
    {
        . = ALIGN(4);
        _sbss = .;
        *(.bss)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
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
        _estack = .;
        . = . + _stack_size;
        _stack_end = .;
        __StackTop = .;
        __StackLimit = _stack_end;
    } > RAM

    /DISCARD/ :
    {
        libc.a (*)
        libm.a (*)
        libgcc.a (*)
    }
}
