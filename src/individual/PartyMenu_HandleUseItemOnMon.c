#include "config.h"
#include "debug.h"
#include "types.h"

#include "constants/ability.h"
#include "constants/file.h"
#include "constants/game.h"
#include "constants/generated/learnsets.h"
#include "constants/hold_item_effects.h"
#include "constants/item.h"
#include "constants/moves.h"
#include "constants/sndseq.h"
#include "constants/species.h"
#include "constants/weather_numbers.h"

#include "bag.h"
#include "battle.h"
#include "overlay.h"
#include "message.h"
#include "party_menu.h"
#include "pokemon.h"
#include "rtc.h"
#include "save.h"
#include "script.h"
#include "sound.h"
#include "sprite.h"
#include "window.h"

int __attribute__((section(".init"))) PartyMenu_HandleUseItemOnMon_Internal(struct PartyMenu *partyMenu, enum PartyItemWorkerAction action);
u32 UseItemMonAttrChangeCheck(struct PartyMenu *wk, void *dat);
BOOL CanUseRevealGlass(struct PartyPokemon *pp);
BOOL CanUseNectar(struct PartyPokemon *pp, u16 nectar);
u32 CanUseDNASplicersGrabSplicerPos(struct PartyPokemon *pp, struct Party *party);
BOOL CanUseRotomCatalog(struct PartyPokemon *pp);
void PartyMenu_ShowRotomCatalogList(struct PartyMenu *partyMenu);

extern const u16 sButtonFrameTileOffsets[];
extern const u8 sButtonRects[][4];

// mirrors the button layout
extern u32 partyMenuSignal;

u16 NatureToMintItem[] = {
    [NATURE_LONELY] = ITEM_LONELY_MINT,
    [NATURE_ADAMANT] = ITEM_ADAMANT_MINT,
    [NATURE_NAUGHTY] = ITEM_NAUGHTY_MINT,
    [NATURE_BRAVE] = ITEM_BRAVE_MINT,
    [NATURE_BOLD] = ITEM_BOLD_MINT,
    [NATURE_IMPISH] = ITEM_IMPISH_MINT,
    [NATURE_LAX] = ITEM_LAX_MINT,
    [NATURE_RELAXED] = ITEM_RELAXED_MINT,
    [NATURE_MODEST] = ITEM_MODEST_MINT,
    [NATURE_MILD] = ITEM_MILD_MINT,
    [NATURE_RASH] = ITEM_RASH_MINT,
    [NATURE_QUIET] = ITEM_QUIET_MINT,
    [NATURE_CALM] = ITEM_CALM_MINT,
    [NATURE_GENTLE] = ITEM_GENTLE_MINT,
    [NATURE_CAREFUL] = ITEM_CAREFUL_MINT,
    [NATURE_SASSY] = ITEM_SASSY_MINT,
    [NATURE_TIMID] = ITEM_TIMID_MINT,
    [NATURE_HASTY] = ITEM_HASTY_MINT,
    [NATURE_JOLLY] = ITEM_JOLLY_MINT,
    [NATURE_NAIVE] = ITEM_NAIVE_MINT,
    [NATURE_SERIOUS] = ITEM_SERIOUS_MINT,
};

enum {
    GOLD_CAP_PANEL_WIDTH = 18,
    GOLD_CAP_PANEL_HEIGHT = 9,
    GOLD_CAP_PANEL_BASE_TILE = 0x260 + (GOLD_CAP_BUTTON_WIDTH - 2) * (GOLD_CAP_BUTTON_HEIGHT - 2),
};

enum {
    BOTTLE_CAP_MSG_CHOOSE_STAT = 244,
    BOTTLE_CAP_MSG_STAT_LABEL,
    BOTTLE_CAP_MSG_MAX_ALL = BOTTLE_CAP_MSG_STAT_LABEL + 6,
    BOTTLE_CAP_MSG_GOLD_TITLE,
    BOTTLE_CAP_MSG_STAT_RESULT,
    BOTTLE_CAP_MSG_ALL_RESULT = BOTTLE_CAP_MSG_STAT_RESULT + 6,
    BOTTLE_CAP_MSG_ALREADY_MAX,
    BOTTLE_CAP_MSG_ALL_MAX,
    BOTTLE_CAP_MSG_CANCEL,
};

static const u8 sBottleCapIvFields[] = {
    MON_DATA_HP_IV, MON_DATA_ATK_IV, MON_DATA_DEF_IV,
    MON_DATA_SPATK_IV, MON_DATA_SPDEF_IV, MON_DATA_SPEED_IV,
};
enum { BOTTLE_CAP_STAT_COUNT = NELEMS(sBottleCapIvFields), BOTTLE_CAP_MAX_IV = 31 };

