.nds
.thumb
.include "armips/include/scriptmacros.s"
.include "armips/include/soundeffects.s"
.include "armips/include/vars.s"

.create "build/daycare_egg_pickup.bin", 0
    // Entered with the Day-Care Man and player already locked.
    npc_msg 52
    yesno VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne _decline
    RunNewCommand 36, 1
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _no_room
    compare VAR_SPECIAL_RESULT, 2
    goto_if_eq _pc
    npc_msg 53
    goto _receipt
_pc:
    npc_msg 54
_receipt:
    play_fanfare SEQ_ME_TAMAGO_GET
    wait_fanfare
    goto _refresh
_decline:
    npc_msg 55
    yesno VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne _close
    reset_day_care_egg
    npc_msg 3
_refresh:
    RunNewCommand 36, 0
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne _finish
    clearflag 0x67
    goto _finish
_no_room:
    npc_msg 56
_finish:
    wait_button
_close:
    closemsg
    releaseall
    end
.close
