/* FontSwap plugin: loaded by the Luma3DS / Azahar plugin loader at 0x07000100 (after the 0x100 PluginHeader).
 * text, rodata, data must be contiguous in this order; bss follows (zeroed by the loader). */
OUTPUT_ARCH(arm)
ENTRY(_start)
SECTIONS
{
    . = 0x07000100;
    .text : { KEEP(*(.text.start)) *(.text .text.* .glue_7 .glue_7t .vfp11_veneer .v4_bx) }
    . = ALIGN(4);
    __rodata_start = .;
    .rodata : { *(.rodata .rodata.*) }
    . = ALIGN(4);
    __data_start = .;
    .data : { *(.data .data.*) }
    . = ALIGN(4);
    __bss_start = .;
    .bss : { *(.bss .bss.* COMMON) }
    . = ALIGN(4);
    __bss_end = .;
    /DISCARD/ : { *(.ARM.exidx*) *(.ARM.extab*) *(.init) *(.fini) *(.init_array*) *(.fini_array*) *(.comment) }
}
