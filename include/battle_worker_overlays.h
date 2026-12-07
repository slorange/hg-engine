#ifndef BATTLE_WORKER_OVERLAYS_H
#define BATTLE_WORKER_OVERLAYS_H

#include "types.h"

struct BattleStruct;
struct BattleSystem;

// Shared service slot. Each worker is loaded only for a synchronous call.
#define BATTLE_WORKER_OVERLAY_ADDRESS 0x023C0400u

struct BattleHeldItemApi {
    BOOL (*statusRecovery)(struct BattleStruct *ctx, int battlerId, int *seqNo);
    BOOL (*tryUse)(void *bw, struct BattleStruct *ctx, int battlerId);
    BOOL (*tryFling)(struct BattleSystem *bsys, struct BattleStruct *ctx, int battlerId);
};

struct EXP_CALCULATOR {
    /* 0x00 */ void *bw;
    /* 0x04 */ struct BattleStruct *sp;
    /* 0x08 */ u8 unk8[0x28 - 0x8];
    /* 0x28 */ u32 seq_no;
    /* 0x2C */ u32 ballID;
    /* 0x30 */ u32 work[8];
}; // size = 0x50

struct BattleExperienceState {
    u8 monCount;
    u8 monCountFromItem;
    u8 trackPartyExperience;
};

struct BattleRewardsApi {
    void (*prepareExperience)(struct EXP_CALCULATOR *expcalc, struct BattleExperienceState *state, u8 *evsGiven, BOOL capture);
    BOOL (*generateEndOfBattleItem)(struct BattleSystem *bw, struct BattleStruct *ctx);
};

#endif
