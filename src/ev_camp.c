#include "config.h"
#include "constants/save_arrays.h"
#include "constants/species.h"
#include "daycare_training.h"
#include "game_clock.h"
#include "message.h"
#include "pokemon_storage_system.h"

#ifdef ALLOW_SAVE_CHANGES

#define CAMP_EV_PRICE 50
#define CAMP_EV_MAX 252
#define CAMP_EV_TOTAL_MAX 510
#ifdef EV_CAMP_FAST_TEST
#define CAMP_EV_INTERVAL 1u
#else
#define CAMP_EV_INTERVAL (GAME_CLOCK_REAL_SECONDS_PER_GAME_DAY / 72)
#endif
#define CAMP_PHONE_CONTACT 7
#define CAMP_PHONE_BANK 660
#define CAMP_PHONE_TRIGGER_NONE 255

enum {
    CAMP_STATUS, CAMP_ENROLL, CAMP_LIST, CAMP_QUOTE, CAMP_WITHDRAW,
    CAMP_CHECK_RESET, CAMP_RESET,
};

static const u16 sEVFields[] = {
    MON_DATA_HP_EV, MON_DATA_ATK_EV, MON_DATA_DEF_EV,
    MON_DATA_SPATK_EV, MON_DATA_SPDEF_EV, MON_DATA_SPEED_EV,
};

extern BOOL LONG_CALL Party_RemoveMon(struct Party *party, int slot);
extern void LONG_CALL DaycarePC_CopyPokemonToBox(const struct PartyPokemon *source, struct BoxPokemon *destination);
extern void LONG_CALL DaycareTraining_BufferNumber(MessageFormat *, u32, u32, u32, u32, BOOL);
extern void *LONG_CALL DaycareTraining_GetPhoneManager(FieldSystem *field);
extern int LONG_CALL EVCamp_NativeSelectCall(void *manager, void *phoneBook, u32 location);
extern void LONG_CALL EVCamp_NativeSetupCall(void *manager, int contact, int parameter0, int parameter1,
    int type, int message);
extern void LONG_CALL EVCamp_NativeStartRing(void *manager);
extern void LONG_CALL EVCamp_NativeClearTrigger(void *phoneSave, u8 trigger);

static u8 sCompletionCallStat;

int EVCamp_SelectPhoneCall(void *manager, void *phoneBook, u32 location)
{
    int call = EVCamp_NativeSelectCall(manager, phoneBook, location);
    if (call != 0)
        return call;

    struct EVCampSave *camp = &Sav2_Misc_get(SaveBlock2_get())->evCamp;
    if (!camp->completionPending || camp->completionStat >= NELEMS(sEVFields))
        return 0;

    sCompletionCallStat = camp->completionStat + 1;
    camp->completionPending = FALSE;
    // Reuse an otherwise unused contact and leave vanilla trigger flags alone.
    EVCamp_NativeSetupCall(manager, CAMP_PHONE_CONTACT, 255, 0, 3, 0);
    ((u8 *)manager)[7] = CAMP_PHONE_TRIGGER_NONE;
    EVCamp_NativeStartRing(manager);
    return 1;
}

void EVCamp_ClearPhoneTrigger(void *phoneSave, u8 trigger)
{
    if (trigger != CAMP_PHONE_TRIGGER_NONE)
        EVCamp_NativeClearTrigger(phoneSave, trigger);
}

void EVCamp_ReadPhoneMessage(MsgData *data, u32 message, String *destination)
{
    if (sCompletionCallStat && data->file_id == CAMP_PHONE_BANK && (message == 1 || message == 2)) {
        message = 2 + sCompletionCallStat;
        sCompletionCallStat = 0;
    }
    ReadMsgDataIntoString(data, message, destination);
}

static BOOL IsEgg(struct PartyPokemon *mon)
{
    return GetMonData(mon, MON_DATA_IS_EGG, NULL)
        || GetMonData(mon, MON_DATA_SPECIES_OR_EGG, NULL) == SPECIES_EGG;
}

static void Train(struct EVCampEntry *entry, u8 target)
{
    u32 values[NELEMS(sEVFields)];
    u32 total = 0;
    int protected = -1;
    for (int i = 0; i < (int)NELEMS(sEVFields); i++) {
        values[i] = GetBoxMonData(&entry->mon, sEVFields[i], NULL);
        total += values[i];
        // Ties protect the first stat in the program menu's order.
        if (i != target && (protected < 0 || values[i] > values[protected]))
            protected = i;
    }

    // Legacy records can exceed the modern total. Remove only eligible EVs.
    while (total >= CAMP_EV_TOTAL_MAX) {
        u8 donors[NELEMS(sEVFields)];
        int count = 0;
        for (int i = 0; i < (int)NELEMS(sEVFields); i++) {
            if (i != target && i != protected && values[i] != 0)
                donors[count++] = i;
        }
        if (count == 0)
            return;
        int donor = donors[gf_rand() % count];
        values[donor]--;
        SetBoxMonData(&entry->mon, sEVFields[donor], &values[donor]);
        total--;
    }

    values[target]++;
    SetBoxMonData(&entry->mon, sEVFields[target], &values[target]);
    entry->gained++;
}

