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
    get_party_count VAR_SPECIAL_x8000
    compare VAR_SPECIAL_x8000, 6
    goto_if_ge full
    give_mon 133, 10, 0, 0, 0, VAR_SPECIAL_RESULT
    get_party_count VAR_SPECIAL_x8001
    compare VAR_SPECIAL_x8001, VAR_SPECIAL_x8000
    goto_if_le full
    setflag FLAG_GOT_CELADON_EEVEE
    hide_person 1
    play_fanfare SEQ_ME_POKEGET
    npc_msg 3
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
