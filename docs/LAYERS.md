# Layers: what goes where

The kit is layered the way a class hierarchy is:

```
ds/            the DS: the base
  dsi/         the DSi: extends ds
    games/fsae/  Four Swords Anniversary Edition: extends dsi
```

**Dependencies point from specific to general, never back.** `ds/` builds and tests with the other two switched
off. `tools/check_layers.py` (the `layers` test) fails on an include that points the wrong way.

## The layer follows the console a game targets, not its media

A DS game sits on `ds`; a DSi game sits on `dsi`. Whether it shipped on a cartridge or as a download does not
decide the layer:

| Game | Layer |
|---|---|
| Yoshi's Island DS, Kirby Squeak Squad (DS cartridges) | `games/<name>` on `ds` |
| A DSi cartridge (DSi-enhanced or DSi-only) | `games/<name>` on `dsi` |
| Four Swords Anniversary Edition (DSiWare) | `games/fsae` on `dsi` |

So cart handling, which both consoles share, belongs in `ds`. What only DSiWare needs (the virtual NAND,
`public.sav` on it, the launch state the DSi menu leaves, `.cia` input) is a media concern inside `dsi`, and lives
in `dsi/dsiware/`. A DSi cartridge game uses `dsi/` and leaves `dsi/dsiware/` alone.

## Folders

| Folder | Holds |
|---|---|
| `ds/common/` | ROM parsing (header, autoloads, overlays, NitroFS), BLZ, SHA-1, AES, NitroFS patching |
| `ds/recompiler/` | The ARM9/ARM7 to C recompiler |
| `ds/runtime/` | The guest CPU header, BIOS calls, melonDS platform glue, interpreter census, dirty-page mirror fix |
| `dsi/common/` | Modcrypt |
| `dsi/recompiler/` | The ARM9i and ARM7i modules |
| `dsi/runtime/` | DSi BIOS calls, DSi AES, the recompiled ARM7 |
| `dsi/dsiware/` | Virtual NAND, DSiWare launch state, `.cia` reader |
| `dsi/tools/` | TWL-only scripts |
| `games/fsae/` | Addresses, hooks, known dumps, region tool |
| `integration/` | Changes to host files the kit does not hold whole (see `integration/README.md`) |

## How a layer changes the one below (the "virtual methods")

| The DS declares | Default | Overridden by |
|---|---|---|
| `recomp::console::add_arm9_modules` / `add_arm7_modules` | `ds/recompiler/src/ds_modules.cpp` (none) | `dsi/recompiler/twl_modules.cpp`, chosen with `NTR_CONSOLE_MODULES` |
| `ntr::set_swi_override` (`ntr/console_ext.hpp`) | none | `ntr::dsi::install_bios_swis()` |
| `ntr::set_virtual_file` (`ntr/console_ext.hpp`) | none | `ntr::vnand::install_virtual_file()` |
| `ntr::known_roms()`, `ntr::twl_key_offsets()` (`ntr/rom.hpp`) | `ds/common/src/default_game.cpp` (empty) | `games/fsae/known_roms.cpp` |
| `ntr::on_interpreted` (`ntr/interp_hook.hpp`, patch 0030) | none | a game |

The first and fourth are chosen at link time; the others are registered at run time.

## Where not-yet-done DS work goes

| Work | Home |
|---|---|
| A plain DS runtime mode (`melonDS::NDS` instead of `DSi`) | The host's `runtime.cpp` is not in the kit and builds only a DSi. New runtime code goes in `ds/runtime/`, with the DSi part as an override in `dsi/runtime/` |
| ARM7 `nitrocode` module params and autoload handling | `ds/common/src/rom.cpp` (`load_static`) and `ds/recompiler/src/program.cpp` |
| 12-byte autoload entries in the ARM7 seed script | `dsi/tools/arm7_seeds.py` is TWL-only today; move it to `ds/tools/` once it reads both |
| The ARM7 runtime for DS games | `dsi/runtime/arm7core.*` takes a DSi object and reads NWRAM and `SCFG`. Split it: the core to `ds/runtime/`, those two as a DSi override |

## Known exceptions

These are in `ds/` but know about the DSi. None of them includes anything from `dsi/`.

- `ds/common/src/rom.cpp` reads 16-byte autoload entries when the header says TWL.
- `ds/common/src/rom_patch.cpp` rebuilds TWL digest tables when the ROM has them. Splitting it means reworking
  its relocation code, which only synthetic fixtures test.
- `ds/recompiler` and `ds/runtime/include/ntr/recomp.h` name the ARM9i and ARM7i module ids.
- `ds/runtime/src/interp_census.*` and `arm7_state.hpp` need host headers (`bus_census.hpp`, `fiber.hpp`), so they
  only build in a host tree.

## Promoting something to a more general layer

Code that has only been run on one title stays in that title's folder.

1. **Show it is true there.** For `games/x` to `dsi`: it holds no address, id or layout of that game, and a second
   DSi title uses it, or it follows from the hardware or SDK. For `dsi` to `ds`: it needs no `DSi` object, TWL
   header field or DSi register, and it has been run on a DS title or a DS-mode test.
2. **Take the game's constants out first.** Pass them in, or declare an interface where the general layer can see
   it and define it in the game folder, as `twl_key_offsets()` does.
3. **Move it in its own commit** with `git mv`, so the history follows. Change behaviour in a different commit.
4. **Check the direction:** `ctest -R layers`, then build with `-DNTR_LAYER_DSI=OFF -DNTR_GAME_FSAE=OFF` if it
   went into `ds`.
5. Update the tables above and, if a host file must now compile it, add a patch under `integration/patches/`.

Candidates waiting in `games/fsae`: `tools/make_eu_config.py` (the technique is general; its constants are Four
Swords').

## Building

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug && cmake --build build && ctest --test-dir build
```

This covers the recompiler, `rominfo` and the ROM-free tests. Use a Debug build: `test_cia` checks with `assert`.
The runtime files build only inside a host game (`docs/INTEGRATION.md`).
