.nds
.thumb
.include "armips/include/scriptmacros.s"
.include "armips/include/vars.s"
.include "armips/include/flags.s"
.include "armips/include/soundeffects.s"

.equ SPOOKY_PLATE, 310

.create "build/lavender_fuji.bin", 0
    play_se SEQ_SE_DP_SELECT
    lockall
    faceplayer
    goto_if_set FLAG_GOT_FUJI_SPOOKY_PLATE, respects
    get_party_lead_alive VAR_TEMP_x4000
    mon_get_friendship VAR_SPECIAL_RESULT, VAR_TEMP_x4000
    compare VAR_SPECIAL_RESULT, 220
    goto_if_lt encouragement
    npc_msg 5
    setvar VAR_SPECIAL_x8004, SPOOKY_PLATE
    setvar VAR_SPECIAL_x8005, 1
    hasspaceforitem VAR_SPECIAL_x8004, VAR_SPECIAL_x8005, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq fullBag
    callstd std_give_item_verbose
    setflag FLAG_GOT_FUJI_SPOOKY_PLATE
    closemsg
    releaseall
    end
fullBag:
    callstd std_bag_is_full
    closemsg
    releaseall
    end
encouragement:
    npc_msg 4
    goto fujiDone
respects:
    npc_msg 0
fujiDone:
    wait_button
    closemsg
    releaseall
    end
.close

.create "build/lavender_director.bin", 0
    play_se SEQ_SE_DP_SELECT
    lockall
    faceplayer
    goto_if_set FLAG_GOT_EXPN_CARD, broadcasts
    npc_msg 3
    wait_button
    npc_msg 4
    wait_button
    npc_msg 5
    buffer_players_name 0
    npc_msg 6
    play_fanfare SEQ_ME_KEYITEM
    wait_fanfare
    setflag FLAG_GOT_EXPN_CARD
    goto_if_set FLAG_GOT_RADIO_CARD, broadcasts
    register_pokegear_card 2
broadcasts:
    npc_msg 7
    wait_button
    closemsg
    releaseall
    end
.close
