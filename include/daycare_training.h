#ifndef DAYCARE_TRAINING_H
#define DAYCARE_TRAINING_H

#include "pokemon.h"
#include "script.h"

BOOL DaycareTraining_IsPerfect(struct BoxPokemon *mon);
BOOL LONG_CALL Daycare_SanitizeMon(FieldSystem *field, struct PartyPokemon *mon);
BOOL DaycarePC_HandleScript(SCRIPTCONTEXT *ctx, u16 action);
void DaycareBreeding_Tick(void *save, Daycare *daycare);
u8 DaycareBreeding_GetPendingEggCount(void *save);
u8 DaycareBreeding_CollectAll(void *save);
void DaycareBreeding_DeclineAll(void *save);
void EVCamp_Tick(FieldSystem *field);
BOOL EVCamp_RunCommand(SCRIPTCONTEXT *ctx, u16 action);

#endif
