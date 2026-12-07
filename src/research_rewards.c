#include "research_rewards.h"
#include "constants/file.h"
#include "overlay.h"

static const struct ResearchRewardsApi *OpenResearchRewardsWorker(void)
{
    if (!HandleLoadOverlay(OVERLAY_RESEARCH_REWARDS_WORKER, 2))
        return NULL;
    return (const void *)RESEARCH_REWARDS_WORKER_ADDRESS;
}

BOOL ResearchReward_IsAvailable(void *save, u16 id)
{
    const struct ResearchRewardsApi *api = OpenResearchRewardsWorker();
    if (api == NULL)
        return FALSE;

    BOOL available = api->isAvailable(save, id);
    UnloadOverlayByID(OVERLAY_RESEARCH_REWARDS_WORKER);
    return available;
}

u16 ResearchReward_Redeem(void *save, u16 id, struct ResearchRewardReceipt *receipt)
{
    const struct ResearchRewardsApi *api = OpenResearchRewardsWorker();
    if (api == NULL)
        return REWARD_RETRY;

    u16 result = api->redeem(save, id, receipt);
    UnloadOverlayByID(OVERLAY_RESEARCH_REWARDS_WORKER);
    return result;
}