void EVCamp_Tick(FieldSystem *field)
{
    struct EVCampSave *camp = &Sav2_Misc_get(field->savedata)->evCamp;
    if (camp->stat >= NELEMS(sEVFields))
        return;

    BOOL finished = TRUE;
    BOOL gained = FALSE;
    for (int i = 0; i < EV_CAMP_CAPACITY; i++) {
        struct EVCampEntry *entry = &camp->entries[i];
        if (!entry->occupied || GetBoxMonData(&entry->mon, sEVFields[camp->stat], NULL) >= CAMP_EV_MAX)
            continue;
        if (++entry->seconds >= CAMP_EV_INTERVAL) {
            entry->seconds = 0;
            u16 before = entry->gained;
            Train(entry, camp->stat);
            gained |= entry->gained != before;
        }
        if (GetBoxMonData(&entry->mon, sEVFields[camp->stat], NULL) < CAMP_EV_MAX)
            finished = FALSE;
    }
    if (finished && gained) {
        camp->completionPending = TRUE;
        camp->completionStat = camp->stat;
    }
    if (camp->completionPending) {
        s32 *manager = DaycareTraining_GetPhoneManager(field);
        if (manager && manager[2] < manager[3] - 1)
            manager[2] = manager[3] - 1;
    }
}

static u16 Enroll(struct EVCampSave *camp, struct Party *party, u16 slot, u16 stat, int count,
    MessageFormat *format)
{
    if (slot >= party->count || stat >= NELEMS(sEVFields) || count >= EV_CAMP_CAPACITY)
        return 0;
    struct PartyPokemon *mon = Party_GetMonByIndex(party, slot);
    if (IsEgg(mon))
        return 0;
    BufferBoxMonNickname(format, 0, &mon->box);
    if (GetMonData(mon, sEVFields[stat], NULL) >= CAMP_EV_MAX)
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
        struct PartyPokemon mon = {0};
        CopyBoxPokemonToPokemon(&entry->mon, &mon);
        RecalcPartyPokemonStats(&mon);
        return Party_AddMon(party, &mon);
    }
    return PCStorage_PlaceMonInFirstEmptySlotInAnyBox(SaveArray_Get(save, SAVE_PC_STORAGE), &entry->mon);
}

static u16 CleanSlate(struct Party *party, u16 slot, MessageFormat *format, BOOL reset)
{
    if (slot >= party->count)
        return 0;
    struct PartyPokemon *mon = Party_GetMonByIndex(party, slot);
    if (IsEgg(mon))
        return 0;

    BufferBoxMonNickname(format, 0, &mon->box);
    u32 total = 0;
    u32 zero = 0;
    for (int i = 0; i < (int)NELEMS(sEVFields); i++) {
        total += GetMonData(mon, sEVFields[i], NULL);
        if (reset)
            SetMonData(mon, sEVFields[i], &zero);
    }
    if (reset && total != 0)
        RecalcPartyPokemonStats(mon);
    return total != 0 ? 1 : 2;
}

BOOL EVCamp_RunCommand(SCRIPTCONTEXT *ctx, u16 action)
{
    FieldSystem *field = ctx->fsys;
    void *save = field->savedata;
    struct EVCampSave *camp = &Sav2_Misc_get(save)->evCamp;
    MessageFormat **format = GetEvScriptWorkMemberAdrs(field, SCRIPTENV_MSGFMT);
    if (action == CAMP_CHECK_RESET || action == CAMP_RESET) {
        struct Party *party = SaveData_GetPlayerPartyPtr(save);
        u16 slot = VarGet(field, 0x8002);
        VarSet(field, 0x800C, CleanSlate(party, slot, *format, action == CAMP_RESET));
        return FALSE;
    }
    int count = 0;
    while (count < EV_CAMP_CAPACITY && camp->entries[count].occupied)
        count++;

    if (action == CAMP_STATUS) {
        VarSet(field, 0x8000, count);
        VarSet(field, 0x8001, camp->stat);
        DaycareTraining_BufferNumber(*format, 2, count, 1, 0, TRUE);
        return FALSE;
    }

    u16 slot = VarGet(field, 0x8002);
    struct Party *party = SaveData_GetPlayerPartyPtr(save);
    if (action == CAMP_ENROLL) {
        u16 stat = count ? camp->stat : VarGet(field, 0x8001);
        VarSet(field, 0x800C, Enroll(camp, party, slot, stat, count, *format));
    } else if (action == CAMP_LIST) {
        for (int i = 0; i < count; i++)
            BufferBoxMonNickname(*format, i + 3, &camp->entries[i].mon);
    } else if (slot < count && camp->stat < NELEMS(sEVFields)) {
        struct EVCampEntry *entry = &camp->entries[slot];
        u16 cost = CAMP_EV_PRICE * entry->gained;
        if (action == CAMP_QUOTE) {
            BufferBoxMonNickname(*format, 0, &entry->mon);
            DaycareTraining_BufferNumber(*format, 2, entry->gained, 3, 0, TRUE);
            DaycareTraining_BufferNumber(*format, 3, cost, 5, 0, TRUE);
            VarSet(field, 0x8004, cost);
            VarSet(field, 0x800C, GetBoxMonData(&entry->mon, sEVFields[camp->stat], NULL) >= CAMP_EV_MAX);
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
    return FALSE;
}
#endif