static void PartyMenu_ClearGoldCapButtons(const struct PartyMenu *menu)
{
    FillBgTilemapRect(menu->bgConfig, 0, 0, GOLD_CAP_CONFIRM_LEFT, GOLD_CAP_BUTTON_TOP,
        GOLD_CAP_BUTTON_WIDTH, GOLD_CAP_BUTTON_HEIGHT, TILEMAP_FILL_OVWT_PAL);
    FillBgTilemapRect(menu->bgConfig, 0, 0, GOLD_CAP_CANCEL_LEFT, GOLD_CAP_BUTTON_TOP,
        GOLD_CAP_BUTTON_WIDTH, GOLD_CAP_BUTTON_HEIGHT, TILEMAP_FILL_OVWT_PAL);
    ScheduleBgTilemapBufferTransfer(menu->bgConfig, 0);
}

static void PartyMenu_CloseBottleCapMenu(struct PartyMenu *menu)
{
    ClearFrameAndWindow2(&menu->windows[PARTY_MENU_WINDOW_ID_33], TRUE);
    if (PartyMenu_IsGoldCapPreview(menu)) {
        struct Window *panel = &menu->levelUpStatsWindow[0];
        FillBgTilemapRect(menu->bgConfig, 0, 0, panel->tilemapLeft, panel->tilemapTop,
            panel->width, panel->height, TILEMAP_FILL_OVWT_PAL);
        RemoveWindow(panel);
    }
    PartyMenu_DeleteContextMenuAndList(menu);
    if (PartyMenu_IsGoldCapPreview(menu)) {
        PartyMenu_ClearGoldCapButtons(menu);
    }
    PartyMenu_DisableMainScreenBlend_AfterYesNo();
}

static int PartyMenu_CancelBottleCap_Internal(struct PartyMenu *menu)
{
    PartyMenu_CloseBottleCapMenu(menu);
    return PartyMenu_ReturnToItemPicker(menu);
}

// The vanilla item-use path uses these routines to reload and redraw a party slot.
BOOL LONG_CALL PartyMenu_LoadMonDrawState(struct PartyMenu *menu, int slot);
void LONG_CALL PartyMenu_RedrawMonWindows(struct PartyMenu *menu, int slot);
void LONG_CALL PartyMenu_CopyMonWindowsToVram(struct PartyMenu *menu, int slot);

static int PartyMenu_ApplyBottleCap_Internal(struct PartyMenu *menu)
{
    // The two-column layout places Cancel after the first three stats.
    static const u8 statByButton[] = { 0, 1, 2, 0, 3, 4, 5 };
    BOOL gold = menu->args->itemId == ITEM_GOLD_BOTTLE_CAP;
    int stat = statByButton[menu->contextMenuButtonAnim.selection];
    int first = gold ? 0 : stat;
    int end = gold ? BOTTLE_CAP_STAT_COUNT : stat + 1;
    struct PartyPokemon *mon = Party_GetMonByIndex(menu->args->party, menu->partyMonIndex);
    u8 perfect = BOTTLE_CAP_MAX_IV;
    BOOL canImprove = FALSE;
    int message = gold ? BOTTLE_CAP_MSG_ALL_MAX : BOTTLE_CAP_MSG_ALREADY_MAX;

    PartyMenu_CloseBottleCapMenu(menu);
    for (int i = first; i < end; i++) {
        if (GetMonData(mon, sBottleCapIvFields[i], NULL) < perfect) {
            canImprove = TRUE;
            break;
        }
    }

    menu->itemUseCallback = PartyMenu_WaitForItemRetry;
    if (canImprove) {
        message = 102; // It won't have any effect.
        if (Bag_TakeItem(menu->args->bag, menu->args->itemId, 1, HEAP_ID_PARTY_MENU)) {
            for (int i = first; i < end; i++) {
                SetMonData(mon, sBottleCapIvFields[i], &perfect);
            }
            RecalcPartyPokemonStats(mon);
            PartyMenu_LoadMonDrawState(menu, menu->partyMonIndex);
            PartyMenu_RedrawMonWindows(menu, menu->partyMonIndex);
            PartyMenu_CopyMonWindowsToVram(menu, menu->partyMonIndex);
            message = gold ? BOTTLE_CAP_MSG_ALL_RESULT : BOTTLE_CAP_MSG_STAT_RESULT + stat;
            menu->itemUseCallback = PartyMenu_WaitForItemResult;
        }
    }
    PartyMenu_PrintMessageOnWindow34(menu, message, TRUE);
    return PARTY_MENU_STATE_ITEM_USE_CB;
}

