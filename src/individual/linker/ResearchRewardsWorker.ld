/* Overlay 155 */
OUTPUT_ARCH(arm)
MEMORY {
        rom     : ORIGIN = 0x023C0400, LENGTH = 0x2000
}

SECTIONS {
        .text : {
                KEEP(*(.research_rewards_api))
                *(.text)
                *(.rodata)
                *(.data)
        } >rom
        .bss (NOLOAD) : { *(.bss) *(COMMON) } >rom
        ASSERT(SIZEOF(.bss) == 0, "Research rewards must keep mutable state outside the worker")
}
