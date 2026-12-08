#include "../include/battle.h"
#include "../include/constants/buttons.h"
#include "../include/constants/sndseq.h"
#include "../include/message.h"
#include "../include/pokemon.h"
#include "../include/pokemon_storage_system.h"
#include "../include/sound.h"
#include "../include/system.h"
#include "../include/window.h"

enum {
    SPIKE_BOX = 0,
    SPIKE_BOX_SLOT = 0,
    MENU_PALETTE_OFFSET = 0x1E8,
    MENU_MESSAGE_BANK_OFFSET = 0x1FA8,
    MENU_PROMPT_WINDOW_OFFSET = 0x2050,
    MENU_WAIT_FOR_PARTY_INPUT = 1,
    NARC_MESSAGE_DATA = 27,
    PARTY_MESSAGE_BANK = 300,
    PC_BUTTON_MESSAGE = 263,
};

struct BattleBoxSpikeMenuArgs {
    struct Party *displayParty;
    u32 unk04;
    struct BattleSystem *battle;
    u32 heap;
    u8 unk10;
    u8 selection;
    u8 unk12[0x16];
    int battler;
    u8 slotMap[6];
    u8 unk32[3];
    u8 mode;
};

static struct BattleSetup *sBattleSetup;
static struct Party *sBattleParty;
static int sBoxBattleSlot = -1;
static struct PartyPokemon sParkedMon;
static BOOL sHasParkedMon;
static struct PartyPokemon sPendingCapture;
static BOOL sHasPendingCapture;

extern void LONG_CALL BattleBoxSpike_NativeLaunch(FieldSystem *field, struct BattleSetup *setup);
extern void LONG_CALL BattleBoxSpike_NativePartyCopy(const struct Party *from, struct Party *to);
extern int LONG_CALL BattleBoxSpike_NativeMenuInput(void *menu);
extern int LONG_CALL BattleBoxSpike_NativeActionPage(void *menu);
extern void LONG_CALL BattleBoxSpike_NativePrompt(void *menu, int message);
extern void LONG_CALL BattleBoxSpike_RefreshMenuData(void *menu);
extern void LONG_CALL BattleBoxSpike_CreateMenuSprites(void *menu);
extern void LONG_CALL BattleBoxSpike_DestroyMenuSprites(void *menu);
extern BOOL LONG_CALL BattleBoxSpike_MenuIsFading(void *palette);
extern BOOL LONG_CALL Party_RemoveMon(struct Party *party, int slot);
extern void LONG_CALL CopyPokemonToPokemon(const struct PartyPokemon *from, struct PartyPokemon *to);
extern BOOL PCStorage_PlaceMonInBoxByIndexPair(PCStorage *storage, u32 box, u32 slot, struct BoxPokemon *mon);

static BOOL BattleBoxSpike_SupportsBattle(u32 battleType)
{
    return battleType == BATTLE_TYPE_WILD_MON || (battleType & ~BATTLE_TYPE_CAN_LOSE) == BATTLE_TYPE_TRAINER;
}

void BattleBoxSpike_Launch(FieldSystem *field, struct BattleSetup *setup)
{
    sBattleSetup = BattleBoxSpike_SupportsBattle(setup->battleType) ? setup : NULL;
    sBattleParty = NULL;
    sBoxBattleSlot = -1;
    sHasParkedMon = FALSE;
    sHasPendingCapture = FALSE;
    BattleBoxSpike_NativeLaunch(field, setup);
}

static BOOL BattleBoxSpike_HasMenu(const struct BattleBoxSpikeMenuArgs *args)
{
    return args->mode == 0 && args->battler == BATTLER_PLAYER
        && BattleBoxSpike_SupportsBattle(args->battle->battleType);
}

