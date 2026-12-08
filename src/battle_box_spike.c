#include "../include/battle.h"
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
    PICKER_BG = 4,
    PICKER_WIDTH = 32,
    PICKER_HEIGHT = 24,
    PICKER_TILES = PICKER_WIDTH * PICKER_HEIGHT,
    PICKER_COLUMNS = 6,
    PICKER_ROWS = 5,
    PICKER_CELL_WIDTH = 40,
    PICKER_LEFT = 8,
    PICKER_TOP = 16,
    PICKER_ICON_SIZE = 32,
    PICKER_FOOTER = PICKER_TOP + PICKER_ROWS * PICKER_ICON_SIZE,
    ICON_PALETTE_FIRST = 8,
    ICON_PALETTE_COUNT = 3,
    ICON_PALETTE_COLORS = 16,
    ICON_PALETTE_WHITE = 3,
    ICON_NCLR_DATA_OFFSET = 40,
    ICON_NCGR_DATA_OFFSET = 48,
    SUB_DISPLAY_OBJ = 1 << 12,
};

#define SUB_DISPLAY_CONTROL (*(volatile u32 *)0x04001000)
#define SUB_BG0_CONTROL (*(volatile u16 *)0x04001008)
#define SUB_BG_PALETTE ((volatile u16 *)0x05000400)

_Static_assert(PICKER_COLUMNS * PICKER_ROWS == MONS_PER_BOX, "Box grid must fit every slot");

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

struct BattleBoxPicker {
    struct Window window;
    String *text;
    volatile u16 *charMemory;
    u16 *bgTilemap;
    BOOL objectsVisible;
    int box;
    int slot;
    u8 iconPalette[MONS_PER_BOX];
    u16 savedPalette[ICON_PALETTE_COUNT * ICON_PALETTE_COLORS];
    u16 savedUnfaded[ICON_PALETTE_COUNT * ICON_PALETTE_COLORS];
    u16 savedFaded[ICON_PALETTE_COUNT * ICON_PALETTE_COLORS];
    u16 *unfaded;
    u16 *faded;
    u16 tilemap[PICKER_TILES];
    u16 tiles[PICKER_TILES * 16];
};

static struct BattleBoxPicker *sPicker;

struct BattleBoxPaletteBuffer {
    u16 *unfaded;
    u16 *faded;
    u32 size;
    u8 fadeState[8];
};

extern void LONG_CALL BattleBoxSpike_NativeLaunch(FieldSystem *field, struct BattleSetup *setup);
extern void LONG_CALL BattleBoxSpike_NativePartyCopy(const struct Party *from, struct Party *to);
extern int LONG_CALL BattleBoxSpike_NativeMenuInput(void *menu);
extern int LONG_CALL BattleBoxSpike_NativeActionPage(void *menu);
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
extern void *LONG_CALL Heap_Alloc(u32 heap, u32 size);
extern void LONG_CALL CopyWindowPixelsToVram(struct Window *window);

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

static struct BoxPokemon *BattleBoxSpike_BoxOccupant(PCStorage *storage, int box, int slot, int *origin)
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

static int BattleBoxSpike_Preview(struct BattleBoxSpikeMenuArgs *args, int box, int boxSlot)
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

// Overlay 8 owns the sub-engine BG0 character memory and its 32x32 text map.
// Keep its backing data intact so the stock party and action screens can resume.
static BOOL BattleBoxPicker_Open(struct BattleBoxSpikeMenuArgs *args, const struct Window *prompt,
    struct BattleBoxPaletteBuffer *paletteBuffers)
{
    u16 control = SUB_BG0_CONTROL;
    u32 charOffset = ((control >> 2) & 15) * 0x4000;
    if (prompt->bgId != PICKER_BG || prompt->pixelBuffer == NULL || (control & 0xC080)
        || charOffset + PICKER_TILES * 32 > 0x20000)
        return FALSE;

    // Each native BgConfig layer is 0x2C bytes, with its tilemap pointer at offset 8.
    u16 *tilemap = *(u16 **)((u8 *)prompt->bgConfig + 8 + PICKER_BG * 0x2C);
    if (tilemap == NULL)
        return FALSE;

    // The battle palette manager uploads its faded buffer during VBlank.
    const struct BattleBoxPaletteBuffer *subBg = &paletteBuffers[1];
    int paletteOffset = ICON_PALETTE_FIRST * ICON_PALETTE_COLORS;
    if (subBg->unfaded == NULL || subBg->faded == NULL
        || subBg->size < (paletteOffset + ICON_PALETTE_COUNT * ICON_PALETTE_COLORS) * sizeof(u16))
        return FALSE;

