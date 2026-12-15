#include "constants/battle_script_constants.h"
.include "battle_commands.inc"

.data
    Call BATTLE_SUBSCRIPT_WAKE_UP
    GoToSubscript BATTLE_SUBSCRIPT_ENEMY_ESCAPE
