.nds
.thumb
.include "armips/include/scriptmacros.s"
.include "armips/include/flags.s"
.include "armips/include/vars.s"
.include "armips/include/soundeffects.s"

.equ ITEM_TM064, 391

.create "build/a012/2_181", 0
    scrdef uncleRage
    scrdef onEntry
    scrdef_end

// Header 426 still invokes the second entry on load.
onEntry:
    end

uncleRage:
    play_se SEQ_SE_DP_SELECT
    lockall
    faceplayer
    goto_if_set FLAG_GOT_TM64_FROM_UNCLE_RAGE, echo
    npc_msg 0
    closemsg
    setvar VAR_SPECIAL_x8004, ITEM_TM064
    setvar VAR_SPECIAL_x8005, 1
    hasspaceforitem VAR_SPECIAL_x8004, VAR_SPECIAL_x8005, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq fullBag
    callstd std_obtain_item_verbose
    setflag FLAG_GOT_TM64_FROM_UNCLE_RAGE
    npc_msg 1
    closemsg
    npc_msg 2
    goto done
fullBag:
    npc_msg 3
    goto done
echo:
    npc_msg 4
done:
    wait_button
    closemsg
    releaseall
    end
.close