enum {
    ABILITY_BANK = 720,
    ABILITY_RESULT = 193,
    ABILITY_PROMPT = 265,
};

static BOOL IsAbilityItem(u16 item)
{
    return item == ITEM_ABILITY_CAPSULE || item == ITEM_ABILITY_PATCH;
}

// Resolve the same regular slot as SetBoxMonAbility, even when a Patch
// restores a slot previously selected with a Capsule.
static u16 AbilityAfterItem(struct PartyPokemon *mon, u16 item)
{
    if (GetMonData(mon, MON_DATA_IS_EGG, NULL))
        return 0;
    u16 species = GetMonData(mon, MON_DATA_SPECIES, NULL);
    u16 form = GetMonData(mon, MON_DATA_FORM, NULL);
    BOOL hidden = GET_MON_HIDDEN_ABILITY_BIT(mon) != 0;
    BOOL swap = GET_MON_SWAP_ABILITY_SLOT_BIT(mon) != 0;
    if (item == ITEM_ABILITY_PATCH) {
        u16 ability = GetMonHiddenAbility(species, form);
        if (!ability || !hidden)
            return ability;
    } else {
        if (hidden)
            return 0;
        swap = !swap;
    }
    u16 first = PokeFormNoPersonalParaGet(species, form, PERSONAL_ABILITY_1);
    u16 second = PokeFormNoPersonalParaGet(species, form, PERSONAL_ABILITY_2);
    if (item == ITEM_ABILITY_CAPSULE && (!second || first == second))
        return 0;
    return second && ((GetMonData(mon, MON_DATA_PERSONALITY, NULL) & 1) ^ swap) ? second : first;
}

static int NoItemEffect(struct PartyMenu *menu)
{
    PartyMenu_PrintMessageOnWindow34(menu, 102, TRUE);
    menu->itemUseCallback = PartyMenu_WaitForItemRetry;
    return PARTY_MENU_STATE_ITEM_USE_CB;
}

static int HandleAbilityItem(struct PartyMenu *menu, BOOL apply)
{
    u16 item = menu->args->itemId;
    struct PartyPokemon *mon = Party_GetMonByIndex(menu->args->party, menu->partyMonIndex);
    u16 next = AbilityAfterItem(mon, item);
    u16 current = GetMonData(mon, MON_DATA_ABILITY, NULL);
    if (!next || current == next)
        return NoItemEffect(menu);

    MsgData *names = NewMsgDataFromNarc(MSGDATA_LOAD_LAZY, ARC_MSG_DATA, ABILITY_BANK, HEAP_ID_PARTY_MENU);
    if (!names)
        return NoItemEffect(menu);
    // Window 34 accepts a preformatted string with message ID -1.
    if (apply) {
        BufferBoxMonNickname(menu->msgFormat, 0, &mon->box);
    } else {
        ReadMsgDataIntoString(names, current, menu->unformattedStrBuf);
        SetStringAsPlaceholder(menu->msgFormat, 0, menu->unformattedStrBuf, NULL);
    }
    ReadMsgDataIntoString(names, next, menu->unformattedStrBuf);
    DestroyMsgData(names);
    SetStringAsPlaceholder(menu->msgFormat, 1, menu->unformattedStrBuf, NULL);
    ReadMsgDataIntoString(menu->msgData, apply ? ABILITY_RESULT : ABILITY_PROMPT, menu->unformattedStrBuf);
    StringExpandPlaceholders(menu->msgFormat, menu->formattedStrBuf, menu->unformattedStrBuf);
    if (!apply) {
        PartyMenu_PrintMessageOnWindow34(menu, -1, TRUE);
        menu->yesCallback = PartyMenu_ConfirmAbility;
        menu->noCallback = PartyMenu_ReturnToItemPicker;
        menu->afterTextPrinterState = PARTY_MENU_STATE_YES_NO_INIT;
        return PARTY_MENU_STATE_WAIT_TEXT_PRINTER;
    }
    if (!Bag_TakeItem(menu->args->bag, item, 1, HEAP_ID_PARTY_MENU))
        return NoItemEffect(menu);
    if (item == ITEM_ABILITY_CAPSULE) {
        TOGGLE_MON_SWAP_ABILITY_SLOT_BIT(mon)
    } else {
        TOGGLE_MON_HIDDEN_ABILITY_BIT(mon)
    }
    SetMonData(mon, MON_DATA_ABILITY, &next);
    PartyMenu_PrintMessageOnWindow34(menu, -1, TRUE);
    menu->itemUseCallback = PartyMenu_WaitForItemResult;
    return PARTY_MENU_STATE_ITEM_USE_CB;
}

