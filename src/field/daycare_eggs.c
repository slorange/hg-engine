#include "constants/save_arrays.h"
#include "daycare_training.h"
#include "pokemon_storage_system.h"
#include "save.h"

#ifdef ALLOW_SAVE_CHANGES

// Keep the Thumb address on the imported resident memcpy.
extern void *LONG_CALL DaycareEgg_Copy(void *, const void *, u32) asm("memcpy");

static BOOL CollectToPC(struct DaycareEggQueue *queue, PCStorage *storage, u8 quantity)
{
    struct BoxPokemon *destinations[DAYCARE_EGG_CAPACITY];
    u8 boxes[DAYCARE_EGG_CAPACITY];
    u8 found = 0;
    for (u32 offset = 0; offset < NUM_PC_BOXES && found < quantity; offset++) {
        u32 box = (storage->curBox + offset) % NUM_PC_BOXES;
        for (u32 slot = 0; slot < MONS_PER_BOX && found < quantity; slot++) {
            struct BoxPokemon *destination = PCStorage_GetMonByIndexPair(storage, box, slot);
            if (GetBoxMonData(destination, MON_DATA_SPECIES, NULL) == SPECIES_NONE) {
                destinations[found] = destination;
                boxes[found++] = box;
            }
        }
    }
    if (found != quantity) {
        return FALSE;
    }
    for (u8 i = 0; i < quantity; i++) {
        struct BoxPokemon *egg = &queue->eggs[(queue->head + i) % DAYCARE_EGG_CAPACITY];
        RestoreBoxMonPP(egg);
        DaycareEgg_Copy(destinations[i], egg, sizeof(*egg));
        PCStorage_SetBoxModified(storage, boxes[i]);
    }
    return TRUE;
}

u8 DaycareBreeding_FieldCollectAll(void *save)
{
    struct DaycareEggQueue *queue = &Sav2_Misc_get(save)->daycareEggQueue;
    u8 quantity = DaycareBreeding_GetPendingEggCount(save);
    if (quantity == 0) {
        return 0;
    }
    u8 destination = 1;
    if (!DaycareBreeding_CollectToParty(queue, SaveData_GetPlayerPartyPtr(save), quantity)) {
        destination = 2;
        if (!CollectToPC(queue, SaveArray_Get(save, SAVE_PC_STORAGE), quantity)) {
            return 0;
        }
    }
    for (u8 i = 0; i < quantity; i++) {
        DaycareBreeding_PopEgg(queue);
    }
    return destination;
}

#endif
