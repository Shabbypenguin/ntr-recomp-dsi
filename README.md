# ntr-recomp-dsi

**DSi support for Nintendo DS static recompilations: run DSiWare and DSi-enhanced games as native PC programs,
with both of the console's CPUs recompiled and no console dumps needed from players.**

A static recompilation (a "recomp") translates a game's original machine code into C and compiles it into a
normal PC program, instead of emulating the console. The DS recomp engine this builds on, **ntr-recomp** (from
[FFCCEOT-Recomp](https://github.com/JonathanDC64/FFCCEOT-Recomp)), was made for plain DS games. It recompiles the
main ARM9 CPU, and the DS hardware, including the second ARM7 CPU, is modelled by melonDS.

DSi titles need more than that: a different ROM layout, extra code modules, encryption, a NAND file system the game
expects to find, and BIOS functions the open replacement BIOS doesn't have. This repository is everything that was
needed to get a DSiWare title running that way, plus the **ARM7 recompile**, which turns the second CPU into native
code as well.

It was built for **Four Swords Recomp**, a PC port of *The Legend of Zelda: Four Swords Anniversary Edition*
(DSiWare, game code `KQ9E`), and pulled out of that project so other DSi recomps can use it.

> **About this code: it was written with AI.** Nearly all of it was written by AI coding agents (Anthropic's
> Claude in chat sessions, Google's Antigravity, and agents run through OpenCode), directed, reviewed and
> play-tested by the project owner. Some projects do not accept AI-written code, so check a project's policy
> before offering this code to it. melonDS, for example, does not accept AI contributions.

---

## Contents

- [What it gives a DSi recomp](#what-it-gives-a-dsi-recomp)
- [No console dumps](#no-console-dumps)
- [The ARM7 recompile](#the-arm7-recompile)
- [Status](#status)
- [Who it's for](#who-its-for)
- [Repository layout](#repository-layout)
- [Where things came from (history)](#where-things-came-from-history)
- [Using it in another game](#using-it-in-another-game)
- [Known limits](#known-limits)
- [FAQ](#faq)
- [Credits and licence](#credits-and-licence)

---

## What it gives a DSi recomp

- **DSi ROM handling.** The DSi ("TWL") header and its 16-byte autoload entries; the extra ARM9i and ARM7i code
  modules; removal of modcrypt, the encryption on retail DSi ROMs.
- **A virtual NAND.** DSiWare expects to be installed on the console's internal storage (an encrypted eMMC holding a
  FAT16 file system). `vnand.cpp` builds that storage on the fly around the game and its save, so players don't need
  a NAND dump.
- **DSiWare launch state.** When the DSi menu starts a DSiWare title it leaves information in memory that the game
  relies on: which storage devices exist, the boot type, the system settings, and access rights to the SD/MMC
  controller. melonDS's "direct boot" skips some of this; `dsiware_boot.cpp` fills it in. Among other things, the
  game's save code only runs when the boot type says it was started from the menu.
- **DSi BIOS functions.** The DSi BIOS adds RSA and SHA-1 functions and changes how the sound pitch table is read.
  The open replacement BIOS (FreeBIOS) doesn't have these; `dsi_swi.cpp` provides them natively, for both CPUs.
- **Mod-safe ROM patching.** `rom_patch.cpp` replaces files inside the game's file system in memory and, for DSi
  ROMs, rebuilds the digest tables and header signature so the patched ROM still validates. The key for that is
  derived from the player's own ROM; none ships here.
- **The ARM7 recompile** (below).

## No console dumps

Players need only their own copy of the game:

- **BIOS:** melonDS's built-in FreeBIOS images (DS and DSi), with the missing DSi functions done by `dsi_swi.cpp`.
- **Firmware:** melonDS's generated default firmware.
- **NAND:** the virtual NAND from `vnand.cpp`.

The DSi crypto constants used (the key scrambler and the NAND key derivation) are the same public values melonDS
itself uses. No console-unique keys are included or needed.

## The ARM7 recompile

The DS and DSi have two CPUs. Recomps normally recompile only the main ARM9 and leave the ARM7 (sound, wireless,
storage, power, touch screen) to the emulator. This repository recompiles the ARM7 too, including the DSi-only
ARM7i code:

- **Recompiler:** ARMv4T rules for the ARM7 (loading the program counter does not switch ARM/Thumb mode), the ARM7
  and ARM7i modules read straight from the ROM, a separate function table per CPU, and a jump-table pattern common
  in ARM7 SDK code.
- **Runtime (`arm7core.cpp`):** the ARM7's own memory map, including the DSi's shared work RAM as the ARM7 sees it;
  its threads on host fibers; BIOS calls and interrupt entry handled natively; and a hand-off between interpreted and
  recompiled code for anything not yet covered.
- **Seeds:** `tools/arm7_seeds.py` finds the ARM7 functions to recompile from the ROM.

In Four Swords, every ARM7 function except two boot stubs runs as recompiled code. It was checked against melonDS's
interpreter for frames, audio, save state round trips, save/reload and 2-player online play with rollback, on Linux
and Windows. `docs/ARM7.md` has the full plan and findings.

## Status

**Working in Four Swords Recomp:** boot to gameplay, saves, audio, the recompiled ARM7 on by default, online play,
on Windows and Linux.

**As a reusable kit: not yet a library.** The code is organised and its history kept, but it still builds inside a
Four Swords Recomp style tree (ntr-recomp plus melonDS). `docs/INTEGRATION.md` lists what a host game needs. A
second DSi game using it would be the real test.

## Who it's for

- **People making a static recompilation of a DSiWare or DSi-enhanced game**, especially on ntr-recomp.
- **ntr-recomp projects that want the ARM7 recompiled**, DSi or not. The ARM7 work applies to plain DS games too.
  phantom-tracks (Phantom Hourglass and Spirit Tracks) lists this as future work in its engine plan, for example.
- **Anyone curious** what it takes to boot DSiWare without a console's own files.

## Repository layout

| Path | What it is |
|---|---|
| `src/runtime/vnand.*`, `third_party_aes/` | The virtual DSi NAND (with tiny-AES-c) |
| `src/runtime/dsiware_boot.*` | DSiWare launch state after melonDS's direct boot |
| `src/runtime/dsi_swi.*` | DSi BIOS functions FreeBIOS lacks (RSA, SHA-1, pitch table) |
| `src/runtime/arm7core.*`, `arm7_state.hpp` | The recompiled ARM7's runtime |
| `src/common/rom_patch.*`, `sha1.cpp` | File-system patching with DSi re-signing |
| `host/common/`, `host/recompiler/`, `host/runtime/` | Upstream ntr-recomp files changed for DSi and the ARM7, with their full history |
| `integration/patches/` | Changes to the host runtime, hooks and build, one patch per original commit |
| `examples/kq9e/` | Four Swords' ARM7 seed list, hook list and hook glue |
| `tools/arm7_seeds.py` | Generates ARM7 function seeds from a ROM |
| `tools/rominfo/` | ROM identity and file-system extraction tool |
| `tools/dsd_prep.py`, `patches/dsd-twl.diff` | Research tooling: makes a DSi ROM readable by ds-decomp |
| `patches/melonDS-dsi.diff` | Debug patch for melonDS used during bring-up |
| `tests/` | AES and ROM layout tests |
| `docs/ARM7.md`, `docs/INTEGRATION.md` | The ARM7 recompile; how to wire all of this into a game |

**Paths in the older docs.** `docs/ARM7.md` was written inside Four Swords Recomp:

| Path in the docs | Path here |
|---|---|
| `runtime/src/arm7core.cpp`, `vnand.cpp`, `dsi_swi.cpp`, `dsiware_boot.cpp` | `src/runtime/` |
| `common/src/rom.cpp`, `recompiler/src/...`, `runtime/src/swi.cpp`, `melon_platform.cpp` | `host/...` (same path below `host/`) |
| `kq9e/config/arm7.txt`, `hooks.txt`, `kq9e/kq9e_hooks.cpp` | `examples/kq9e/...` |
| `kq9e/tools/arm7_seeds.py` | `tools/arm7_seeds.py` |
| `runtime/src/runtime.cpp`, `kq9e/setup.cpp`, CMake files | not copied; their changes are in `integration/patches/` |

## Where things came from (history)

`git log` is the real history of this code, filtered down to the files above. Every commit ends with an `Origin:`
line naming the repository and commit it came from.

- **Root commit (2026-10-17, JonathanDC64).** The upstream files this kit changes, exactly as FFCCEOT-Recomp had
  them, so every later diff under `host/` is a DSi or ARM7 change.
- **2026-12-04 (Claude chat sessions).** DSi mode, the DSi ROM layout and ARM9i module (`bc457c9`), then the
  virtual NAND and DSiWare boot (`9213ef6`), on to gameplay.
- **2026-12-05 to 12-06 (Claude chat sessions).** The ARM7 recompile: plan and module layout, the recompiler
  changes (`fd478e4`), then the runtime, interrupt handling and coverage (`3accdbf`).
- **2026-12-09, one commit: "Work between the Dec 6 handoff and the FSAE-Recomp baseline" (`d7ca1d3`).** Work done
  with Antigravity had no commit history: Windows verification with the recompiled ARM7 on by default, and DSi
  re-signing for mods.
- **2026-12-09 onwards (FSAE-Recomp, OpenCode agents).** For example `291e92e`, Four Swords in the known-ROM table.

## Using it in another game

Read `docs/INTEGRATION.md`. In short:

1. **Run in DSi mode** on melonDS's DSi model with the FreeBIOS images, and route the DSi BIOS functions to
   `dsi_swi.cpp`.
2. **Boot DSiWare** from the virtual NAND, then apply `setup_dsiware_boot()` after melonDS's direct boot.
3. **Optionally recompile the ARM7:** generate seeds, add `arm7core`, and hook the game's ARM7 SDK thread and
   interrupt functions (addresses are per game).
4. **Check it** against melonDS's interpreter: frames, audio, save states, and an online session if the game has one.

## Known limits

- **Per-game addresses.** The ARM7 SDK hook addresses and interrupt tables are found by hand for each game; finding
  them by code pattern is open work.
- **Tested on one title.** Only Four Swords so far.
- **Not a library yet** (see Status).
- **Not for upstream melonDS.** melonDS does not accept AI-written code, so the melonDS-side fixes here (DSi BIOS
  functions for FreeBIOS, DSiWare direct-boot setup) stay in this repository.

## FAQ

**Do players need a DSi, a BIOS dump or a NAND dump?** No. Only their own copy of the game.

**Does this include any game code or data?** No. `examples/kq9e/` holds only addresses.

**Does the ARM7 recompile help plain DS games?** Yes, the ARM7 work applies to them as well. The DSi-specific parts
are the ARM7i modules and the shared work-RAM mapping.

**Is this an emulator?** No. It is support code for recomps; melonDS still models the hardware the recomp doesn't
replace.

## Credits and licence

- Engine base: [FFCCEOT-Recomp](https://github.com/JonathanDC64/FFCCEOT-Recomp) by JonathanDC64 (GPL-3.0).
- Hardware model and FreeBIOS in the host build: [melonDS](https://github.com/melonDS-emu/melonDS) (GPL-3.0). Not
  included here, and this repository is not part of melonDS.
- `src/runtime/third_party_aes/`: tiny-AES-c, public domain (Unlicense).
- Written with AI agents (see the note at the top); directed and tested by the project owner.

Released under the **GNU General Public License v3.0 or later** (`LICENSE`). See `NOTICE.md` for details. No game
code, game data or console keys are included. *The Legend of Zelda: Four Swords Anniversary Edition* is © Nintendo;
this project is not affiliated with or endorsed by Nintendo.
