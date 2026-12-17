.nds
.thumb
.include "armips/include/scriptmacros.s"
.include "armips/include/vars.s"
.include "armips/include/flags.s"
.include "armips/include/soundeffects.s"

.create "build/a012/2_115", 0
    scrdef bugsy
    scrdef onEntry
    scrdef_end

onEntry:
    check_badge BADGE_HIVE, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 1
    goto_if_ne hideBugsy
    clearflag FLAG_HIDE_VIRIDIAN_FOREST_BUGSY
    end
hideBugsy:
    setflag FLAG_HIDE_VIRIDIAN_FOREST_BUGSY
    end

bugsy:
    play_se SEQ_SE_DP_SELECT
    lockall
    faceplayer
    npc_msg 0
    wait_button
    closemsg
    releaseall
    end
.close
