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

BOOL Daycare_SanitizeMon(FieldSystem *fieldSystem, struct PartyPokemon *partyMon)
{
    u32 held_item = GetMonData(partyMon, MON_DATA_HELD_ITEM, NULL);
    if (held_item == ITEM_GRISEOUS_ORB) {
        BAG_DATA *bag = Sav2_Bag_get(fieldSystem->savedata);
        if (!Bag_AddItem(bag, ITEM_GRISEOUS_ORB, 1, 11)) {
            return FALSE;
        }

        u32 no_item = ITEM_NONE;
        SetMonData(partyMon, MON_DATA_HELD_ITEM, &no_item);
    }

    s32 form = GetMonData(partyMon, MON_DATA_FORM, NULL);
    if (form > 0) {
        u32 species = GetMonData(partyMon, MON_DATA_SPECIES, NULL);
        switch (species) {
        case SPECIES_GIRATINA:
            PokeParaGiratinaFormChange(partyMon);
            break;
        case SPECIES_ROTOM:
            Mon_UpdateRotomForm(partyMon, 0, 0);
            break;
        case SPECIES_SHAYMIN:
            Mon_UpdateShayminForm(partyMon, 0);
            break;
        }
    }

    // Get the other mon in the Daycare
    Daycare *daycare = Save_Daycare_Get(fieldSystem->savedata);
    struct BoxPokemon *daycareMon;

    daycareMon = Daycare_GetBoxMonI(daycare, 0);

    // Only perform custom logic if there is already a deposited mon
    if (GetBoxMonData(daycareMon, MON_DATA_SPECIES, NULL) != SPECIES_NONE) {
        u32 inheriterMoves[4];
        u32 donorMoves[4];
        u16 temp_egg_moves[MAX_EGG_MOVES];
        u16 baby_egg_moves[MAX_EGG_MOVES];
        u8 potentialOverrideMoveSlot;
        u8 numEggMoves;
        u32 newMove;
        u32 pp;
        // u8 buf[64];

        // Begin custom logic for Mirror Herb
        if (GetMonData(partyMon, MON_DATA_HELD_ITEM, NULL) == ITEM_MIRROR_HERB || GetMonData(partyMon, MON_DATA_SPECIES, NULL) == GetBoxMonData(daycareMon, MON_DATA_SPECIES, NULL)) {
            // sprintf(buf, "Party mon logic.\n");
            // debugsyscall(buf);

            // Check if there is an empty moveslot
            for (potentialOverrideMoveSlot = 0; potentialOverrideMoveSlot < 4; potentialOverrideMoveSlot++) {
                if (GetMonData(partyMon, MON_DATA_MOVE1 + potentialOverrideMoveSlot, NULL) == MOVE_NONE) {
                    break;
                }
            }

            // sprintf(buf, "potentialOverrideMoveSlot: %d.\n", potentialOverrideMoveSlot);
            // debugsyscall(buf);

            for (u8 i = 0; i < 4; i++) {
                inheriterMoves[i] = GetMonData(partyMon, MON_DATA_MOVE1 + i, NULL);
                // sprintf(buf, "inheriterMoves %d: %d.\n", i, inheriterMoves[i]);
                // debugsyscall(buf);
            }

            if (potentialOverrideMoveSlot != 4) {
                numEggMoves = LoadEggMoves(partyMon, temp_egg_moves);

                u32 numAvailableToInheritMoves = 0;
                for (u8 i = 0; i < numEggMoves; i++) {
                    if (temp_egg_moves[i] != inheriterMoves[0] && temp_egg_moves[i] != inheriterMoves[1] && temp_egg_moves[i] != inheriterMoves[2] && temp_egg_moves[i] != inheriterMoves[3]) {
                        baby_egg_moves[numAvailableToInheritMoves] = temp_egg_moves[i];

                        // sprintf(buf, "baby_egg_moves %d: %d.\n", numAvailableToInheritMoves, baby_egg_moves[numAvailableToInheritMoves]);
                        // debugsyscall(buf);

                        numAvailableToInheritMoves++;
                    }
                }

                donorMoves[0] = GetBoxMonData(daycareMon, MON_DATA_MOVE1, NULL);
                donorMoves[1] = GetBoxMonData(daycareMon, MON_DATA_MOVE2, NULL);
                donorMoves[2] = GetBoxMonData(daycareMon, MON_DATA_MOVE3, NULL);
                donorMoves[3] = GetBoxMonData(daycareMon, MON_DATA_MOVE4, NULL);

                for (u8 i = 0; i < 4; i++) {
                    for (u8 j = 0; j < numAvailableToInheritMoves; j++) {
                        if (donorMoves[i] == baby_egg_moves[j]) {
                            newMove = baby_egg_moves[j];
                            SetMonData(partyMon, MON_DATA_MOVE1 + potentialOverrideMoveSlot, &newMove);
                            pp = GetMonData(partyMon, MON_DATA_MOVE1MAXPP + potentialOverrideMoveSlot, NULL);
                            SetMonData(partyMon, MON_DATA_MOVE1PP + potentialOverrideMoveSlot, &pp);
                            potentialOverrideMoveSlot++;
                            if (potentialOverrideMoveSlot >= 4) {
                                break;
                            }
                        }
                    }
                    if (potentialOverrideMoveSlot >= 4) {
                        break;
                    }
                }
            }
        }

        if (GetBoxMonData(daycareMon, MON_DATA_HELD_ITEM, NULL) == ITEM_MIRROR_HERB || GetMonData(partyMon, MON_DATA_SPECIES, NULL) == GetBoxMonData(daycareMon, MON_DATA_SPECIES, NULL)) {
            // sprintf(buf, "Party mon logic.\n");
            // debugsyscall(buf);

            // Check if there is an empty moveslot
            for (potentialOverrideMoveSlot = 0; potentialOverrideMoveSlot < 4; potentialOverrideMoveSlot++) {
                if (GetBoxMonData(daycareMon, MON_DATA_MOVE1 + potentialOverrideMoveSlot, NULL) == MOVE_NONE) {
                    break;
                }
            }

            // sprintf(buf, "potentialOverrideMoveSlot: %d.\n", potentialOverrideMoveSlot);
            // debugsyscall(buf);

            for (u8 i = 0; i < 4; i++) {
                inheriterMoves[i] = GetMonData(partyMon, MON_DATA_MOVE1 + i, NULL);
                // sprintf(buf, "inheriterMoves %d: %d.\n", i, inheriterMoves[i]);
                // debugsyscall(buf);
            }

            if (potentialOverrideMoveSlot != 4) {
                numEggMoves = LoadEggMoves((struct PartyPokemon *)daycareMon, baby_egg_moves);

                u32 numAvailableToInheritMoves = 0;
                for (u8 i = 0; i < numEggMoves; i++) {
                    if (temp_egg_moves[i] != inheriterMoves[0] && temp_egg_moves[i] != inheriterMoves[1] && temp_egg_moves[i] != inheriterMoves[2] && temp_egg_moves[i] != inheriterMoves[3]) {
                        baby_egg_moves[numAvailableToInheritMoves] = temp_egg_moves[i];

                        // sprintf(buf, "baby_egg_moves %d: %d.\n", numAvailableToInheritMoves, baby_egg_moves[numAvailableToInheritMoves]);
                        // debugsyscall(buf);

                        numAvailableToInheritMoves++;
                    }
                }

                donorMoves[0] = GetMonData(partyMon, MON_DATA_MOVE1, NULL);
                donorMoves[1] = GetMonData(partyMon, MON_DATA_MOVE2, NULL);
                donorMoves[2] = GetMonData(partyMon, MON_DATA_MOVE3, NULL);
                donorMoves[3] = GetMonData(partyMon, MON_DATA_MOVE4, NULL);

                for (u8 i = 0; i < 4; i++) {
                    for (u8 j = 0; j < numAvailableToInheritMoves; j++) {
                        if (donorMoves[i] == baby_egg_moves[j]) {
                            newMove = baby_egg_moves[j];
                            SetBoxMonData(daycareMon, MON_DATA_MOVE1 + potentialOverrideMoveSlot, &newMove);
                            pp = GetBoxMonData(daycareMon, MON_DATA_MOVE1MAXPP + potentialOverrideMoveSlot, NULL);
                            SetBoxMonData(daycareMon, MON_DATA_MOVE1PP + potentialOverrideMoveSlot, &pp);
                            potentialOverrideMoveSlot++;
                            if (potentialOverrideMoveSlot >= 4) {
                                break;
                            }
                        }
                    }
                    if (potentialOverrideMoveSlot >= 4) {
                        break;
                    }
                }
            }
        }
    }
    return TRUE;
}
