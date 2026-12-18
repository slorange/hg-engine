"""Exercise Ability preview, cancellation and delivery in the packed item worker."""

from verify_bottle_caps_arm import (
    BottleCapMachine, CALLBACK, F, ITEM_USE_CB, MENU, REGS,
    UC_ARM_REG_LR, UC_ARM_REG_PC, UC_ARM_REG_R0, USE_ITEM_SELECT_MON,
)

WAIT_TEXT, YES_NO_INIT = 24, 26
CAPSULE, PATCH = 645, 1606
ABILITY = F['MON_DATA_ABILITY']
HIDDEN, SWAP = F['MON_DATA_RESERVED_113'], F['MON_DATA_RESERVED_114']
NAMES = 0x030A5000


class AbilityMachine(BottleCapMachine):
    def __init__(self):
        super().__init__()
        self.regular = [50, 91]
        self.hidden = 107
        self.ivs.update({ABILITY: 50, HIDDEN: 0, SWAP: 0, F['MON_DATA_PERSONALITY']: 0,
                         F['MON_DATA_SPECIES']: 133, F['MON_DATA_FORM']: 0})
        self.names = []
        self.templates = []
        self.bag_ok = True

    def select(self, button):
        assert not self.menu_actions and self.uc.mem_read(MENU + 0xC62, 1)[0] == YES_NO_INIT
        assert self.templates[-1] == 265 and self.messages[-1] == 0xFFFFFFFF
        callback = self.r32(MENU + 0xC58 + 4 * button)
        assert callback == self.symbols[('PartyMenu_ConfirmAbility', 'PartyMenu_ReturnToItemPicker')[button]]
        return self.call(callback, MENU)

    def hook(self, uc, addr, size, unused):
        name = getattr(self, 'native', {}).get(addr)
        r0, r1, r2, _ = (uc.reg_read(reg) for reg in REGS)
        result = 0
        if name == 'PokeFormNoPersonalParaGet':
            result = self.regular[r2 - 24]
        elif name == 'GetMonHiddenAbility':
            result = self.hidden
        elif name == 'NewMsgDataFromNarc':
            assert (r1, r2) == (27, 720)
            result = NAMES
        elif name in ('NewString_ReadMsgData', 'ReadMsgDataIntoString') and r0 == NAMES:
            self.names.append(r1)
            result = 0x030A4000
        elif name == 'ReadMsgDataIntoString':
            self.templates.append(r1)
        elif name == 'SetMonData':
            self.ivs[r1] = int.from_bytes(uc.mem_read(r2, 1 if r1 == HIDDEN else 2), 'little')
        elif name == 'Bag_TakeItem' and not self.bag_ok:
            result = 0
        elif name not in ('DestroyMsgData', 'BufferBoxMonNickname'):
            return super().hook(uc, addr, size, unused)
        uc.reg_write(UC_ARM_REG_R0, result)
        uc.reg_write(UC_ARM_REG_PC, uc.reg_read(UC_ARM_REG_LR))


def main():
    m = AbilityMachine()
    for item, target in [(CAPSULE, 91), (PATCH, 107), (PATCH, 91), (CAPSULE, 50)]:
        before, bag = m.ivs.copy(), m.consumed.copy()
        assert m.open(item) == WAIT_TEXT and not m.loaded
        assert m.names[-2:] == [before[ABILITY], target]
        assert m.select(1) == USE_ITEM_SELECT_MON
        assert m.ivs == before and m.consumed == bag
        assert m.open(item) == WAIT_TEXT and m.select(0) == ITEM_USE_CB
        assert m.ivs[ABILITY] == target and m.consumed == bag + [item]
        assert m.templates[-1] == 193 and m.names[-1] == target and m.messages[-1] == 0xFFFFFFFF
        assert m.r32(CALLBACK) == m.symbols['PartyMenu_WaitForItemResult']
        if item == PATCH and target == 107:
            assert m.open(CAPSULE) == ITEM_USE_CB and m.messages[-1] == 102
            assert m.consumed == bag + [item]

    before, bag = m.ivs.copy(), m.consumed.copy()
    m.bag_ok = False
    assert m.open(PATCH) == WAIT_TEXT and m.select(0) == ITEM_USE_CB
    assert m.ivs == before and m.consumed == bag and m.messages[-1] == 102
    m.bag_ok = True
    m.regular[1] = 0
    m.hidden = 0
    for item in (CAPSULE, PATCH):
        assert m.open(item) == ITEM_USE_CB and m.messages[-1] == 102 and not m.menu_actions
    m.hidden = 300
    m.egg = True
    assert m.open(PATCH) == ITEM_USE_CB and m.ivs == before and m.consumed == bag
    m.egg = False
    assert m.open(PATCH) == WAIT_TEXT and m.select(0) == ITEM_USE_CB
    assert m.ivs[ABILITY] == 300 and m.names[-1] == 300
    print('OK: Ability previews, cancellation, Capsule, Patch reversal, invalid targets and failed removal')


if __name__ == '__main__':
    main()
