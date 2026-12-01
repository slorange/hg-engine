#include "../include/config.h"
#include "../include/apricorn_craft.h"
#include "../include/apricorn_tree.h"
#include "../include/abra_travel.h"
#include "../include/game_clock.h"
#include "../include/constants/file.h"
#include "../include/constants/item.h"
#include "../include/constants/save_arrays.h"
#include "../include/constants/species.h"
#include "../include/ecology/ecology_script.h"
#include "../include/encounter_overlay.h"
#include "../include/field_pickups.h"
#include "../include/fishing_rod.h"
#include "../include/pokedex.h"
#include "../include/pokemon.h"
#include "../include/pokemon_storage_system.h"
#include "../include/repel.h"
#include "../include/roamer.h"
#include "../include/save.h"
#include "../include/script.h"
#include "../include/types.h"

#define SCRIPT_NEW_CMD_REPEL_USE             0
#define SCRIPT_NEW_CMD_FISHING_ROD_COUNT     1
#define SCRIPT_NEW_CMD_FISHING_ROD_REMAINING 2
#define SCRIPT_NEW_CMD_GIVE_JOHTO_BADGE       3
#define SCRIPT_NEW_CMD_ECOLOGY_GENERATE       4
#define SCRIPT_NEW_CMD_APRICORN_CRAFT         5
#define SCRIPT_NEW_CMD_ABRA_TRAVEL            6
#define SCRIPT_NEW_CMD_CENTER_REST            7
#define SCRIPT_NEW_CMD_FIELD_PICKUP           8
#define SCRIPT_NEW_CMD_APRICORN_TREE          9
#define SCRIPT_NEW_CMD_UNOWN_RESEARCH       10
#define SCRIPT_NEW_CMD_FOSSIL_RESTORATION   26
#define SCRIPT_NEW_CMD_MAX 256
#define FOSSIL_RESTORATION_FEE             500

extern BOOL LONG_CALL FieldSystem_ApricornTree_HasFruit(FieldSystem *, LocalMapObject *);
extern int LONG_CALL FieldSystem_ApricornTree_GetApricorn(FieldSystem *, LocalMapObject *);

// Indexed by the seven consecutive fossil item IDs, starting at Root Fossil.
static const u16 sFossilSpecies[] = {
    SPECIES_LILEEP, SPECIES_ANORITH, SPECIES_OMANYTE, SPECIES_KABUTO,
    SPECIES_AERODACTYL, SPECIES_SHIELDON, SPECIES_CRANIDOS,
};

static u16 RestoreFossil(void *save, u16 item)
{
    struct PlayerProfile *profile = Sav2_PlayerData_GetProfileAddr(save);
    struct Party *party = SaveData_GetPlayerPartyPtr(save);
    BAG_DATA *bag = Sav2_Bag_get(save);

    if (item < ITEM_ROOT_FOSSIL || item > ITEM_SKULL_FOSSIL)
        return 0;
    if (profile->money < FOSSIL_RESTORATION_FEE)
        return 3;
    if (party->count >= party->maxPossibleCount
        && PCStorage_CountEmptySpotsInAllBoxes(SaveArray_Get(save, SAVE_PC_STORAGE)) == 0)
        return 4;

    BAG_DATA *trial = sys_AllocMemory(HEAPID_WORLD, sizeof(*trial));
    if (trial == NULL)
        return 0;
    Sav2_Bag_copy(bag, trial);
    int delivery = 0;
    if (Bag_TakeItem(trial, item, 1, HEAPID_WORLD)) {
        delivery = GiveMonWithStorage(HEAPID_WORLD, save, sFossilSpecies[item - ITEM_ROOT_FOSSIL],
                                      20, ITEM_POKE_BALL, 0);
        if (delivery) {
            Sav2_Bag_copy(trial, bag);
            profile->money -= FOSSIL_RESTORATION_FEE;
        }
    }
    sys_FreeMemoryEz(trial);
    return delivery;
}

static void CheckApricornHarvest(FieldSystem *field)
{
    LocalMapObject **tree = FieldSysGetAttrAddr(field, SCRIPTENV_LAST_TALKED);
    u16 *result = GetVarPointer(field, 0x800C);
    // 0 = empty, 1 = ready, 2 = Bag full. The animation marks the tree picked.
    *result = 0;
    if (tree == NULL || !FieldSystem_ApricornTree_HasFruit(field, *tree))
        return;

    int colour = FieldSystem_ApricornTree_GetApricorn(field, *tree);
    u16 item = ITEM_RED_APRICORN + colour;
    if (colour == APRICORN_TYPE_PURPLE - 1)
        item = ITEM_PURPLE_APRICORN;
    else if (colour == APRICORN_TYPE_GREY - 1)
        item = ITEM_GREY_APRICORN;
    *GetVarPointer(field, 0x8004) = item;
    u16 quantity = 3 + gf_rand() % 3;
    *GetVarPointer(field, 0x8005) = quantity;
    *result = Bag_HasSpaceForItem(Sav2_Bag_get(field->savedata), item, quantity, HEAPID_WORLD) ? 1 : 2;
}

