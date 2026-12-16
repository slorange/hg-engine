.nds
.thumb
.include "armips/include/scriptmacros.s"
.include "armips/include/flags.s"
.include "armips/include/soundeffects.s"
.include "armips/include/vars.s"

.equ ITEM_BOTTLE_CAP, 795

.create "build/a012/2_172", 0
    scrdef aide
    scrdef guard
    scrdef_end

aide:
    play_se SEQ_SE_DP_SELECT
    lockall
    faceplayer
    goto_if_set FLAG_ROUTE_2_RESEARCH_BOTTLE_CAP, thanks
    // Check actual reports, including discoveries below the first full percent.
    compare VAR_RESEARCH_REPORTED_UNOWN, 0
    goto_if_ne reward
    compare VAR_RESEARCH_REPORTED_PLATES, 0
    goto_if_ne reward
    compare VAR_RESEARCH_REPORTED_DEX, 0
    goto_if_ne reward
    npc_msg 0
    goto finish

reward:
    npc_msg 1
    wait_ab_press
    goto_if_no_item_space_2 ITEM_BOTTLE_CAP, 1, full
    giveitem_no_check ITEM_BOTTLE_CAP, 1
    setflag FLAG_ROUTE_2_RESEARCH_BOTTLE_CAP
thanks:
    npc_msg 2
    goto finish

full:
    callstd std_bag_is_full
    closemsg
    releaseall
    end

guard:
    play_se SEQ_SE_DP_SELECT
    lockall
    faceplayer
    npc_msg 3
finish:
    wait_ab_press
    closemsg
    releaseall
    end
    .align 4
.close
