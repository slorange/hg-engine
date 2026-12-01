#!/usr/bin/env python3
"""Exercise packed Bottle Cap menu actions with native UI and inventory adapters."""
import struct

import ndspy.rom

from verify_abra_travel_arm import Machine, REGS, ROOT
from verify_encounter_overlay import F, symbols
from unicorn.arm_const import UC_ARM_REG_LR, UC_ARM_REG_PC, UC_ARM_REG_R0

MENU, ARGS, MON, STATE = 0x030A0000, 0x030A1000, 0x030A2000, 0x030A3000
ITEM_ID = ARGS + 0x28
CALLBACK = MENU + 0xC54
BUTTON_SELECTION = MENU + 0xC95
BOTTLE_CAP, GOLD_BOTTLE_CAP, FLAME_PLATE = 795, 796, 298
CONTEXT_INPUT, USE_ITEM_SELECT_MON, ITEM_USE_CB = 2, 4, 5
IV_FIELDS = [F[f'MON_DATA_{stat}_IV'] for stat in ('HP', 'ATK', 'DEF', 'SPATK', 'SPDEF', 'SPEED')]


class BottleCapMachine(Machine):
    def __init__(self):
        super().__init__()
        rom = ndspy.rom.NintendoDSRom.fromFile(str(ROOT / 'test.nds'))
        resident = struct.unpack_from('<8I', rom.arm9OverlayTable, 129 * 32)
        self.uc.mem_write(resident[1], bytes(rom.files[resident[6]]))
        entry = struct.unpack_from('<8I', rom.arm9OverlayTable, 149 * 32)
        assert entry[0:2] == (149, 0x023C0400) and entry[2] <= 0x3C00 and entry[3] == 0
        self.start, self.worker = entry[1], bytes(rom.files[entry[6]])
        assert self.worker == (ROOT / 'build/output_PartyMenu_HandleUseItemOnMon.bin').read_bytes()
        linked = symbols(ROOT / 'build/PartyMenu_HandleUseItemOnMon_linked.o')
        assert linked['PartyMenu_HandleUseItemOnMon_Internal'][0] == self.start | 1
        self.native = {addr & ~1: name for name, addr in self.symbols.items() if addr & 1}
        self.loaded = self.egg = self.fail_load = False
        self.events, self.menu_actions, self.messages, self.consumed, self.box_writes = [], [], [], [], []
        self.ivs = dict.fromkeys(IV_FIELDS, 12)
        self.w32(MENU + 0x654, ARGS)
        self.uc.mem_write(ARGS + 0x24, bytes([5]))  # PARTY_MENU_CONTEXT_USE_ITEM

    def hook(self, uc, addr, size, unused):
        name = getattr(self, 'native', {}).get(addr)
        r0, r1, r2, _ = (uc.reg_read(reg) for reg in REGS)
        result = 0
        if name == 'IsOverlayLoaded':
            assert r0 == 149
            result = self.loaded
        elif name == 'HandleLoadOverlay':
            assert (r0, r1) == (149, 2) and not self.loaded
            if not self.fail_load:
                self.events.append('load')
                self.uc.mem_write(self.start, self.worker)
                self.loaded = result = True
        elif name == 'UnloadOverlayByID':
            assert r0 == 149 and self.loaded
            self.events.append('unload')
            self.loaded = False
            self.uc.mem_write(self.start, bytes([0xDE]) * len(self.worker))
        elif name == 'Party_GetMonByIndex':
            result = MON
        elif name == 'GetMonData':
            result = int(self.egg) if r1 == F['MON_DATA_IS_EGG'] else self.ivs[r1]
        elif name == 'SetMonData':
            self.ivs[r1] = uc.mem_read(r2, 1)[0]
        elif name == 'SetBoxMonData':
            self.box_writes.append((r1, uc.mem_read(r2, 1)[0]))
        elif name == 'Bag_TakeItem':
            assert r2 == 1
            self.consumed.append(r1)
            result = 1
        elif name == 'PartyMenu_PrintMessageOnWindow34':
            self.messages.append(r1)
        elif name == 'ListMenuItems_AddItem':
            self.menu_actions.append(r2)
        elif name in ('ListMenuItems_New', 'String_New', 'NewString_ReadMsgData'):
            result = 0x030A4000
        elif name in (
            'AddTextPrinterParameterizedWithColor', 'AddWindow', 'ClearFrameAndWindow2',
            'CopyU16ArrayToString', 'FillBgTilemapRect', 'FillWindowPixelBuffer',
            'FillWindowPixelRect', 'FontID_String_GetCenterAlignmentX',
            'PartyMenu_CopyMonWindowsToVram', 'PartyMenu_DeleteContextMenuAndList',
            'PartyMenu_DisableMainScreenBlend_AfterYesNo', 'PartyMenu_LoadMonDrawState',
            'PartyMenu_OpenItemContextMenu', 'PartyMenu_PrintMessageOnWindow32',
            'PartyMenu_RedrawMonWindows', 'RecalcPartyPokemonStats', 'RemoveWindow',
            'ScheduleBgTilemapBufferTransfer', 'ScheduleWindowCopyToVram',
            'SetStringAsPlaceholder', 'StringExpandPlaceholders', 'String_Delete',
            'TextPrinterCheckActive', 'sub_0207E068',
        ):
            pass
        else:
            return super().hook(uc, addr, size, unused)
        uc.reg_write(UC_ARM_REG_R0, int(result))
        uc.reg_write(UC_ARM_REG_PC, uc.reg_read(UC_ARM_REG_LR))

    def open(self, item):
        self.menu_actions.clear()
        self.uc.mem_write(ITEM_ID, struct.pack('<H', item))
        return self.call('PartyMenu_HandleUseItemOnMon', MENU)

    def select(self, button):
        self.uc.mem_write(BUTTON_SELECTION, bytes([button]))
        self.call(self.menu_actions[button], MENU, STATE)
        return self.r32(STATE)


