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
struct BattleBoxSpikeMenuArgs;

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
struct BoxPokemon *LONG_CALL BattleBoxSpike_BoxOccupant(PCStorage *storage, int box, int slot, int *origin);
int LONG_CALL BattleBoxSpike_Preview(struct BattleBoxSpikeMenuArgs *args, int box, int boxSlot);

#endif
