#include "debug.h"
#include "types.h"

#include "constants/ability.h"
#include "constants/battle_message_constants.h"
#include "constants/battle_script_constants.h"
#include "constants/file.h"
#include "constants/hold_item_effects.h"
#include "constants/item.h"
#include "constants/move_effects.h"
#include "constants/moves.h"
#include "constants/species.h"
#include "constants/weather_numbers.h"

#include "battle.h"
#include "battle_worker_overlays.h"
#include "pokemon.h"

static BOOL HeldItemStatusRecovery(struct BattleStruct *ctx, int battlerId, int *seq_no)
{
    int itemHeldEffect = HeldItemHoldEffectGet(ctx, battlerId);
    *seq_no = 0;

    switch (itemHeldEffect) {
    case HOLD_EFFECT_PRZ_RESTORE:
        if (ctx->battlemon[battlerId].condition & STATUS_PARALYSIS) {
            *seq_no = BATTLE_SUBSCRIPT_HELD_ITEM_PRZ_RESTORE;
        }
        break;
    case HOLD_EFFECT_SLP_RESTORE:
        if (ctx->battlemon[battlerId].condition & STATUS_SLEEP) {
            *seq_no = BATTLE_SUBSCRIPT_HELD_ITEM_SLP_RESTORE;
        }
        break;
    case HOLD_EFFECT_PSN_RESTORE:
        if (ctx->battlemon[battlerId].condition & STATUS_POISON_ALL) {
            *seq_no = BATTLE_SUBSCRIPT_HELD_ITEM_PSN_RESTORE;
        }
        break;
    case HOLD_EFFECT_BRN_RESTORE:
        if (ctx->battlemon[battlerId].condition & STATUS_BURN) {
            *seq_no = BATTLE_SUBSCRIPT_HELD_ITEM_BRN_RESTORE;
        }
        break;
    case HOLD_EFFECT_FRZ_RESTORE:
        if (ctx->battlemon[battlerId].condition & STATUS_FREEZE) {
            *seq_no = BATTLE_SUBSCRIPT_HELD_ITEM_PRZ_RESTORE;
        }
        break;
    case HOLD_EFFECT_CONFUSE_RESTORE:
        if (ctx->battlemon[battlerId].condition2 & STATUS2_CONFUSION) {
            *seq_no = BATTLE_SUBSCRIPT_HELD_ITEM_CNF_RESTORE;
        }
        break;
    case HOLD_EFFECT_STATUS_RESTORE:
        if ((ctx->battlemon[battlerId].condition & STATUS_ALL) || (ctx->battlemon[battlerId].condition2 & STATUS2_CONFUSION)) {
            if (ctx->battlemon[battlerId].condition & STATUS_PARALYSIS) {
                *seq_no = BATTLE_SUBSCRIPT_HELD_ITEM_PRZ_RESTORE;
            }
            if (ctx->battlemon[battlerId].condition & STATUS_SLEEP) {
                *seq_no = BATTLE_SUBSCRIPT_HELD_ITEM_SLP_RESTORE;
            }
            if (ctx->battlemon[battlerId].condition & STATUS_POISON_ALL) {
                *seq_no = BATTLE_SUBSCRIPT_HELD_ITEM_PSN_RESTORE;
            }
            if (ctx->battlemon[battlerId].condition & STATUS_BURN) {
                *seq_no = BATTLE_SUBSCRIPT_HELD_ITEM_BRN_RESTORE;
            }
            if (ctx->battlemon[battlerId].condition & STATUS_FREEZE) {
                *seq_no = BATTLE_SUBSCRIPT_HELD_ITEM_PRZ_RESTORE;
            }
            if (ctx->battlemon[battlerId].condition2 & STATUS2_CONFUSION) {
                *seq_no = BATTLE_SUBSCRIPT_HELD_ITEM_CNF_RESTORE;
            }
            if ((ctx->battlemon[battlerId].condition & STATUS_ALL) && (ctx->battlemon[battlerId].condition2 & STATUS2_CONFUSION)) {
                *seq_no = BATTLE_SUBSCRIPT_HELD_ITEM_MULTI_RESTORE;
            }
        }
        break;
    default:
        break;
    }

    return *seq_no != 0;
}

