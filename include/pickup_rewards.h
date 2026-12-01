#ifndef PICKUP_REWARDS_H
#define PICKUP_REWARDS_H

#include "field_pickups.h"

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
} PickupPool;

enum PickupPoolId {
    PICKUP_POOL_TREASURES,
    PICKUP_POOL_EVOLUTION_ITEMS,
    PICKUP_POOL_HELD_ITEMS,
    PICKUP_POOL_TMS,
    PICKUP_POOL_BALLS,
    PICKUP_POOL_APRICORNS,
    PICKUP_POOL_UPGRADES,
    PICKUP_POOL_COUNT,
};

// A fixed integer mixer keeps a spot's reward stable across reloads and retries.
static inline u32 PickupRoll(u32 value)
{
    value = (value ^ (value >> 16)) * 0x7FEB352Du;
    value = (value ^ (value >> 15)) * 0x846CA68Bu;
    return value ^ (value >> 16);
}

static inline const PickupEntry *PickEntry(const PickupEntry *entry, u8 count, u32 random)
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

#endif