    struct BattleBoxPicker *picker = Heap_Alloc(args->heap, sizeof(*picker));
    if (picker == NULL)
        return FALSE;
    picker->text = String_New(48, args->heap);
    if (picker->text == NULL) {
        Heap_Free(picker);
        return FALSE;
    }
    WindowTemplate template = {PICKER_BG, 0, 0, PICKER_WIDTH, PICKER_HEIGHT, prompt->paletteNum, 0};
    memset(&picker->window, 0, sizeof(picker->window));
    AddWindow(prompt->bgConfig, &picker->window, &template);
    if (picker->window.pixelBuffer == NULL) {
        String_Delete(picker->text);
        Heap_Free(picker);
        return FALSE;
    }

    picker->charMemory = (volatile u16 *)(0x06200000 + charOffset);
    picker->bgTilemap = tilemap;
    memcpy(picker->tilemap, tilemap, sizeof(picker->tilemap));
    for (unsigned i = 0; i < NELEMS(picker->tiles); i++)
        picker->tiles[i] = picker->charMemory[i];
    u16 palette[ICON_PALETTE_COUNT * ICON_PALETTE_COLORS];
    ReadFromNarcMemberByIdPair(palette, ARC_POKEICON, PokeIconPalArcIndexGet(), ICON_NCLR_DATA_OFFSET, sizeof(palette));
    volatile u16 *subPalette = SUB_BG_PALETTE + paletteOffset;
    picker->unfaded = subBg->unfaded + paletteOffset;
    picker->faded = subBg->faded + paletteOffset;
    for (unsigned i = 0; i < NELEMS(palette); i++) {
        picker->savedPalette[i] = subPalette[i];
        picker->savedUnfaded[i] = picker->unfaded[i];
        picker->savedFaded[i] = picker->faded[i];
        picker->unfaded[i] = palette[i];
        picker->faded[i] = palette[i];
        subPalette[i] = palette[i];
    }
    picker->objectsVisible = (SUB_DISPLAY_CONTROL & SUB_DISPLAY_OBJ) != 0;
    SUB_DISPLAY_CONTROL &= ~SUB_DISPLAY_OBJ;
    PCStorage *storage = sBattleSetup->storagePC;
    picker->box = storage->curBox >= 0 && storage->curBox < NUM_PC_BOXES ? storage->curBox : 0;
    picker->slot = 0;
    sPicker = picker;
    return TRUE;
}

static void BattleBoxPicker_Close(void)
{
    struct BattleBoxPicker *picker = sPicker;
    void *bgConfig = picker->window.bgConfig;
    for (unsigned i = 0; i < NELEMS(picker->tiles); i++)
        picker->charMemory[i] = picker->tiles[i];
    for (unsigned i = 0; i < NELEMS(picker->savedPalette); i++) {
        picker->unfaded[i] = picker->savedUnfaded[i];
        picker->faded[i] = picker->savedFaded[i];
        SUB_BG_PALETTE[ICON_PALETTE_FIRST * ICON_PALETTE_COLORS + i] = picker->savedPalette[i];
    }
    LoadRectToBgTilemapRect(bgConfig, PICKER_BG, picker->tilemap, 0, 0, PICKER_WIDTH, PICKER_HEIGHT);
    ScheduleBgTilemapBufferTransfer(bgConfig, PICKER_BG);
    if (picker->objectsVisible)
        SUB_DISPLAY_CONTROL |= SUB_DISPLAY_OBJ;
    RemoveWindow(&picker->window);
    String_Delete(picker->text);
    Heap_Free(picker);
    sPicker = NULL;
}

static void BattleBoxPicker_Print(int x, int y)
{
    AddTextPrinterParameterizedWithColor(&sPicker->window, 1, sPicker->text, x, y, 0xFF, 0x01020F, NULL);
}

static void BattleBoxPicker_Label(const char *label, int x, int y)
{
    // English letters and digits are contiguous in the game's text encoding.
    u16 encoded[32];
    int i = 0;
    for (; label[i] && i < 31; i++) {
        char c = label[i];
        if (c >= 'A' && c <= 'Z')
            encoded[i] = 0x12B + c - 'A';
        else if (c >= 'a' && c <= 'z')
            encoded[i] = 0x145 + c - 'a';
        else
            encoded[i] = 0x1DE;
    }
    encoded[i] = 0xFFFF;
    CopyU16ArrayToString(sPicker->text, encoded);
    BattleBoxPicker_Print(x, y);
}

static int BattleBoxPicker_IconX(int slot)
{
    return PICKER_LEFT + slot % PICKER_COLUMNS * PICKER_CELL_WIDTH;
}

static int BattleBoxPicker_IconY(int slot)
{
    return PICKER_TOP + slot / PICKER_COLUMNS * PICKER_ICON_SIZE;
}

