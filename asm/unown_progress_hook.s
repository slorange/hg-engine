.syntax unified
.thumb

.global UnownBattleCaughtIconHook
.thumb_func
UnownBattleCaughtIconHook:
    push {r4, lr}
    movs r2, r4
    bl UnownBattleCaughtIcon
    pop {r4, pc}

.global Summary_ReadMoveType_R5
.thumb_func
Summary_ReadMoveType_R5:
    push {r4, lr}
    movs r2, r5
    bl Summary_ReadMoveType
    pop {r4, pc}

// The battle party screen keeps the entry's Pokémon pointer at r6 + 4.
.global BattleParty_ReadMoveType_hook
.thumb_func
BattleParty_ReadMoveType_hook:
    push {r4, lr}
    ldr r2, [r6, #4]
    bl ReadPokemonMoveType
    pop {r4, pc}

.global Summary_ShowTypeIcon_R4
.thumb_func
Summary_ShowTypeIcon_R4:
    push {r4, lr}
    movs r2, r4
    bl Summary_ShowPokemonTypeIcon
    pop {r4, pc}

.global Summary_ShowTypeIcon_R5
.thumb_func
Summary_ShowTypeIcon_R5:
    push {r5, lr}
    movs r2, r5
    bl Summary_ShowPokemonTypeIcon
    pop {r5, pc}
