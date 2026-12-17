.nds
.thumb
.include "armips/include/scriptmacros.s"
.include "armips/include/vars.s"
.include "armips/include/flags.s"
.include "armips/include/soundeffects.s"

.equ FLAME_PLATE, 298

.create "build/cinnabar_entry.bin", 0
    goto_if_set FLAG_GOT_FLAME_PLATE, hideBlaine
    check_badge BADGE_VOLCANO, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 1
    goto_if_ne hideBlaine
    clearflag FLAG_HIDE_CINNABAR_BLAINE
    end
hideBlaine:
    setflag FLAG_HIDE_CINNABAR_BLAINE
    end
.close

.create "build/cinnabar_blaine.bin", 0
    play_se SEQ_SE_DP_SELECT
    lockall
    faceplayer
    goto_if_set FLAG_GOT_FLAME_PLATE, photo
    npc_msg 10
    wait_button
    setvar VAR_SPECIAL_x8004, FLAME_PLATE
    setvar VAR_SPECIAL_x8005, 1
    hasspaceforitem VAR_SPECIAL_x8004, VAR_SPECIAL_x8005, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq fullBag
    callstd std_give_item_verbose
    setflag FLAG_GOT_FLAME_PLATE
    npc_msg 11
    wait_button
    goto finish
fullBag:
    callstd std_bag_is_full
finish:
    closemsg
    releaseall
    end
photo:
    // The installer appends a jump to the original photo prompt.
.close

// Run the visibility check on entry and retain the battle resume script.
.create "build/a012/2_275", 0
    .byte 2, 3, 0, 0, 0, 4, 2, 0, 0, 0, 0, 0
.close
.create "build/a012/2_014", 0
    scrdef articuno
    scrdef resumeBattle
    scrdef enterCave
    scrdef_end

enterCave:
    goto_if_set FLAG_CAUGHT_ARTICUNO, hideBird
    count_badges VAR_TEMP_x4004
    compare VAR_TEMP_x4004, 10
    goto_if_lt hideBird
    // Leave the Hall of Fame respawn logic in charge after a knockout.
    goto_if_set FLAG_DEFEATED_ARTICUNO, entryDone
    clearflag FLAG_HIDE_SEAFOAM_ISLAND_ARTICUNO
    end
hideBird:
    setflag FLAG_HIDE_SEAFOAM_ISLAND_ARTICUNO
entryDone:
    end

resumeBattle:
    goto_if_unset FLAG_ENGAGING_STATIC_POKEMON, entryDone
    setflag FLAG_HIDE_SEAFOAM_ISLAND_ARTICUNO
    hide_person 2
    clearflag FLAG_ENGAGING_STATIC_POKEMON
    end

articuno:
    play_se SEQ_SE_DP_SELECT
    lockall
    faceplayer
    play_cry 144, 0
    wait_cry
    setflag FLAG_ENGAGING_STATIC_POKEMON
    wild_battle 144, 50, 0
    clearflag FLAG_ENGAGING_STATIC_POKEMON
    check_battle_won VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq loss
    scrcmd_683 VAR_TEMP_x4002
    compare VAR_TEMP_x4002, 4
    goto_if_eq caught
    compare VAR_TEMP_x4002, 1
    goto_if_ne leaveBattle
    setflag FLAG_DEFEATED_ARTICUNO
    goto resolved
caught:
    setflag FLAG_CAUGHT_ARTICUNO
resolved:
    setflag FLAG_HIDE_SEAFOAM_ISLAND_ARTICUNO
leaveBattle:
    releaseall
    end
loss:
    white_out
    releaseall
    end
.close
