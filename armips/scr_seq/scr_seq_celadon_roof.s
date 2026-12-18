.nds
.thumb
.include "armips/include/scriptmacros.s"
.include "armips/include/vars.s"
.include "armips/include/flags.s"
.include "armips/include/soundeffects.s"

.create "build/a012/2_799", 0
    scrdef visitor
    scrdef onEntry
    scrdef eevee
    scrdef_end

onEntry:
    setvar 0x4125, 0
    end

visitor:
    play_se SEQ_SE_DP_SELECT
    lockall
    faceplayer
    npc_msg 0
    wait_button
    closemsg
    releaseall
    end

eevee:
    play_se SEQ_SE_DP_SELECT
    lockall
    goto_if_set FLAG_GOT_CELADON_EEVEE, done
    npc_msg 1
    wait_button
    RunNewCommand 41, 10
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq full
    setflag FLAG_GOT_CELADON_EEVEE
    hide_person 1
    play_fanfare SEQ_ME_POKEGET
    compare VAR_SPECIAL_RESULT, 2
    goto_if_eq boxed
    npc_msg 3
    goto received
boxed:
    npc_msg 4
received:
    wait_fanfare
    goto finish
full:
    npc_msg 2
finish:
    wait_button
    closemsg
done:
    releaseall
    end
.close
