/* Overlay 156 */
OUTPUT_ARCH(arm)
MEMORY {
        rom     : ORIGIN = 0x023C0400, LENGTH = 0x2000
}

SECTIONS {
        .text : {
                KEEP(*(.battle_box_picker_api))
                *(.text)
                *(.rodata .rodata.*)
                *(.data .data.*)
        } >rom
        .bss (NOLOAD) : { *(.bss .bss.*) *(COMMON) } >rom
        ASSERT(SIZEOF(.bss) == 0, "Battle Box picker must keep mutable state outside the worker")
}