static void BattleBoxPicker_DrawIcon(int slot, struct BoxPokemon *mon)
{
    if (mon == NULL || !GetBoxMonData(mon, MON_DATA_SPECIES_EXISTS, NULL))
        return;

    u32 species = GetBoxMonData(mon, MON_DATA_SPECIES, NULL);
    BOOL egg = GetBoxMonData(mon, MON_DATA_IS_EGG, NULL) || mon->checksum_fail;
    u32 form = egg ? 0 : GetBoxMonData(mon, MON_DATA_FORM, NULL);
    u32 member = PokeIconIndexGetByMonsNumber(species, egg, form);
    u32 palette = GetMonIconPalette(species, form, egg);
    if (palette >= ICON_PALETTE_COUNT)
        return;

    // The first frame has 16 row-major 4bpp tiles. Replace transparent pixels
    // with the white shared by all three icon palettes to cover the party BG.
    u8 tiles[PICKER_ICON_SIZE * PICKER_ICON_SIZE / 2];
    ReadFromNarcMemberByIdPair(tiles, ARC_POKEICON, member, ICON_NCGR_DATA_OFFSET, sizeof(tiles));
    int x = BattleBoxPicker_IconX(slot) / 8;
    int y = BattleBoxPicker_IconY(slot) / 8;
    for (int row = 0; row < PICKER_ICON_SIZE / 8; row++) {
        u8 *dest = (u8 *)sPicker->window.pixelBuffer + ((y + row) * PICKER_WIDTH + x) * 32;
        const u8 *src = tiles + row * (PICKER_ICON_SIZE / 8) * 32;
        for (int i = 0; i < (PICKER_ICON_SIZE / 8) * 32; i++) {
            u8 pixels = src[i];
            if (!(pixels & 0x0F))
                pixels |= ICON_PALETTE_WHITE;
            if (!(pixels & 0xF0))
                pixels |= ICON_PALETTE_WHITE << 4;
            dest[i] = pixels;
        }
    }
    sPicker->iconPalette[slot] = ICON_PALETTE_FIRST + palette;
}

static void BattleBoxPicker_DrawCursor(int slot, u8 color)
{
    int x = BattleBoxPicker_IconX(slot);
    int y = BattleBoxPicker_IconY(slot) + 3;
    FillWindowPixelRect(&sPicker->window, color, x - 2, y, 2, PICKER_ICON_SIZE - 6);
    FillWindowPixelRect(&sPicker->window, color, x + PICKER_ICON_SIZE, y, 2, PICKER_ICON_SIZE - 6);
}

static void BattleBoxPicker_Upload(void)
{
    u16 tile = sPicker->window.paletteNum << 12;
    for (int i = 0; i < PICKER_TILES; i++)
        sPicker->bgTilemap[i] = tile + i;
    for (int slot = 0; slot < MONS_PER_BOX; slot++) {
        if (sPicker->iconPalette[slot] == 0)
            continue;
        int x = BattleBoxPicker_IconX(slot) / 8;
        int y = BattleBoxPicker_IconY(slot) / 8;
        for (int row = 0; row < PICKER_ICON_SIZE / 8; row++) {
            u16 *tile = sPicker->bgTilemap + (y + row) * PICKER_WIDTH + x;
            for (int col = 0; col < PICKER_ICON_SIZE / 8; col++)
                tile[col] = (tile[col] & 0x0FFF) | (sPicker->iconPalette[slot] << 12);
        }
    }
    CopyWindowPixelsToVram(&sPicker->window);
    ScheduleBgTilemapBufferTransfer(sPicker->window.bgConfig, PICKER_BG);
}

static void BattleBoxPicker_Draw(void)
{
    struct BattleBoxPicker *picker = sPicker;
    PCStorage *storage = sBattleSetup->storagePC;
    struct Window *window = &picker->window;
    FillWindowPixelBuffer(window, 1);
    FillWindowPixelRect(window, 15, 2, 1, 252, 14);
    FillWindowPixelRect(window, 15, 2, PICKER_TOP, 252, PICKER_FOOTER - PICKER_TOP);
    FillWindowPixelRect(window, 15, 2, PICKER_FOOTER + 1, 252, 14);
    BattleBoxPicker_Label("L", 8, 0);
    BattleBoxPicker_Label("R", 239, 0);

    u16 name[BOX_NAME_LENGTH + 1];
    memcpy(name, storage->box_names[picker->box], BOX_NAME_LENGTH * sizeof(u16));
    name[BOX_NAME_LENGTH] = 0xFFFF;
    CopyU16ArrayToString(picker->text, name);
    BattleBoxPicker_Print(24 + FontID_String_GetCenterAlignmentX(1, picker->text, 0, 208), 0);

    memset(picker->iconPalette, 0, sizeof(picker->iconPalette));
    for (int i = 0; i < MONS_PER_BOX; i++) {
        int origin;
        BattleBoxPicker_DrawIcon(i, BattleBoxSpike_BoxOccupant(storage, picker->box, i, &origin));
    }

    BattleBoxPicker_Label("A Select", 8, PICKER_FOOTER + 2);
    BattleBoxPicker_Label("B Back", 199, PICKER_FOOTER + 2);
    BattleBoxPicker_DrawCursor(picker->slot, 1);
    BattleBoxPicker_Upload();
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
    return BattleBoxSpike_NativeActionPage(menu);
}

