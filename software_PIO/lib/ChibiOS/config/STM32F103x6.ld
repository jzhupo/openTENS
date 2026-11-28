/* STM32F103C6 layout for ChibiOS CRT, compatible with the PIO GCC 7 linker.
   This device has one Flash bank and one RAM bank. */
ENTRY(Reset_Handler)
MEMORY
{
    flash0 (rx) : ORIGIN = 0x08000000, LENGTH = 32K
    ram0 (rwx) : ORIGIN = 0x20000000, LENGTH = 10K
}
SECTIONS
{
    .vectors :
    {
        __textvectors_base__ = .;
        __vectors_base__ = .;
        KEEP(*(.vectors))
        __vectors_end__ = .;
    } > flash0
    .xtors :
    {
        . = ALIGN(4);
        __init_array_base__ = .;
        KEEP(*(SORT(.init_array.*)))
        KEEP(*(.init_array))
        __init_array_end__ = .;
        __fini_array_base__ = .;
        KEEP(*(.fini_array))
        KEEP(*(SORT(.fini_array.*)))
        __fini_array_end__ = .;
    } > flash0
    .text :
    {
        *(.text .text.*)
        *(.rodata .rodata.*)
        *(.glue_7 .glue_7t)
        *(.gcc*)
        KEEP(*(.init))
        KEEP(*(.fini))
    } > flash0
    .ARM.extab : { *(.ARM.extab* .gnu.linkonce.armextab.*) } > flash0
    .ARM.exidx :
    {
        __exidx_start = .;
        *(.ARM.exidx* .gnu.linkonce.armexidx.*)
        __exidx_end = .;
    } > flash0
    .stacks (NOLOAD) :
    {
        . = ALIGN(8);
        __main_stack_base__ = .;
        . += __main_stack_size__;
        __main_stack_end__ = .;
        __process_stack_base__ = .;
        . += __process_stack_size__;
        __process_stack_end__ = .;
    } > ram0
    .data :
    {
        . = ALIGN(4);
        __data_base__ = .;
        *(.data .data.* .ramtext)
        . = ALIGN(4);
        __data_end__ = .;
    } > ram0 AT > flash0
    __textdata_base__ = LOADADDR(.data);
    .bss (NOLOAD) :
    {
        . = ALIGN(4);
        __bss_base__ = .;
        *(.bss .bss.*)
        *(COMMON)
        . = ALIGN(4);
        __bss_end__ = .;
    } > ram0
    .noinit (NOLOAD) :
    {
        *(.noinit .noinit.*)
        . = ALIGN(8);
        __heap_base__ = .;
        end = .;
    } > ram0
    __heap_end__ = ORIGIN(ram0) + LENGTH(ram0);
}
/* No additional RAM areas are used; the CRT area descriptors are empty. */
__ram0_init_text__ = __bss_end__;
__ram0_init__ = __bss_end__;
__ram0_clear__ = __bss_end__;
__ram0_noinit__ = __bss_end__;
__ram1_init_text__ = __bss_end__;
__ram1_init__ = __bss_end__;
__ram1_clear__ = __bss_end__;
__ram1_noinit__ = __bss_end__;
__ram2_init_text__ = __bss_end__;
__ram2_init__ = __bss_end__;
__ram2_clear__ = __bss_end__;
__ram2_noinit__ = __bss_end__;
__ram3_init_text__ = __bss_end__;
__ram3_init__ = __bss_end__;
__ram3_clear__ = __bss_end__;
__ram3_noinit__ = __bss_end__;
__ram4_init_text__ = __bss_end__;
__ram4_init__ = __bss_end__;
__ram4_clear__ = __bss_end__;
__ram4_noinit__ = __bss_end__;
__ram5_init_text__ = __bss_end__;
__ram5_init__ = __bss_end__;
__ram5_clear__ = __bss_end__;
__ram5_noinit__ = __bss_end__;
__ram6_init_text__ = __bss_end__;
__ram6_init__ = __bss_end__;
__ram6_clear__ = __bss_end__;
__ram6_noinit__ = __bss_end__;
__ram7_init_text__ = __bss_end__;
__ram7_init__ = __bss_end__;
__ram7_clear__ = __bss_end__;
__ram7_noinit__ = __bss_end__;
ASSERT(__heap_base__ <= __heap_end__, "RAM overflow including stacks")