def main():
    m = BottleCapMachine()
    apply = m.symbols['PartyMenu_ApplyBottleCap']
    cancel = m.symbols['PartyMenu_CancelBottleCap']
    retry = m.symbols['PartyMenu_WaitForBottleCapRetry']
    success = m.symbols['PartyMenu_WaitForItemResult']

    assert m.open(BOTTLE_CAP) == CONTEXT_INPUT and not m.loaded
    assert m.menu_actions == [apply] * 3 + [cancel] + [apply] * 3
    assert m.select(4) == ITEM_USE_CB and not m.loaded
    assert m.ivs == dict.fromkeys(IV_FIELDS, 12) | {F['MON_DATA_SPATK_IV']: 31}
    assert m.consumed == [BOTTLE_CAP] and m.r32(CALLBACK) == success
    assert m.events == ['load', 'unload'] * 2
    assert m.call(m.r32(CALLBACK), MENU) == ITEM_USE_CB

    assert m.open(GOLD_BOTTLE_CAP) == CONTEXT_INPUT
    assert m.menu_actions == [apply, cancel]
    assert m.select(1) == USE_ITEM_SELECT_MON and m.consumed == [BOTTLE_CAP]
    assert m.open(GOLD_BOTTLE_CAP) == CONTEXT_INPUT
    assert m.select(0) == ITEM_USE_CB and set(m.ivs.values()) == {31}
    assert m.consumed == [BOTTLE_CAP, GOLD_BOTTLE_CAP]
    assert m.open(GOLD_BOTTLE_CAP) == CONTEXT_INPUT and m.select(0) == ITEM_USE_CB
    assert m.consumed == [BOTTLE_CAP, GOLD_BOTTLE_CAP] and m.r32(CALLBACK) == retry
    assert m.call(m.r32(CALLBACK), MENU) == ITEM_USE_CB and not m.loaded

    m.egg = True
    assert m.open(BOTTLE_CAP) == ITEM_USE_CB and m.messages[-1] == 102
    assert not m.menu_actions and m.r32(CALLBACK) == retry
    m.egg = False
    assert m.open(FLAME_PLATE) == ITEM_USE_CB and m.r32(CALLBACK) == success
    assert m.box_writes == [(F['MON_DATA_HIDDEN_POWER_TYPE'], 10)] and not m.loaded

    m.fail_load = True
    assert m.open(BOTTLE_CAP) == USE_ITEM_SELECT_MON and not m.loaded
    assert m.consumed == [BOTTLE_CAP, GOLD_BOTTLE_CAP]
    print('OK: packed overlay 149, resident callbacks, Bottle Cap apply/cancel/retry, egg and Plate paths')


if __name__ == '__main__':
    main()