static int PartyMenu_OpenBottleCapMenu(struct PartyMenu *menu)
{
    struct PartyPokemon *mon = Party_GetMonByIndex(menu->args->party, menu->partyMonIndex);
    if (GetMonData(mon, MON_DATA_IS_EGG, NULL)) {
        PartyMenu_PrintMessageOnWindow34(menu, 102, TRUE);
        menu->itemUseCallback = PartyMenu_WaitForItemRetry;
        return PARTY_MENU_STATE_ITEM_USE_CB;
    }

    BOOL gold = menu->args->itemId == ITEM_GOLD_BOTTLE_CAP;
    int numItems = gold ? 2 : BOTTLE_CAP_STAT_COUNT + 1;
    String *cancel = menu->contextMenuStrings[PARTY_MON_CONTEXT_MENU_QUIT];
    ClearFrameAndWindow2(&menu->windows[PARTY_MENU_WINDOW_ID_32], TRUE);
    sub_0207E068(menu);
    menu->listMenuItems = ListMenuItems_New(numItems, HEAP_ID_PARTY_MENU);

    struct Window *panel = &menu->levelUpStatsWindow[0];
    if (gold) {
        // The panel uses the context-menu tiles immediately after Max all IVs.
        WindowTemplate layout = {
            .bgId = 0,
            .left = (32 - GOLD_CAP_PANEL_WIDTH) / 2,
            .top = (24 - GOLD_CAP_PANEL_HEIGHT) / 2,
            .width = GOLD_CAP_PANEL_WIDTH,
            .height = GOLD_CAP_PANEL_HEIGHT,
            .palette = 13,
            .baseTile = GOLD_CAP_PANEL_BASE_TILE,
        };
        AddWindow(menu->bgConfig, panel, &layout);
        FillWindowPixelBuffer(panel, 1);
        FillWindowPixelRect(panel, 15, 1, 1, layout.width * 8 - 2, layout.height * 8 - 2);
        String *title = NewString_ReadMsgData(menu->msgData, BOTTLE_CAP_MSG_GOLD_TITLE);
        u32 titleX = FontID_String_GetCenterAlignmentX(1, title, 0, layout.width * 8);
        AddTextPrinterParameterizedWithColor(panel, 1, title, titleX, 5,
            TEXT_SPEED_NOTRANSFER, MAKE_TEXT_COLOR(1, 2, 15), NULL);
        String_Delete(title);
    }

    // Reuse one temporary String. Both the list and the message formatter copy it.
    String *number = String_New(3, HEAP_ID_PARTY_MENU);
    for (int i = 0; i < BOTTLE_CAP_STAT_COUNT; i++) {
        u32 iv = GetMonData(mon, sBottleCapIvFields[i], NULL);
        // HGSS decimal glyphs begin at 0x0121.
        u16 digits[] = { 0x0121 + iv / 10, 0x0121 + iv % 10, 0xFFFF };
        CopyU16ArrayToString(number, iv < 10 ? &digits[1] : digits);
        String *label = NewString_ReadMsgData(menu->msgData, BOTTLE_CAP_MSG_STAT_LABEL + i);
        SetStringAsPlaceholder(menu->msgFormat, 0, number, NULL);
        StringExpandPlaceholders(menu->msgFormat, menu->formattedStrBuf, label);
        String_Delete(label);

        if (gold) {
            AddTextPrinterParameterizedWithColor(panel, 0, menu->formattedStrBuf,
                i < 3 ? 10 : 80, 23 + 15 * (i % 3),
                TEXT_SPEED_NOTRANSFER, MAKE_TEXT_COLOR(1, 2, 15), NULL);
        } else {
            ListMenuItems_AddItem(menu->listMenuItems, menu->formattedStrBuf, (u32)PartyMenu_ApplyBottleCap);
            if (i == 2) {
                ListMenuItems_AddItem(menu->listMenuItems, cancel, (u32)PartyMenu_CancelBottleCap);
            }
        }
    }
    String_Delete(number);

    // Menu actions are resident trampolines because they run on later frames.
    if (gold) {
        String *label = NewString_ReadMsgData(menu->msgData, BOTTLE_CAP_MSG_MAX_ALL);
        ListMenuItems_AddItem(menu->listMenuItems, label, (u32)PartyMenu_ApplyBottleCap);
        String_Delete(label);
        String *cancelLabel = NewString_ReadMsgData(menu->msgData, BOTTLE_CAP_MSG_CANCEL);
        ListMenuItems_AddItem(menu->listMenuItems, cancelLabel, (u32)PartyMenu_CancelBottleCap);
        String_Delete(cancelLabel);
    } else {
        PartyMenu_PrintMessageOnWindow32(menu, BOTTLE_CAP_MSG_CHOOSE_STAT, TRUE);
    }
    PartyMenu_OpenItemContextMenu(menu, numItems, !gold);
    if (gold) {
        ScheduleWindowCopyToVram(panel);
    }
    return PARTY_MENU_STATE_HANDLE_CONTEXT_MENU_INPUT;
}

