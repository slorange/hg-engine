.nds
.thumb
.include "armips/include/scriptmacros.s"
.include "armips/include/flags.s"
.include "armips/include/vars.s"
.include "armips/include/soundeffects.s"

.equ LOST_DOLL, 479
.equ MIND_PLATE, 307

// Vermilion Fan Club. Neither the Train Pass nor Steven is part of the exchange.
.create "build/fan_club_doll.bin", 0
    play_se SEQ_SE_DP_SELECT
    lockall
    faceplayer
    goto_if_set FLAG_GOT_COPYCAT_MIND_PLATE, realClefairy
    getitemquantity LOST_DOLL, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne realClefairy
    goto_if_unset FLAG_COPYCAT_REQUESTED_DOLL, beforeRequest
    npc_msg 11
    setvar VAR_SPECIAL_x8004, LOST_DOLL
    setvar VAR_SPECIAL_x8005, 1
    hasspaceforitem VAR_SPECIAL_x8004, VAR_SPECIAL_x8005, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq noRoom
    hide_person 5
    setflag FLAG_HIDE_VERMILION_FAN_CLUB_LOST_ITEM
    callstd std_give_item_verbose
    closemsg
    releaseall
    end
beforeRequest:
    npc_msg 9
    goto fanDone
realClefairy:
    npc_msg 13
    goto fanDone
noRoom:
    npc_msg 7
fanDone:
    wait_button
    closemsg
    releaseall
    end
.close

// Called from Copycat's original interaction with the field already locked.
.create "build/copycat_return.bin", 0
    setvar VAR_SPECIAL_x8004, MIND_PLATE
    setvar VAR_SPECIAL_x8005, 1
    hasspaceforitem VAR_SPECIAL_x8004, VAR_SPECIAL_x8005, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq plateFull
    npc_msg 6
    takeitem LOST_DOLL, 1, VAR_SPECIAL_RESULT
    clearflag FLAG_HIDE_COPYCAT_DOLL
    show_person 1
    setvar VAR_UNK_40FF, 2
    callstd std_give_item_verbose
    setflag FLAG_GOT_COPYCAT_MIND_PLATE
    npc_msg 8
    wait_button
    closemsg
    releaseall
    end
plateFull:
    callstd std_bag_is_full
    closemsg
    releaseall
    end
.close