static int BattleBoxSpike_TryStage(struct BattleBoxSpikeMenuArgs *args)
{
    struct BattleSystem *battle = args->battle;
    if (sBattleSetup == NULL)
        return -1;

    PCStorage *storage = sBattleSetup->storagePC;
    struct Party *party = BattleWorkPokePartyGet(battle, BATTLER_PLAYER);
    int slot = party->count;
    int selection = args->displayParty->count;
    int capacity = NELEMS(party->members);

    if (sBoxBattleSlot >= 0) {
        for (int i = 0; i < selection; i++) {
            if (args->slotMap[i] == sBoxBattleSlot)
                return i;
        }
        return -1;
    }

    if (storage == NULL || battle->storage != storage || slot < 1 || slot > capacity
        || slot != selection || slot != sBattleSetup->party[BATTLER_PLAYER]->count
        || args->displayParty == party)
        return -1;

    BOOL full = slot == capacity;
    if (full) {
        slot--;
        // The active Pokémon still owns the battle state that is written back to this slot.
        if (battle->sp->sel_mons_no[BATTLER_PLAYER] == slot)
            return -1;
        for (selection = 0; selection < capacity; selection++) {
            if (args->slotMap[selection] == slot)
                break;
        }
        if (selection == capacity)
            return -1;
    } else if (selection >= args->displayParty->maxPossibleCount) {
        return -1;
    }

    struct BoxPokemon *boxed = PCStorage_GetMonByIndexPair(storage, SPIKE_BOX, SPIKE_BOX_SLOT);
    // The held-item restore snapshot is created at battle start. Use an itemless test Pokémon.
    if (!GetBoxMonData(boxed, MON_DATA_SPECIES_EXISTS, NULL)
        || GetBoxMonData(boxed, MON_DATA_IS_EGG, NULL)
        || GetBoxMonData(boxed, MON_DATA_HELD_ITEM, NULL))
        return -1;

    struct PartyPokemon candidate;
    memset(&candidate, 0, sizeof(candidate));
    CopyBoxPokemonToPokemon(boxed, &candidate);
    if (full) {
        struct PartyPokemon *last = Party_GetMonByIndex(party, slot);
        CopyPokemonToPokemon(last, &sParkedMon);
        CopyPokemonToPokemon(&candidate, last);
        CopyPokemonToPokemon(&candidate, Party_GetMonByIndex(args->displayParty, selection));
        for (unsigned i = 0; i < NELEMS(battle->sp->obtained_exp_right_flag); i++)
            battle->sp->obtained_exp_right_flag[i] &= ~(1U << slot);
        sHasParkedMon = TRUE;
    } else {
        if (!Party_AddMon(party, &candidate))
            return -1;
        if (!Party_AddMon(args->displayParty, &candidate)) {
            Party_RemoveMon(party, slot);
            return -1;
        }

        // The picker serializes six indices. Ensure the new index is in its visible range.
        u8 *order = battle->sp->list_row[BATTLER_PLAYER];
        for (int i = slot + 1; i < capacity; i++) {
            if (order[i] == slot) {
                order[i] = order[slot];
                break;
            }
        }
        order[slot] = slot;
        args->slotMap[selection] = slot;
    }
    sBattleParty = party;
    sBoxBattleSlot = slot;
    return selection;
}

void BattleBoxSpike_PrintPrompt(void *menu, int message)
{
    const struct BattleBoxSpikeMenuArgs *args = *(struct BattleBoxSpikeMenuArgs **)menu;
    if (!BattleBoxSpike_HasMenu(args)) {
        BattleBoxSpike_NativePrompt(menu, message);
        return;
    }

    MsgData *pcMessages = NewMsgDataFromNarc(MSGDATA_LOAD_LAZY, NARC_MESSAGE_DATA, PARTY_MESSAGE_BANK, args->heap);
    if (pcMessages == NULL) {
        BattleBoxSpike_NativePrompt(menu, message);
        return;
    }

    MsgData **messages = (MsgData **)((u8 *)menu + MENU_MESSAGE_BANK_OFFSET);
    MsgData *nativeMessages = *messages;
    *messages = pcMessages;
    BattleBoxSpike_NativePrompt(menu, PC_BUTTON_MESSAGE);
    *messages = nativeMessages;
    DestroyMsgData(pcMessages);
}

static BOOL BattleBoxSpike_TappedPrompt(const struct Window *window)
{
    int x = gSystem.touchX - window->tilemapLeft * 8;
    int y = gSystem.touchY - window->tilemapTop * 8;
    return gSystem.touchNew && x >= 0 && x < window->width * 8 && y >= 0 && y < window->height * 8;
}