static BOOL UseHeldItem(void *bw, struct BattleStruct *ctx, int battlerId)
{
    BOOL ret = FALSE;
    int script;
    int itemHeldEffect;
    int boost;

    if (battlerId == BATTLER_NONE) {
        return FALSE;
    }

    itemHeldEffect = HeldItemHoldEffectGet(ctx, battlerId);
    boost = HeldItemAtkGet(ctx, battlerId, ATK_CHECK_NORMAL);
    BOOL hpLowerThan50 = (ctx->battlemon[battlerId].hp <= (s32)(ctx->battlemon[battlerId].maxhp) / 2);

    if (ctx->battlemon[battlerId].hp) {
        switch (itemHeldEffect) {
        case HOLD_EFFECT_HP_RESTORE: // oran berry, berry juice
            if (hpLowerThan50) {
                ctx->hp_calc_work = boost;
                script = BATTLE_SUBSCRIPT_HELD_ITEM_HP_RESTORE;
                ret = TRUE;
            }
            break;
        case HOLD_EFFECT_HP_PCT_RESTORE: // sitrus berry
            if (hpLowerThan50) {
                ctx->hp_calc_work = BattleDamageDivide(ctx->battlemon[battlerId].maxhp * boost, 100);
                script = BATTLE_SUBSCRIPT_HELD_ITEM_HP_RESTORE;
                ret = TRUE;
            }
            break;
        case HOLD_EFFECT_PP_RESTORE: // leppa berry
        {
            int index;
            for (index = 0; index < CLIENT_MAX; index++) {
                if (ctx->battlemon[battlerId].move[index] && !ctx->battlemon[battlerId].pp[index]) {
                    break;
                }
            }
            if (index != CLIENT_MAX) {
                BattleMon_AddVar(&ctx->battlemon[battlerId], MON_DATA_MOVE1PP + index, boost);
                CopyBattleMonToPartyMon(bw, ctx, battlerId);
                ctx->waza_work = ctx->battlemon[battlerId].move[index];
                script = BATTLE_SUBSCRIPT_HELD_ITEM_PP_RESTORE;
                ret = TRUE;
            }
            break;
        }
        case HOLD_EFFECT_PRZ_RESTORE:
        case HOLD_EFFECT_SLP_RESTORE:
        case HOLD_EFFECT_PSN_RESTORE:
        case HOLD_EFFECT_BRN_RESTORE:
        case HOLD_EFFECT_FRZ_RESTORE:
        case HOLD_EFFECT_CONFUSE_RESTORE:
        case HOLD_EFFECT_STATUS_RESTORE:
            ret = HeldItemStatusRecovery(ctx, battlerId, &script);
            break;
        case HOLD_EFFECT_HP_RESTORE_SPICY: // figy berry
            if (hpLowerThan50) {
                ctx->hp_calc_work = BattleDamageDivide(ctx->battlemon[battlerId].maxhp, boost);
                ctx->msg_work = 0;
                if (GetFlavorPreferenceFromPID(ctx->battlemon[battlerId].personal_rnd, FLAVOR_SPICY) == -1) {
                    script = BATTLE_SUBSCRIPT_HELD_ITEM_DISLIKE_FLAVOR;
                } else {
                    script = BATTLE_SUBSCRIPT_HELD_ITEM_HP_RESTORE;
                }
                ret = TRUE;
            }
            break;
        case HOLD_EFFECT_HP_RESTORE_DRY: // wiki berry
            if (hpLowerThan50) {
                ctx->hp_calc_work = BattleDamageDivide(ctx->battlemon[battlerId].maxhp, boost);
                ctx->msg_work = 1;
                if (GetFlavorPreferenceFromPID(ctx->battlemon[battlerId].personal_rnd, FLAVOR_DRY) == -1) {
                    script = BATTLE_SUBSCRIPT_HELD_ITEM_DISLIKE_FLAVOR;
                } else {
                    script = BATTLE_SUBSCRIPT_HELD_ITEM_HP_RESTORE;
                }
                ret = TRUE;
            }
            break;
        case HOLD_EFFECT_HP_RESTORE_SWEET: // mago berry
            if (hpLowerThan50) {
                ctx->hp_calc_work = BattleDamageDivide(ctx->battlemon[battlerId].maxhp, boost);
                ctx->msg_work = 2;
                if (GetFlavorPreferenceFromPID(ctx->battlemon[battlerId].personal_rnd, FLAVOR_SWEET) == -1) {
                    script = BATTLE_SUBSCRIPT_HELD_ITEM_DISLIKE_FLAVOR;
                } else {
                    script = BATTLE_SUBSCRIPT_HELD_ITEM_HP_RESTORE;
                }
                ret = TRUE;
            }
            break;
        case HOLD_EFFECT_HP_RESTORE_BITTER: // aguav berry
            if (hpLowerThan50) {
                ctx->hp_calc_work = BattleDamageDivide(ctx->battlemon[battlerId].maxhp, boost);
                ctx->msg_work = 3;
                if (GetFlavorPreferenceFromPID(ctx->battlemon[battlerId].personal_rnd, FLAVOR_BITTER) == -1) {
                    script = BATTLE_SUBSCRIPT_HELD_ITEM_DISLIKE_FLAVOR;
                } else {
                    script = BATTLE_SUBSCRIPT_HELD_ITEM_HP_RESTORE;
                }
                ret = TRUE;
            }
            break;
        case HOLD_EFFECT_HP_RESTORE_SOUR: // iapapa berry
            if (hpLowerThan50) {
                ctx->hp_calc_work = BattleDamageDivide(ctx->battlemon[battlerId].maxhp, boost);
                ctx->msg_work = 4;
                if (GetFlavorPreferenceFromPID(ctx->battlemon[battlerId].personal_rnd, FLAVOR_SOUR) == -1) {
                    script = BATTLE_SUBSCRIPT_HELD_ITEM_DISLIKE_FLAVOR;
                } else {
                    script = BATTLE_SUBSCRIPT_HELD_ITEM_HP_RESTORE;
                }
                ret = TRUE;
            }
            break;
        case HOLD_EFFECT_PINCH_ATK_UP: // liechi berry
            if (GetBattlerAbility(ctx, battlerId) == ABILITY_GLUTTONY) {
                boost /= 2;
            }
            if (ctx->battlemon[battlerId].hp <= (s32)(ctx->battlemon[battlerId].maxhp) / boost && ctx->battlemon[battlerId].states[1] < BATTLE_SUBSCRIPT_UPDATE_STAT_STAGE) {
                ctx->msg_work = 1;
                script = BATTLE_SUBSCRIPT_HELD_ITEM_RAISE_STAT;
                ret = TRUE;
            }
            break;
        case HOLD_EFFECT_PINCH_DEF_UP: // ganlon berry
            if (GetBattlerAbility(ctx, battlerId) == ABILITY_GLUTTONY) {
                boost /= 2;
            }
            if (ctx->battlemon[battlerId].hp <= (s32)(ctx->battlemon[battlerId].maxhp) / boost && ctx->battlemon[battlerId].states[2] < BATTLE_SUBSCRIPT_UPDATE_STAT_STAGE) {
                ctx->msg_work = 2;
                script = BATTLE_SUBSCRIPT_HELD_ITEM_RAISE_STAT;
                ret = TRUE;
            }
            break;
        case HOLD_EFFECT_PINCH_SPEED_UP: // salac berry
            if (GetBattlerAbility(ctx, battlerId) == ABILITY_GLUTTONY) {
                boost /= 2;
            }
            if (ctx->battlemon[battlerId].hp <= (s32)(ctx->battlemon[battlerId].maxhp) / boost && ctx->battlemon[battlerId].states[3] < BATTLE_SUBSCRIPT_UPDATE_STAT_STAGE) {
                ctx->msg_work = 3;
                script = BATTLE_SUBSCRIPT_HELD_ITEM_RAISE_STAT;
                ret = TRUE;
            }
            break;
        case HOLD_EFFECT_PINCH_SPATK_UP: // petaya berry
            if (GetBattlerAbility(ctx, battlerId) == ABILITY_GLUTTONY) {
                boost /= 2;
            }
            if (ctx->battlemon[battlerId].hp <= (s32)(ctx->battlemon[battlerId].maxhp) / boost && ctx->battlemon[battlerId].states[4] < BATTLE_SUBSCRIPT_UPDATE_STAT_STAGE) {
                ctx->msg_work = 4;
                script = BATTLE_SUBSCRIPT_HELD_ITEM_RAISE_STAT;
                ret = TRUE;
            }
            break;
        case HOLD_EFFECT_PINCH_SPDEF_UP: // apicot berry
            if (GetBattlerAbility(ctx, battlerId) == ABILITY_GLUTTONY) {
                boost /= 2;
            }
            if (ctx->battlemon[battlerId].hp <= (s32)(ctx->battlemon[battlerId].maxhp) / boost && ctx->battlemon[battlerId].states[5] < BATTLE_SUBSCRIPT_UPDATE_STAT_STAGE) {
                ctx->msg_work = 5;
                script = BATTLE_SUBSCRIPT_HELD_ITEM_RAISE_STAT;
                ret = TRUE;
            }
            break;
        case HOLD_EFFECT_PINCH_CRITRATE_UP: // lansat berry
            if (GetBattlerAbility(ctx, battlerId) == ABILITY_GLUTTONY) {
                boost /= 2;
            }
            if (ctx->battlemon[battlerId].hp <= (s32)(ctx->battlemon[battlerId].maxhp) / boost && !(ctx->battlemon[battlerId].condition2 & STATUS2_FOCUS_ENERGY)) {
                script = BATTLE_SUBSCRIPT_HELD_ITEM_RAISE_CRIT;
                ret = TRUE;
            }
            break;
        case HOLD_EFFECT_PINCH_RANDOM_UP: // starf berry
            if (GetBattlerAbility(ctx, battlerId) == ABILITY_GLUTTONY) {
                boost /= 2;
            }
            if (ctx->battlemon[battlerId].hp <= (s32)(ctx->battlemon[battlerId].maxhp) / boost) {
                int stat;
                for (stat = 0; stat < 5; stat++) {
                    if (ctx->battlemon[battlerId].states[1 + stat] < BATTLE_SUBSCRIPT_UPDATE_STAT_STAGE) {
                        break;
                    }
                }
                if (stat != 5) {
                    do {
                        stat = BattleRand(bw) % 5;
                    } while (ctx->battlemon[battlerId].states[1 + stat] == BATTLE_SUBSCRIPT_UPDATE_STAT_STAGE);
                    ctx->msg_work = stat + 1;
                    script = BATTLE_SUBSCRIPT_HELD_ITEM_SHARPLY_RAISE_STAT;
                    ret = TRUE;
                }
            }
            break;
        case HOLD_EFFECT_HEAL_MENTAL_CONDITIONS: // Mental Herb
            if (ctx->battlemon[battlerId].condition2 & STATUS2_ATTRACT
                || ctx->battlemon[battlerId].condition2 & STATUS2_TORMENT
                || ctx->battlemon[battlerId].moveeffect.tauntTurns
                || ctx->battlemon[battlerId].moveeffect.encoredTurns
                || ctx->battlemon[battlerId].moveeffect.healBlockTurns
                || ctx->battlemon[battlerId].moveeffect.disabledTurns) {
                script = BATTLE_SUBSCRIPT_HELD_ITEM_HEAL_MENTAL_CONDITIONS;
                ret = TRUE;
            }
            break;
        case HOLD_EFFECT_PINCH_ACC_UP: // micle berry
            if (GetBattlerAbility(ctx, battlerId) == ABILITY_GLUTTONY) {
                boost /= 2;
            }
            if (ctx->battlemon[battlerId].hp <= ((s32)(ctx->battlemon[battlerId].maxhp) / boost)) {
                script = BATTLE_SUBSCRIPT_HELD_ITEM_TEMP_ACC_UP;
                ret = TRUE;
            }
            break;
        default:
            break;
        }
        if (ret == TRUE) {
            ctx->battlerIdTemp = battlerId;
            ctx->item_work = GetBattleMonItem(ctx, battlerId);
            LoadBattleSubSeqScript(ctx, ARC_BATTLE_SUB_SEQ, script);
            ctx->next_server_seq_no = ctx->server_seq_no;
            ctx->server_seq_no = 22;

            if (IS_ITEM_BERRY(ctx->item_work)) {
                ctx->onceOnlyMoveConditionFlags[SanitizeClientForTeamAccess(bw, battlerId)][ctx->sel_mons_no[battlerId]].berryEatenAndCanBelch = TRUE;
            }
        }
    }
    return ret;
}

