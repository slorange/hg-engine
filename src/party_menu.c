#include "../include/party_menu.h"

#include "../include/bag.h"
#include "../include/battle.h"
#include "../include/config.h"
#include "../include/constants/buttons.h"
#include "../include/constants/file.h"
#include "../include/constants/item.h"
#include "../include/constants/moves.h"
#include "../include/constants/species.h"
#include "../include/message.h"
#include "../include/overlay.h"
#include "../include/pokemon.h"
#include "../include/evolution_overlay.h"
#include "../include/system.h"
#include "../include/types.h"
#include "../include/window.h"

extern const u16 sButtonFrameTileOffsets[];
extern const u8 sButtonRects[][4];
extern const WindowTemplate sButtonWindowTemplates[];
extern const s8 sButtonWindowIDs[][2][8];

// Replacement for ARM9 0207DC20, the evolution-item compatibility label.
void LONG_CALL PartyMenu_PrintEvoStoneCompatString(struct PartyMenu *partyMenu, u8 slot, u8 compatibility)
{
    u32 overlayId;
    BOOL owned;
    const struct EvolutionOverlayApi *api = OpenEvolutionOverlay(&overlayId, &owned);
    if (api == NULL) {
        return;
    }
    api->printCompatibility(partyMenu, slot, compatibility);
    CloseEvolutionOverlay(overlayId, owned);
}

// mirrors the button layout
static const u8 sPartyMenuRotomCatalogFormOrder[] = { 3, 4, 5, /*quit*/ 0, 0, 1, 2 };

u32 LONG_CALL getButtonColorDepressed(int selection);
u32 LONG_CALL getButtonColorRaised(int selection);
void PartyMenu_ShowRotomCatalogList(struct PartyMenu *partyMenu);

u8 LONG_CALL sub_0207B0B0(struct PartyMenu *wk, u8 *buf)
{
    struct PartyPokemon *pp = Party_GetMonByIndex(wk->args->party, wk->partyMonIndex);
    u16 move;
    u8 fieldMoveIndex = 0;
    u8 i;
    u8 count = 0;
    u8 fieldEffect;

    u8 isEgg = GetMonData(pp, MON_DATA_IS_EGG, NULL);
    u32 item = GetMonData(pp, MON_DATA_HELD_ITEM, NULL);

    buf[count] = PARTY_MON_CONTEXT_MENU_SUMMARY;
    ++count;
    if (!FieldSystem_MapIsBattleTowerMultiPartnerSelectRoom(wk->args->fieldSystem)) {
        buf[count] = PARTY_MON_CONTEXT_MENU_SWITCH;
        ++count;
        if (!isEgg) {
            if (IS_ITEM_MAIL(item)) {
                buf[count] = PARTY_MON_CONTEXT_MENU_MAIL;
            } else {
                buf[count] = PARTY_MON_CONTEXT_MENU_ITEM;
            }
            ++count;
            buf[count] = PARTY_MON_CONTEXT_MENU_QUIT;
            ++count;

            // here is where a custom check would go.  replace the below for loop with your own checks

            for (i = 0; i < MAX_MON_MOVES; ++i) {
                move = GetMonData(pp, MON_DATA_MOVE1 + i, NULL);
                if (move == MOVE_NONE) {
                    break;
                }

                fieldEffect = MoveId_GetFieldEffectId(move);
                if (fieldEffect != 0xFF) {
                    buf[count] = fieldEffect;
                    ++count;
                    PartyMenu_ContextMenuAddFieldMove(wk, move, fieldMoveIndex);
                    ++fieldMoveIndex;
                }
            }
        } else {
            buf[count] = PARTY_MON_CONTEXT_MENU_QUIT;
            ++count;
        }
    } else {
        buf[count] = PARTY_MON_CONTEXT_MENU_QUIT;
        ++count;
    }

    return count;
}

