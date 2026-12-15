.nds
.thumb

.include "armips/include/scriptmacros.s"
.include "armips/include/flags.s"
.include "armips/include/soundeffects.s"
.include "armips/include/vars.s"

.open "build/a012/2_213", 0

// Replace the six guard scripts and retire the flag-based guard repositioning.
// Keep Janine's map initialization and interaction in slots 8 and 9.
scrdef route26
scrdef victoryRoad
scrdef route28
scrdef talkSouth
scrdef talkNorth
scrdef talkWest
scrdef initGuards

.org 1484
initGuards:
    end

// Only check outbound steps so arrivals can always reach the junction.
route26:
    scrcmd_609
    lockall
    get_player_facing VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 1
    goto_if_ne passGate
    count_badges VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 13
    goto_if_ge passGate
    npc_msg 0
    apply_movement obj_player, stepNorth
    goto denied

victoryRoad:
    scrcmd_609
    lockall
    get_player_facing VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne passGate
    count_badges VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 16
    goto_if_ge passGate
    npc_msg 2
    apply_movement obj_player, stepSouth
    goto denied

route28:
    scrcmd_609
    lockall
    get_player_facing VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 2
    goto_if_ne passGate
    goto_if_set FLAG_GAME_CLEAR, passGate
    npc_msg 1
    apply_movement obj_player, stepEast

denied:
    wait_movement
    wait_button_or_walk_away
    closemsg
passGate:
    releaseall
    end

talkSouth:
    count_badges VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 13
    goto_if_ge allowSouth
    simple_npc_msg 0
    end
allowSouth:
    simple_npc_msg 5
    end

talkNorth:
    count_badges VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 16
    goto_if_ge allowNorth
    simple_npc_msg 2
    end
allowNorth:
    simple_npc_msg 4
    end

talkWest:
    goto_if_set FLAG_GAME_CLEAR, allowWest
    simple_npc_msg 1
    end
allowWest:
    simple_npc_msg 3
    end

.align 4
stepNorth:
    step 12, 1
    step 0, 1
    step_end
stepSouth:
    step 13, 1
    step 1, 1
    step_end
stepEast:
    step 15, 1
    step 3, 1
    step_end

.close
