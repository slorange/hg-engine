.nds
.thumb
.include "armips/include/scriptmacros.s"
.include "armips/include/vars.s"
.include "armips/include/flags.s"

// Replace the automatic battle on map entry with a visibility check.
.create "build/a012/2_268", 0
    .byte 2
    .halfword 2
    .byte 0, 0, 0, 0, 0
.close

.create "build/a012/2_007", 0
    scrdef challenge
    scrdef onEntry
    scrdef_end

onEntry:
    compare VAR_MT_MOON_RIVAL_STATE, 0
    goto_if_ne completed
    clearflag FLAG_HIDE_MT_MOON_RIVAL
    end
completed:
    setflag FLAG_HIDE_MT_MOON_RIVAL
    end

challenge:
    scrcmd_609
    lockall
    callstd std_play_rival_intro_music
    get_player_coords VAR_SPECIAL_x8004, VAR_SPECIAL_x8005
    compare VAR_SPECIAL_x8004, 6
    goto_if_eq west
    compare VAR_SPECIAL_x8004, 8
    goto_if_eq east
    compare VAR_SPECIAL_x8005, 2
    goto_if_eq north
    apply_movement obj_player, turnUp
    apply_movement 0, turnDown
    goto talk
west:
    apply_movement obj_player, turnRight
    apply_movement 0, turnLeft
    goto talk
east:
    apply_movement obj_player, turnLeft
    apply_movement 0, turnRight
    goto talk
north:
    apply_movement obj_player, turnDown
    apply_movement 0, turnUp
talk:
    wait_movement
    buffer_rivals_name 1
    npc_msg 0
    closemsg
    get_starter_choice VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 152
    goto_if_eq fireTeam
    compare VAR_SPECIAL_RESULT, 155
    goto_if_eq waterTeam
    trainer_battle 285, 0, 0, 0
    goto result
fireTeam:
    trainer_battle 286, 0, 0, 0
    goto result
waterTeam:
    trainer_battle 287, 0, 0, 0
result:
    check_battle_won VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq lost
    callstd std_play_rival_outro_music
    buffer_rivals_name 1
    npc_msg 1
    closemsg
    // Leave on the clear side of the player. Re-read position after battle.
    get_player_coords VAR_SPECIAL_x8004, VAR_SPECIAL_x8005
    compare VAR_SPECIAL_x8004, 6
    goto_if_eq leaveEast
    apply_movement 0, toRoute3
    goto finish
leaveEast:
    apply_movement 0, intoCave
finish:
    wait_movement
    hide_person 0
    callstd std_fade_end_rival_outro_music
    setflag FLAG_HIDE_MT_MOON_RIVAL
    setvar VAR_MT_MOON_RIVAL_STATE, 1
    releaseall
    end
lost:
    white_out
    releaseall
    end

.align 4
turnUp:
    step LookUp, 1
    step_end
turnDown:
    step LookDown, 1
    step_end
turnLeft:
    step LookLeft, 1
    step_end
turnRight:
    step LookRight, 1
    step_end
toRoute3:
    step WalkLeftFast, 3
    step WalkDownFast, 1
    step_end
intoCave:
    step WalkRightFast, 3
    step WalkDownFast, 6
    step_end
.close