int BattleBoxSpike_HandleMenu(void *menu)
{
    struct BattleBoxSpikeMenuArgs *args = *(struct BattleBoxSpikeMenuArgs **)menu;
    struct Window *prompt = (struct Window *)((u8 *)menu + MENU_PROMPT_WINDOW_OFFSET);
    if (!BattleBoxSpike_HasMenu(args) || (!(gSystem.newKeys & PAD_BUTTON_X) && !BattleBoxSpike_TappedPrompt(prompt)))
        return BattleBoxSpike_NativeMenuInput(menu);

    if (BattleBoxSpike_MenuIsFading(*(void **)((u8 *)menu + MENU_PALETTE_OFFSET)))
        return MENU_WAIT_FOR_PARTY_INPUT;

    BOOL reload = sBoxBattleSlot < 0;
    int selection = BattleBoxSpike_TryStage(args);
    if (selection < 0) {
        PlaySE(SEQ_SE_DP_CUSTOM06);
        return MENU_WAIT_FOR_PARTY_INPUT;
    }

    if (reload) {
        BattleBoxSpike_DestroyMenuSprites(menu);
        BattleBoxSpike_RefreshMenuData(menu);
        BattleBoxSpike_CreateMenuSprites(menu);
    }
    args->selection = selection;
    PlaySE(SEQ_SE_DP_SELECT);
    return BattleBoxSpike_NativeActionPage(menu);
}

static void BattleBoxSpike_DepositResult(struct PartyPokemon *mon, PCStorage *storage)
{
    struct BoxPokemon result = mon->box;
    struct BoxPokemon *original = PCStorage_GetMonByIndexPair(storage, SPIKE_BOX, SPIKE_BOX_SLOT);
    if (!result.party_lock && !result.box_lock
        && result.pid == original->pid
        && GetBoxMonData(&result, MON_DATA_SPECIES, NULL) != SPECIES_NONE
        && !result.checksum_fail
        && !GetBoxMonData(&result, MON_DATA_IS_EGG, NULL)
        && GetBoxMonData(&result, MON_DATA_OTID, NULL) == GetBoxMonData(original, MON_DATA_OTID, NULL))
        PCStorage_PlaceMonInBoxByIndexPair(storage, SPIKE_BOX, SPIKE_BOX_SLOT, &result);
}

struct PartyPokemon *BattleBoxSpike_GetParkedMon(const struct Party *party, int slot)
{
    if (sHasParkedMon && party == sBattleParty && slot == sBoxBattleSlot)
        return &sParkedMon;
    return NULL;
}

int BattleBoxSpike_CapturePartyCount(const struct Party *party)
{
    return party->count - (party == sBattleParty && !sHasParkedMon);
}

BOOL BattleBoxSpike_AddCapturedMon(struct Party *party, struct PartyPokemon *caught)
{
    if (Party_AddMon(party, caught))
        return TRUE;

    if (party != sBattleParty || sHasParkedMon || sHasPendingCapture || party->count != sBoxBattleSlot + 1)
        return FALSE;

    // The box Pokémon still needs its battle slot for capture rewards. Reuse that slot at writeback.
    CopyPokemonToPokemon(caught, &sPendingCapture);
    sHasPendingCapture = TRUE;
    return TRUE;
}

void BattleBoxSpike_CopyPartyResult(struct Party *from, struct Party *to)
{
    if (sBattleSetup != NULL && from == sBattleSetup->party[BATTLER_PLAYER]) {
        if (sBoxBattleSlot >= 0 && from->count > sBoxBattleSlot) {
            struct PartyPokemon *mon = Party_GetMonByIndex(from, sBoxBattleSlot);
            BattleBoxSpike_DepositResult(mon, sBattleSetup->storagePC);
            if (sHasParkedMon)
                CopyPokemonToPokemon(&sParkedMon, mon);
            else
                Party_RemoveMon(from, sBoxBattleSlot);
        }
        if (sHasPendingCapture)
            Party_AddMon(from, &sPendingCapture);
        sBattleSetup = NULL;
        sBattleParty = NULL;
        sBoxBattleSlot = -1;
        sHasParkedMon = FALSE;
        sHasPendingCapture = FALSE;
    }
    BattleBoxSpike_NativePartyCopy(from, to);
}
