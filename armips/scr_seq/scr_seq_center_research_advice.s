.nds
.thumb
.include "armips/include/scriptmacros.s"
.include "armips/include/soundeffects.s"
.include "armips/include/vars.s"
.include "armips/include/unown_roamer_release.inc"

.macro advice_option,count,threshold,label,reply
    compare count, threshold
    goto_if_lt skip
    AddListOption label, 255, reply
skip:
.endmacro

.create "build/center_research_advice.bin", 0
    play_se SEQ_SE_DP_SELECT
    lockall
    faceplayer
    npc_msg 147
    wait_button_or_walk_away
    RunNewCommand 30, 0
    npc_msg 148
    goto _categories

_topics:
    npc_msg 89
_categories:
    call _open_list
    AddListOption 151, 255, 1
    AddListOption 152, 255, 2
    AddListOption 153, 255, 3
    call _choose
    compare VAR_SPECIAL_x8006, 1
    goto_if_eq _unown
    compare VAR_SPECIAL_x8006, 2
    goto_if_eq _plates
    compare VAR_SPECIAL_x8006, 3
    goto_if_eq _dex
    releaseall
    end

_unown:
    npc_msg 89
    call _open_list
    advice_option VAR_SPECIAL_x8000, 0, 154, 185
    advice_option VAR_SPECIAL_x8000, 1, 155, 186
    advice_option VAR_SPECIAL_x8000, 2, 156, 187
    advice_option VAR_SPECIAL_x8000, 3, 157, 188
    advice_option VAR_SPECIAL_x8000, 5, 158, 189
    advice_option VAR_SPECIAL_x8000, 8, 159, 190
    advice_option VAR_SPECIAL_x8000, 12, 160, 191
    advice_option VAR_SPECIAL_x8000, 16, 161, 192
    goto_if_unown_roamers_locked _unown_after_roamers
    AddListOption 162, 255, 193
_unown_after_roamers:
    advice_option VAR_SPECIAL_x8000, 28, 163, 194
    call _choose
    compare VAR_SPECIAL_x8006, 185
    goto_if_lt _topics
    compare VAR_SPECIAL_x8006, 215
    goto_if_gt _topics
    compare VAR_SPECIAL_x8006, 191
    goto_if_ne _show_0
    copyvar VAR_SPECIAL_x8006, VAR_SPECIAL_x8003
_show_0:
    npc_msg_var VAR_SPECIAL_x8006
    wait_button_or_walk_away
    closemsg
    goto _unown

_plates:
    npc_msg 89
    call _open_list
    advice_option VAR_SPECIAL_x8001, 0, 164, 195
    advice_option VAR_SPECIAL_x8001, 1, 165, 196
    advice_option VAR_SPECIAL_x8001, 2, 166, 197
    advice_option VAR_SPECIAL_x8001, 3, 167, 198
    advice_option VAR_SPECIAL_x8001, 5, 168, 199
    advice_option VAR_SPECIAL_x8001, 6, 169, 200
    advice_option VAR_SPECIAL_x8001, 10, 170, 201
    advice_option VAR_SPECIAL_x8001, 17, 171, 202
    call _choose
    compare VAR_SPECIAL_x8006, 185
    goto_if_lt _topics
    compare VAR_SPECIAL_x8006, 215
    goto_if_gt _topics
    compare VAR_SPECIAL_x8006, 200
    goto_if_ne _show_1
    copyvar VAR_SPECIAL_x8006, VAR_SPECIAL_x8004
_show_1:
    npc_msg_var VAR_SPECIAL_x8006
    wait_button_or_walk_away
    closemsg
    goto _plates

_dex:
    npc_msg 89
    call _open_list
    advice_option VAR_SPECIAL_x8002, 0, 172, 203
    advice_option VAR_SPECIAL_x8002, 10, 173, 204
    advice_option VAR_SPECIAL_x8002, 25, 174, 205
    advice_option VAR_SPECIAL_x8002, 40, 175, 206
    advice_option VAR_SPECIAL_x8002, 60, 176, 207
    advice_option VAR_SPECIAL_x8002, 85, 177, 208
    advice_option VAR_SPECIAL_x8002, 110, 178, 209
    advice_option VAR_SPECIAL_x8002, 150, 179, 210
    advice_option VAR_SPECIAL_x8002, 200, 180, 211
    advice_option VAR_SPECIAL_x8002, 250, 181, 212
    advice_option VAR_SPECIAL_x8002, 300, 182, 213
    advice_option VAR_SPECIAL_x8002, 375, 183, 214
    advice_option VAR_SPECIAL_x8002, 450, 184, 215
    call _choose
    compare VAR_SPECIAL_x8006, 185
    goto_if_lt _topics
    compare VAR_SPECIAL_x8006, 215
    goto_if_gt _topics
    npc_msg_var VAR_SPECIAL_x8006
    wait_button_or_walk_away
    closemsg
    goto _dex

_open_list:
    touchscreen_menu_hide
    ListLocalText 1, 1, 0, 1, VAR_SPECIAL_x8006
    return

_choose:
    AddListOption 82, 255, 0
    ShowList
    touchscreen_menu_show
    closemsg
    return
.close
