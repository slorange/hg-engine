.nds
.thumb
.include "armips/include/scriptmacros.s"
.include "armips/include/vars.s"
.include "armips/include/flags.s"
.include "armips/include/soundeffects.s"

.equ ZAPDOS_BADGES, 10
.equ ZAP_PLATE, 300

.create "build/route10_entry.bin", 0
    setflag FLAG_HIDE_ROUTE_10_LT_SURGE
    goto_if_set FLAG_CAUGHT_ZAPDOS, hideZapdos
    count_badges VAR_TEMP_x4004
    compare VAR_TEMP_x4004, ZAPDOS_BADGES
    goto_if_lt hideZapdos
    // After a knockout the Hall of Fame script controls subsequent appearances.
    goto_if_set FLAG_DEFEATED_ZAPDOS, done
    clearflag FLAG_HIDE_ROUTE_10_ZAPDOS
    end
hideZapdos:
    setflag FLAG_HIDE_ROUTE_10_ZAPDOS
done:
    end
.close

.create "build/route10_zapdos.bin", 0
    play_se SEQ_SE_DP_SELECT
    lockall
    faceplayer
    play_cry 145, 0
    wait_cry
    // The existing resume script removes the overworld object during battle.
    setflag FLAG_ENGAGING_STATIC_POKEMON
    wild_battle 145, 50, 0
    clearflag FLAG_ENGAGING_STATIC_POKEMON
    check_battle_won VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq loss
    scrcmd_683 VAR_TEMP_x4002
    compare VAR_TEMP_x4002, 4
    goto_if_eq caught
    compare VAR_TEMP_x4002, 1
    goto_if_ne finish
    setflag FLAG_DEFEATED_ZAPDOS
    goto resolved
caught:
    setflag FLAG_CAUGHT_ZAPDOS
resolved:
    setflag FLAG_HIDE_ROUTE_10_ZAPDOS
finish:
    releaseall
    end
loss:
    white_out
    releaseall
    end
.close

.create "build/power_plant_manager.bin", 0
    play_se SEQ_SE_DP_SELECT
    lockall
    faceplayer
    goto_if_set FLAG_GOT_ZAP_PLATE, generator
    goto_if_set FLAG_CAUGHT_ZAPDOS, reward
    goto_if_set FLAG_DEFEATED_ZAPDOS, reward
    count_badges VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, ZAPDOS_BADGES
    goto_if_lt occasional
    npc_msg 1
    goto talkEnd
occasional:
    npc_msg 0
    goto talkEnd
reward:
    npc_msg 2
    setvar VAR_SPECIAL_x8004, ZAP_PLATE
    setvar VAR_SPECIAL_x8005, 1
    hasspaceforitem VAR_SPECIAL_x8004, VAR_SPECIAL_x8005, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq fullBag
    callstd std_give_item_verbose
    setflag FLAG_GOT_ZAP_PLATE
    closemsg
    releaseall
    end
fullBag:
    callstd std_bag_is_full
    closemsg
    releaseall
    end
generator:
    npc_msg 3
talkEnd:
    wait_button
    closemsg
    releaseall
    end
.close
