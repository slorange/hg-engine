/* Overlay 154 */
OUTPUT_ARCH(arm)
MEMORY {
        rom     : ORIGIN = 0x023C0400, LENGTH = 0x2000
}

SECTIONS {
        .text : {
                KEEP(*(.battle_worker_api))
                *(.text)
                *(.rodata)
                *(.data)
        } >rom
        .bss (NOLOAD) : { *(.bss) *(COMMON) } >rom
        ASSERT(SIZEOF(.bss) == 0, "Battle workers must keep mutable task state resident")
}
