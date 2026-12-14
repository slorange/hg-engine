#ifndef BATTLE_BOX_PICKER_H
#define BATTLE_BOX_PICKER_H

#include "pokemon_storage_system.h"

#define BATTLE_BOX_PICKER_ADDRESS 0x023C0400
#define SUB_DISPLAY_CONTROL (*(volatile u32 *)0x04001000)
#define SUB_DISPLAY_BG0 (1 << 8)
#define PICKER_HIDDEN_PLANES 0x1E00
#define SUB_DISPLAY_PLANES (PICKER_HIDDEN_PLANES | SUB_DISPLAY_BG0)

enum {
    BATTLE_BOX_PICKER_ACTIVE = -1,
    BATTLE_BOX_PICKER_CLOSED = -2,
};

struct Window;
struct BattleBoxPicker;
struct BattleSystem;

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

// Resident state shared by picker preview and the later confirm/cancel hooks.
struct BattleBoxRoster {
    struct BattleBoxLoan loans[6];
    struct PartyPokemon *displaced;
    u32 entered;
    int boxOccupant[6];
    int previewOrigin;
    int previewRow;
    int previewSlot;
    int browseBox;
    int browseSlot;
    BOOL previewReplacesRow;
    u8 previousSelection;
    u8 previousSlotMap;
    struct PartyPokemon previewOriginal;
};

struct BattleBoxPaletteBuffer {
    u16 *unfaded;
    u16 *faded;
    u32 size;
    u8 fadeState[8];
};

struct BattleBoxPickerApi {
    BOOL (*open)(u32 heap, const struct Window *prompt, const struct BattleBoxPaletteBuffer *palette,
        PCStorage *storage, int box, int slot);
    int (*input)(struct BattleBoxSpikeMenuArgs *args, u32 *actionPlanes);
    void (*close)(u32 *actionPlanes);
};

extern struct BattleBoxPicker *gBattleBoxPicker;
extern struct BattleBoxRoster gBattleBoxRoster;
void LONG_CALL BattleBoxSpike_RecordSendOut(struct BattleSystem *battle, int client, int slot);

#endif
