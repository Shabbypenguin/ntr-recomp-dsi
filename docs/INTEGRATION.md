# Wiring the DSi kit into a recomp

What a host game (an ntr-recomp port) needs for a DSiWare or DSi-enhanced title, and for the ARM7 recompile.
Four Swords Recomp (`KQ9E`) is the worked example: `integration/patches/` holds its changes in order, and the
`ds/` files show the engine changes with their history (`git log -p --follow <file>`). `docs/LAYERS.md`
says which folder holds what.

## 1. Run the title in DSi mode

- **Hardware model:** run on `melonDS::DSi` with the FreeBIOS DSi images (patch 0001, `runtime.cpp`).
- **BIOS calls:** route the ARM9's DSi SWIs through `ds/runtime/src/swi.cpp` and the ARM7's through
  `arm7_hle_swi` (0001, then 0007 makes it shared by the interpreter and the recompiled ARM7) into
  `dsi/runtime/dsi_swi.cpp`.
- **ROM layout:** `ds/common/src/rom.cpp` reads TWL autoload entries (16 bytes) and the ARM9i/ARM7i modules;
  `dsi/recompiler/twl_modules.cpp` places the ARM9i module at its run address.

## 2. Boot DSiWare without a NAND dump

- `dsi/dsiware/vnand.cpp` builds the eMMC; `ds/runtime/src/melon_platform.cpp` serves it to melonDS as the
  NAND file (`kVirtualNandPath`). The title's `public.sav` is the save the host loads and stores
  (`save_dirty()` / `take_save()`).
- After melonDS's direct boot, call `setup_dsiware_boot()` (`dsi/dsiware/dsiware_boot.cpp`) for the launch state
  the DSi menu would have set (patch 0002).
- Retail dumps are modcrypted: `ntr::dsi::modcrypt_decrypt()` (or the setup's normalisation) removes it.

## 3. Recompile the ARM7 (optional, recommended)

Follow `docs/ARM7.md`. In short:

1. **Recompiler:** the `ds/recompiler/` history adds ARMv4T modules (PC loads do not switch ARM/Thumb), the
   ARM7, ARM7i A and ARM7i B modules read from the ROM, and the ARM halfword jump-table pattern.
2. **Seeds:** run `dsi/tools/arm7_seeds.py` on the ROM to make the game's `arm7.txt` (Four Swords':
   `games/fsae/config/arm7.txt`). Run a `KQ9E_TRACE_ENTRY` build with `NTR_ARM7_TRACE=N` to list entry points that still fall back to
   the interpreter, seed them, rebuild; repeat until only boot stubs remain.
3. **Runtime:** add `dsi/runtime/arm7core.*` and wire it in as patch 0007 does (`runtime.cpp`,
   `runtime_internal.hpp`, `nitro.h`). Recompiled ARM7 is on by default (patch 0008); `NTR_ARM7=interp` falls back
   to melonDS's interpreter and `NTR_ARM7_INTERP=lo-hi` interprets chosen ranges for bisection.
4. **SDK hooks:** the ARM7 SDK's `OS_InitContext`, `OS_SaveContext`, `OS_LoadContext` and `OS_IrqHandler` are
   replaced (threads on host fibers, native IRQ dispatch). The addresses and IRQ table locations are per game:
   Four Swords' are in `games/fsae/hooks.txt` and `kq9e_arm7_irq_handler` in `games/fsae/kq9e_hooks.cpp`.
   Finding them by code pattern instead of by hand is open work.

5. **BIOS calls:** with the game recompiled, check what is still interpreted with `NTR_INTERP_CENSUS=<file>`. In Four
   Swords almost all of it was two FreeBIOS calls, now native at FreeBIOS's exact cycle cost (patches 0009, 0010)
   with a startup check of the loaded BIOS and a fallback (0012). A wrong cycle count passes every result check
   and then desyncs much later, so measure the cost against the BIOS you load.
6. **ARM9 boot stubs:** if the census shows ARM9 code at `0x01FF8000` during boot, it is NitroSDK's temporary
   ITCM handshake code, overwritten later by the real ITCM image. Handle it as patch 0011 does; never seed those
   addresses from the final image. The addresses patch 0011 matches are Four Swords' own; find your game's.
   `docs/ITCM_FALLBACK.md` has the details.

**Check it** the way Four Swords was checked: frame hashes and screenshots against `NTR_ARM7=interp`, an audio
comparison, a savestate round trip (`NTR_STATE_TEST`), and a netplay session with rollback.

Patches 0013-0015 add the census and make interpreter fallbacks loud by default (`NTR_INTERP_QUIET` silences
them). `docs/RECOMP_FORKING.md` covers the whole approach in more depth.

Patches 0022-0031 bring the engine up to FSAE-Recomp `8fa6515`: bounds and hardening fixes, scheduler speed,
dirty-page rollback (with `NTR_RB_VERIFY=1` to check it), `ntr::on_interpreted`, and a fix for dirty pages written
through a main RAM mirror. Apply them in order, after 0021. The native SPU mixer is not part of this kit, so
FSAE-Recomp's PCM8/PCM16/noise support for it (`5f55237`) is not here.

Patches 0032-0036 point a host at the layered files (module selection, DSi registration, new sources).

## 4. Mods on DSi ROMs

`ds/common/src/rom_patch.cpp` (`patch_nitrofs`) replaces NitroFS files in an in-memory ROM and, for TWL ROMs,
rebuilds the digest tables, header HMAC and CRC so the patched ROM still validates.

## 5. DSi AES (optional)

`dsi/runtime/dsi_aes.*` is a native AES-CTR model of the DSi crypto engine and `aes_shadow.*` compares it against
melonDS while melonDS stays in charge (patch 0016). In Four Swords every operation was CTR on key slot 3, the
console-unique eMMC key; `docs/STORAGE.md` has the measurements. Patch 0017 adds the virtual NAND's save image to
rollback snapshots.

## 6. Other recent pieces

- **CIA input** (patch 0018): Setup accepts an unencrypted `.cia` and extracts the game with `dsi/dsiware/cia.*`.
- **A second region** (0019): the European dump (`KQ9V`) runs from a config derived with `games/fsae/tools/make_eu_config.py`.
- **Rollback and saves** (0020): a rollback invalidates the other snapshots, saves are acknowledged only on
  success, and the virtual NAND's overlay is part of the saved state.
- **Module identity** (0021): the generated game module records which ROM it was built from, so a module built from
  one dump isn't loaded with another.
- **ARM7 state loads** no longer force a full page remap (in `arm7core.cpp`'s history), which matters for rollback.