void LONG_CALL sub_0207AFC4(struct PartyMenu *wk)
{
    ClearFrameAndWindow2(&wk->windows[PARTY_MENU_WINDOW_ID_32], TRUE);

    u8 *buf;
    buf = sys_AllocMemory(HEAP_ID_PARTY_MENU, MAX_BUTTONS_IN_PARTY_MENU);
    u8 numItems;

    switch (wk->args->context) //(partyMenu->args->context)
    {
    case PARTY_MENU_CONTEXT_0:
        numItems = sub_0207B0B0(wk, buf);
        break;
    case PARTY_MENU_CONTEXT_UNION_ROOM_BATTLE_SELECT:
    case PARTY_MENU_CONTEXT_17:
        numItems = sub_0207B23C(wk, buf);
        break;
    case PARTY_MENU_CONTEXT_ATTACH_CAPSULE:
        numItems = PartyMenu_SetContextMenuItems_GiveCapsule(wk, buf);
        break;
    case PARTY_MENU_CONTEXT_18:
        numItems = sub_0207B1C8(wk, buf);
        break;
    case PARTY_MENU_CONTEXT_SPIN_TRADE:
        numItems = PartyMenu_SetContextMenuItems_SpinTrade(wk, buf);
        break;
    case PARTY_MENU_CONTEXT_BATTLE_HALL:
        numItems = PartyMenu_SetContextMenuItems_BattleHallEntry(wk, buf);
        break;
    case PARTY_MENU_CONTEXT_23:
        numItems = sub_0207B2DC(wk, buf);
        break;
    default:
        numItems = sub_0207B200(wk, buf);
        break;
    }

    PartyMenu_OpenContextMenu(wk, buf, numItems);
    Heap_FreeExplicit(HEAP_ID_PARTY_MENU, buf);
    sub_0207D1C8(wk);
    PartyMenu_PrintMessageOnWindow33(wk, -1, TRUE);
    thunk_Sprite_SetPalIndex(wk->sprites[PARTY_MENU_SPRITE_ID_CURSOR], 1);
}

/*
 * @brief hooks rare candy usage in the bag to allow for repeated use without returning to the bag between each
 * thanks to yako for the for the format
 */
int PartyMenu_ItemUseFunc_LevelUpLearnMovesLoop_Case6(struct PartyMenu *wk)
{
    struct PartyPokemon *mon = Party_GetMonByIndex(wk->args->party, wk->partyMonIndex);
    wk->args->species = GetMonEvolution(wk->args->party, mon, EVOCTX_LEVELUP, EVO_NONE, (int *)&wk->args->evoMethod);
    if (wk->args->species != SPECIES_NONE) {
        wk->args->selectedAction = 0x9;
        return 0x20;
    }
    wk->args->selectedAction = 0x0;
    if (Bag_HasItem(wk->args->bag, wk->args->itemId, 1, HEAP_ID_PARTY_MENU)) {
        ClearFrameAndWindow2(&wk->windows[34], TRUE);
        PartyMenu_PrintMessageOnWindow32(wk, 33, TRUE); // message index in 300.txt
        return 0x4;
    }
    return 0x20;
}

/*
 * @brief hooks into the ending of pokeheartgold PartyMenu_ItemUseFunc_WaitTextPrinterThenExit
 * to allow for item reuse if not an evo item and the bag has more of the item
 */
int PartyMenu_ItemUseFunc_ReuseItem(struct PartyMenu *wk)
{
    wk->args->selectedAction = 0;
    u16 item = wk->args->itemId;
    if (!IS_ITEM_ARCEUS_PLATE(item) && item != ITEM_BOTTLE_CAP && item != ITEM_GOLD_BOTTLE_CAP
        && GetItemData(item, ITEM_PARAM_EVOLUTION, HEAP_ID_PARTY_MENU) == 0
        && Bag_HasItem(wk->args->bag, item, 1, HEAP_ID_PARTY_MENU)) {
        ClearFrameAndWindow2(&wk->windows[34], TRUE);
        PartyMenu_PrintMessageOnWindow32(wk, 33, TRUE); // message index in 300.txt
        return 0x4;
    }
    return 0x20;
}

int LONG_CALL PartyMenu_WaitForItemResult(struct PartyMenu *menu)
{
    if (!(gSystem.newKeys & PAD_BUTTON_A)) {
        return PARTY_MENU_STATE_ITEM_USE_CB;
    }
    return PartyMenu_ItemUseFunc_WaitTextPrinterThenExit(menu);
}

u8 PartyMenu_AbilityResultIsActive(u8 printerId, const struct PartyMenu *menu)
{
    if (TextPrinterCheckActive(printerId)) {
        return TRUE;
    }

    u16 item = menu->args->itemId;
    return (item == ITEM_ABILITY_CAPSULE || item == ITEM_ABILITY_PATCH) && !(gSystem.newKeys & PAD_BUTTON_A);
}

