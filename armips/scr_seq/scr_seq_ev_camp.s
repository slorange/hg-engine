
.nds
.thumb
.include "armips/include/scriptmacros.s"
.include "armips/include/soundeffects.s"
.include "armips/include/vars.s"

.create "build/ev_camp.bin", 0
    play_se SEQ_SE_DP_SELECT
    lockall
    faceplayer
    npc_msg 0
    wait_button
    RunNewCommand 39, 0
    compare VAR_SPECIAL_x8000, 0
    goto_if_eq _empty
    call _stat_name
    npc_msg 2
    touchscreen_menu_hide
    menu_init 1, 1, 0, 1, VAR_SPECIAL_RESULT
    menu_item_add 3, 255, 0
    menu_item_add 4, 255, 1
    menu_item_add 5, 255, 2
    menu_exec
    touchscreen_menu_show
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _enroll
    compare VAR_SPECIAL_RESULT, 1
    goto_if_eq _withdraw
    goto _close
_empty:
    npc_msg 1
    yesno VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne _close
    npc_msg 7
    prepare_list_local_text 1, 1, 0, 1, VAR_SPECIAL_x8001
    add_list_option 8, 255, 0
    add_list_option 9, 255, 1
    add_list_option 10, 255, 2
    add_list_option 11, 255, 3
    add_list_option 12, 255, 4
    add_list_option 13, 255, 5
    show_prepared_list
    compare VAR_SPECIAL_x8001, 5
    goto_if_gt _close
_enroll:
    compare VAR_SPECIAL_x8000, 5
    goto_if_eq _full
    npc_msg 6
    closemsg
    FadeScreen 6, 1, 0, 0
    WaitFadeScreen
    setvar VAR_SPECIAL_x8002, 0
    scrcmd_551 VAR_SPECIAL_x8002
    scrcmd_552 VAR_SPECIAL_x8002, VAR_SPECIAL_RESULT
    scrcmd_150
    FadeScreen 6, 1, 1, 0
    WaitFadeScreen
    touchscreen_menu_show
    compare VAR_SPECIAL_x8002, 255
    goto_if_eq _enroll_cancelled
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne _enroll_cancelled
    RunNewCommand 39, 1
    call _stat_name
    compare VAR_SPECIAL_RESULT, 2
    goto_if_eq _maxed
    compare VAR_SPECIAL_RESULT, 3
    goto_if_eq _holding_mail
    compare VAR_SPECIAL_RESULT, 1
    goto_if_ne _ineligible
    register_gear_number PHONE_CONTACT_DAY_C_LADY
    npc_msg 14
    wait_button
    RunNewCommand 39, 0
    npc_msg 15
    yesno VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _enroll
    goto _close
_enroll_cancelled:
    npc_msg 34
    goto _finish
_maxed:
    npc_msg 17
    goto _finish
_ineligible:
    npc_msg 25
    goto _finish
_holding_mail:
    npc_msg 33
    goto _finish
_full:
    npc_msg 16
    goto _finish
_withdraw:
    RunNewCommand 39, 2
    npc_msg 27
    prepare_list_local_text 1, 1, 0, 1, VAR_SPECIAL_x8002
    add_list_option 28, 255, 0
    compare VAR_SPECIAL_x8000, 1
    goto_if_eq _show_roster
    add_list_option 29, 255, 1
    compare VAR_SPECIAL_x8000, 2
    goto_if_eq _show_roster
    add_list_option 30, 255, 2
    compare VAR_SPECIAL_x8000, 3
    goto_if_eq _show_roster
    add_list_option 31, 255, 3
    compare VAR_SPECIAL_x8000, 4
    goto_if_eq _show_roster
    add_list_option 32, 255, 4
_show_roster:
    show_prepared_list
    compare VAR_SPECIAL_x8002, 4
    goto_if_gt _decline
    call _stat_name
    RunNewCommand 39, 3
    compare VAR_SPECIAL_RESULT, 1
    goto_if_eq _quote_max
    npc_msg 18
    goto _confirm
_quote_max:
    npc_msg 19
_confirm:
    yesno VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne _decline
    hasenoughmoneyvar VAR_SPECIAL_RESULT, VAR_SPECIAL_x8004
    compare VAR_SPECIAL_RESULT, 1
    goto_if_ne _no_funds
    RunNewCommand 39, 4
    compare VAR_SPECIAL_RESULT, 1
    goto_if_ne _no_room
    submoneyvar VAR_SPECIAL_x8004
    npc_msg 20
    wait_button
    RunNewCommand 39, 0
    compare VAR_SPECIAL_x8000, 0
    goto_if_eq _close
    npc_msg 21
    yesno VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _withdraw
_decline:
    npc_msg 23
    goto _finish
_no_funds:
    npc_msg 22
    goto _finish
_no_room:
    npc_msg 24
_finish:
    wait_button
_close:
    closemsg
    releaseall
    end
_stat_name:
    compare VAR_SPECIAL_x8001, 1
    goto_if_eq _atk
    compare VAR_SPECIAL_x8001, 2
    goto_if_eq _def
    compare VAR_SPECIAL_x8001, 3
    goto_if_eq _spa
    compare VAR_SPECIAL_x8001, 4
    goto_if_eq _spd
    compare VAR_SPECIAL_x8001, 5
    goto_if_eq _spe
    buffer_stat_name 1, 0
    return
_atk:
    buffer_stat_name 1, 1
    return
_def:
    buffer_stat_name 1, 2
    return
_spa:
    buffer_stat_name 1, 4
    return
_spd:
    buffer_stat_name 1, 5
    return
_spe:
    buffer_stat_name 1, 3
    return
.close

.create "build/ev_clean_slate.bin", 0
    play_se SEQ_SE_DP_SELECT
    lockall
    faceplayer
    npc_msg 35
    yesno VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne _reset_goodbye
_reset_pick:
    npc_msg 36
    wait_button
    closemsg
    FadeScreen 6, 1, 0, 0
    WaitFadeScreen
    setvar VAR_SPECIAL_x8002, 0
    scrcmd_551 VAR_SPECIAL_x8002
    scrcmd_552 VAR_SPECIAL_x8002, VAR_SPECIAL_RESULT
    scrcmd_150
    FadeScreen 6, 1, 1, 0
    WaitFadeScreen
    touchscreen_menu_show
    compare VAR_SPECIAL_x8002, 255
    goto_if_eq _reset_goodbye
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne _reset_goodbye
    RunNewCommand 39, 5
    compare VAR_SPECIAL_RESULT, 2
    goto_if_eq _reset_already_clean
    compare VAR_SPECIAL_RESULT, 1
    goto_if_ne _reset_ineligible
    npc_msg 37
    yesno VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne _reset_goodbye
    RunNewCommand 39, 6
    npc_msg 38
    goto _reset_repeat
_reset_already_clean:
    npc_msg 39
    goto _reset_repeat
_reset_ineligible:
    npc_msg 42
_reset_repeat:
    wait_button
    npc_msg 40
    yesno VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _reset_pick
_reset_goodbye:
    npc_msg 41
    wait_button
    closemsg
    releaseall
    end
.close

