#include "constants/maps.h"
#include "constants/save_arrays.h"
#include "daycare_training.h"
#include "pokemon_storage_system.h"
#include "save.h"
#include "script.h"

#ifdef ALLOW_SAVE_CHANGES

#define EGG_QUEUE_MAGIC 0x31474745u
#define EGG_MEAN_SECONDS 360u
#define DAYCARE_EGG_HEAP 4

extern void LONG_CALL DaycareBreeding_GeneratePID(Daycare *daycare);
extern void LONG_CALL DaycareBreeding_NativeGiveEgg(Daycare *daycare, struct Party *party,
    struct PlayerProfile *profile);
extern u8 LONG_CALL DaycareBreeding_NativeCompatibility(Daycare *daycare);
extern void LONG_CALL DaycareBreeding_CopyToBox(const struct PartyPokemon *mon, struct BoxPokemon *box);
extern struct Party *LONG_CALL DaycareBreeding_NewScratchParty(u32 heap);
extern BOOL LONG_CALL Party_RemoveMon(struct Party *party, int slot);

static struct DaycareEggQueue *EggQueue(void *save)
{
    return &Sav2_Misc_get(save)->daycareEggQueue;
}

static u8 EggCount(const struct DaycareEggQueue *queue)
{
    return queue->magic == EGG_QUEUE_MAGIC && queue->count <= DAYCARE_EGG_CAPACITY
        && queue->head < DAYCARE_EGG_CAPACITY ? queue->count : 0;
}

static BOOL Compatible(Daycare *daycare)
{
    return GetBoxMonData(&daycare->mons[0].mon, MON_DATA_SPECIES, NULL) != SPECIES_NONE
        && GetBoxMonData(&daycare->mons[1].mon, MON_DATA_SPECIES, NULL) != SPECIES_NONE
        && DaycareBreeding_NativeCompatibility(daycare) != 0;
}

void DaycareBreeding_InheritIVs(struct PartyPokemon *egg, Daycare *daycare)
{
    for (u32 stat = MON_DATA_HP_IV; stat <= MON_DATA_SPDEF_IV; stat++) {
        u32 parentA = GetBoxMonData(&daycare->mons[0].mon, stat, NULL);
        u32 parentB = GetBoxMonData(&daycare->mons[1].mon, stat, NULL);
        u32 average = (parentA + parentB) / 2;
        u32 roll = gf_rand() % 32;
        u8 iv = roll > average ? roll : average;
        SetMonData(egg, stat, &iv);
    }
    RecalcPartyPokemonStats(egg);
}

u16 DaycareBreeding_KeepBabyForm(u16 species)
{
    return species;
}

u8 DaycareBreeding_BinaryCompatibility(Daycare *daycare)
{
    return Compatible(daycare) ? 0 : 3;
}

u32 DaycareBreeding_NoStepGrowth(void)
{
    // The native step handler still advances the party's egg hatch cycle.
    // Its daycare egg production branch only runs on step 255.
    return 0;
}

BOOL DaycareBreeding_HasEgg(Daycare *daycare)
{
    return EggCount(EggQueue(SaveBlock2_get())) != 0 || (daycare->egg_pid != 0 && Compatible(daycare));
}

void DaycareBreeding_Tick(void *save, Daycare *daycare)
{
#ifdef DAYCARE_FAST_TEST
    static u8 testSeconds;
#endif
    struct DaycareEggQueue *queue = EggQueue(save);
    u8 count = EggCount(queue);
    if (count == DAYCARE_EGG_CAPACITY || !Compatible(daycare)) {
#ifdef DAYCARE_FAST_TEST
        testSeconds = 0;
#endif
        return;
    }
    if (daycare->egg_pid == 0) {
#ifdef DAYCARE_FAST_TEST
        if (++testSeconds < DAYCARE_FAST_TEST_SECONDS) {
            return;
        }
        testSeconds = 0;
#else
        // Reject the incomplete end of the 16-bit range to keep the odds at 1/360.
        u16 roll;
        do {
            roll = gf_rand();
        } while (roll >= (65536u / EGG_MEAN_SECONDS) * EGG_MEAN_SECONDS);
        if (roll % EGG_MEAN_SECONDS != 0) {
            return;
        }
#endif
    }

    struct Party *scratch = DaycareBreeding_NewScratchParty(DAYCARE_EGG_HEAP);
    if (scratch == NULL) {
        return;
    }
    if (daycare->egg_pid == 0) {
        DaycareBreeding_GeneratePID(daycare);
    }
    if (daycare->egg_pid != 0) {
        u8 hatchCycle = daycare->egg_cycles;
        DaycareBreeding_NativeGiveEgg(daycare, scratch, Sav2_PlayerData_GetProfileAddr(save));
        daycare->egg_cycles = hatchCycle;
        if (scratch->count == 1) {
            if (count == 0) {
                queue->head = 0;
            }
            u8 tail = (queue->head + count) % DAYCARE_EGG_CAPACITY;
            DaycareBreeding_CopyToBox(Party_GetMonByIndex(scratch, 0), &queue->eggs[tail]);
            queue->magic = EGG_QUEUE_MAGIC;
            queue->count = count + 1;
        }
    }
    Heap_Free(scratch);
}