int __attribute__((section(".init"))) PartyMenu_HandleUseItemOnMon_Internal(struct PartyMenu *partyMenu, enum PartyItemWorkerAction action)
{
    if (action == PARTY_ITEM_WORKER_APPLY_CAP) {
        return PartyMenu_ApplyBottleCap_Internal(partyMenu);
    }
    if (action == PARTY_ITEM_WORKER_CANCEL_CAP) {
        return PartyMenu_CancelBottleCap_Internal(partyMenu);
    }

    u16 item = partyMenu->args->itemId;
    if (IsAbilityItem(item))
        return HandleAbilityItem(partyMenu, action == PARTY_ITEM_WORKER_APPLY_ABILITY);
    if (item == ITEM_BOTTLE_CAP || item == ITEM_GOLD_BOTTLE_CAP) {
        return PartyMenu_OpenBottleCapMenu(partyMenu);
    }
    if (IS_ITEM_ARCEUS_PLATE(item)) {
        // Match the order of the original plate item IDs.
        static const u8 plateTypes[] = {
            TYPE_FIRE, TYPE_WATER, TYPE_ELECTRIC, TYPE_GRASS, TYPE_ICE,
            TYPE_FIGHTING, TYPE_POISON, TYPE_GROUND, TYPE_FLYING, TYPE_PSYCHIC,
            TYPE_BUG, TYPE_ROCK, TYPE_GHOST, TYPE_DRAGON, TYPE_DARK, TYPE_STEEL,
        };
        struct PartyPokemon *mon = Party_GetMonByIndex(partyMenu->args->party, partyMenu->partyMonIndex);
        int message = 102; // It won't have any effect.
        if (!GetMonData(mon, MON_DATA_IS_EGG, NULL)) {
            u8 type = item == ITEM_PIXIE_PLATE ? TYPE_FAIRY : plateTypes[item - ITEM_FLAME_PLATE];
            SetBoxMonData(&mon->box, MON_DATA_HIDDEN_POWER_TYPE, &type);
            message = 226 + type; // Fighting starts at message 227.
        }
        PartyMenu_PrintMessageOnWindow34(partyMenu, message, TRUE);
        partyMenu->itemUseCallback = PartyMenu_WaitForItemResult;
        return PARTY_MENU_STATE_ITEM_USE_CB;
    }

    struct ItemData *itemData = LoadItemDataOrGfx(item, 0, HEAP_ID_PARTY_MENU);

    if (partyMenu->args->itemId == ITEM_ROTOM_CATALOG && CanUseRotomCatalog(Party_GetMonByIndex(partyMenu->args->party, partyMenu->partyMonIndex))) {
        PartyMenu_ShowRotomCatalogList(partyMenu);
        sys_FreeMemoryEz(itemData);
        return PARTY_MENU_STATE_HANDLE_CONTEXT_MENU_INPUT;
    }

    if (GetItemAttr_PreloadedItemData(itemData, ITEM_PARAM_PP_UP) || GetItemAttr_PreloadedItemData(itemData, ITEM_PARAM_PP_MAX)) {
        sys_FreeMemoryEz(itemData);
        PartyMenu_SelectMoveForPpRestoreOrPpUp(partyMenu, 0);
        return PARTY_MENU_STATE_SELECT_MOVE;
    }
    if (GetItemAttr_PreloadedItemData(itemData, ITEM_PARAM_PP_RECOVERY) && !GetItemAttr_PreloadedItemData(itemData, ITEM_PARAM_ALL_PP_RECOVERY)) {
        sys_FreeMemoryEz(itemData);
        PartyMenu_SelectMoveForPpRestoreOrPpUp(partyMenu, 1);
        return PARTY_MENU_STATE_SELECT_MOVE;
    }

    if (UseItemMonAttrChangeCheck(partyMenu, itemData) == TRUE) {
        return PARTY_MENU_STATE_FORM_CHANGE_ANIM;
    }

    if (CanUseItemOnMonInParty(partyMenu->args->party, partyMenu->args->itemId, partyMenu->partyMonIndex, 0, HEAP_ID_PARTY_MENU) == TRUE) {
        if (GetItemAttr_PreloadedItemData(itemData, ITEM_PARAM_EVOLUTION)) {
            Bag_TakeItem(partyMenu->args->bag, partyMenu->args->itemId, 1, HEAP_ID_PARTY_MENU);
            struct PartyPokemon *mon = Party_GetMonByIndex(partyMenu->args->party, partyMenu->partyMonIndex);
            partyMenu->args->species = GetMonEvolution(NULL, mon, EVOCTX_ITEM_USE, partyMenu->args->itemId, &partyMenu->args->evoMethod);
            partyMenu->args->selectedAction = 8;
            sys_FreeMemoryEz(itemData);
            return PARTY_MENU_STATE_BEGIN_EXIT;
        } else {
            Bag_TakeItem(partyMenu->args->bag, partyMenu->args->itemId, 1, HEAP_ID_PARTY_MENU);
            PartyMenu_SetItemUseFuncFromBagSelection(partyMenu);
        }
    } else {
        PartyMenu_PrintMessageOnWindow34(partyMenu, 102, TRUE);
        partyMenu->partyMonIndex = 8;
        partyMenu->itemUseCallback = PartyMenu_WaitForItemResult;
    }
    sys_FreeMemoryEz(itemData);
    return PARTY_MENU_STATE_ITEM_USE_CB;
}