void PartyMenu_LearnMoveToSlot(struct PartyMenu *partyMenu, struct PartyPokemon *mon, int moveIdx)
{
    int data = partyMenu->args->moveId;
    SetMonData(mon, MON_DATA_MOVE1 + moveIdx, &data);
    data = 0;
    SetMonData(mon, MON_DATA_MOVE1PPUP + moveIdx, &data);
    data = GetMoveMaxPP(partyMenu->args->moveId, 0);
    SetMonData(mon, MON_DATA_MOVE1PP + moveIdx, &data);
    if (partyMenu->args->itemId != ITEM_NONE) {
#ifdef REUSABLE_TMS
        BOOL consumeItem = IS_ITEM_TR(partyMenu->args->itemId);
#else
        BOOL consumeItem = IS_ITEM_TM(partyMenu->args->itemId) || IS_ITEM_TR(partyMenu->args->itemId);
#endif // REUSABLE_TMS
        if (consumeItem) {
            Bag_TakeItem(partyMenu->args->bag, partyMenu->args->itemId, 1, HEAP_ID_PARTY_MENU);
        }
        MonApplyFriendshipMod(mon, 4, PartyMenu_GetCurrentMapSec(partyMenu));
        ApplyMonMoodModifier(mon, 3);
    }
}

void LONG_CALL PartyMonContextMenuAction_RotomCatalog(struct PartyMenu *partyMenu, int *pState)
{
    u8 form = 0;
    u8 sel = partyMenu->contextMenuButtonAnim.selection;
    if (sel <= 6) {
        form = sPartyMenuRotomCatalogFormOrder[sel];
    }
    partyMenu->args->species = PokeOtherFormMonsNoGet(SPECIES_ROTOM, form);
    Mon_UpdateRotomForm(Party_GetMonByIndex(partyMenu->args->party, partyMenu->partyMonIndex), form, 0);
    // TODO eventually expand PartyMenu_FormChangeScene_Begin with animations for Rotom
    PartyMenu_FormChangeScene_Begin(partyMenu);
    PartyMenu_DeleteContextMenuAndList(partyMenu);
    *pState = PARTY_MENU_STATE_FORM_CHANGE_ANIM;
}

void LONG_CALL PartyMonContextMenuAction_QuitToBag(struct PartyMenu *partyMenu, int *pState)
{
    // clean up submenu UI elements
    ClearFrameAndWindow2(&partyMenu->windows[PARTY_MENU_WINDOW_ID_33], TRUE);
    PartyMenu_DeleteContextMenuAndList(partyMenu);
    PartyMenu_DisableMainScreenBlend_AfterYesNo();

    // fully quit out rather than just quitting the submenu
    partyMenu->args->selectedAction = PARTY_MENU_ACTION_RETURN_0;
    *pState = PARTY_MENU_STATE_BEGIN_EXIT;
}

BOOL LONG_CALL PartyMenu_IsGoldCapPreview(const struct PartyMenu *menu)
{
    return menu->args->context == PARTY_MENU_CONTEXT_USE_ITEM && menu->args->itemId == ITEM_GOLD_BOTTLE_CAP;
}

int LONG_CALL Touchscreen_FindNewTouchRect(const u8 (*rects)[4]);

int PartyMenu_FindContextMenuTouch(const u8 (*rects)[4], const struct PartyMenu *menu)
{
    if (!PartyMenu_IsGoldCapPreview(menu)) {
        return Touchscreen_FindNewTouchRect(rects);
    }

    const u8 goldRects[][4] = {
        {
            GOLD_CAP_BUTTON_TOP * 8,
            (GOLD_CAP_BUTTON_TOP + GOLD_CAP_BUTTON_HEIGHT) * 8,
            GOLD_CAP_CONFIRM_LEFT * 8,
            (GOLD_CAP_CONFIRM_LEFT + GOLD_CAP_BUTTON_WIDTH) * 8,
        },
        {
            GOLD_CAP_BUTTON_TOP * 8,
            (GOLD_CAP_BUTTON_TOP + GOLD_CAP_BUTTON_HEIGHT) * 8,
            GOLD_CAP_CANCEL_LEFT * 8,
            (GOLD_CAP_CANCEL_LEFT + GOLD_CAP_BUTTON_WIDTH) * 8,
        },
        { 0xFF, 0, 0, 0 },
    };
    int hit = Touchscreen_FindNewTouchRect(goldRects);
    return hit == 1 ? GOLD_CAP_CANCEL_BUTTON_ID : hit;
}

BOOL LONG_CALL PartyMenu_MoveContextMenuSelection(u8 *selection, int numItems, int direction);

