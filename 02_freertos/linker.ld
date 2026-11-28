/* Memory layout */

MEMORY
{
    CODE_RAM (rx)  : ORIGIN = 0x00000000, LENGTH = 0x00400000
    RAM (rwx)   : ORIGIN = 0x20000000, LENGTH = 0x00400000
}

ENTRY(Reset_Handler)

SECTIONS
{
    .isr_vector ORIGIN(CODE_RAM) :
    {
        __vector_table_start = .;
        KEEP(*(.isr_vector))
    } > CODE_RAM

    .text :
    {
        *(.text)
        *(.text*)
    } > CODE_RAM

    .rodata :
    {
        *(.rodata)
        *(.rodata*)
    } > CODE_RAM

    .ARM.extab :
    {
        *(.ARM.extab*)
    } > CODE_RAM

    .ARM.exidx :
    {
        *(.ARM.exidx*)
    } > CODE_RAM

    .data :
    {
        . = ALIGN(4);
        _sdata = .;
        *(.data)
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } > RAM AT > CODE_RAM

    _sidata = LOADADDR(.data);

    .bss :
    {
        . = ALIGN(4);
        _sbss = .;
        *(.bss)
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
    } > RAM
}

_estack = ORIGIN(RAM) + LENGTH(RAM);

ASSERT((_estack & 7) == 0, "Stack must be 8-byte aligned");
ASSERT(_ebss <= _estack, "RAM overflow")
