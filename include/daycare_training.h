#ifndef DAYCARE_TRAINING_H
#define DAYCARE_TRAINING_H

#include "pokemon.h"

BOOL DaycareTraining_IsPerfect(struct BoxPokemon *mon);
void DaycareBreeding_Tick(void *save, Daycare *daycare);
u8 DaycareBreeding_GetPendingEggCount(void *save);
u8 DaycareBreeding_CollectAll(void *save);

#endif
