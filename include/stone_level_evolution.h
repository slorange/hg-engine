#ifndef STONE_LEVEL_EVOLUTION_H
#define STONE_LEVEL_EVOLUTION_H

#include "pokemon.h"
#include "constants/item.h"
#include "constants/pokemon.h"
#include "constants/species.h"

static inline u8 StoneLevelEvolutionItemType(u16 item)
{
    switch (item) {
    case ITEM_FIRE_STONE: return TYPE_FIRE;
    case ITEM_WATER_STONE: return TYPE_WATER;
    case ITEM_LEAF_STONE: return TYPE_GRASS;
    case ITEM_THUNDER_STONE: return TYPE_ELECTRIC;
    case ITEM_ICE_STONE: return TYPE_ICE;
    case ITEM_METAL_COAT: return TYPE_STEEL;
    case ITEM_DUSK_STONE: return TYPE_GHOST;
    default: return TYPE_NONE;
    }
}

static inline BOOL CanAccelerateStoneEvolutionTarget(u16 target)
{
    return target != SPECIES_NONE && target != SPECIES_METANG && target != SPECIES_METAGROSS;
}

static inline u8 StoneLevelEvolutionThreshold(u16 normalLevel)
{
    // ceil(normal level * 0.90 - 3), with a minimum requirement of level 1.
    u16 scaled = (normalLevel * 90u + 99u) / 100u;
    return scaled > 3 ? scaled - 3 : 1;
}

// Early item evolution applies only to plain level evolutions.
static inline u8 StoneLevelEvolutionRequirement(u16 item, const struct Evolution *evolution)
{
    u8 type;
    u16 target = evolution->target & 0x07FF;
    if (evolution->method != EVO_LEVEL || !CanAccelerateStoneEvolutionTarget(target)) {
        return 0;
    }
    type = StoneLevelEvolutionItemType(item);
    if (type == TYPE_NONE) {
        return 0;
    }
    u8 form = evolution->target >> 11;
    if (PokeFormNoPersonalParaGet(target, form, PERSONAL_TYPE_1) != type &&
        PokeFormNoPersonalParaGet(target, form, PERSONAL_TYPE_2) != type) {
        return 0;
    }
    return StoneLevelEvolutionThreshold(evolution->param);
}

u8 LONG_CALL GetStoneLevelEvolutionRequirement(struct PartyPokemon *mon, u16 item);

#endif