BOOL PartyMenu_MoveContextMenuSelectionHorizontally(u8 *selection, int numItems, int direction, const struct PartyMenu *menu)
{
    if (numItems == 2 && PartyMenu_IsGoldCapPreview(menu)) {
        *selection ^= 1;
        return TRUE;
    }
    return PartyMenu_MoveContextMenuSelection(selection, numItems, direction);
}

void LONG_CALL PartyMenu_OpenItemContextMenu(struct PartyMenu *menu, int numItems, BOOL twoColumns)
{
    struct PartyMenuContextMenu contextMenu = {
        .items = menu->listMenuItems,
        .window = &menu->windows[PARTY_MENU_WINDOW_ID_36],
        .unk_09 = 1,
        .numItems = numItems,
        .scrollEnabled = twoColumns,
    };
    menu->contextMenuCursor = PartyMenu_CreateContextMenuCursor(menu, &contextMenu, 0, HEAP_ID_PARTY_MENU, 0);

    if (twoColumns) {
        // Match the top of the right-hand column.
        for (int i = 0; i < 3; i++) {
            WindowTemplate template = sButtonWindowTemplates[i];
            RemoveWindow(&menu->contextMenuButtonWindows[i]);
            template.top--;
            AddWindow(menu->bgConfig, &menu->contextMenuButtonWindows[i], &template);
            FillWindowPixelBuffer(&menu->contextMenuButtonWindows[i], 4);
        }
    } else if (PartyMenu_IsGoldCapPreview(menu)) {
        const u8 buttonIds[] = { 0, GOLD_CAP_CANCEL_BUTTON_ID };
        for (int i = 0; i < 2; i++) {
            u8 id = buttonIds[i];
            const u8 *rect = sButtonRects[id];
            struct Window *window = &menu->contextMenuButtonWindows[id];
            WindowTemplate layout = sButtonWindowTemplates[id];
            RemoveWindow(window);
            FillBgTilemapRect(menu->bgConfig, 0, 0, rect[0], rect[1], rect[2], rect[3], TILEMAP_FILL_OVWT_PAL);
            layout.left = (i == 0 ? GOLD_CAP_CONFIRM_LEFT : GOLD_CAP_CANCEL_LEFT) + 1;
            layout.top = GOLD_CAP_BUTTON_TOP + 1;
            layout.width = GOLD_CAP_BUTTON_WIDTH - 2;
            layout.height = GOLD_CAP_BUTTON_HEIGHT - 2;
            if (id == GOLD_CAP_CANCEL_BUTTON_ID) {
                // The normal picker prompt is hidden while the IV panel is open.
                layout.baseTile = menu->windows[PARTY_MENU_WINDOW_ID_32].baseTile;
            }
            AddWindow(menu->bgConfig, window, &layout);
        }
    }
    sub_0207E54C(menu, numItems, 0, 0);
    sub_0207E358(menu, &contextMenu, numItems, 0, 0);
}

int LONG_CALL PartyMenu_ReturnToItemPicker(struct PartyMenu *menu)
{
    ClearFrameAndWindow2(&menu->windows[PARTY_MENU_WINDOW_ID_34], TRUE);
    PartyMenu_PrintMessageOnWindow32(menu, 33, TRUE);
    return PARTY_MENU_STATE_USE_ITEM_SELECT_MON;
}

int LONG_CALL PartyMenu_WaitForItemRetry(struct PartyMenu *menu)
{
    if (TextPrinterCheckActive(menu->textPrinterId) || !(gSystem.newKeys & PAD_BUTTON_A)) {
        return PARTY_MENU_STATE_ITEM_USE_CB;
    }
    return PartyMenu_ReturnToItemPicker(menu);
}

static int PartyMenu_RunItemWorker(struct PartyMenu *menu, enum PartyItemWorkerAction action, int fallbackState)
{
    const u32 overlayId = OVERLAY_PARTY_HANDLEUSEITEMONMON;
    BOOL owned = !IsOverlayLoaded(overlayId);
    if (owned && !HandleLoadOverlay(overlayId, 2)) {
        return fallbackState;
    }

    PartyItemWorkerEntry worker = (PartyItemWorkerEntry)(PARTY_ITEM_WORKER_ADDRESS | 1);
    int state = worker(menu, action);
    if (owned) {
        UnloadOverlayByID(overlayId);
    }
    return state;
}

// The native Yes/No handler runs after the item worker has unloaded.
int LONG_CALL PartyMenu_ConfirmAbility(struct PartyMenu *menu)
{
    return PartyMenu_RunItemWorker(menu, PARTY_ITEM_WORKER_APPLY_ABILITY, PARTY_MENU_STATE_BEGIN_EXIT);
}

