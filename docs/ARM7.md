# Recompiling the ARM7: plan and findings

Status: C1 done (where the code is); C2 (recompiler) next. melonDS's ARM7 interpreter stays as the fallback.

## Why

In play the ARM7 interpreter costs about 0.9 ms a frame (sandbox), the largest piece still on melonDS. Weighted by host
time, about 30% of that is spent in the ARM7 BIOS (interrupt dispatch, IntrWait/Halt) and about 65% in code that runs
from DSi work RAM at 0x037C3000-0x037CC000 (the sound driver, by its place in the binary); the rest in main RAM at
0x02F88000 and 0x02FC2000.

## C1. Where the ARM7 code is (all from the ROM, no boot snapshot needed)

| Module | Run address | Size | From |
|---|---|---|---|
| arm7 startup | 0x02380000 | 0x5B4 | ARM7 binary (header 0x30), stays at its load address |
| arm7 main | 0x037C0000 | 0x2529C | ARM7 binary from 0x023805B4: its one autoload (bss 0x1BCA4) |
| arm7i A | 0x03040000 | 0x3F50 | ARM7i binary (header 0x1D0, modcrypt removed) from +4 |
| arm7i B | 0x02F88000 | 0x4579C | ARM7i binary, after A (static initialisers 0x02FCBAD0, bss 0x1AA74) |

- The ARM7 binary has the same module params as the ARM9 (found by the 0xDEC00621/0x2106C0DE pair, here at 0x2380560):
  autoload list 0x023A5850-0x023A5860, autoload data from 0x023805B4, TWL 16-byte entries {run address, size, static
  initialisers, bss size}: one entry, 0x037C0000 / 0x2529C.
- The ARM7i binary keeps its autoload list at its end, found through the TWL params before the module params
  (0x238052C: list 0x02EC96F0-0x02EC9710, data from 0x02E80004): two entries, A then B, data back to back.
- 0x03040000 is shared/NWRAM, mirrored across 0x03000000-0x037FFFFF on the ARM7 bus.

## C2. Recompiler

- ARMv4T mode for ARM7 modules: loading the PC (LDR pc, LDM {..pc}, Thumb POP {pc}) does not switch ARM/Thumb; only BX
  does. No BLX, CLZ, saturating arithmetic, LDRD/STRD or CP15 (undefined if reached).
- The four modules above, a separate function table for the ARM7 (addresses must never resolve across CPUs).
- Seeds: the entry (0x02380000), crt0's calls into the autoloads, IRQ/thread entry points from literal pools, and the
  usual call-graph discovery; anything missed runs on the interpreter fallback and is logged for seeding.

## C3. Runtime

- A second NtrCpu with its own page tables (main RAM, ARM7 work RAM 0x03800000, the shared/NWRAM mapping as the ARM7
  sees it); everything else through melonDS's ARM7 bus (ARM7Read*/Write*).
- Time: its cycles are melonDS's ARM7Timestamp. It runs on its own host fiber: the scheduler's ARM7 catch-up switches to
  it with a target, and its poll switches back once cycles reach the target (in place of ARM7.Execute).
- BIOS calls and IRQ entry natively (ARM7 BIOS SWIs; IRQ vector at 0x0380FFFC), which removes the BIOS share of the
  time. The ARM7 SDK's threads on fibers, like the ARM9's.
- Interpreter fallback (melonDS ARMv4) for code without a recompiled function; rollback states include the ARM7 context
  and fibers.

## C4. Checks

- Game state and audio against interpreter runs (timing is approximate: about one cycle per instruction instead of
  melonDS's memory timings, so sound-driver interrupts land slightly differently; deterministic, so netplay holds).
- Netplay and rollback tests, speed, Windows build. A setting keeps the interpreter.
