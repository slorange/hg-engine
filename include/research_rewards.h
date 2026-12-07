#ifndef RESEARCH_REWARDS_H
#define RESEARCH_REWARDS_H

#include "types.h"

#define VAR_RESEARCH_CANDY_CLAIMS 0x416F
#define RESEARCH_REWARDS_WORKER_ADDRESS 0x023C3000u

enum ResearchRewardResult {
    REWARD_GIVEN = 1,
    REWARD_UNAVAILABLE,
    REWARD_NO_TOKEN,
    REWARD_BAG_FULL,
    REWARD_PARTY_FULL,
    REWARD_STORAGE_FULL,
    REWARD_SENT_TO_PC,
    REWARD_RETRY,
};

struct ResearchRewardReceipt {
    u16 kind;
    u16 count;
    struct {
        u16 id;
        u16 quantity;
    } items[5];
};

struct ResearchRewardsApi {
    BOOL (*isAvailable)(void *save, u16 id);
    u16 (*redeem)(void *save, u16 id, struct ResearchRewardReceipt *receipt);
};

BOOL ResearchReward_IsAvailable(void *save, u16 id);
u16 ResearchReward_Redeem(void *save, u16 id, struct ResearchRewardReceipt *receipt);

#endif
