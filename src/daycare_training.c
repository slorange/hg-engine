#include "bag.h"
#include "battle.h"
#include "constants/generated/learnsets.h"
#include "constants/item.h"
#include "constants/moves.h"
#include "constants/species.h"
#include "config.h"
#include "constants/maps.h"
#include "constants/save_arrays.h"
#include "daycare_training.h"
#include "game_clock.h"
#include "pokemon.h"
#include "pokemon_storage_system.h"
#include "save.h"

#ifdef DAYCARE_FAST_TEST
#define IV_INTERVAL_SECONDS DAYCARE_FAST_TEST_SECONDS
#else
#define IV_INTERVAL_SECONDS (GAME_CLOCK_REAL_SECONDS_PER_GAME_DAY / 12)
#endif
#define IV_TRAINING_PRICE 300
#define IV_TRAINING_MARKER 0xA7000000u
#define DAYCARE_PARTY_HEAP 4
#define DAYCARE_PHONE_TRIGGER 5

_Static_assert(sizeof(DaycareMon) == 0xEC, "Native Daycare deposit stride");
_Static_assert(__builtin_offsetof(DaycareMon, steps) == 0xE8, "Native Daycare step offset");
_Static_assert(__builtin_offsetof(Daycare, egg_pid) == 0x1D8, "Native pending Egg offset");
_Static_assert(sizeof(Daycare) == 0x1E0, "Native Daycare save size");

struct FieldProcessManager {
    void *parent;
    void *child;
    BOOL isPaused;
};

extern BOOL LONG_CALL DaycareTraining_FieldTaskRunning(FieldSystem *field);
extern void *LONG_CALL DaycareTraining_GetPhoneManager(FieldSystem *field);
extern void LONG_CALL DaycareTraining_QueuePhoneCall(void *manager, u8 trigger, BOOL prioritize);
extern void LONG_CALL DaycareTraining_BufferNumber(MessageFormat *format, u32 field, u32 number,
    u32 digits, u32 alignment, BOOL english);

static u32 TrainingProgress(const DaycareMon *entry)
{
    if ((entry->steps & 0xFF000000u) != IV_TRAINING_MARKER) {
        return 0;
    }
    return (entry->steps >> 8) & 0xFFFFu;
}

BOOL DaycareTraining_IsPerfect(struct BoxPokemon *mon)
{
    for (u32 stat = MON_DATA_HP_IV; stat <= MON_DATA_SPDEF_IV; stat++) {
        if (GetBoxMonData(mon, stat, NULL) < 31) {
            return FALSE;
        }
    }
    return TRUE;
}

static BOOL TrainOneSecond(DaycareMon *entry)
{
    struct BoxPokemon *mon = &entry->mon;
    u32 progress = TrainingProgress(entry);
    u32 seconds = (progress >> 8) + 1;
    u32 gained = progress & 0xFF;
    u8 candidates[6];
    u32 count = 0;

    if (GetBoxMonData(mon, MON_DATA_SPECIES, NULL) == SPECIES_NONE) {
        return FALSE;
    }
    for (u32 stat = 0; stat < 6; stat++) {
        if (GetBoxMonData(mon, MON_DATA_HP_IV + stat, NULL) < 31) {
            candidates[count++] = stat;
        }
    }
    if (count == 0) {
        return FALSE;
    }
    if (seconds >= IV_INTERVAL_SECONDS) {
        u32 stat = MON_DATA_HP_IV + candidates[gf_rand() % count];
        u8 iv = GetBoxMonData(mon, stat, NULL) + 1;
        SetBoxMonData(mon, stat, &iv);
        gained++;
        seconds = 0;
    }
    // Vanilla breeding reads only the low byte. The deposit and compaction
    // routines already reset and copy the full word with the Pokémon.
    entry->steps = IV_TRAINING_MARKER | (seconds << 16) | (gained << 8) | (entry->steps & 0xFFu);
    return seconds == 0;
}

