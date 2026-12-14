#include "config.h"
#include "constants/save_arrays.h"
#include "constants/species.h"
#include "daycare_training.h"
#include "message.h"
#include "pokemon_storage_system.h"

#ifdef ALLOW_SAVE_CHANGES

#define CAMP_EV_PRICE 50

enum {
    CAMP_STATUS, CAMP_ENROLL, CAMP_LIST, CAMP_QUOTE, CAMP_WITHDRAW,
    CAMP_CHECK_RESET, CAMP_RESET,
};

extern BOOL LONG_CALL Party_RemoveMon(struct Party *party, int slot);
extern void LONG_CALL DaycarePC_CopyPokemonToBox(const struct PartyPokemon *source, struct BoxPokemon *destination);
extern void LONG_CALL DaycareTraining_BufferNumber(MessageFormat *, u32, u32, u32, u32, BOOL);
extern void *LONG_CALL FieldService_Zero(void *, int, u32) asm("memset");

static BOOL IsEgg(struct PartyPokemon *mon)
{
    return GetMonData(mon, MON_DATA_IS_EGG, NULL)
        || GetMonData(mon, MON_DATA_SPECIES_OR_EGG, NULL) == SPECIES_EGG;
}

static u16 Enroll(struct EVCampSave *camp, struct Party *party, u16 slot, u16 stat, int count,
    MessageFormat *format, const u16 *evFields)
{
    if (slot >= party->count || stat >= EV_CAMP_STAT_COUNT || count >= EV_CAMP_CAPACITY)
        return 0;
    struct PartyPokemon *mon = Party_GetMonByIndex(party, slot);
    if (IsEgg(mon))
        return 0;
    BufferBoxMonNickname(format, 0, &mon->box);
    if (GetMonData(mon, evFields[stat], NULL) >= CAMP_EV_MAX)
        return 2;
    if (BoxMonIsHoldingMail(&mon->box))
        return 3;

    BOOL canBattle = FALSE;
    for (int i = 0; i < party->count; i++) {
        struct PartyPokemon *other = Party_GetMonByIndex(party, i);
        if (i != slot && !IsEgg(other) && GetMonData(other, MON_DATA_HP, NULL) != 0)
            canBattle = TRUE;
    }
    if (!canBattle)
        return 0;

    // Keep occupied entries together so list choices map directly to the roster.
    DaycarePC_CopyPokemonToBox(mon, &camp->entries[count].mon);
    if (!Party_RemoveMon(party, slot))
        return 0;
    if (count == 0)
        camp->stat = stat;
    camp->entries[count].gained = 0;
    camp->entries[count].seconds = 0;
    camp->entries[count].occupied = TRUE;
    return 1;
}

static BOOL Withdraw(void *save, struct EVCampEntry *entry, struct Party *party)
{
    if (party->count < party->maxPossibleCount) {
        struct PartyPokemon mon;
        FieldService_Zero(&mon, 0, sizeof(mon));
        CopyBoxPokemonToPokemon(&entry->mon, &mon);
        RecalcPartyPokemonStats(&mon);
        return Party_AddMon(party, &mon);
    }
    return PCStorage_PlaceMonInFirstEmptySlotInAnyBox(SaveArray_Get(save, SAVE_PC_STORAGE), &entry->mon);
}

static u16 CleanSlate(struct Party *party, u16 slot, MessageFormat *format, BOOL reset, const u16 *evFields)
{
    if (slot >= party->count)
        return 0;
    struct PartyPokemon *mon = Party_GetMonByIndex(party, slot);
    if (IsEgg(mon))
        return 0;

    BufferBoxMonNickname(format, 0, &mon->box);
    u32 total = 0;
    u32 zero = 0;
    for (int i = 0; i < (int)EV_CAMP_STAT_COUNT; i++) {
        total += GetMonData(mon, evFields[i], NULL);
        if (reset)
            SetMonData(mon, evFields[i], &zero);
    }
    if (reset && total != 0)
        RecalcPartyPokemonStats(mon);
    return total != 0 ? 1 : 2;
}

void EVCamp_FieldRun(SCRIPTCONTEXT *ctx, u16 action, const u16 *evFields)
{
    FieldSystem *field = ctx->fsys;
    void *save = field->savedata;
    struct EVCampSave *camp = &Sav2_Misc_get(save)->evCamp;
    MessageFormat **format = GetEvScriptWorkMemberAdrs(field, SCRIPTENV_MSGFMT);
    if (action == CAMP_CHECK_RESET || action == CAMP_RESET) {
        struct Party *party = SaveData_GetPlayerPartyPtr(save);
        u16 slot = VarGet(field, 0x8002);
        VarSet(field, 0x800C, CleanSlate(party, slot, *format, action == CAMP_RESET, evFields));
        return;
    }
    int count = 0;
    while (count < EV_CAMP_CAPACITY && camp->entries[count].occupied)
        count++;

    if (action == CAMP_STATUS) {
        VarSet(field, 0x8000, count);
        VarSet(field, 0x8001, camp->stat);
        DaycareTraining_BufferNumber(*format, 2, count, 1, 0, TRUE);
        return;
    }

    u16 slot = VarGet(field, 0x8002);
    struct Party *party = SaveData_GetPlayerPartyPtr(save);
    if (action == CAMP_ENROLL) {
        u16 stat = count ? camp->stat : VarGet(field, 0x8001);
        VarSet(field, 0x800C, Enroll(camp, party, slot, stat, count, *format, evFields));
    } else if (action == CAMP_LIST) {
        for (int i = 0; i < count; i++)
            BufferBoxMonNickname(*format, i + 3, &camp->entries[i].mon);
    } else if (slot < count && camp->stat < EV_CAMP_STAT_COUNT) {
        struct EVCampEntry *entry = &camp->entries[slot];
        u16 cost = CAMP_EV_PRICE * entry->gained;
        if (action == CAMP_QUOTE) {
            BufferBoxMonNickname(*format, 0, &entry->mon);
            DaycareTraining_BufferNumber(*format, 2, entry->gained, 3, 0, TRUE);
            DaycareTraining_BufferNumber(*format, 3, cost, 5, 0, TRUE);
            VarSet(field, 0x8004, cost);
            VarSet(field, 0x800C, GetBoxMonData(&entry->mon, evFields[camp->stat], NULL) >= CAMP_EV_MAX);
        } else if (action == CAMP_WITHDRAW) {
            VarSet(field, 0x800C, Withdraw(save, entry, party));
            if (VarGet(field, 0x800C)) {
                if (slot != count - 1)
                    camp->entries[slot] = camp->entries[count - 1];
                camp->entries[count - 1].occupied = FALSE;
            }
        }
    } else {
        VarSet(field, 0x800C, 0);
    }
    return;
}
#endif
