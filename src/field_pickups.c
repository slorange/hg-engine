#include "field_pickups.h"

#include "bag.h"
#include "constants/file.h"
#include "constants/item.h"
#include "map_events_internal.h"

typedef struct {
    u16 firstItem;
    u16 lastItem;
    u8 weight;
    u8 minQuantity;
    u8 maxQuantity;
} PickupEntry;

typedef struct {
    const PickupEntry *entries;
    u8 count;
    u8 weight;
} PickupCategory;

#define RANGE(first, last, weight, min, max) { first, last, weight, min, max }
#define BUNDLE(item, weight, min, max) RANGE(item, item, weight, min, max)
#define SINGLE(item) BUNDLE(item, 1, 1, 1)
#define CATEGORY(entries, weight) { entries, sizeof(entries) / sizeof((entries)[0]), weight }
#define FLAG_HIDE_UNION_CAVE_INSECT_PLATE 1359
#define FLAG_HIDE_ITEMBALL_D39R0101_ICICLE_PLATE 1111
#define FLAG_GOT_OLIVINE_LIGHTHOUSE_IRON_PLATE 1358
#define FLAG_HIDE_ITEMBALL_D15R0103_ESCAPE_ROPE 1064

static const PickupEntry sTreasures[] = {
    SINGLE(ITEM_TINY_MUSHROOM), SINGLE(ITEM_BIG_MUSHROOM), SINGLE(ITEM_PEARL),
    SINGLE(ITEM_BIG_PEARL), SINGLE(ITEM_STARDUST), SINGLE(ITEM_STAR_PIECE),
    SINGLE(ITEM_NUGGET), SINGLE(ITEM_HEART_SCALE),
};

// Evolution items with at least three distinct users in the evolution data.
static const PickupEntry sEvolutionItems[] = {
    SINGLE(ITEM_FIRE_STONE), SINGLE(ITEM_THUNDER_STONE), SINGLE(ITEM_WATER_STONE),
    SINGLE(ITEM_LEAF_STONE), SINGLE(ITEM_ICE_STONE), SINGLE(ITEM_DUSK_STONE),
    SINGLE(ITEM_METAL_COAT),
};

static const PickupEntry sHeldItems[] = {
    SINGLE(ITEM_SILK_SCARF), SINGLE(ITEM_CHARCOAL), SINGLE(ITEM_MYSTIC_WATER),
    SINGLE(ITEM_MAGNET), SINGLE(ITEM_MIRACLE_SEED), SINGLE(ITEM_NEVER_MELT_ICE),
    SINGLE(ITEM_BLACK_BELT), SINGLE(ITEM_POISON_BARB), SINGLE(ITEM_SOFT_SAND),
    SINGLE(ITEM_SHARP_BEAK), SINGLE(ITEM_TWISTED_SPOON), SINGLE(ITEM_SILVER_POWDER),
    SINGLE(ITEM_HARD_STONE), SINGLE(ITEM_SPELL_TAG), SINGLE(ITEM_DRAGON_FANG),
    SINGLE(ITEM_BLACK_GLASSES), SINGLE(ITEM_METAL_COAT), SINGLE(ITEM_FAIRY_FEATHER),
};

// Weight each range by its size so each TM or berry is equally likely.
#define UNIFORM_RANGE(first, last) RANGE(first, last, (last) - (first) + 1, 1, 1)

static const PickupEntry sTms[] = {
    UNIFORM_RANGE(ITEM_TM001, ITEM_TM092),
};

static const PickupEntry sBalls[] = {
    BUNDLE(ITEM_ULTRA_BALL, 2, 3, 5), BUNDLE(ITEM_NET_BALL, 1, 2, 3),
    BUNDLE(ITEM_REPEAT_BALL, 1, 2, 3), BUNDLE(ITEM_TIMER_BALL, 1, 2, 3),
    BUNDLE(ITEM_FAST_BALL, 1, 2, 3), BUNDLE(ITEM_LEVEL_BALL, 1, 2, 3),
    BUNDLE(ITEM_HEAVY_BALL, 1, 2, 3), BUNDLE(ITEM_LOVE_BALL, 1, 2, 3),
    BUNDLE(ITEM_FRIEND_BALL, 1, 2, 3),
    BUNDLE(ITEM_DREAM_BALL, 1, 2, 3), BUNDLE(ITEM_QUICK_BALL, 1, 2, 3),
    BUNDLE(ITEM_DUSK_BALL, 1, 2, 3),
};

static const PickupEntry sAbilityBerries[] = {
    UNIFORM_RANGE(ITEM_CHERI_BERRY, ITEM_SITRUS_BERRY),
    UNIFORM_RANGE(ITEM_POMEG_BERRY, ITEM_TAMATO_BERRY),
    UNIFORM_RANGE(ITEM_OCCA_BERRY, ITEM_ROWAP_BERRY),
    SINGLE(ITEM_ROSELI_BERRY),
};

