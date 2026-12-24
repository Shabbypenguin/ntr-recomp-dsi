# Host changes

The patches change files of a host game that the kit does not hold whole. They are one series, in history order,
and apply in number order; they are not split by layer because most early commits changed several at once.
**Layer** is where the content belongs, which is what matters when porting a patch to another game.

| Patch | Layer | About |
|---|---|---|
| 0001-0003 | dsi, games/fsae | DSi mode, DSiWare boot, Four Swords to gameplay |
| 0004 | games/fsae | Last interpreted game routines |
| 0005-0008 | ds (ARM7), dsi, games/fsae | ARM7 recompile |
| 0009-0010 | dsi | Native FreeBIOS calls (measured on the DSi BIOS image) |
| 0011 | games/fsae | ITCM boot stubs, matched by Four Swords' return addresses |
| 0012 | dsi | Self-check of those BIOS calls |
| 0013-0015 | ds | Interpreter warnings and census |
| 0016 | dsi | AES model |
| 0017 | dsi (dsiware) | Rollback includes the NAND save |
| 0018 | dsi (dsiware), games/fsae | `.cia` input |
| 0019 | games/fsae | European dump |
| 0020 | ds, dsi (dsiware) | Rollback invalidation, save acknowledgement |
| 0021 | ds | Module carries its ROM identity |
| 0022-0029 | ds | Sync to FSAE-Recomp `8fa6515`: bounds checks, scheduler, dirty-page rollback |
| 0030-0031 | ds | `on_interpreted`; main RAM mirror dirty pages |
| 0032-0036 | build glue | Point a host at the layered files |

## Where the kit's files sit in a host tree

The patches use the host's paths (Four Swords Recomp's).

| Kit | Host |
|---|---|
| `ds/common/`, `ds/recompiler/`, `ds/runtime/` | `common/`, `recompiler/`, `runtime/` (not `default_game.cpp`) |
| `dsi/common/`, `dsi/runtime/`, `dsi/dsiware/` | `runtime/src/` (`cia.*` goes to `kq9e/`) |
| `dsi/recompiler/` | `recompiler/src/` |
| `ds/tools/rominfo/`, `dsi/tools/` | `tools/rominfo/`, `kq9e/tools/` (`dsd-twl.diff`: `kq9e/patches/`) |
| `games/fsae/config/`, `games/fsae/hooks.txt` | `kq9e/config/` |
| `games/fsae/known_roms.cpp` | `common/src/known_roms.cpp` |

`games/fsae/kq9e_hooks.cpp` is an old illustration (FSAE-Recomp `8fd8683`) that no longer compiles against the
current host; take `kq9e/kq9e_hooks.cpp` from the host itself.
