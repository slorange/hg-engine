.include "armips/include/flags.s"

.macro goto_if_unown_roamers_locked,dest
    goto_if_unset FLAG_SYS_ALPH_PUZZLE_KABUTO, dest
    goto_if_unset FLAG_SYS_ALPH_PUZZLE_AERODACTYL, dest
    goto_if_unset FLAG_SYS_ALPH_PUZZLE_OMANYTE, dest
    goto_if_unset FLAG_SYS_ALPH_PUZZLE_HO_OH, dest
.endmacro