void LONG_CALL PartyMenu_ApplyBottleCap(struct PartyMenu *menu, int *state)
{
    *state = PartyMenu_RunItemWorker(menu, PARTY_ITEM_WORKER_APPLY_CAP, PARTY_MENU_STATE_HANDLE_CONTEXT_MENU_INPUT);
}

void LONG_CALL PartyMenu_CancelBottleCap(struct PartyMenu *menu, int *state)
{
    *state = PartyMenu_RunItemWorker(menu, PARTY_ITEM_WORKER_CANCEL_CAP, PARTY_MENU_STATE_HANDLE_CONTEXT_MENU_INPUT);
}

int LONG_CALL PartyMenu_HandleUseItemOnMon(struct PartyMenu *menu)
{
    return PartyMenu_RunItemWorker(menu, PARTY_ITEM_WORKER_USE_ITEM, PARTY_MENU_STATE_USE_ITEM_SELECT_MON);
}

void LONG_CALL PartyMenu_PrintContextMenuItemText(struct PartyMenu *partyMenu, struct PartyMenuContextMenu *contextMenu, int numItems, int selection, int state, BOOL depressed)
{
    enum { PARTY_PICKER_SELECT_MESSAGE = 264 };
    u32 color;
    u32 y;
    u32 x = 0;
    u32 fillValue;
    u8 windowId;
    String *label = contextMenu->items[selection].text;
    String *selectLabel = NULL;

    // Keep the native selection action and change only its displayed label.
    if (partyMenu->args->context == PARTY_MENU_CONTEXT_18
        && label == partyMenu->contextMenuStrings[PARTY_MON_CONTEXT_MENU_STORE]) {
        selectLabel = NewString_ReadMsgData(partyMenu->msgData, PARTY_PICKER_SELECT_MESSAGE);
        if (selectLabel != NULL)
            label = selectLabel;
    }

    windowId = sButtonWindowIDs[numItems - 1][state][selection];

    if (windowId == 7) {
        if (depressed == FALSE) {
            fillValue = 4;
            color = MAKE_TEXT_COLOR(14, 15, 4);
        } else {
            fillValue = 11;
            color = MAKE_TEXT_COLOR(14, 15, 11);
        }
        y = 4;
        x = FontID_String_GetCenterAlignmentX(4, label, 0, GetWindowWidth(&partyMenu->contextMenuButtonWindows[windowId]) * 8);
    } else {
        if (partyMenu->args->itemId == ITEM_ROTOM_CATALOG
            || partyMenu->args->itemId == ITEM_BOTTLE_CAP
            || partyMenu->args->itemId == ITEM_GOLD_BOTTLE_CAP) {
            // use the normal white colored text instead of blue field move text
            if (depressed == FALSE) {
                fillValue = 4;
                color = MAKE_TEXT_COLOR(14, 15, 4);
            } else {
                fillValue = 11;
                color = MAKE_TEXT_COLOR(14, 15, 11);
            }
        } else {
            if (depressed == FALSE) {
                fillValue = 4;
                color = getButtonColorRaised(selection);
            } else {
                fillValue = 11;
                color = getButtonColorDepressed(selection);
            }
        }
        y = 0;
        if (windowId == 0 && numItems == 2 && PartyMenu_IsGoldCapPreview(partyMenu)) {
            y = 4;
            x = FontID_String_GetCenterAlignmentX(4, label, 0,
                GetWindowWidth(&partyMenu->contextMenuButtonWindows[windowId]) * 8);
        }
    }
    FillWindowPixelBuffer(&partyMenu->contextMenuButtonWindows[windowId], fillValue);
    AddTextPrinterParameterizedWithColor(&partyMenu->contextMenuButtonWindows[windowId], 4, label, x, y, TEXT_SPEED_NOTRANSFER, color, NULL);
    if (selectLabel != NULL)
        String_Delete(selectLabel);
    ScheduleWindowCopyToVram(&partyMenu->contextMenuButtonWindows[windowId]);
}

