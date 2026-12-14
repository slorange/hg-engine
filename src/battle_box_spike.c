#include "../include/battle.h"
#include "battle_box_picker.h"
#include "overlay.h"
#include "../include/constants/buttons.h"
#include "../include/constants/file.h"
#include "../include/constants/sndseq.h"
#include "../include/message.h"
#include "../include/pokemon.h"
#include "../include/pokemon_storage_system.h"
#include "../include/sound.h"
#include "../include/sprite.h"
#include "../include/system.h"
#include "../include/window.h"

enum {
    MENU_PALETTE_OFFSET = 0x1E8,
    MENU_MESSAGE_BANK_OFFSET = 0x1FA8,
    MENU_PROMPT_WINDOW_OFFSET = 0x2050,
    MENU_PARTY_CACHE_OFFSET = 4,
    MENU_PARTY_CACHE_ROW_SIZE = 0x50,
    MENU_WAIT_FOR_PARTY_INPUT = 1,
    PARTY_MENU_VOLUNTARY_SWITCH = 0,
    PARTY_MENU_FORCED_REPLACEMENT = 1,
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
// A battle slot keeps its occupant once that Pokémon is committed. PC coordinates
// below describe the battle's view of storage; the save is updated at writeback.
struct BattleBoxLoan {
    BOOL used;
    int box;
    int boxSlot;
    int fieldOrigin;
    int displaced;
    u16 startItem;
};

static struct BattleBoxLoan sLoans[6];
static struct PartyPokemon sDisplaced[6];
static u32 sReturnedField;
static u32 sEntered;
static int sFieldCount;
static int sPreviewOrigin;
static int sBoxOccupant[6];
static struct PartyPokemon sPendingCapture;
static BOOL sHasPendingCapture;
static int sPreviewRow = -1;
static int sPreviewSlot;
static int sBrowseBox;
static int sBrowseSlot;
static BOOL sPreviewReplacesRow;
static BOOL sReopenPicker;
static u8 sPreviousSelection;
static u8 sPreviousSlotMap;
static struct PartyPokemon sPreviewOriginal;

struct BattleBoxPicker *gBattleBoxPicker;
static BOOL sOwnsPickerOverlay;
static volatile BOOL sActionPageReady;
static u32 sActionPlanes;

extern void LONG_CALL BattleBoxSpike_NativeLaunch(FieldSystem *field, struct BattleSetup *setup);
extern void LONG_CALL BattleBoxSpike_NativePartyCopy(const struct Party *from, struct Party *to);
extern int LONG_CALL BattleBoxSpike_NativeMenuInput(void *menu);
extern int LONG_CALL BattleBoxSpike_NativeActionPage(void *menu);
extern void LONG_CALL BattleBoxSpike_NativeBattleBgTransfer(void *bgConfig);
extern int LONG_CALL BattleBoxSpike_NativePartyPage(void *menu);
extern BOOL LONG_CALL BattleBoxSpike_NativeValidateShift(void *menu);
extern int LONG_CALL BattleBoxSpike_NativeCycleMon(void *menu, int selection, int direction);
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
    memset(sLoans, 0, sizeof(sLoans));
    sReturnedField = 0;
    sEntered = 0;
    sFieldCount = sBattleSetup != NULL ? setup->party[BATTLER_PLAYER]->count : 0;
    sHasPendingCapture = FALSE;
    sPreviewRow = -1;
    sReopenPicker = FALSE;
    BattleBoxSpike_NativeLaunch(field, setup);
}

static BOOL BattleBoxSpike_HasMenu(const struct BattleBoxSpikeMenuArgs *args)
{
    return (args->mode == PARTY_MENU_VOLUNTARY_SWITCH || args->mode == PARTY_MENU_FORCED_REPLACEMENT)
        && args->battler == BATTLER_PLAYER
        && BattleBoxSpike_SupportsBattle(args->battle->battleType);
}

void BattleBoxSpike_RecordSendOut(struct BattleSystem *battle, int client, int slot)
{
    if (sBattleSetup != NULL && client == BATTLER_PLAYER && slot >= 0 && slot < 6
        && battle->storage == sBattleSetup->storagePC)
        sEntered |= 1U << slot;
}

struct BoxPokemon *LONG_CALL BattleBoxSpike_BoxOccupant(PCStorage *storage, int box, int slot, int *origin)
{
    *origin = -1;
    for (int i = 0; i < 6; i++) {
        if (!sLoans[i].used || sLoans[i].fieldOrigin >= 0 || sLoans[i].box != box || sLoans[i].boxSlot != slot)
            continue;
        if (sBoxOccupant[i] >= 0) {
            *origin = sBoxOccupant[i];
            return &sDisplaced[*origin].box;
        }
        return NULL;
    }
    return PCStorage_GetMonByIndexPair(storage, box, slot);
}