static BOOL FlingHeldItem(struct BattleSystem *bsys, struct BattleStruct *sp, int battlerId)
{
    int item = GetHeldItemFlingEffect(sp, battlerId);
    int mod = GetHeldItemModifier(sp, battlerId, 2);

    sp->damage_power = GetHeldItemFlingPower(sp, battlerId);
    sp->flingScript = 0;
    sp->addeffect_type = 0;

    if (!sp->damage_power) {
        return FALSE;
    }

    switch (item) {
    case STEAL_EFFECT_RESTORE_HP: // Oran Berry
        sp->flingData = mod;
        sp->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_HP_RESTORE;
        break;
    case STEAL_EFFECT_RESTORE_HP_PERCENT: // Sitrus Berry
        sp->flingData = BattleDamageDivide(sp->battlemon[sp->defence_client].maxhp * mod, 100);
        sp->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_HP_RESTORE;
        break;
    case STEAL_EFFECT_CURE_PARALYSIS: // Cheri Berry
        if (sp->battlemon[sp->defence_client].condition & STATUS_PARALYSIS) {
            sp->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_PRZ_RESTORE;
        }
        break;
    case STEAL_EFFECT_CURE_SLEEP: // Chesto Berry
        if (sp->battlemon[sp->defence_client].condition & STATUS_SLEEP) {
            sp->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_SLP_RESTORE;
        }
        break;
    case STEAL_EFFECT_CURE_POISON: // Pecha Berry
        if (sp->battlemon[sp->defence_client].condition & STATUS_POISON_ALL) {
            sp->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_PSN_RESTORE;
        }
        break;
    case STEAL_EFFECT_CURE_BURN: // Rawst Berry
        if (sp->battlemon[sp->defence_client].condition & STATUS_BURN) {
            sp->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_BRN_RESTORE;
        }
        break;
    case STEAL_EFFECT_CURE_FREEZE: // Aspear Berry
        if (sp->battlemon[sp->defence_client].condition & STATUS_FREEZE) {
            sp->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_PRZ_RESTORE;
        }
        break;
    case STEAL_EFFECT_RESTORE_PP: // Leppa Berry
    {
        int missingPP;
        int index;
        int mostMissingPP = 0;
        int mostMissingIndex;
        // Restore PP to the move with the most missing PP.
        for (index = 0; index < 4; index++) { // 4 == MAX_MON_MOVES
            // If there is a move at the current index...
            if (sp->battlemon[sp->defence_client].move[index]) {
                // Get the missing PP from the move.
                missingPP = GetMoveMaxPP(sp->battlemon[sp->defence_client].move[index], sp->battlemon[sp->defence_client].pp_count[index]) - sp->battlemon[sp->defence_client].pp[index];
                // If this move is missing the most PP so far, keep track of it.
                if (missingPP > mostMissingPP) {
                    mostMissingPP = missingPP;
                    mostMissingIndex = index;
                }
            }
        }
        // If any of our moves are missing PP, mostMissingPP will be greater than 0.
        if (mostMissingPP) {
            // Make sure we don't restore above max PP.
            if (mod > mostMissingPP) {
                mod = mostMissingPP;
            }
            sp->battlemon[sp->defence_client].pp[mostMissingIndex] += mod;
            CopyBattleMonToPartyMon(bsys, sp, sp->defence_client);
            sp->waza_work = sp->battlemon[sp->defence_client].move[mostMissingIndex];
            sp->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_PP_RESTORE;
        }
        break;
    }
    case STEAL_EFFECT_CURE_CONFUSION: // Persim Berry
        if (sp->battlemon[sp->defence_client].condition2 & STATUS2_CONFUSION) {
            sp->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_CNF_RESTORE;
        }
        break;
    case STEAL_EFFECT_CURE_ALL: // Lum Berry
        if ((sp->battlemon[sp->defence_client].condition & STATUS_ALL) || (sp->battlemon[sp->defence_client].condition2 & STATUS2_CONFUSION)) {
            if (sp->battlemon[sp->defence_client].condition & STATUS_PARALYSIS) {
                sp->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_PRZ_RESTORE;
            }
            if (sp->battlemon[sp->defence_client].condition & STATUS_SLEEP) {
                sp->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_SLP_RESTORE;
            }
            if (sp->battlemon[sp->defence_client].condition & STATUS_POISON_ALL) {
                sp->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_PSN_RESTORE;
            }
            if (sp->battlemon[sp->defence_client].condition & STATUS_BURN) {
                sp->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_BRN_RESTORE;
            }
            if (sp->battlemon[sp->defence_client].condition & STATUS_FREEZE) {
                sp->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_PRZ_RESTORE;
            }
            if (sp->battlemon[sp->defence_client].condition2 & STATUS2_CONFUSION) {
                sp->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_CNF_RESTORE;
            }
            if ((sp->battlemon[sp->defence_client].condition & STATUS_ALL) && (sp->battlemon[sp->defence_client].condition2 & STATUS2_CONFUSION)) {
                sp->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_MULTI_RESTORE;
            }
        }
        break;
    case STEAL_EFFECT_RESTORE_SPICY: // Figy Berry
        sp->flingData = BattleDamageDivide(sp->battlemon[sp->defence_client].maxhp, mod);
        sp->msg_work = FLAVOR_SPICY;
        if (GetFlavorPreferenceFromPID(sp->battlemon[sp->defence_client].personal_rnd, FLAVOR_SPICY) == -1) {
            sp->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_DISLIKE_FLAVOR;
        } else {
            sp->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_HP_RESTORE;
        }
        break;
    case STEAL_EFFECT_RESTORE_DRY: // Wiki Berry
        sp->flingData = BattleDamageDivide(sp->battlemon[sp->defence_client].maxhp, mod);
        sp->msg_work = FLAVOR_DRY;
        if (GetFlavorPreferenceFromPID(sp->battlemon[sp->defence_client].personal_rnd, FLAVOR_DRY) == -1) {
            sp->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_DISLIKE_FLAVOR;
        } else {
            sp->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_HP_RESTORE;
        }
        break;
    case STEAL_EFFECT_RESTORE_SWEET: // Mago Berry
        sp->flingData = BattleDamageDivide(sp->battlemon[sp->defence_client].maxhp, mod);
        sp->msg_work = FLAVOR_SWEET;
        if (GetFlavorPreferenceFromPID(sp->battlemon[sp->defence_client].personal_rnd, FLAVOR_SWEET) == -1) {
            sp->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_DISLIKE_FLAVOR;
        } else {
            sp->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_HP_RESTORE;
        }
        break;
    case STEAL_EFFECT_RESTORE_BITTER: // Aguav Berry
        sp->flingData = BattleDamageDivide(sp->battlemon[sp->defence_client].maxhp, mod);
        sp->msg_work = FLAVOR_BITTER;
        if (GetFlavorPreferenceFromPID(sp->battlemon[sp->defence_client].personal_rnd, FLAVOR_BITTER) == -1) {
            sp->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_DISLIKE_FLAVOR;
        } else {
            sp->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_HP_RESTORE;
        }
        break;
    case STEAL_EFFECT_RESTORE_SOUR: // Iapapa Berry
        sp->flingData = BattleDamageDivide(sp->battlemon[sp->defence_client].maxhp, mod);
        sp->msg_work = FLAVOR_SOUR;
        if (GetFlavorPreferenceFromPID(sp->battlemon[sp->defence_client].personal_rnd, FLAVOR_SOUR) == -1) {
            sp->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_DISLIKE_FLAVOR;
        } else {
            sp->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_HP_RESTORE;
        }
        break;
    case STEAL_EFFECT_RESET_STATS: // White Herb
    {
        int stat;
        for (stat = 0; stat < 8; stat++) {
            if (sp->battlemon[sp->defence_client].states[stat] < 6) {
                sp->battlemon[sp->defence_client].states[stat] = 6;
                sp->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_STATDOWN_RESTORE;
            }
        }
    } break;
    case STEAL_EFFECT_CURE_MENTAL_CONDITIONS: // Mental Herb
        if (sp->battlemon[sp->defence_client].condition2 & STATUS2_ATTRACT
            || sp->battlemon[sp->defence_client].condition2 & STATUS2_TORMENT
            || sp->battlemon[sp->defence_client].moveeffect.tauntTurns
            || sp->battlemon[sp->defence_client].moveeffect.encoredTurns
            || sp->battlemon[sp->defence_client].moveeffect.healBlockTurns
            || sp->battlemon[sp->defence_client].moveeffect.disabledTurns) {
            sp->msg_work = 6; // TODO: Check if this msg_work should have an infatuate const.
            sp->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_HEAL_MENTAL_CONDITIONS;
        }
        break;
    case STEAL_EFFECT_FLINCH: // King's Rock, Razor Fang
        sp->state_client = battlerId;
        sp->addeffect_type = SIDE_EFFECT_TYPE_INDIRECT;
        sp->flingScript = BATTLE_SUBSCRIPT_FLINCH_MON;
        break;
    case STEAL_EFFECT_PARALYZE: // Light Ball
        sp->state_client = battlerId;
        sp->addeffect_type = SIDE_EFFECT_TYPE_INDIRECT;
        sp->flingScript = BATTLE_SUBSCRIPT_PARALYZE;
        break;
    case STEAL_EFFECT_POISON: // Poison Barb
        sp->state_client = battlerId;
        sp->addeffect_type = SIDE_EFFECT_TYPE_INDIRECT;
        sp->flingScript = BATTLE_SUBSCRIPT_POISON;
        break;
    case STEAL_EFFECT_BAD_POISON: // Toxic Orb
        sp->state_client = battlerId;
        sp->addeffect_type = SIDE_EFFECT_TYPE_INDIRECT;
        sp->flingScript = BATTLE_SUBSCRIPT_BADLY_POISON;
        break;
    case STEAL_EFFECT_BURN: // Flame Orb
        sp->state_client = battlerId;
        sp->addeffect_type = SIDE_EFFECT_TYPE_INDIRECT;
        sp->flingScript = BATTLE_SUBSCRIPT_BURN;
        break;
    case STEAL_EFFECT_ATK_UP: // Liechi Berry
        if (sp->battlemon[sp->defence_client].states[STAT_ATTACK] < 12) {
            sp->msg_work = STAT_ATTACK;
            sp->flingScript = BATTLE_SUBSCRIPT_BADLY_POISON;
        }
        break;
    case STEAL_EFFECT_DEF_UP: // Ganlon Berry, Kee Berry
        if (sp->battlemon[sp->defence_client].states[STAT_DEFENSE] < 12) {
            sp->msg_work = STAT_DEFENSE;
            sp->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_RAISE_STAT;
        }
        break;
    case STEAL_EFFECT_SPEED_UP: // Salac Berry
        if (sp->battlemon[sp->defence_client].states[STAT_SPEED] < 12) {
            sp->msg_work = STAT_SPEED;
            sp->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_RAISE_STAT;
        }
        break;
    case STEAL_EFFECT_SPATK_UP: // Petaya Berry
        if (sp->battlemon[sp->defence_client].states[STAT_SPECIAL_ATTACK] < 12) {
            sp->msg_work = STAT_SPECIAL_ATTACK;
            sp->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_RAISE_STAT;
        }
        break;
    case STEAL_EFFECT_SPDEF_UP: // Apicot Berry, Maranga Berry
        if (sp->battlemon[sp->defence_client].states[STAT_SPECIAL_DEFENSE] < 12) {
            sp->msg_work = STAT_SPECIAL_DEFENSE;
            sp->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_RAISE_STAT;
        }
        break;
    case STEAL_EFFECT_RANDOM_UP: // Starf Berry
    {
        int stat;
        for (stat = 0; stat < 5; stat++) {
            if (sp->battlemon[sp->defence_client].states[1 + stat] < 12) {
                break;
            }
        }
        if (stat != 5) {
            do {
                stat = BattleRand(bsys) % 5;
            } while (sp->battlemon[sp->defence_client].states[1 + stat] == 12);
            sp->msg_work = stat + 1;
            sp->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_SHARPLY_RAISE_STAT;
        }
        break;
    }
    case STEAL_EFFECT_CRITRATE_UP: // Lansat Berry
        if (!(sp->battlemon[sp->defence_client].condition2 & STATUS2_FOCUS_ENERGY)) {
            sp->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_RAISE_CRIT;
        }
        break;
    case STEAL_EFFECT_ACC_UP: // Micle Berry
        sp->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_TEMP_ACC_UP;
        break;
    default:
        break;
    }

    if (sp->battlemon[sp->defence_client].effect_of_moves & MOVE_EFFECT_FLAG_EMBARGO) {
        sp->flingScript = 0;
    } else {
        sp->item_work = sp->battlemon[battlerId].item;
        if (!sp->addeffect_type && sp->flingScript) {
            sp->oneSelfFlag[sp->attack_client].status_flag |= SELF_TURN_FLAG_PLUCK_BERRY;
        }
        sp->battlerIdTemp = sp->defence_client;
    }

    return TRUE;
}

const struct BattleHeldItemApi gBattleHeldItemApi __attribute__((section(".battle_worker_api"))) = {
    .statusRecovery = HeldItemStatusRecovery,
    .tryUse = UseHeldItem,
    .tryFling = FlingHeldItem,
};
