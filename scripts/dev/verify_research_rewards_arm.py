#!/usr/bin/env python3
"""Check the packed Lapras reward path and the instruction mode of its imports."""

import re
import struct

from verify_abra_travel_arm import Machine, REGS, ROOT
from unicorn.arm_const import UC_ARM_REG_CPSR, UC_ARM_REG_LR, UC_ARM_REG_PC, UC_ARM_REG_R0


OVERLAY_ID = 155
LAPRAS_REWARD_ID = 25
LAPRAS = 131
REWARD_SENT_TO_PC = 7
SAVE, FLAGS, DEX, BAG, TRIAL, RECEIPT = range(0x03020000, 0x03026000, 0x1000)


class ResearchRewardMachine(Machine):
    def __init__(self):
        super().__init__()
        rom = (ROOT / "test.nds").read_bytes()
        fat, _, table = struct.unpack_from("<3I", rom, 0x48)
        _, self.worker_address, size, bss, _, _, file_id, _ = struct.unpack_from(
            "<8I", rom, table + 32 * OVERLAY_ID
        )
        start, end = struct.unpack_from("<2I", rom, fat + 8 * file_id)
        self.worker = rom[start:end]
        assert self.worker_address == 0x023C0400 and size == len(self.worker) and bss == 0
        assert self.worker == (ROOT / "build/output_ResearchRewardsWorker.bin").read_bytes()

        names = (
            "HandleLoadOverlay", "UnloadOverlayByID", "SavArray_Flags_get", "SaveData_GetDexPtr",
            "GetCaughtFlag", "Sav2_Bag_get", "Bag_HasItem", "sys_AllocMemory", "Sav2_Bag_copy",
            "Bag_TakeItem", "GiveMonWithStorage", "sys_FreeMemoryEz",
        )
        linker = (ROOT / "build/rom_gen.ld").read_text()
        self.imports = {}
        for name in names:
            match = re.search(rf"^{name} = (0x[0-9a-fA-F]+)", linker, re.MULTILINE)
            assert match, name
            self.imports[int(match[1], 16) & ~1] = name
        self.events = []

    def hook(self, uc, address, size, unused):
        name = getattr(self, "imports", {}).get(address)
        if name is None:
            return super().hook(uc, address, size, unused)

        assert uc.reg_read(UC_ARM_REG_CPSR) & 0x20, f"{name} entered in ARM mode at {address:#010x}"
        r0, r1, r2, r3 = (uc.reg_read(reg) for reg in REGS)
        result = 0
        if name == "HandleLoadOverlay":
            assert (r0, r1) == (OVERLAY_ID, 2)
            uc.mem_write(self.worker_address, self.worker)
            result = 1
        elif name == "UnloadOverlayByID":
            assert r0 == OVERLAY_ID
            uc.mem_write(self.worker_address, bytes(len(self.worker)))
        elif name == "SavArray_Flags_get":
            assert r0 == SAVE
            result = FLAGS
        elif name == "SaveData_GetDexPtr":
            assert r0 == SAVE
            result = DEX
        elif name == "GetCaughtFlag":
            assert (r0, r1) == (DEX, LAPRAS)
        elif name == "Sav2_Bag_get":
            assert r0 == SAVE
            result = BAG
        elif name == "Bag_HasItem":
            assert r0 == BAG and r2 == 1
            result = 1
        elif name == "sys_AllocMemory":
            result = TRIAL
        elif name == "Sav2_Bag_copy":
            assert (r0, r1) in ((BAG, TRIAL), (TRIAL, BAG))
        elif name == "Bag_TakeItem":
            assert r0 == TRIAL and r2 == 1
            result = 1
        elif name == "GiveMonWithStorage":
            assert (r1, r2, r3) == (SAVE, LAPRAS, 10)
            result = 2
        elif name == "sys_FreeMemoryEz":
            assert r0 == TRIAL
        self.events.append(name)
        uc.reg_write(UC_ARM_REG_R0, result)
        uc.reg_write(UC_ARM_REG_PC, uc.reg_read(UC_ARM_REG_LR))


if __name__ == "__main__":
    machine = ResearchRewardMachine()
    assert machine.call("ResearchReward_Redeem", SAVE, LAPRAS_REWARD_ID, RECEIPT) == REWARD_SENT_TO_PC
    assert struct.unpack("<4H", machine.uc.mem_read(RECEIPT, 8)) == (0, 1, LAPRAS, 1)
    assert machine.events[-4:] == ["GiveMonWithStorage", "Sav2_Bag_copy", "sys_FreeMemoryEz", "UnloadOverlayByID"]
    print("Packed Lapras claim reached resident delivery and bag routines in Thumb mode.")
