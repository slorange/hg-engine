.nds
.thumb

// After the map's nonempty tree header check, replace the coordinate and
// Trainer ID lookup. Ecology picks the species from one shared Headbutt pool.
.open "base/overlay/overlay_0001.bin", 0x021E5900
.org 0x02204F2A
    bl 0x0201FD44      // gf_rand returns a 16-bit value
    lsr r0, r0, #14
    beq 0x02204F5C     // 1 in 4: original no-encounter cleanup
    b 0x02204F72       // use the normal six slots for encounter setup
.close
