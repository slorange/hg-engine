.nds
.thumb
.include "armips/include/scriptmacros.s"
.include "armips/include/soundeffects.s"
.include "armips/include/vars.s"

.macro fossil_option,item,message,skip
    hasitem item, 1, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq skip
    menu_item_add message, 255, item
skip:
.endmacro

.create "build/center_fossils.bin", 0
    play_se SEQ_SE_DP_SELECT
    lockall
    faceplayer
    npc_msg 53
    RunNewCommand 26, 0
    compare VAR_SPECIAL_RESULT, 1
    goto_if_le _no_menu

    touchscreen_menu_hide
    menu_init 1, 1, 0, 1, VAR_SPECIAL_x8000
    fossil_option 99, 56, _skip_root
    fossil_option 100, 57, _skip_claw
    fossil_option 101, 58, _skip_helix
    fossil_option 102, 59, _skip_dome
    fossil_option 103, 60, _skip_amber
    fossil_option 104, 61, _skip_armor
    fossil_option 105, 62, _skip_skull
    menu_item_add 63, 255, 0
    menu_exec
    touchscreen_menu_show
    compare VAR_SPECIAL_x8000, 99
    goto_if_lt _cancel
    compare VAR_SPECIAL_x8000, 105
    goto_if_gt _cancel
    goto _offer

_no_menu:
    wait_button_or_walk_away
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _empty
_offer:
    buffer_item_name_indef 0, VAR_SPECIAL_x8000
    npc_msg 64
    yesno VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne _declined
    RunNewCommand 26, VAR_SPECIAL_x8000
    compare VAR_SPECIAL_RESULT, 3
    goto_if_eq _money
    compare VAR_SPECIAL_RESULT, 4
    goto_if_eq _full
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _failed
    closemsg
    fade_screen 6, 1, 0, RGB_BLACK
    wait_fade
    wait 30, VAR_SPECIAL_x8002
    fade_screen 6, 1, 1, RGB_BLACK
    wait_fade

    // Item 99 opens message 65, and the other six follow in the same order.
    copyvar VAR_SPECIAL_x8001, VAR_SPECIAL_x8000
    subvar VAR_SPECIAL_x8001, 34
    npc_msg_var VAR_SPECIAL_x8001
    compare VAR_SPECIAL_RESULT, 2
    goto_if_ne _finish
    wait_button_or_walk_away
    npc_msg 72
    goto _finish

_empty:
    hasitem 425, 1, VAR_SPECIAL_RESULT // HM06 Rock Smash
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne _has_rock_smash
    npc_msg 54
    goto _finish
_has_rock_smash:
    npc_msg 55
    goto _finish
_money:
    npc_msg 73
    goto _finish
_full:
    npc_msg 74
    goto _finish
_failed:
    npc_msg 75
    goto _finish
_declined:
    npc_msg 76
_finish:
    wait_button_or_walk_away
_cancel:
    closemsg
    releaseall
    end
.close
