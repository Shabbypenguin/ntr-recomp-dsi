# Wiring the DSi kit into a recomp

What a host game (an ntr-recomp port) needs for a DSiWare or DSi-enhanced title, and for the ARM7 recompile.
Four Swords Recomp (`KQ9E`) is the worked example: `integration/patches/` holds its changes in order, and the
`host/` files show the engine changes with their history (`git log -p host/`).

## 1. Run the title in DSi mode

- **Hardware model:** run on `melonDS::DSi` with the FreeBIOS DSi images (patch 0001, `runtime.cpp`).
- **BIOS calls:** route the ARM9's DSi SWIs through `host/runtime/src/swi.cpp` and the ARM7's through
  `arm7_hle_swi` (0001, then 0007 makes it shared by the interpreter and the recompiled ARM7) into
  `src/runtime/dsi_swi.cpp`.
- **ROM layout:** `host/common/src/rom.cpp` reads TWL autoload entries (16 bytes) and the ARM9i/ARM7i modules;
  `host/recompiler/src/program.cpp` places the ARM9i module at its run address.

## 2. Boot DSiWare without a NAND dump

- `src/runtime/vnand.cpp` builds the eMMC; `host/runtime/src/melon_platform.cpp` serves it to melonDS as the
  NAND file (`kVirtualNandPath`). The title's `public.sav` is the save the host loads and stores
  (`save_dirty()` / `take_save()`).
- After melonDS's direct boot, call `setup_dsiware_boot()` (`src/runtime/dsiware_boot.cpp`) for the launch state
  the DSi menu would have set (patch 0002).
- Retail dumps are modcrypted: `vnand::modcrypt_decrypt()` (or the setup's normalisation) removes it.

## 3. Recompile the ARM7 (optional, recommended)

Follow `docs/ARM7.md`. In short:

1. **Recompiler:** the `host/recompiler/` history adds ARMv4T modules (PC loads do not switch ARM/Thumb), the
   ARM7, ARM7i A and ARM7i B modules read from the ROM, and the ARM halfword jump-table pattern.
2. **Seeds:** run `tools/arm7_seeds.py` on the ROM to make the game's `arm7.txt` (Four Swords':
   `examples/kq9e/config/arm7.txt`). Run a `KQ9E_TRACE_ENTRY` build with `NTR_ARM7_TRACE=N` to list entry points that still fall back to
   the interpreter, seed them, rebuild; repeat until only boot stubs remain.
3. **Runtime:** add `src/runtime/arm7core.*` and wire it in as patch 0007 does (`runtime.cpp`,
   `runtime_internal.hpp`, `nitro.h`). Recompiled ARM7 is on by default (patch 0008); `NTR_ARM7=interp` falls back
   to melonDS's interpreter and `NTR_ARM7_INTERP=lo-hi` interprets chosen ranges for bisection.
4. **SDK hooks:** the ARM7 SDK's `OS_InitContext`, `OS_SaveContext`, `OS_LoadContext` and `OS_IrqHandler` are
   replaced (threads on host fibers, native IRQ dispatch). The addresses and IRQ table locations are per game:
   Four Swords' are in `examples/kq9e/hooks.txt` and `kq9e_arm7_irq_handler` in `examples/kq9e/kq9e_hooks.cpp`.
   Finding them by code pattern instead of by hand is open work.

**Check it** the way Four Swords was checked: frame hashes and screenshots against `NTR_ARM7=interp`, an audio
comparison, a savestate round trip (`NTR_STATE_TEST`), and a netplay session with rollback.

## 4. Mods on DSi ROMs

`src/common/rom_patch.cpp` (`patch_nitrofs`) replaces NitroFS files in an in-memory ROM and, for TWL ROMs,
rebuilds the digest tables, header HMAC and CRC so the patched ROM still validates.
