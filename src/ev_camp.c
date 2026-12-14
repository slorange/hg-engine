#include "config.h"
#include "constants/file.h"
#include "daycare_training.h"
#include "game_clock.h"
#include "message.h"
#include "overlay.h"

#ifdef ALLOW_SAVE_CHANGES

#define CAMP_EV_TOTAL_MAX 510
#ifdef EV_CAMP_FAST_TEST
#define CAMP_EV_INTERVAL 1u
#else
#define CAMP_EV_INTERVAL (GAME_CLOCK_REAL_SECONDS_PER_GAME_DAY / 72)
#endif
#define CAMP_PHONE_CONTACT 7
#define CAMP_PHONE_BANK 660
#define CAMP_PHONE_TRIGGER_NONE 255

static const u16 sEVFields[EV_CAMP_STAT_COUNT] = {
    MON_DATA_HP_EV, MON_DATA_ATK_EV, MON_DATA_DEF_EV,
    MON_DATA_SPATK_EV, MON_DATA_SPDEF_EV, MON_DATA_SPEED_EV,
};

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

// The ROM packer binds this entry after linking the field extension.
u32 EVCampFieldAddr;

BOOL EVCamp_RunCommand(SCRIPTCONTEXT *ctx, u16 action)
{
    typedef void (*EVCampFieldRun)(SCRIPTCONTEXT *, u16, const u16 *);
    if (EVCampFieldAddr && IsOverlayLoaded(OVERLAY_FIELD_EXTENSION)) {
        ((EVCampFieldRun)EVCampFieldAddr)(ctx, action, sEVFields);
    } else {
        VarSet(ctx->fsys, 0x800C, 0);
    }
    return FALSE;
}
#endif