int LONG_CALL BattleBoxSpike_Preview(struct BattleBoxSpikeMenuArgs *args, int box, int boxSlot)
{
    struct BattleSystem *battle = args->battle;
    if (sBattleSetup == NULL)
        return -1;

    PCStorage *storage = sBattleSetup->storagePC;
    struct Party *party = BattleWorkPokePartyGet(battle, BATTLER_PLAYER);
    int slot = party->count;
    int selection = args->displayParty->count;
    int capacity = NELEMS(party->members);

    if (storage == NULL || battle->storage != storage || slot < 1 || slot > capacity
        || slot != selection
        || args->displayParty == party)
        return -1;

    BOOL full = slot == capacity;
    int active = battle->sp->sel_mons_no[BATTLER_PLAYER];
    BattleBoxSpike_RecordSendOut(battle, BATTLER_PLAYER, active);
    if (full) {
        do {
            slot--;
        } while (slot >= 0 && (slot == active || sLoans[slot].used || (sEntered & (1U << slot))));
        if (slot < 0)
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

    int origin;
    struct BoxPokemon *boxed = BattleBoxSpike_BoxOccupant(storage, box, boxSlot, &origin);
    if (boxed == NULL || !GetBoxMonData(boxed, MON_DATA_SPECIES_EXISTS, NULL)
        || GetBoxMonData(boxed, MON_DATA_IS_EGG, NULL) || boxed->checksum_fail)
        return -1;

    struct PartyPokemon candidate;
    memset(&candidate, 0, sizeof(candidate));
    if (origin >= 0)
        CopyPokemonToPokemon(&sDisplaced[origin], &candidate);
    else
        CopyBoxPokemonToPokemon(boxed, &candidate);
    if (full) {
        struct PartyPokemon *row = Party_GetMonByIndex(args->displayParty, selection);
        CopyPokemonToPokemon(row, &sPreviewOriginal);
        CopyPokemonToPokemon(&candidate, row);
    } else if (!Party_AddMon(args->displayParty, &candidate)) {
        return -1;
    }
    sPreviousSelection = args->selection;
    sPreviousSlotMap = args->slotMap[selection];
    args->slotMap[selection] = slot;
    sPreviewRow = selection;
    sPreviewSlot = slot;
    sPreviewOrigin = origin;
    sPreviewReplacesRow = full;
    sBrowseBox = box;
    sBrowseSlot = boxSlot;
    return selection;
}

BOOL BattleBoxSpike_ValidateShift(void *menu)
{
    if (!BattleBoxSpike_NativeValidateShift(menu))
        return FALSE;
    if (sPreviewRow < 0)
        return TRUE;

    struct BattleBoxSpikeMenuArgs *args = *(struct BattleBoxSpikeMenuArgs **)menu;
    struct BattleSystem *battle = args->battle;
    struct Party *party = BattleWorkPokePartyGet(battle, BATTLER_PLAYER);
    struct PartyPokemon *candidate = Party_GetMonByIndex(args->displayParty, sPreviewRow);
    int slot = sPreviewSlot;
    if (sPreviewReplacesRow) {
        struct PartyPokemon *last = Party_GetMonByIndex(party, slot);
        CopyPokemonToPokemon(last, &sDisplaced[slot]);
        CopyPokemonToPokemon(candidate, last);
        for (unsigned i = 0; i < NELEMS(battle->sp->obtained_exp_right_flag); i++)
            battle->sp->obtained_exp_right_flag[i] &= ~(1U << slot);
    } else {
        if (!Party_AddMon(party, candidate))
            return FALSE;

        // The picker serializes six indices. Ensure the new index is in its visible range.
        u8 *order = battle->sp->list_row[BATTLER_PLAYER];
        for (int i = slot + 1; i < (int)NELEMS(party->members); i++) {
            if (order[i] == slot) {
                order[i] = order[slot];
                break;
            }
        }
        order[slot] = slot;
    }
    sBattleParty = party;
    struct BattleBoxLoan *loan = &sLoans[slot];
    loan->used = TRUE;
    loan->box = sBrowseBox;
    loan->boxSlot = sBrowseSlot;
    loan->fieldOrigin = sPreviewOrigin;
    loan->displaced = sPreviewReplacesRow ? slot : -1;
    sBoxOccupant[slot] = loan->displaced;
    if (sPreviewOrigin >= 0) {
        sReturnedField |= 1U << sPreviewOrigin;
        // The original loan owns this coordinate. Update its visible occupant.
        for (int i = 0; i < 6; i++) {
            if (i != slot && sLoans[i].used && sLoans[i].fieldOrigin < 0
                && sLoans[i].box == loan->box && sLoans[i].boxSlot == loan->boxSlot) {
                sBoxOccupant[i] = loan->displaced;
                break;
            }
        }
        loan->startItem = GetMonData(Party_GetMonByIndex(sBattleSetup->party[BATTLER_PLAYER], sPreviewOrigin),
            MON_DATA_HELD_ITEM, NULL);
    } else {
        loan->startItem = GetMonData(candidate, MON_DATA_HELD_ITEM, NULL);
    }
    sPreviewRow = -1;
    return TRUE;
}

int BattleBoxSpike_CycleMon(void *menu, int selection, int direction)
{
    if (sPreviewRow >= 0)
        return 0xFF;
    return BattleBoxSpike_NativeCycleMon(menu, selection, direction);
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

void BattleBoxSpike_CommitBattleDisplay(void *bgConfig)
{
    BattleBoxSpike_NativeBattleBgTransfer(bgConfig);
    if (sActionPageReady) {
        SUB_DISPLAY_CONTROL = (SUB_DISPLAY_CONTROL & ~SUB_DISPLAY_PLANES) | sActionPlanes;
        sActionPageReady = FALSE;
    }
}

static void BattleBoxSpike_RefreshParty(void *menu, int removedRow)
{
    BattleBoxSpike_DestroyMenuSprites(menu);
    // The native refresh only visits rows below the current party count.
    if (removedRow >= 0)
        memset((u8 *)menu + MENU_PARTY_CACHE_OFFSET + removedRow * MENU_PARTY_CACHE_ROW_SIZE, 0, MENU_PARTY_CACHE_ROW_SIZE);
    BattleBoxSpike_RefreshMenuData(menu);
    BattleBoxSpike_CreateMenuSprites(menu);
}

int BattleBoxSpike_ReturnToParty(void *menu)
{
    if (sPreviewRow >= 0) {
        struct BattleBoxSpikeMenuArgs *args = *(struct BattleBoxSpikeMenuArgs **)menu;
        if (sPreviewReplacesRow)
            CopyPokemonToPokemon(&sPreviewOriginal, Party_GetMonByIndex(args->displayParty, sPreviewRow));
        else
            Party_RemoveMon(args->displayParty, sPreviewRow);
        args->slotMap[sPreviewRow] = sPreviousSlotMap;
        args->selection = sPreviousSelection;
        int removedRow = sPreviewReplacesRow ? -1 : sPreviewRow;
        sPreviewRow = -1;
        sReopenPicker = TRUE;
        BattleBoxSpike_RefreshParty(menu, removedRow);
    }
    return BattleBoxSpike_NativePartyPage(menu);
}

static int BattleBoxSpike_ShowAction(void *menu, int selection)
{
    struct BattleBoxSpikeMenuArgs *args = *(struct BattleBoxSpikeMenuArgs **)menu;
    BattleBoxSpike_RefreshParty(menu, -1);
    args->selection = selection;
    PlaySE(SEQ_SE_DP_SELECT);
    int state = BattleBoxSpike_NativeActionPage(menu);
    // The battle VBlank handler reveals the new page after uploading its maps
    // and OAM. Until then the party graphics are only used as working data.
    sActionPageReady = TRUE;
    return state;
}

static const struct BattleBoxPickerApi *const sPickerApi = (const void *)BATTLE_BOX_PICKER_ADDRESS;

static void BattleBoxSpike_ReleasePickerOverlay(void)
{
    if (sOwnsPickerOverlay) {
        UnloadOverlayByID(OVERLAY_BATTLE_BOX_PICKER);
        sOwnsPickerOverlay = FALSE;
    }
}

int BattleBoxSpike_HandleMenu(void *menu)
{
    struct BattleBoxSpikeMenuArgs *args = *(struct BattleBoxSpikeMenuArgs **)menu;
    struct Window *prompt = (struct Window *)((u8 *)menu + MENU_PROMPT_WINDOW_OFFSET);
    if (!BattleBoxSpike_HasMenu(args))
        return BattleBoxSpike_NativeMenuInput(menu);
    if (gBattleBoxPicker != NULL) {
        int result = sPickerApi->input(args, &sActionPlanes);
        if (result == BATTLE_BOX_PICKER_ACTIVE)
            return MENU_WAIT_FOR_PARTY_INPUT;
        BattleBoxSpike_ReleasePickerOverlay();
        if (result >= 0)
            return BattleBoxSpike_ShowAction(menu, result);
        return MENU_WAIT_FOR_PARTY_INPUT;
    }
    if (!sReopenPicker && !(gSystem.newKeys & PAD_BUTTON_X) && !BattleBoxSpike_TappedPrompt(prompt))
        return BattleBoxSpike_NativeMenuInput(menu);
    struct BattleBoxPaletteBuffer *palette = *(void **)((u8 *)menu + MENU_PALETTE_OFFSET);
    if (BattleBoxSpike_MenuIsFading(palette))
        return MENU_WAIT_FOR_PARTY_INPUT;

    BOOL reopen = sReopenPicker;
    sReopenPicker = FALSE;
    if (sBattleSetup != NULL && sBattleSetup->storagePC != NULL
        && HandleLoadOverlay(OVERLAY_BATTLE_BOX_PICKER, 2)) {
        sOwnsPickerOverlay = TRUE;
        if (sPickerApi->open(args->heap, prompt, palette, sBattleSetup->storagePC,
            reopen ? sBrowseBox : -1, reopen ? sBrowseSlot : 0)) {
            if (!reopen)
                PlaySE(SEQ_SE_DP_SELECT);
            return MENU_WAIT_FOR_PARTY_INPUT;
        }
        BattleBoxSpike_ReleasePickerOverlay();
    }

    PlaySE(SEQ_SE_DP_CUSTOM06);
    return MENU_WAIT_FOR_PARTY_INPUT;
}

static void BattleBoxSpike_DepositResult(struct PartyPokemon *mon, PCStorage *storage, int box, int slot)
{
    struct BoxPokemon result = mon->box;
    struct BoxPokemon *original = PCStorage_GetMonByIndexPair(storage, box, slot);
    if (!result.party_lock && !result.box_lock
        && result.pid == original->pid
        && GetBoxMonData(&result, MON_DATA_SPECIES, NULL) != SPECIES_NONE
        && !result.checksum_fail
        && !GetBoxMonData(&result, MON_DATA_IS_EGG, NULL)
        && GetBoxMonData(&result, MON_DATA_OTID, NULL) == GetBoxMonData(original, MON_DATA_OTID, NULL))
        PCStorage_PlaceMonInBoxByIndexPair(storage, box, slot, &result);
}

u16 BattleBoxSpike_GetStartItem(const struct Party *party, int slot, u16 startItem)
{
    if (party == sBattleParty && sLoans[slot].used)
        return sLoans[slot].startItem;
    return startItem;
}

struct PartyPokemon *BattleBoxSpike_GetParkedMon(const struct Party *party, int slot)
{
    if (party == sBattleParty && sLoans[slot].used && sLoans[slot].displaced >= 0
        && !(sReturnedField & (1U << slot)))
        return &sDisplaced[slot];
    return NULL;
}

int BattleBoxSpike_CapturePartyCount(const struct Party *party)
{
    return party == sBattleParty ? sFieldCount : party->count;
}

BOOL BattleBoxSpike_AddCapturedMon(struct Party *party, struct PartyPokemon *caught)
{
    if (Party_AddMon(party, caught))
        return TRUE;

    if (party != sBattleParty || sFieldCount >= 6 || sHasPendingCapture)
        return FALSE;

    // The box Pokémon still needs its battle slot for capture rewards. Reuse that slot at writeback.
    CopyPokemonToPokemon(caught, &sPendingCapture);
    sHasPendingCapture = TRUE;
    return TRUE;
}

void BattleBoxSpike_CopyPartyResult(struct Party *from, struct Party *to)
{
    if (sBattleSetup != NULL && from == sBattleSetup->party[BATTLER_PLAYER]) {
        if (gBattleBoxPicker != NULL) {
            sPickerApi->close(NULL);
            BattleBoxSpike_ReleasePickerOverlay();
        }
        int count = from->count < 6 ? from->count : 6;
        for (int i = 0; i < count; i++) {
            const struct BattleBoxLoan *loan = &sLoans[i];
            if (!loan->used)
                continue;
            struct PartyPokemon *mon = Party_GetMonByIndex(from, i);
            if (loan->fieldOrigin >= 0)
                CopyPokemonToPokemon(mon, &sDisplaced[loan->fieldOrigin]);
            else
                BattleBoxSpike_DepositResult(mon, sBattleSetup->storagePC, loan->box, loan->boxSlot);
        }
        for (int i = count - 1; i >= 0; i--) {
            if (!sLoans[i].used)
                continue;
            if (sLoans[i].displaced >= 0)
                CopyPokemonToPokemon(&sDisplaced[i], Party_GetMonByIndex(from, i));
            else
                Party_RemoveMon(from, i);
        }
        if (sHasPendingCapture)
            Party_AddMon(from, &sPendingCapture);
        sBattleSetup = NULL;
        sBattleParty = NULL;
        sHasPendingCapture = FALSE;
    }
    BattleBoxSpike_NativePartyCopy(from, to);
}