BOOL Script_RunNewCmd(SCRIPTCONTEXT *ctx)
{
    u8 sw = ScriptReadByte(ctx);
    u16 UNUSED arg0 = ScriptReadHalfword(ctx);

    if (sw >= SCRIPT_NEW_CMD_GYM_POKEMON_HINT && sw <= SCRIPT_NEW_CMD_BLAINE_POKEMON_HINT) {
        u16 choice = VarGet(ctx->fsys, arg0);
        BOOL owned;
        const struct EncounterOverlayApi *api = EncounterOverlay_Open(&owned);
        if (api == NULL) {
            SetScriptVar(0x800C, 0);
        } else {
            api->runGymHint(sw, choice);
            EncounterOverlay_Close(owned);
        }
        return FALSE;
    }

    switch (sw) {
    case SCRIPT_NEW_CMD_FOSSIL_RESTORATION: {
        void *save = ctx->fsys->savedata;
        if (arg0 != 0) {
            SetScriptVar(0x800C, RestoreFossil(save, VarGet(ctx->fsys, arg0)));
            break;
        }
        BAG_DATA *bag = Sav2_Bag_get(save);
        u16 count = 0;
        u16 found = ITEM_NONE;
        for (u16 item = ITEM_ROOT_FOSSIL; item <= ITEM_SKULL_FOSSIL; item++) {
            if (Bag_HasItem(bag, item, 1, HEAPID_WORLD)) {
                found = item;
                count++;
            }
        }
        SetScriptVar(0x8000, found);
        SetScriptVar(0x800C, count);
        break;
    }
    case SCRIPT_NEW_CMD_UNOWN_RESEARCH: {
        void *save = ctx->fsys->savedata;
        u8 count = Pokedex_CountCaughtUnown(SaveData_GetDexPtr(save));
        u16 result = count;
        if (arg0 != 0) {
            result = count == 28 && Bag_AddItem(Sav2_Bag_get(save), ITEM_TM010, 1, HEAPID_WORLD);
        }
        SetScriptVar(0x800C, result);
        break;
    }
    case SCRIPT_NEW_CMD_APRICORN_TREE:
        CheckApricornHarvest(ctx->fsys);
        break;
    case SCRIPT_NEW_CMD_FIELD_PICKUP:
        FieldPickup_Run(ctx, arg0);
        break;
    case SCRIPT_NEW_CMD_CENTER_REST:
#ifdef IMPLEMENT_ACCELERATED_GAME_CLOCK
        SetScriptVar(0x800C, GameClock_RestUntilHour(GetScriptVar(arg0)));
#else
        SetScriptVar(0x800C, FALSE);
#endif
        break;
    case SCRIPT_NEW_CMD_ABRA_TRAVEL:
        return AbraTravel_Command(ctx, arg0);
    case SCRIPT_NEW_CMD_APRICORN_CRAFT: {
        u16 total, feeHundreds;
        u16 status = ApricornCraft_Run(ctx->fsys->savedata, arg0 != 0, &total, &feeHundreds);
        SetScriptVar(0x8000, total);
        SetScriptVar(0x8001, feeHundreds);
        SetScriptVar(0x800C, status);
        break;
    }
    case SCRIPT_NEW_CMD_REPEL_USE:;
#ifdef IMPLEMENT_REUSABLE_REPELS
        u16 most_recent_repel = Repel_GetMostRecent();
        SetScriptVar(arg0, most_recent_repel);
        Repel_Use(most_recent_repel, HEAPID_MAIN_HEAP);
#endif
        break;

    case SCRIPT_NEW_CMD_FISHING_ROD_COUNT:
        SetScriptVar(arg0, CountCaughtWaterTypeFamilies(ctx->fsys->savedata));
        break;

    case SCRIPT_NEW_CMD_FISHING_ROD_REMAINING:
        SetScriptVar(arg0, FishingRod_RemainingForNextTier(ctx->fsys->savedata));
        break;

    case SCRIPT_NEW_CMD_GIVE_JOHTO_BADGE: {
        u16 badgeId = arg0;
        struct PlayerProfile *profile = Sav2_PlayerData_GetProfileAddr(ctx->fsys->savedata);

        if (badgeId < 8) {
            profile->johtoBadges |= (u8)(1u << badgeId);
        } else if (badgeId < 16) {
            profile->kantoBadges |= (u8)(1u << (badgeId - 8));
        }
        break;
    }

#ifdef IMPLEMENT_ECOLOGY_GENERATION
    case SCRIPT_NEW_CMD_ECOLOGY_GENERATE:
        EcologyRunNewGameGeneration(ctx->fsys->savedata);
        break;
#endif

    default:
        break;
    }

    return FALSE;
}

#ifdef EXPAND_ROAMERS
BOOL LONG_CALL ScrCmd_CreateRoamer(SCRIPTCONTEXT *ctx)
{
    u8 roamerNo = ScriptReadByte(ctx);
    Save_CreateRoamerByID(ctx->fsys->savedata, roamerNo);
    return FALSE;
}
#endif // EXPAND_ROAMERS
