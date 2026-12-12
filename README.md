# ntr-recomp-dsi

DSi support for static recompilations on the ntr-recomp engine from
[FFCCEOT-Recomp](https://github.com/JonathanDC64/FFCCEOT-Recomp): what it takes to run a **DSiWare or
DSi-enhanced title** as a recompiled PC program, plus the **ARM7 recompile** (both CPUs as native code, the DSi's
ARM7i code included).

It was built for **Four Swords Recomp** (The Legend of Zelda: Four Swords Anniversary Edition, `KQ9E`, DSiWare)
and extracted from that project so other DSi recomps can reuse it.

> **Status: source kit, not a standalone library yet.** The code is organised and its full history kept, but
> it still builds inside a Four Swords Recomp style tree (ntr-recomp + melonDS). `docs/INTEGRATION.md` lists
> what a host game has to wire up.

## What it gives a DSi recomp

- **No NAND dump or console keys for players.** The DSi NAND is a **virtual eMMC** built on the fly around the
  title and its save, and the DSi BIOS calls that melonDS's FreeBIOS images lack (RSA, SHA-1, the ARM7 sound
  pitch table) are done natively.
- **DSi ROM handling:** the TWL header and its 16-byte autoload entries, the ARM9i/ARM7i modules, modcrypt
  decryption, and **re-signing**: when mods change files, the TWL digest tables and header HMAC are rebuilt with
  a key derived from the player's own ROM (none ship).
- **DSiWare launch state** that melonDS's direct boot skips (device list, TWL settings, boot type, SCFG access).
- **ARM7 recompile:** ARMv4T rules in the recompiler, the ARM7 and ARM7i modules found straight from the ROM, a
  separate function table per CPU, the DSi shared-RAM (NWRAM) mapping as the ARM7 sees it, native BIOS calls and
  IRQ entry, a hand-off between interpreted and recompiled code, and a seed generator. Validated on Four Swords
  against the interpreter (frames, audio, save/reload, 2-player netplay with rollback) on Linux and Windows.

## What's in it

| Path | What it is |
|---|---|
| `src/runtime/vnand.*`, `third_party_aes/` | Virtual DSi NAND (FAT16 eMMC, AES-CTR encrypted as on a console, no$gba footer) |
| `src/runtime/dsiware_boot.*` | DSiWare launch state after melonDS's direct boot |
| `src/runtime/dsi_swi.*` | DSi BIOS calls FreeBIOS doesn't implement |
| `src/runtime/arm7core.*`, `arm7_state.hpp` | The recompiled ARM7: its CPU, page tables, fibers, BIOS/IRQ handling, interpreter hand-off |
| `src/common/rom_patch.*`, `sha1.cpp` | NitroFS patching with TWL re-signing (used by mods) |
| `host/common/`, `host/recompiler/`, `host/runtime/` | Upstream ntr-recomp files changed for DSi and the ARM7, with their full history |
| `integration/patches/` | Changes to the host runtime, hooks and build, one patch per original commit |
| `tools/arm7_seeds.py` | Generates ARM7 function seeds from the ROM's ARM7 modules |
| `tools/rominfo/` | ROM identity and NitroFS extraction tool |
| `tools/dsd_prep.py`, `patches/dsd-twl.diff` | Research tooling: makes a TWL ROM readable by ds-decomp (dsd) |
| `patches/melonDS-dsi.diff` | Debug patch for melonDS used while bringing the game up (ARM7 instruction ring) |
| `examples/kq9e/` | Four Swords' ARM7 seed list and hook lines |
| `docs/ARM7.md` | The ARM7 recompile: plan, findings and checks |

## How the history is laid out

- **Root commit (2026-10-17, JonathanDC64):** the upstream files this kit changes, exactly as upstream had them;
  every later diff under `host/` is a DSi or ARM7 change.
- **2026-12-04, Claude:** DSi mode, TWL layout and ARM9i (`bc457c9`), virtual NAND and DSiWare boot
  (`9213ef6`), on to gameplay.
- **2026-12-05 to 12-06, Claude:** the ARM7 recompile, C1-C2 (`fd478e4`) and C3-C4 (`3accdbf`).
- **2026-12-09, "Work between the Dec 6 handoff and the FSAE-Recomp baseline" (`08bc0c7`):** Antigravity's
  Windows verification ([ARM7-WIN], recompiled ARM7 on by default) and the mod re-signing ([MODS]); that period
  has no finer history.
- **2026-12-09 onwards, FSAE-Recomp (OpenCode agents):** e.g. `68cb3b5`, KQ9E in the known-ROM table.

Every commit ends with an `Origin:` line naming its source repository and commit.

## Licence

GPL-3.0, as the project it comes from (see `LICENSE` and `NOTICE.md`). tiny-AES-c under
`src/runtime/third_party_aes/` is public domain (Unlicense).