/**
 *  @brief see if an item changes attributes of the pokémon or not
 *
 *  @param wk work structure
 *  @param dat data structure
 */
u32 UseItemMonAttrChangeCheck(struct PartyMenu *wk, void *dat)
{
    struct PartyPokemon *pp = Party_GetMonByIndex(wk->args->party, wk->partyMonIndex);
    partyMenuSignal = 0; // ensure it is 0 before potentially queuing up a different message

    // handle shaymin
    if (wk->args->itemId == ITEM_GRACIDEA
        && Mon_CanUseGracidea(pp) == TRUE) {
        wk->args->species = 1; // change to sky forme
        sys_FreeMemoryEz(dat);
        PokeList_FormDemoOverlayLoad(wk);
        ChangePartyPokemonToForm(pp, 1); // this works alright
        return TRUE;
    }

// Unused: retained for reference; commented out to save space in overlay 129.
//     // handle tornadus/thundurus/landorus/enamorus
//
//     if (wk->args->itemId == ITEM_REVEAL_GLASS
//         && CanUseRevealGlass(pp) == TRUE) {
//         u32 currForm = GetMonData(pp, MON_DATA_FORM, NULL);
//         wk->args->species = currForm ^ 1; // toggle form between therian/incarnate
//         sys_FreeMemoryEz(dat);
//         PokeList_FormDemoOverlayLoad(wk);
//         ChangePartyPokemonToForm(pp, wk->args->species); // this works alright
//         return TRUE;
//     }
//
//     // handle oricorio form changes
//     // This code relies on the item ids of the nectars being consecutive
//
//     if (wk->args->itemId >= ITEM_RED_NECTAR && wk->args->itemId <= ITEM_PURPLE_NECTAR
//         && CanUseNectar(pp, wk->args->itemId) == TRUE) {
//         void *bag = Sav2_Bag_get(SaveBlock2_get());
//         wk->args->species = wk->args->itemId - ITEM_RED_NECTAR;
//         sys_FreeMemoryEz(dat);
//         PokeList_FormDemoOverlayLoad(wk);
//         ChangePartyPokemonToForm(pp, wk->args->species);
//         Bag_TakeItem(bag, wk->args->itemId, 1, 11);
//         return TRUE;
//     }
//
// #ifdef ALLOW_SAVE_CHANGES
//     // handle reshiram/zekrom and kyurem
//
//     u32 splicer_pos = CanUseDNASplicersGrabSplicerPos(pp, wk->args->party);
//     u32 reshiramBool = splicer_pos & RESHIRAM_MASK;
//     splicer_pos &= JUST_SPLICER_POS_MASK;
//
//     // TODO: handle correct item
//     if (wk->args->itemId == ITEM_DNA_SPLICERS_FUSE
//         && (splicer_pos < 6)) {
//         void *saveData = SaveBlock2_get();
//         struct SAVE_MISC_DATA *saveMiscData = Sav2_Misc_get(saveData);
//
//         if (GetMonData(pp, MON_DATA_FORM, NULL) != 0 && saveMiscData->isMonStored[STORED_MONS_DNA_SPLICERS]) // revert forme and put reshiram back in party
//         {
//             u32 currForm = GetMonData(pp, MON_DATA_FORM, NULL);
//
//             // grab reshiram from save
//             // add reshiram to party--can't just use PokeParty_Add because icons freak out when you tell them to animate something that isn't there
//             // PokeParty_Add(wk->args->party, &saveMiscData->storedMons[STORED_MONS_DNA_SPLICERS]);
//             struct PartyPokemon *reshiram = Party_GetMonByIndex(wk->args->party, splicer_pos);
//             *reshiram = saveMiscData->storedMons[STORED_MONS_DNA_SPLICERS];
//             partyMenuSignal = 1;
//
//             // delete reshiram from save--may just be able to leave the old data without having to deal with memset as long as we flag it as no mon there
//             memset((u8 *)&saveMiscData->storedMons[STORED_MONS_DNA_SPLICERS], 0, sizeof(struct PartyPokemon));
//             saveMiscData->isMonStored[STORED_MONS_DNA_SPLICERS] = 0;
//
//             wk->args->species = 0;
//
//             ChangePartyPokemonToForm(pp, 0);
//             SwapPartyPokemonMove(pp, currForm == 1 ? MOVE_ICE_BURN : MOVE_FREEZE_SHOCK, MOVE_GLACIATE);
//             SwapPartyPokemonMove(pp, currForm == 1 ? MOVE_FUSION_FLARE : MOVE_FUSION_BOLT, MOVE_SCARY_FACE);
//         } else if (saveMiscData->isMonStored[STORED_MONS_DNA_SPLICERS] == 0) // return nothing otherwise
//         {
//             // grab reshiram from party
//             // store reshiram in save
//             saveMiscData->storedMons[STORED_MONS_DNA_SPLICERS] = *Party_GetMonByIndex(wk->args->party, splicer_pos); // may have to directly memcpy this but this is good for the moment
//             // delete reshiram from party--splicer_pos has the position to delete
//             PokeParty_Delete(wk->args->party, splicer_pos);
//             saveMiscData->isMonStored[STORED_MONS_DNA_SPLICERS] = 1;
//
//             if (splicer_pos < wk->partyMonIndex) // adjust this position back so that the right pokemon's forme gets changed
//             {
//                 wk->partyMonIndex--;
//                 pp = Party_GetMonByIndex(wk->args->party, wk->partyMonIndex);
//             }
//
//             if (reshiramBool) { // turn to white kyurem
//                 wk->args->species = 1;
//             } else { // turn to black kyurem
//                 wk->args->species = 2;
//             }
//
//             ChangePartyPokemonToForm(pp, wk->args->species);
//             SwapPartyPokemonMove(pp, MOVE_GLACIATE, wk->args->species == 1 ? MOVE_ICE_BURN : MOVE_FREEZE_SHOCK);
//             SwapPartyPokemonMove(pp, MOVE_SCARY_FACE, wk->args->species == 1 ? MOVE_FUSION_FLARE : MOVE_FUSION_BOLT);
//         } else {
//             return FALSE;
//         } // get out because no changes should be made
//         sys_FreeMemoryEz(dat);
//         PokeList_FormDemoOverlayLoad(wk);
//         return TRUE;
//     }
// #endif

    // handle nature mints

    if (IS_ITEM_NATURE_MINT(wk->args->itemId)) {
        u32 nature;
        void *bag = Sav2_Bag_get(SaveBlock2_get());
        for (nature = 0; nature < 25; nature++) {
            if (NatureToMintItem[nature] == wk->args->itemId) {
                break;
            }
        }
        partyMenuSignal = 194 + nature; // signal to change the message to this index
        SET_MON_NATURE_OVERRIDE(pp, nature)
        RecalcPartyPokemonStats(pp);
        Bag_TakeItem(bag, wk->args->itemId, 1, 11);
        sys_FreeMemoryEz(dat);
        PokeList_FormDemoOverlayLoad(wk);
        return TRUE;
    }

    return FALSE;
}