BOOL DaycareTraining_FieldMovementAllowed(FieldSystem *field)
{
    static FieldSystem *previousField;
    static u32 previousPhase;
    static BOOL previousActive;
    u32 phase;
    BOOL taskRunning = DaycareTraining_FieldTaskRunning(field);
    BOOL canMove = !field->processManager->isPaused && field->runningFieldMap && !taskRunning;
    // The field loop still runs while a child application (such as battle) is open.
    BOOL active = field->runningFieldMap || field->processManager->child != NULL;
    // Keep the quote and the outstanding fee in sync during worker scripts.
    if (taskRunning && field->location != NULL &&
        (field->location->mapId == MAP_R34R0101 || field->location->mapId == MAP_R05R0401)) {
        active = FALSE;
    }

    if (GameClock_GetUnadjustedPhase(&phase)) {
        if (active && previousActive && previousField == field
            && phase == (previousPhase + 1) % GAME_CLOCK_REAL_SECONDS_PER_GAME_DAY) {
            Daycare *daycare = Save_Daycare_Get(field->savedata);
            BOOL gainedFirst = TrainOneSecond(&daycare->mons[0]);
            BOOL gainedSecond = TrainOneSecond(&daycare->mons[1]);
#ifdef ALLOW_SAVE_CHANGES
            DaycareBreeding_Tick(field->savedata, daycare);
            EVCamp_Tick(field);
#endif
            if (gainedFirst || gainedSecond) {
                BOOL complete = TRUE;
                for (u32 slot = 0; slot < 2; slot++) {
                    struct BoxPokemon *mon = &daycare->mons[slot].mon;
                    if (GetBoxMonData(mon, MON_DATA_SPECIES, NULL) != SPECIES_NONE
                        && !DaycareTraining_IsPerfect(mon)) {
                        complete = FALSE;
                    }
                }
                if (complete) {
                    DaycareTraining_QueuePhoneCall(DaycareTraining_GetPhoneManager(field),
                        DAYCARE_PHONE_TRIGGER, TRUE);
                }
            }
        }
        previousPhase = phase;
        previousActive = active;
    } else {
        previousActive = FALSE;
    }
    previousField = field;
    return canMove;
}

BOOL DaycareTraining_DisableEggCall(FieldSystem *field)
{
    (void)field;
    return FALSE;
}

void DaycareTraining_CountBreedingStep(DaycareMon *entry, u32 steps)
{
    entry->steps = (entry->steps & ~0xFFu) | ((entry->steps + steps) & 0xFFu);
}

int DaycareTraining_CurrentLevel(struct BoxPokemon *mon)
{
    u32 species = GetBoxMonData(mon, MON_DATA_SPECIES, NULL);
    u32 experience = GetBoxMonData(mon, MON_DATA_EXPERIENCE, NULL);
    return CalcLevelBySpeciesAndExp(species, experience);
}

u8 DaycareTraining_BufferGrowth(DaycareMon *entry, MessageFormat *format)
{
    u32 gained = TrainingProgress(entry) & 0xFF;
    BufferBoxMonNickname(format, 0, &entry->mon);
    DaycareTraining_BufferNumber(format, 1, gained, 3, 0, TRUE);
    return gained;
}

u16 DaycareTraining_BufferCost(DaycareMon *entry, MessageFormat *format)
{
    u32 gained = TrainingProgress(entry) & 0xFF;
    u32 cost = IV_TRAINING_PRICE * (1 + gained);
    BufferBoxMonNickname(format, 0, &entry->mon);
    DaycareTraining_BufferNumber(format, 1, cost, 5, 0, TRUE);
    DaycareTraining_BufferNumber(format, 2, gained, 3, 0, TRUE);
    return cost;
}

int Save_Daycare_MoveMonToParty(struct Party *party, DaycareMon *entry, MessageFormat *format)
{
    struct BoxPokemon *boxMon = &entry->mon;
    u32 species = GetBoxMonData(boxMon, MON_DATA_SPECIES, NULL);
    if (species == SPECIES_NONE) {
        return SPECIES_NONE;
    }

    BufferBoxMonNickname(format, 0, boxMon);
    BOOL hasMail = BoxMonIsHoldingMail(boxMon);
    if (party->count >= party->maxPossibleCount) {
        // A Box Pokémon has no space for the message attached to held Mail.
        if (hasMail) {
            return SPECIES_NONE;
        }
        struct BoxPokemon stored = *boxMon;
        if (!PCStorage_PlaceMonInFirstEmptySlotInAnyBox(
                SaveArray_Get(SaveBlock2_get(), SAVE_PC_STORAGE), &stored)) {
            return SPECIES_NONE;
        }
    } else {
        struct PartyPokemon *mon = AllocMonZeroed(DAYCARE_PARTY_HEAP);
        if (mon == NULL) {
            return SPECIES_NONE;
        }
        CopyBoxPokemonToPokemon(boxMon, mon);
        if (hasMail) {
            SetMonData(mon, MON_DATA_MAIL_STRUCT, DaycareMail_GetMailPtr(&entry->mail));
        }
        RecalcPartyPokemonStats(mon);
        BOOL added = Party_AddMon(party, mon);
        Heap_Free(mon);
        if (!added) {
            return SPECIES_NONE;
        }
    }
    BoxMonInit(boxMon);
    entry->steps = 0;
    return species;
}