static void PopEgg(struct DaycareEggQueue *queue)
{
    BoxMonInit(&queue->eggs[queue->head]);
    queue->head = (queue->head + 1) % DAYCARE_EGG_CAPACITY;
    queue->count--;
}

void DaycareBreeding_DeclineAll(void *save)
{
    struct DaycareEggQueue *queue = EggQueue(save);
    while (EggCount(queue) != 0) {
        PopEgg(queue);
    }
    Save_Daycare_Get(save)->egg_pid = 0;
}

BOOL DaycareBreeding_ScrCmdState(SCRIPTCONTEXT *ctx)
{
    u16 *result = ScriptGetVarPointer(ctx);
    Daycare *daycare = Save_Daycare_Get(ctx->fsys->savedata);
    if (ctx->fsys->location->mapId != MAP_R34R0101 && DaycareBreeding_HasEgg(daycare)) {
        *result = 1;
        return FALSE;
    }

    u16 occupied = 0;
    for (u32 i = 0; i < 2; i++) {
        occupied += GetBoxMonData(&daycare->mons[i].mon, MON_DATA_SPECIES, NULL) != SPECIES_NONE;
    }
    *result = occupied ? occupied + 1 : 0;
    return FALSE;
}

BOOL DaycareBreeding_ScrCmdDecline(SCRIPTCONTEXT *ctx)
{
    void *save = ctx->fsys->savedata;
    struct DaycareEggQueue *queue = EggQueue(save);
    if (EggCount(queue) != 0) {
        PopEgg(queue);
    } else {
        Save_Daycare_Get(save)->egg_pid = 0;
    }
    return FALSE;
}

u8 DaycareBreeding_GetPendingEggCount(void *save)
{
    Daycare *daycare = Save_Daycare_Get(save);
    // Materialize a legacy pending egg before allowing either destination.
    if (daycare->egg_pid != 0) {
        DaycareBreeding_Tick(save, daycare);
    }
    return EggCount(EggQueue(save));
}

static struct BoxPokemon *QueuedEgg(struct DaycareEggQueue *queue, u8 index)
{
    return &queue->eggs[(queue->head + index) % DAYCARE_EGG_CAPACITY];
}

static BOOL CollectToParty(struct DaycareEggQueue *queue, struct Party *party, u8 quantity)
{
    if (quantity > party->maxPossibleCount - party->count) {
        return FALSE;
    }
    struct PartyPokemon *mon = AllocMonZeroed(DAYCARE_EGG_HEAP);
    if (mon == NULL) {
        return FALSE;
    }
    int first = party->count;
    for (u8 i = 0; i < quantity; i++) {
        CopyBoxPokemonToPokemon(QueuedEgg(queue, i), mon);
        if (!Party_AddMon(party, mon)) {
            while (party->count > first) {
                Party_RemoveMon(party, party->count - 1);
            }
            Heap_Free(mon);
            return FALSE;
        }
    }
    Heap_Free(mon);
    return TRUE;
}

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
        struct BoxPokemon *egg = QueuedEgg(queue, i);
        RestoreBoxMonPP(egg);
        memcpy(destinations[i], egg, sizeof(*egg));
        PCStorage_SetBoxModified(storage, boxes[i]);
    }
    return TRUE;
}

u8 DaycareBreeding_CollectAll(void *save)
{
    struct DaycareEggQueue *queue = EggQueue(save);
    u8 quantity = DaycareBreeding_GetPendingEggCount(save);
    if (quantity == 0) {
        return 0;
    }
    u8 destination = 1;
    if (!CollectToParty(queue, SaveData_GetPlayerPartyPtr(save), quantity)) {
        destination = 2;
        if (!CollectToPC(queue, SaveArray_Get(save, SAVE_PC_STORAGE), quantity)) {
            return 0;
        }
    }
    for (u8 i = 0; i < quantity; i++) {
        PopEgg(queue);
    }
    return destination;
}

BOOL DaycareBreeding_ScrCmdCollect(SCRIPTCONTEXT *ctx)
{
    void *save = ctx->fsys->savedata;
    if (DaycareBreeding_GetPendingEggCount(save) > 0
        && CollectToParty(EggQueue(save), SaveData_GetPlayerPartyPtr(save), 1)) {
        PopEgg(EggQueue(save));
    }
    return FALSE;
}

#endif
