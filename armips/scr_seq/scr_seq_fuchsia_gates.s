.nds
.thumb
.include "armips/include/scriptmacros.s"
.include "armips/include/soundeffects.s"
.include "armips/include/vars.s"

.create "build/a012/2_198", 0
    scrdef crossing_init
    scrdef route_11_guard
    scrdef_end
crossing_init:
    setvar VAR_UNK_4085, 0
    end
route_11_guard:
    play_se SEQ_SE_DP_SELECT
    lockall
    faceplayer
    npc_msg 0
    wait_button
    closemsg
    releaseall
    end
    .align 4
.close

.create "build/a012/2_959", 0
    scrdef route_19_guard
    scrdef_end
route_19_guard:
    play_se SEQ_SE_DP_SELECT
    lockall
    faceplayer
    npc_msg 0
    wait_button
    closemsg
    releaseall
    end
    .align 4
.close
