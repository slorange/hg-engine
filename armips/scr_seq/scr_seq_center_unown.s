.nds
.thumb
.include "armips/include/scriptmacros.s"
.include "armips/include/soundeffects.s"
.include "armips/include/vars.s"

// Reward IDs match the order of sRewards in src/research_rewards.c.
.macro reward_option,id
    RunNewCommand 29, id
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq skip
    AddListOption (108 + id), 255, id
skip:
.endmacro

.macro tier_option,item,label,tier
    hasitem item, 1, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq skip
    menu_item_add label, 255, tier
skip:
.endmacro

.macro item_receipt,item,quantity
    buffer_item_name 0, item
    buffer_int 1, quantity
    npc_msg 143
    wait_fanfare
    wait_button_or_walk_away
.endmacro

.create "build/center_unown.bin", 0
    play_se SEQ_SE_DP_SELECT
    lockall
    faceplayer
    npc_msg 147
    wait_button_or_walk_away
    npc_msg 150
    wait_button_or_walk_away
    hasitem 2687, 1, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne _show_tiers
    hasitem 2688, 1, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne _show_tiers
    hasitem 2689, 1, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne _show_tiers
    hasitem 2690, 1, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne _show_tiers
    npc_msg 52
    goto _finish
_show_tiers:
    call _open_menu
    tier_option 2687, 90, 1
    tier_option 2688, 91, 2
    tier_option 2689, 92, 3
    tier_option 2690, 93, 4
    call _choose
    compare VAR_SPECIAL_x8006, 1
    goto_if_eq _tier1
    compare VAR_SPECIAL_x8006, 2
    goto_if_eq _tier2
    compare VAR_SPECIAL_x8006, 3
    goto_if_eq _tier3
    compare VAR_SPECIAL_x8006, 4
    goto_if_eq _tier4
    goto _end

_tier1:
    npc_msg 99
    call _open_list
    reward_option 1
    reward_option 2
    reward_option 3
    reward_option 4
    reward_option 5
    reward_option 6
    reward_option 7
    goto _select_reward

_tier2:
    npc_msg 99
    call _open_list
    reward_option 8
    reward_option 9
    reward_option 10
    reward_option 11
    reward_option 12
    reward_option 13
    reward_option 14
    reward_option 15
    reward_option 16
    reward_option 17
    reward_option 18
    reward_option 19
    reward_option 20
    reward_option 21
    goto _select_reward

_tier3:
    npc_msg 99
    call _open_list
    reward_option 22
    reward_option 23
    reward_option 24
    reward_option 25
    reward_option 26
    reward_option 27
    reward_option 28
    reward_option 29
    reward_option 30
    reward_option 31
    goto _select_reward

_tier4:
    npc_msg 99
    call _open_list
    reward_option 32
    reward_option 33
    reward_option 34
    goto _select_reward

_select_reward:
    AddListOption 82, 255, 0
    ShowList
    touchscreen_menu_show
    closemsg
    compare VAR_SPECIAL_x8006, 1
    goto_if_lt _end
    compare VAR_SPECIAL_x8006, 34
    goto_if_gt _end
    npc_msg 100
    yesno VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne _close
    RunNewCommand 28, VAR_SPECIAL_x8006
    compare VAR_SPECIAL_RESULT, 1
    goto_if_eq _received
    compare VAR_SPECIAL_RESULT, 7
    goto_if_eq _received_pc
    compare VAR_SPECIAL_RESULT, 1
    goto_if_lt _retry
    compare VAR_SPECIAL_RESULT, 7
    goto_if_gt _retry
    addvar VAR_SPECIAL_RESULT, 100
    npc_msg_var VAR_SPECIAL_RESULT
    goto _finish
_retry:
    npc_msg 108
    goto _finish

_received:
    compare VAR_SPECIAL_x800B, 0
    goto_if_eq _received_mon
    compare VAR_SPECIAL_x800B, 1
    goto_if_eq _received_egg
    play_fanfare SEQ_ME_ITEM
    item_receipt VAR_SPECIAL_x8000, VAR_SPECIAL_x8001
    compare VAR_SPECIAL_x800A, 2
    goto_if_lt _close
    item_receipt VAR_SPECIAL_x8002, VAR_SPECIAL_x8003
    compare VAR_SPECIAL_x800A, 3
    goto_if_lt _close
    item_receipt VAR_SPECIAL_x8004, VAR_SPECIAL_x8005
    compare VAR_SPECIAL_x800A, 4
    goto_if_lt _close
    item_receipt VAR_SPECIAL_x8006, VAR_SPECIAL_x8007
    compare VAR_SPECIAL_x800A, 5
    goto_if_lt _close
    item_receipt VAR_SPECIAL_x8008, VAR_SPECIAL_x8009
    goto _close
_received_mon:
    buffer_species_name 0, VAR_SPECIAL_x8000, 0, 0
    play_fanfare SEQ_ME_POKEGET
    npc_msg 144
    goto _finish_fanfare
_received_egg:
    buffer_species_name 0, VAR_SPECIAL_x8000, 0, 0
    play_fanfare SEQ_ME_TAMAGO_GET
    npc_msg 145
    goto _finish_fanfare
_received_pc:
    buffer_species_name 0, VAR_SPECIAL_x8000, 0, 0
    compare VAR_SPECIAL_x800B, 1
    goto_if_eq _received_egg_pc
    play_fanfare SEQ_ME_POKEGET
    npc_msg 146
    goto _finish_fanfare
_received_egg_pc:
    play_fanfare SEQ_ME_TAMAGO_GET
    npc_msg 77
    goto _finish_fanfare

_finish_fanfare:
    wait_fanfare
_finish:
    wait_button_or_walk_away
_close:
    closemsg
_end:
    releaseall
    end

_open_menu:
    touchscreen_menu_hide
    menu_init 1, 1, 0, 1, VAR_SPECIAL_x8006
    return
_choose:
    menu_item_add 82, 255, 0
    menu_exec
    touchscreen_menu_show
    closemsg
    return
_open_list:
    touchscreen_menu_hide
    ListLocalText 1, 1, 0, 1, VAR_SPECIAL_x8006
    return
.close
