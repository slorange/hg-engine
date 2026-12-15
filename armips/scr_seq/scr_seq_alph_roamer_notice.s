.nds
.thumb
.include "armips/include/scriptmacros.s"
.include "armips/include/soundeffects.s"
.include "armips/include/unown_roamer_release.inc"

.create "build/alph_roamer_notice.bin", 0
    play_se 0x646 // Original landing impact sound.
    goto_if_unown_roamers_locked _done
    goto_if_set FLAG_UNOWN_ROAMERS_ANNOUNCED, _done
    setflag FLAG_UNOWN_ROAMERS_ANNOUNCED
    wait_se 0x646
    play_se SEQ_SE_GS_GEARMAPTOUCH
    wait_se SEQ_SE_GS_GEARMAPTOUCH
    MessageFromArchive 381, 253
    wait_button_or_walk_away
    closemsg
_done:
    checkflag 0x111 // Original landing scene's branch condition.
    return
.close
