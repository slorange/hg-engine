.nds
.thumb

.open "base/overlay/overlay_0101.bin", 0x021E7740

// Append two sprites after the 11 fixed sprites and 100 map pins. The
// existing sprite manager handles their movement, animation, and cleanup.
.org 0x021E887A
    mov r0, 113
.org 0x021E8A96
    bl UnownMapMarkerTemplate
.org 0x021E8ACE
    bl UnownMapMarkerAnimation
.org 0x021E8AD8
    cmp r6, 102
.org 0x021E9CBE
    cmp r5, 102 // Translate the two appended sprites with the map pins.

// Render both additions through the native roamer marker loop.
.org 0x021EA394
    bl UnownMapMarkerSlot
    nop
    nop
    nop
    nop
    nop
.org 0x021EA3CE
    bl UnownMapMarkerLookup
.org 0x021EA4B8
    cmp r7, 6

// When the map hides its roamer markers, hide the two appended sprites too.
.org 0x021EA642
    bl UnownMapHideMarkers

.org 0x021FB320
.area 0x100, 0
UnownMapMarkerTemplate:
    cmp r6, 100
    blo @@pin
    ldr r2, =0x021F7E58 // Native roamer sprite template.
    b @@ready
@@pin:
    ldr r2, =0x021F7B3C // Native map pin sprite template.
@@ready:
    mov r0, r1
    bx lr

UnownMapMarkerAnimation:
    push {r4, lr}
    mov r4, r0
    bl 0x0202484C // Preserve the native sprite setup.
    cmp r6, 100
    blo @@done
    mov r0, r4
    mov r1, r6
    sub r1, 88 // Sequences 12 and 13 are Unown ! and ?.
    bl 0x020248F0 // Select the animation sequence.
@@done:
    pop {r4, pc}

UnownMapMarkerSlot:
    cmp r7, 4
    bhs @@unown
    add r5, r7, 7
    lsl r0, r7, 1
    add r1, r4, r0
    ldr r0, =0x9E8 // Native map IDs for the four roamer sprites.
    ldrh r1, [r1, r0]
    bx lr
@@unown:
    push {r4, r6, r7, lr}
    mov r5, r7
    add r5, 107 // Sprite 111 for !, sprite 112 for ?.
    sub r7, 4
    ldr r0, [r4, 0x10]
    ldr r4, [r0, 0x24] // Map context's SaveData pointer.
    mov r0, r4
    bl 0x0202A954 // Sav2_Misc_get
    ldr r1, =0x29E // SAVE_MISC_DATA.unownRoamerRoute
    add r1, r1, r7
    ldrb r6, [r0, r1]
    sub r6, 1
    cmp r6, 15 // Excludes unplaced (0) and knocked out (255).
    bhi @@hidden
    mov r0, r4
    bl 0x0202A634 // SaveData_GetDexPtr
    mov r1, 0x94
    lsl r1, r1, 1 // Save_DexData.unownCaughtOrder (+0x128).
    add r0, r0, r1
    add r1, r7, 0
    add r1, 26 // Punctuation forms follow A through Z.
    mov r2, 28
@@caughtLoop:
    ldrb r3, [r0]
    cmp r3, 28 // End of the caught form list.
    bhs @@route
    cmp r3, r1
    beq @@hidden
    add r0, 1
    sub r2, 1
    bne @@caughtLoop
@@route:
    // Match sUnownRoamerMaps: Johto map IDs 33–48, Kanto 9–25
    // with Route 12 (map ID 20) omitted.
    mov r1, r6
    cmp r7, 0
    bne @@kanto
    add r1, 33
    pop {r4, r6, r7, pc}
@@kanto:
    cmp r1, 11
    blo @@kantoStart
    add r1, 1
@@kantoStart:
    add r1, 9
    pop {r4, r6, r7, pc}
@@hidden:
    mov r1, 0
    pop {r4, r6, r7, pc}

UnownMapMarkerLookup:
    push {r3, lr}
    bl 0x021EA758 // Resolve a map ID in the active map's route table.
    cmp r0, 0
    beq @@missing
    pop {r3, pc}
@@missing:
    // The map can omit a route. Use the loop's existing hide path.
    pop {r2, r3}
    ldr r3, =0x021EA3A7
    bx r3

UnownMapHideMarkers:
    cmp r4, 10
    bgt @@appended
    ldr r0, =0x021EA637 // Continue the native hide loop.
    bx r0
@@appended:
    push {r4, lr}
    // The native hide loop leaves r5 pointing at sprite 11.
    mov r4, r5
    mov r0, 250
    lsl r0, r0, 4 // (111 - 11) * 0x28
    add r4, r4, r0
    ldr r0, [r4, 0x20]
    mov r1, 0
    bl 0x02024830 // Sprite_SetDrawFlag
    add r4, 0x28
    ldr r0, [r4, 0x20]
    mov r1, 0
    bl 0x02024830
    pop {r4, pc}
.pool
.endarea
.close