static const PickupEntry sUtility[] = {
    SINGLE(ITEM_REPEL), SINGLE(ITEM_SUPER_REPEL), SINGLE(ITEM_MAX_REPEL),
    SINGLE(ITEM_ESCAPE_ROPE),
};

static const PickupEntry sApricorns[] = {
    RANGE(ITEM_RED_APRICORN, ITEM_PINK_APRICORN, 5, 3, 5),
    BUNDLE(ITEM_BLACK_APRICORN, 1, 3, 5),
    RANGE(ITEM_PURPLE_APRICORN, ITEM_GREY_APRICORN, 2, 3, 5),
};

enum PickupUpgrade {
    UPGRADE_RARE_CANDY,
    UPGRADE_PP_UP,
    UPGRADE_PP_MAX,
    UPGRADE_VITAMINS,
    UPGRADE_ZINC,
    UPGRADE_BOTTLE_CAP,
    UPGRADE_GOLD_BOTTLE_CAP,
    UPGRADE_MINTS,
    UPGRADE_ABILITY_CAPSULE,
    UPGRADE_ABILITY_PATCH,
};

static const PickupEntry sUpgrades[] = {
    [UPGRADE_RARE_CANDY] = BUNDLE(ITEM_RARE_CANDY, 24, 1, 1),
    [UPGRADE_PP_UP] = BUNDLE(ITEM_PP_UP, 12, 1, 1),
    [UPGRADE_PP_MAX] = BUNDLE(ITEM_PP_MAX, 5, 1, 1),
    [UPGRADE_VITAMINS] = RANGE(ITEM_HP_UP, ITEM_CALCIUM, 18, 1, 1),
    [UPGRADE_ZINC] = BUNDLE(ITEM_ZINC, 3, 1, 1),
    [UPGRADE_BOTTLE_CAP] = BUNDLE(ITEM_BOTTLE_CAP, 10, 1, 1),
    [UPGRADE_GOLD_BOTTLE_CAP] = BUNDLE(ITEM_GOLD_BOTTLE_CAP, 5, 1, 1),
    [UPGRADE_MINTS] = RANGE(ITEM_LONELY_MINT, ITEM_SERIOUS_MINT, 18, 1, 1),
    [UPGRADE_ABILITY_CAPSULE] = BUNDLE(ITEM_ABILITY_CAPSULE, 8, 1, 1),
    [UPGRADE_ABILITY_PATCH] = BUNDLE(ITEM_ABILITY_PATCH, 4, 1, 1),
};

static const PickupCategory sFieldCategories[] = {
    CATEGORY(sTreasures, 20),
    CATEGORY(sEvolutionItems, 15),
    CATEGORY(sHeldItems, 10),
    CATEGORY(sTms, 10),
    CATEGORY(sBalls, 10),
    CATEGORY(sUtility, 0),
    CATEGORY(sApricorns, 15),
    CATEGORY(sUpgrades, 20),
};

typedef struct {
    const PickupEntry *entries;
    u16 weight;
    s16 dropoff;
    u8 count;
} PickupAbilityCategory;

#define ABILITY_POOL(entries, weight, dropoff) { entries, weight, dropoff, sizeof(entries) / sizeof((entries)[0]) }
#define ABILITY_UPGRADE(index, weight, dropoff) { &sUpgrades[index], weight, dropoff, 1 }

// The simulator uses decimal weights. Thousandths keep the level cutoffs exact.
static const PickupAbilityCategory sAbilityCategories[] = {
    ABILITY_POOL(sAbilityBerries,   20000, 500),
    ABILITY_POOL(sApricorns,        15000, 188),
    ABILITY_POOL(sBalls,            10000, 125),
    ABILITY_POOL(sHeldItems,        10000, 250),
    ABILITY_POOL(sTreasures,        15000, 188),
    ABILITY_POOL(sEvolutionItems,   10000, 125),
    ABILITY_POOL(sTms,               5000,  45),
    { &sUpgrades[UPGRADE_VITAMINS],  5000,  45, 2 },
    ABILITY_UPGRADE(UPGRADE_RARE_CANDY,      4000, 35),
    ABILITY_UPGRADE(UPGRADE_MINTS,           2000, 15),
    ABILITY_UPGRADE(UPGRADE_PP_UP,           2000, 20),
    ABILITY_UPGRADE(UPGRADE_BOTTLE_CAP,      1000, 10),
    ABILITY_UPGRADE(UPGRADE_ABILITY_CAPSULE,  400,  0),
    ABILITY_UPGRADE(UPGRADE_PP_MAX,           300,  0),
    ABILITY_UPGRADE(UPGRADE_GOLD_BOTTLE_CAP,  200,  0),
    ABILITY_UPGRADE(UPGRADE_ABILITY_PATCH,    100,  0),
};

