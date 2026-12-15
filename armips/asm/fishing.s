.nds
.thumb

// Scale the A-button window after the rod and follower bonuses are combined.
// The separate wait for a bite at task + 0x14 stays at normal speed.
.open "base/overlay/overlay_0001.bin", 0x021E5900
.org 0x021FC87A
.area 0xE
    add r0, r1, r0
    lsl r0, r0, #2
    str r0, [r4, #0x18]
    mov r0, #4
    str r0, [r4, #0xC]
    mov r0, #1
    pop {r4, pc}
.endarea
.close
