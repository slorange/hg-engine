#include "../include/constants/buttons.h"
#include "../include/constants/sndseq.h"
#include "../include/party_menu.h"
#include "../include/pokemon.h"
#include "../include/sound.h"
#include "../include/system.h"
#include "../include/task.h"

enum {
    FIELD_HEAP = 11,
    CHOOSE_POKEMON_MESSAGE = 29,
    PORTABLE_PC_BUTTON_MESSAGE = 263,
    PARTY_MENU_ACTION_PORTABLE_PC = 0xFF,
    PC_BOX_MODE_MOVE_POKEMON = 2,
    FIELD_MENU_INPUT_STATE_OFFSET = 0x10C,
    START_MENU_APP_ARGS_OFFSET = 0x380,
};

struct PCBoxArgs {
    void *saveData;
    void *menuInputState;
    u32 mode;
};

extern void LONG_CALL PCBox_LaunchApp(FieldSystem *field, struct PCBoxArgs *args);
extern void LONG_CALL PartyMenu_PrintWindowMessage(struct PartyMenu *menu, struct Window *window, int msgId, BOOL drawFrame);
extern void LONG_CALL PartyMenu_DrawMessageFrame(struct Window *window, BOOL deferTransfer, u16 tile, u8 palette);
extern int LONG_CALL PartyMenu_RunNormalSelection(struct PartyMenu *menu);
extern BOOL LONG_CALL StartMenu_LaunchPartyTask(TaskManager *task);
extern BOOL LONG_CALL StartMenu_ReturnFromPartyTask(TaskManager *task);
extern void LONG_CALL sub_0203C8F0(void *menu, TaskFunc callback);

static BOOL PortablePC_IsAvailable(const PartyMenuArgs *args)
{
    // The Start Menu's party launcher supplies the field-move context.
    return args->context == PARTY_MENU_CONTEXT_0 && args->fieldMoveCheckData != NULL;
}

void PortablePC_PrintPartyPrompt(struct PartyMenu *menu, int msgId, BOOL drawFrame)
{
    struct Window *window = &menu->windows[PARTY_MENU_WINDOW_ID_32];
    const PartyMenuArgs *args = menu->args;
    // The held-item return redraws this prompt just before restoring field context.
    BOOL returningFromHeldItem = args->context == PARTY_MENU_CONTEXT_10 && args->fieldMoveCheckData != NULL;
    if (msgId != CHOOSE_POKEMON_MESSAGE || (!PortablePC_IsAvailable(args) && !returningFromHeldItem)) {
        PartyMenu_PrintWindowMessage(menu, window, msgId, drawFrame);
        return;
    }

    if (drawFrame)
        PartyMenu_DrawMessageFrame(window, TRUE, 0x2A, 15);

    FillWindowPixelBuffer(window, 15);
    ReadMsgDataIntoString(menu->msgData, PORTABLE_PC_BUTTON_MESSAGE, menu->formattedStrBuf);
    u32 y = (window->height * 8 - 16) / 2;
    AddTextPrinterParameterizedWithColor(window, 1, menu->formattedStrBuf, 0, y,
        TEXT_SPEED_NOTRANSFER, MAKE_TEXT_COLOR(1, 2, 15), NULL);
    ScheduleWindowCopyToVram(window);
}

static BOOL PortablePC_IsButtonTapped(const struct Window *window)
{
    int x = gSystem.touchX - window->tilemapLeft * 8;
    int y = gSystem.touchY - window->tilemapTop * 8;
    return gSystem.touchNew && x >= 0 && x < window->width * 8
        && y >= 0 && y < window->height * 8;
}

int PortablePC_HandlePartyInput(struct PartyMenu *menu)
{
    if (PortablePC_IsAvailable(menu->args) && !menu->contextMenuButtonAnim.active
        && ((gSystem.newKeys & PAD_BUTTON_X) || PortablePC_IsButtonTapped(&menu->windows[PARTY_MENU_WINDOW_ID_32]))) {
        PlaySE(SEQ_SE_DP_SELECT);
        menu->args->selectedAction = PARTY_MENU_ACTION_PORTABLE_PC;
        return PARTY_MENU_STATE_BEGIN_EXIT;
    }

    return PartyMenu_RunNormalSelection(menu);
}

static BOOL PortablePC_ReturnToParty(TaskManager *task)
{
    void **appArgs = (void **)((u8 *)task->env + START_MENU_APP_ARGS_OFFSET);
    sys_FreeMemoryEz(*appArgs);
    return StartMenu_LaunchPartyTask(task);
}

BOOL PortablePC_HandlePartyReturn(TaskManager *task)
{
    void **appArgs = (void **)((u8 *)task->env + START_MENU_APP_ARGS_OFFSET);
    PartyMenuArgs *partyArgs = *appArgs;
    if (!PortablePC_IsAvailable(partyArgs) || partyArgs->selectedAction != PARTY_MENU_ACTION_PORTABLE_PC)
        return StartMenu_ReturnFromPartyTask(task);

    FieldSystem *field = task->fieldSystem;
    sys_FreeMemoryEz(partyArgs);
    struct PCBoxArgs *storageArgs = sys_AllocMemory(FIELD_HEAP, sizeof(*storageArgs));
    storageArgs->saveData = field->savedata;
    storageArgs->menuInputState = (u8 *)field + FIELD_MENU_INPUT_STATE_OFFSET;
    storageArgs->mode = PC_BOX_MODE_MOVE_POKEMON;

    *appArgs = storageArgs;
    PCBox_LaunchApp(field, storageArgs);
    sub_0203C8F0(task->env, PortablePC_ReturnToParty);
    return FALSE;
}
