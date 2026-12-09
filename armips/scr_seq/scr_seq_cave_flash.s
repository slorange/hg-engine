.nds
.thumb
.include "armips/include/scriptmacros.s"
.include "armips/include/vars.s"

.create "build/cave_flash.bin", 0
    lockall
    // Command 31 takes a 24-bit move argument. Flash is move 148.
    RunNewCommand 31, 148
    .byte 0
    compare VAR_SPECIAL_RESULT, 6
    goto_if_eq blocked
    copyvar VAR_SPECIAL_x8004, VAR_SPECIAL_RESULT
    fade_screen 6, 1, 0, RGB_BLACK
    wait_fade
    RunNewCommand 34, 0
    fade_screen 6, 1, 1, RGB_BLACK
    wait_fade
    RunNewCommand 32, VAR_SPECIAL_x8004
    non_npc_msg_extern 854, 14
    flash_effect
    wait_button
    closemsg
    releaseall
    end
blocked:
    non_npc_msg_extern 854, 13
    wait_button
    closemsg
    // All five entrances are approached from the south.
    // Swap tiles only if the active follower occupies the retreat tile.
    scrcmd_729 VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 1
    goto_if_ne retreat
    get_player_coords VAR_SPECIAL_x8000, VAR_SPECIAL_x8001
    get_person_coords obj_partner_poke, VAR_SPECIAL_x8002, VAR_SPECIAL_x8003
    compare VAR_SPECIAL_x8000, VAR_SPECIAL_x8002
    goto_if_ne retreat
    addvar VAR_SPECIAL_x8001, 1
    compare VAR_SPECIAL_x8001, VAR_SPECIAL_x8003
    goto_if_ne retreat
    apply_movement obj_partner_poke, follower_step_up
retreat:
    apply_movement obj_player, step_away
    wait_movement
    releaseall
    end

.align 4
step_away:
    step LookDown, 1
    step WalkDown, 1
    step_end
follower_step_up:
    step LookUp, 1
    step WalkUp, 1
    step_end
.close