/**
 *  @brief check if a reveal glass can be used on a PartyPokemon
 *
 *  @param pp PartyPokemon to check reveal glass against
 *  @return TRUE if reveal glass can be used; FALSE otherwise
 */
// Unused: retained for reference; commented out to save space in overlay 129.
// BOOL CanUseRevealGlass(struct PartyPokemon *pp)
// {
//     u32 species = GetMonData(pp, MON_DATA_SPECIES, NULL);
//
//     if (species == SPECIES_TORNADUS || species == SPECIES_THUNDURUS || species == SPECIES_LANDORUS) {
//         return TRUE;
//     }
//     return FALSE;
// }

/**
 *  @brief check if a certain type of nectar can be used on a PartyPokemon
 *
 *  @param pp PartyPokemon to check the nectar against
 *  @param nectar Nectar item id to check for
 *  @return TRUE if nectar can be used; FALSE otherwise
 */
// Unused: retained for reference; commented out to save space in overlay 129.
// BOOL CanUseNectar(struct PartyPokemon *pp, u16 nectar)
// {
//     u32 species = GetMonData(pp, MON_DATA_SPECIES, NULL);
//     u16 form = (u16)GetMonData(pp, MON_DATA_FORM, NULL);
//     if (species == SPECIES_ORICORIO && form != nectar - ITEM_RED_NECTAR) {
//         return TRUE;
//     }
//     return FALSE;
// }