// A fixed integer mixer keeps a spot's reward stable across reloads and retries.
static u32 PickupRoll(u32 value)
{
    value = (value ^ (value >> 16)) * 0x7FEB352Du;
    value = (value ^ (value >> 15)) * 0x846CA68Bu;
    return value ^ (value >> 16);
}

static const PickupEntry *PickEntry(const PickupEntry *entry, u8 count, u32 random)
{
    u32 total = 0;
    for (u32 i = 0; i < count; i++)
        total += entry[i].weight;

    u32 roll = random % total;
    while (roll >= entry->weight) {
        roll -= entry->weight;
        entry++;
    }
    return entry;
}

u16 PickupAbility_Roll(u8 level, u32 seed)
{
    u16 weights[sizeof(sAbilityCategories) / sizeof(sAbilityCategories[0])];
    u32 total = 0;
    for (u32 i = 0; i < sizeof(weights) / sizeof(weights[0]); i++) {
        const PickupAbilityCategory *category = &sAbilityCategories[i];
        int weight = category->weight - category->dropoff * level;
        weights[i] = weight > 0 ? weight : 0;
        total += weights[i];
    }

    // The constant premium weights keep the total positive at every level.
    u32 roll = PickupRoll(seed) % total;
    u32 index = 0;
    while (roll >= weights[index]) {
        roll -= weights[index];
        index++;
    }

    const PickupAbilityCategory *category = &sAbilityCategories[index];
    const PickupEntry *entry = PickEntry(category->entries, category->count, PickupRoll(seed + 1));
    return entry->firstItem + PickupRoll(seed + 2) % (entry->lastItem - entry->firstItem + 1);
}

static void PickReward(u32 seed, u16 flag, u16 *item, u16 *quantity)
{
    u32 key = seed ^ ((u32)flag * 0x9E3779B9u);
    u32 total = 0;
    for (u32 i = 0; i < sizeof(sFieldCategories) / sizeof(sFieldCategories[0]); i++)
        total += sFieldCategories[i].weight;
    u32 roll = PickupRoll(key) % total;
    const PickupCategory *category = sFieldCategories;
    while (roll >= category->weight) {
        roll -= category->weight;
        category++;
    }

    const PickupEntry *entry = PickEntry(category->entries, category->count, PickupRoll(key + 1));
    *item = entry->firstItem + PickupRoll(key + 2) % (entry->lastItem - entry->firstItem + 1);
    *quantity = entry->minQuantity + PickupRoll(key + 3) % (entry->maxQuantity - entry->minQuantity + 1);
}

void FieldPickup_Run(SCRIPTCONTEXT *ctx, u16 action)
{
    FieldSystem *field = ctx->fsys;
    void *save = field->savedata;
    u16 *item = GetVarPointer(field, 0x8004);
    u16 *quantity = GetVarPointer(field, 0x8005);
    u16 *result = GetVarPointer(field, 0x800C);

    if (action != FIELD_PICKUP_GRANT) {
        u16 flag = 0;
        if (action == FIELD_PICKUP_CHECK_HIDDEN) {
            flag = *GetVarPointer(field, 0x8006);
        } else {
            LocalMapObject **target = FieldSysGetAttrAddr(field, SCRIPTENV_LAST_TALKED);
            if (target != NULL && *target != NULL)
                flag = (*target)->evFlagId;
        }
        if (action == FIELD_PICKUP_CHECK_GROUND && flag == FLAG_HIDE_UNION_CAVE_INSECT_PLATE) {
            *item = ITEM_INSECT_PLATE;
            *quantity = 1;
        } else if (action == FIELD_PICKUP_CHECK_GROUND && flag == FLAG_HIDE_ITEMBALL_D39R0101_ICICLE_PLATE) {
            *item = ITEM_ICICLE_PLATE;
            *quantity = 1;
        } else if (action == FIELD_PICKUP_CHECK_GROUND && flag == FLAG_GOT_OLIVINE_LIGHTHOUSE_IRON_PLATE) {
            *item = ITEM_IRON_PLATE;
            *quantity = 1;
        } else if (action == FIELD_PICKUP_CHECK_GROUND && flag == FLAG_HIDE_ITEMBALL_D15R0103_ESCAPE_ROPE) {
            *item = ITEM_ESCAPE_ROPE;
            *quantity = 1;
        } else if (flag != 0) {
            PickReward(Sav2_PlayerData_GetProfileAddr(save)->id, flag, item, quantity);
        }
    }

    BAG_DATA *bag = Sav2_Bag_get(save);
    if (action == FIELD_PICKUP_GRANT)
        *result = Bag_AddItem(bag, *item, *quantity, HEAPID_WORLD);
    else
        *result = Bag_HasSpaceForItem(bag, *item, *quantity, HEAPID_WORLD);
}
