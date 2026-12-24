# Notices

This kit is released under the GNU General Public License, version 3 or later (see `LICENSE`). It contains no
game code, no game data and no console keys: the keys it needs are derived at run time from the player's own ROM
or come from public sources (as melonDS uses them).

## Where the code comes from

| Part | Origin |
|---|---|
| Host engine files under `ds/` (base versions; `host/` in the history) | [FFCCEOT-Recomp](https://github.com/JonathanDC64/FFCCEOT-Recomp) by JonathanDC64, commit 934c743 (GPL-3.0) |
| DSi support and the ARM7 recompile (Dec 4-6, 2026) | Four Swords Recomp, written in Claude sessions |
| Windows verification, mod re-signing (Dec 6-8, 2026) | Antigravity (no separate history; one commit) |
| Changes from Dec 9, 2026 | FSAE-Recomp, written by the OpenCode agents under the repository owner's name |
| `dsi/dsiware/third_party_aes/` | tiny-AES-c, public domain (Unlicense) |

## The game

*The Legend of Zelda: Four Swords Anniversary Edition* is (c) Nintendo. `games/fsae/` holds only addresses and dump hashes.
This project is not affiliated with, sponsored or endorsed by Nintendo.

## Host build

melonDS (GPL-3.0) models the DS/DSi hardware in the host build and supplies the FreeBIOS images; it is not
included here.