/**
 *  @brief check if DNA splicers can be used, return position in party if so
 *
 *  @param pp PartyPokemon to check for
 *  @param party Party to search through for matching DNA splicers pokémon
 *  @return party position of pokémon that can be stored by the DNA splicers or'd with RESHIRAM_MASK if reshiram is the first pokémon found
 */
// Unused: retained for reference; commented out to save space in overlay 129.
// u32 CanUseDNASplicersGrabSplicerPos(struct PartyPokemon *pp, struct Party *party)
// {
//     u32 species = GetMonData(pp, MON_DATA_SPECIES, NULL);
//     u32 form_no = GetMonData(pp, MON_DATA_FORM, NULL);
//
//     if (species != SPECIES_KYUREM) // return invalid party slot if species isn't kyurem
//     {
//         return 6;
//     }
//
//     for (s32 i = 0; i < ((form_no != 0) ? 6 : party->count); i++) // check all 6 party slots if looking to revert
//     {
//         struct PartyPokemon *currentmon = Party_GetMonByIndex(party, i);
//         u32 species2 = GetMonData(currentmon, MON_DATA_SPECIES, NULL);
//
//         if (species2 == 0 && form_no != 0) // looking for empty slot to dump reshiram to from save
//         {
//             return i;
//         } else if ((species2 == SPECIES_RESHIRAM || species2 == SPECIES_ZEKROM) && form_no == 0) // looking for a reshiram to store to the save
//         {
//             return (species2 == SPECIES_RESHIRAM ? RESHIRAM_MASK : 0) | i;
//         }
//     }
//     return 6;
// }

void PartyMenu_ShowRotomCatalogList(struct PartyMenu *partyMenu)
{

    ClearFrameAndWindow2(&partyMenu->windows[32], TRUE);
    sub_0207E068(partyMenu);
    PartyMenu_PrintMessageOnWindow32(partyMenu, 220, TRUE);

    const int numItems = 6 + 1; // num rotom forms + QUIT
    partyMenu->listMenuItems = ListMenuItems_New(numItems, HEAP_ID_PARTY_MENU);

    String *s;

    s = NewString_ReadMsgData(partyMenu->msgData, 221);
    ListMenuItems_AddItem(partyMenu->listMenuItems, s, (u32)PartyMonContextMenuAction_RotomCatalog);

    s = NewString_ReadMsgData(partyMenu->msgData, 222);
    ListMenuItems_AddItem(partyMenu->listMenuItems, s, (u32)PartyMonContextMenuAction_RotomCatalog);

    s = NewString_ReadMsgData(partyMenu->msgData, 223);
    ListMenuItems_AddItem(partyMenu->listMenuItems, s, (u32)PartyMonContextMenuAction_RotomCatalog);

    // quit button in 4th slot
    ListMenuItems_AddItem(partyMenu->listMenuItems, partyMenu->contextMenuStrings[PARTY_MON_CONTEXT_MENU_QUIT], (u32)PartyMonContextMenuAction_QuitToBag);

    s = NewString_ReadMsgData(partyMenu->msgData, 224);
    ListMenuItems_AddItem(partyMenu->listMenuItems, s, (u32)PartyMonContextMenuAction_RotomCatalog);

    s = NewString_ReadMsgData(partyMenu->msgData, 225);
    ListMenuItems_AddItem(partyMenu->listMenuItems, s, (u32)PartyMonContextMenuAction_RotomCatalog);

    s = NewString_ReadMsgData(partyMenu->msgData, 226);
    ListMenuItems_AddItem(partyMenu->listMenuItems, s, (u32)PartyMonContextMenuAction_RotomCatalog);

    String_Delete(s);

    PartyMenu_OpenItemContextMenu(partyMenu, numItems, TRUE);
}