void LONG_CALL sub_0207E3A8(struct PartyMenu *partyMenu, int numItems, int selection, int state, int frameType)
{
    u16 tiles[8];
    s8 id = sButtonWindowIDs[numItems - 1][state][selection];

    // shallow copy vanilla rectangle
    u8 tempRect[4];
    const u8 *rect = sButtonRects[id];
    tempRect[0] = rect[0];
    tempRect[1] = rect[1];
    tempRect[2] = rect[2];
    tempRect[3] = rect[3];

    if (PartyMenu_IsGoldCapPreview(partyMenu) && numItems == 2) {
        tempRect[0] = id == 0 ? GOLD_CAP_CONFIRM_LEFT : GOLD_CAP_CANCEL_LEFT;
        tempRect[1] = GOLD_CAP_BUTTON_TOP;
        tempRect[2] = GOLD_CAP_BUTTON_WIDTH;
        tempRect[3] = GOLD_CAP_BUTTON_HEIGHT;
    }

    // nudge down one tile to line up columns
    if (partyMenu->args->itemId == ITEM_ROTOM_CATALOG || partyMenu->args->itemId == ITEM_BOTTLE_CAP) {
        if (id == 0 || id == 1 || id == 2) {
            tempRect[1] -= 1;
        }
    }

    u32 tileStart;
    if (frameType == 0) {
        tileStart = 0x2000;
    } else if (frameType == 1) {
        tileStart = 0x2009;
    } else {
        tileStart = 0x2012;
    }
    tileStart += 10;
    for (int i = 0; i < 8; ++i) { // MAX_BUTTONS_IN_PARTY_MENU ?
        tiles[i] = tileStart + sButtonFrameTileOffsets[i];
    }

    LoadRectToBgTilemapRect(partyMenu->bgConfig, 0, &tiles[0], tempRect[0], tempRect[1], 1, 1);
    LoadRectToBgTilemapRect(partyMenu->bgConfig, 0, &tiles[1], tempRect[0] + tempRect[2] - 1, tempRect[1], 1, 1);
    LoadRectToBgTilemapRect(partyMenu->bgConfig, 0, &tiles[2], tempRect[0], tempRect[1] + tempRect[3] - 1, 1, 1);
    LoadRectToBgTilemapRect(partyMenu->bgConfig, 0, &tiles[3], tempRect[0] + tempRect[2] - 1, tempRect[1] + tempRect[3] - 1, 1, 1);
    FillBgTilemapRect(partyMenu->bgConfig, 0, tiles[4], tempRect[0], tempRect[1] + 1, 1, tempRect[3] - 2, TILEMAP_FILL_OVWT_PAL);
    FillBgTilemapRect(partyMenu->bgConfig, 0, tiles[5], tempRect[0] + tempRect[2] - 1, tempRect[1] + 1, 1, tempRect[3] - 2, TILEMAP_FILL_OVWT_PAL);
    FillBgTilemapRect(partyMenu->bgConfig, 0, tiles[6], tempRect[0] + 1, tempRect[1], tempRect[2] - 2, 1, TILEMAP_FILL_OVWT_PAL);
    FillBgTilemapRect(partyMenu->bgConfig, 0, tiles[7], tempRect[0] + 1, tempRect[1] + tempRect[3] - 1, tempRect[2] - 2, 1, TILEMAP_FILL_OVWT_PAL);
}

void LONG_CALL PartyMenu_StartContextMenuButtonPressAnim_FromCursorObj(struct PartyMenu *partyMenu, PartyMenuContextMenuCursor *cursor, int followUpState)
{
    int followUpStateTmp = followUpState;

    if (followUpState == LIST_CANCEL) {
        for (int i = 0; i < cursor->numItems; i++) {
            u32 action = cursor->menu.items[i].value;
            if (action == (u32)PartyMonContextMenuAction_QuitToBag || action == (u32)PartyMenu_CancelBottleCap) {
                cursor->selection = i;
                followUpStateTmp = action;
                break;
            }
        }
    }

    PartyMenuContextButtonAnimData *animData = &partyMenu->contextMenuButtonAnim;

    animData->autoAnimTimer = 0;
    animData->buttonAnimState = 0;
    animData->template = &cursor->menu;
    animData->numItems = cursor->numItems;
    animData->selection = cursor->selection;
    animData->state = cursor->state;
    animData->followUpState = followUpStateTmp;
    animData->active = TRUE;
}

/**
 *  @brief check if a rotom catalog can be used on a PartyPokemon
 *
 *  @param pp PartyPokemon to check reveal glass against
 *  @return TRUE if rotom catalog can be used; FALSE otherwise
 */
BOOL CanUseRotomCatalog(struct PartyPokemon *pp)
{
    return GetMonData(pp, MON_DATA_SPECIES, NULL) == SPECIES_ROTOM;
}
