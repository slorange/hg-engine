.nds
.thumb
.include "armips/include/scriptmacros.s"
.include "armips/include/soundeffects.s"
.include "armips/include/vars.s"

// One persistent flag per Plate. Keep the mapping stable for existing saves.
PLATE_RESEARCH_FLAG_FIRST equ 2895

.macro register_plate,item,index
    goto_if_set (PLATE_RESEARCH_FLAG_FIRST + index), skip
    hasitem item, 1, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq skip
    setflag (PLATE_RESEARCH_FLAG_FIRST + index)
    addvar VAR_SPECIAL_x8001, 1
skip:
.endmacro

.create "build/center_plates.bin", 0
    play_se SEQ_SE_DP_SELECT
    lockall
    faceplayer
    setvar VAR_SPECIAL_x8001, 0 // Newly registered this visit

    // Flame through Iron occupy consecutive item IDs. Pixie is separate.
    register_plate 298, 0
    register_plate 299, 1
    register_plate 300, 2
    register_plate 301, 3
    register_plate 302, 4
    register_plate 303, 5
    register_plate 304, 6
    register_plate 305, 7
    register_plate 306, 8
    register_plate 307, 9
    register_plate 308, 10
    register_plate 309, 11
    register_plate 310, 12
    register_plate 311, 13
    register_plate 312, 14
    register_plate 313, 15
    register_plate 644, 16

    compare VAR_SPECIAL_x8001, 0
    goto_if_eq _progress
    npc_msg 77
    wait_button_or_walk_away
_progress:
    RunNewCommand 27, 0
    buffer_int 0, VAR_SPECIAL_x8000
    buffer_int 1, VAR_SPECIAL_x8001
    buffer_int 2, VAR_SPECIAL_x8002
    buffer_int 3, VAR_SPECIAL_x8003
    buffer_int 4, VAR_SPECIAL_x8004
    npc_msg 48
    wait_button_or_walk_away
    compare VAR_SPECIAL_x8005, 0
    goto_if_eq _check_delivery
    buffer_int 0, VAR_SPECIAL_x8005
    npc_msg 79
    wait_button_or_walk_away
_check_delivery:
    compare VAR_SPECIAL_x8006, 0
    goto_if_eq _finish
    npc_msg 47
    wait_button_or_walk_away
_finish:
    closemsg
    releaseall
    end
.close
