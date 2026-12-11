.nds
.thumb
.include "armips/include/scriptmacros.s"
.include "armips/include/soundeffects.s"
.include "armips/include/vars.s"

.create "build/daycare_egg_pickup.bin", 0
    RunNewCommand 36, 0
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _refresh
    copyvar VAR_SPECIAL_x8003, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_x8003, 1
    goto_if_eq _single
    buffer_int 0, VAR_SPECIAL_x8003
    npc_msg 60
    wait_button
    npc_msg 62
    touchscreen_menu_hide
    menu_init 1, 1, 0, 1, VAR_SPECIAL_RESULT
    menu_item_add 64, 255, 0
    menu_item_add 66, 255, 1
    goto _menu
_single:
    npc_msg 52
    wait_button
    npc_msg 61
    touchscreen_menu_hide
    menu_init 1, 1, 0, 1, VAR_SPECIAL_RESULT
    menu_item_add 63, 255, 0
    menu_item_add 65, 255, 1
_menu:
    menu_exec
    touchscreen_menu_show
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _take
    compare VAR_SPECIAL_RESULT, 1
    goto_if_eq _decline
    goto _close
_take:
    RunNewCommand 36, 1
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _no_room
    copyvar VAR_SPECIAL_x8004, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_x8003, 1
    goto_if_eq _single_receipt
    npc_msg 53
    goto _receipt
_single_receipt:
    npc_msg 67
_receipt:
    play_fanfare SEQ_ME_TAMAGO_GET
    wait_fanfare
    compare VAR_SPECIAL_x8004, 2
    goto_if_ne _refresh
    wait_button
    compare VAR_SPECIAL_x8003, 1
    goto_if_eq _single_pc
    npc_msg 54
    goto _refresh
_single_pc:
    npc_msg 76
    goto _refresh
_decline:
    RunNewCommand 36, 2
    compare VAR_SPECIAL_x8003, 1
    goto_if_eq _single_decline
    npc_msg 69
    goto _refresh
_single_decline:
    npc_msg 68
_refresh:
    RunNewCommand 36, 0
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne _finish
    clearflag 0x67
    goto _finish
_no_room:
    compare VAR_SPECIAL_x8003, 1
    goto_if_eq _single_no_room
    npc_msg 56
    goto _finish
_single_no_room:
    npc_msg 70
_finish:
    wait_button
_close:
    closemsg
    releaseall
    end
.close
