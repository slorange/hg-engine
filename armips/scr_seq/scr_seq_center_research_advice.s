.nds
.thumb
.include "armips/include/scriptmacros.s"
.include "armips/include/soundeffects.s"

.create "build/center_research_advice.bin", 0
    play_se SEQ_SE_DP_SELECT
    lockall
    faceplayer
    npc_msg 46
    wait_button_or_walk_away
    npc_msg 49
    wait_button_or_walk_away
    closemsg
    releaseall
    end
.close
