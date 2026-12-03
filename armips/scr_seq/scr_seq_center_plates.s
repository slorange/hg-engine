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
skip:
.endmacro

.macro report_message,message
    setvar VAR_SPECIAL_x800A, message
    npc_msg_var VAR_SPECIAL_x800A
    wait_button_or_walk_away
.endmacro

.macro report_new,count,message
    compare count, 0
    goto_if_eq skip
    buffer_int 0, count
    report_message message
skip:
.endmacro

.create "build/center_plates.bin", 0
    play_se SEQ_SE_DP_SELECT
    lockall
    faceplayer
    npc_msg 147
    wait_button_or_walk_away
    npc_msg 149
    wait_button_or_walk_away
    npc_msg 46
    yesno VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne _finish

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

    RunNewCommand 27, 0
    report_message 51
    report_new VAR_SPECIAL_x8007, 48
    report_new VAR_SPECIAL_x8008, 49
    report_new VAR_SPECIAL_x8009, 50

    buffer_int 0, VAR_SPECIAL_x8001
    buffer_int 1, VAR_SPECIAL_x8000
    buffer_int 2, VAR_SPECIAL_x8002
    buffer_int 3, VAR_SPECIAL_x8003
    buffer_int 4, VAR_SPECIAL_x8004
    npc_msg_var VAR_SPECIAL_x800B
    wait_button_or_walk_away
    compare VAR_SPECIAL_x8005, 0
    goto_if_eq _check_delivery
    buffer_int 0, VAR_SPECIAL_x8005
    play_fanfare SEQ_ME_ITEM
    npc_msg 79
    wait_fanfare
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