static int BattleBoxPicker_Input(void *menu, struct BattleBoxSpikeMenuArgs *args)
{
    struct BattleBoxPicker *picker = sPicker;
    int keys = gSystem.newKeys;
    int touchX = gSystem.touchX;
    int touchY = gSystem.touchY;
    BOOL touch = gSystem.touchNew;
    if ((keys & (PAD_BUTTON_B | PAD_BUTTON_X)) || (touch && touchY >= PICKER_FOOTER && touchX >= 190)) {
        BattleBoxPicker_Close();
        PlaySE(SEQ_SE_DP_SELECT);
        return MENU_WAIT_FOR_PARTY_INPUT;
    }

    int box = picker->box;
    int slot = picker->slot;
    BOOL select = (keys & PAD_BUTTON_A) != 0;
    if ((keys & PAD_BUTTON_L) || (touch && touchY < PICKER_TOP && touchX < 32))
        box = (box + NUM_PC_BOXES - 1) % NUM_PC_BOXES;
    else if ((keys & PAD_BUTTON_R) || (touch && touchY < PICKER_TOP && touchX >= 224))
        box = (box + 1) % NUM_PC_BOXES;
    else if (touch && touchY >= PICKER_TOP && touchY < PICKER_FOOTER
        && touchX >= PICKER_LEFT && touchX < PICKER_LEFT + PICKER_COLUMNS * PICKER_CELL_WIDTH) {
        slot = (touchY - PICKER_TOP) / PICKER_ICON_SIZE * PICKER_COLUMNS + (touchX - PICKER_LEFT) / PICKER_CELL_WIDTH;
        select = TRUE;
    } else if (keys & PAD_KEY_LEFT)
        slot = (slot + MONS_PER_BOX - 1) % MONS_PER_BOX;
    else if (keys & PAD_KEY_RIGHT)
        slot = (slot + 1) % MONS_PER_BOX;
    else if (keys & PAD_KEY_UP)
        slot = (slot + MONS_PER_BOX - PICKER_COLUMNS) % MONS_PER_BOX;
    else if (keys & PAD_KEY_DOWN)
        slot = (slot + PICKER_COLUMNS) % MONS_PER_BOX;

    if (select) {
        int selection = BattleBoxSpike_Preview(args, box, slot);
        if (selection >= 0) {
            BattleBoxPicker_Close();
            return BattleBoxSpike_ShowAction(menu, selection);
        }
        PlaySE(SEQ_SE_DP_CUSTOM06);
    }

    if (box != picker->box) {
        picker->box = box;
        picker->slot = slot;
        BattleBoxPicker_Draw();
    } else if (slot != picker->slot) {
        BattleBoxPicker_DrawCursor(picker->slot, 15);
        picker->slot = slot;
        BattleBoxPicker_DrawCursor(slot, 1);
        BattleBoxPicker_Upload();
    }
    return MENU_WAIT_FOR_PARTY_INPUT;
}

int BattleBoxSpike_HandleMenu(void *menu)
{
    struct BattleBoxSpikeMenuArgs *args = *(struct BattleBoxSpikeMenuArgs **)menu;
    struct Window *prompt = (struct Window *)((u8 *)menu + MENU_PROMPT_WINDOW_OFFSET);
    if (!BattleBoxSpike_HasMenu(args))
        return BattleBoxSpike_NativeMenuInput(menu);
    if (sPicker != NULL)
        return BattleBoxPicker_Input(menu, args);
    if (!sReopenPicker && !(gSystem.newKeys & PAD_BUTTON_X) && !BattleBoxSpike_TappedPrompt(prompt))
        return BattleBoxSpike_NativeMenuInput(menu);
    struct BattleBoxPaletteBuffer *palette = *(void **)((u8 *)menu + MENU_PALETTE_OFFSET);
    if (BattleBoxSpike_MenuIsFading(palette))
        return MENU_WAIT_FOR_PARTY_INPUT;

    BOOL reopen = sReopenPicker;
    sReopenPicker = FALSE;
    if (sBattleSetup != NULL && sBattleSetup->storagePC != NULL && BattleBoxPicker_Open(args, prompt, palette)) {
        if (reopen) {
            sPicker->box = sBrowseBox;
            sPicker->slot = sBrowseSlot;
        }
        BattleBoxPicker_Draw();
        if (!reopen)
            PlaySE(SEQ_SE_DP_SELECT);
        return MENU_WAIT_FOR_PARTY_INPUT;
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
