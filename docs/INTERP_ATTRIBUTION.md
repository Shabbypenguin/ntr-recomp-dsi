# Interpreter execution attribution

## Intent

Measure how much ARM9 and ARM7 code actually executes through melonDS's
interpreter, and which guest PCs start those interpreter calls. The result will
answer whether interpreted execution is concentrated in a few stubs/functions
or spread across a long tail, informing whether interpreter removal is
practical.

## Design

- Add an optional `NTR_INTERP_CENSUS=<file>` summary sink. When unset, allocate
  no attribution sink and preserve the existing interpreter instruction loops.
- Instrument only `ARMv5::Execute<Interpreter>` and
  `ARMv4::Execute<Interpreter>`. Keep a disabled specialization with the
  original loop body and dispatch to it once per `Execute` call when no sink is
  installed. Do not add a per-instruction conditional to the disabled loop or
  touch generated/recompiled guest code.
- In the enabled specialization, count the actual interpreted instructions
  executed by each call and aggregate by CPU and the guest PC at Execute entry.
  Retain both Execute-call count and instruction count for each key.
- Emit deterministic, summary-only output with separate ARM9 and ARM7
  inventories: total interpreted instructions, distinct entry PCs, and the
  top 32 entry PCs by instruction count with each key's calls and instructions.
  Report the top-32 instruction fraction separately for each CPU. Keep zero-use
  CPUs explicit.
- Resolve names only where the existing function/config data has an exact
  address/name entry; otherwise print the raw guest address and say no name is
  available. Do not infer function boundaries from an Execute entry PC.

## Interpretation limits

An entry PC is where one Execute call began, not necessarily a function
boundary. In this runtime, the ARM7 interpreter fallback can enter mid-function
for a continuation; it may also execute missing or explicitly interpreter-
selected functions. Thus a hot entry address is evidence of interpreter
activity at that PC, not by itself proof of one missing function. The per-CPU
tables must remain separate so near-zero ARM9 activity is visible rather than
hidden in an aggregate.

## Verification

- Unit-test deterministic aggregation, per-CPU separation, call/instruction
  totals, top-32 ordering/fraction, and sink failures without game data.
- Run the same 9,000-frame scripted route twice with attribution enabled; the
  two summary files must be byte-identical. Measure and report wall-clock cost.
  If 9,000 frames is unreasonably slow, use 3,000 and document why.
- With the sink unset, compare scheduler ledger, state hashes, LCD ledger, WAV,
  and audio buffers byte-for-byte against the census branch on the same route
  and wireless slot.
- Require release CTest 10/10, ROM-free CTest 7/7, and a clean game-data guard.

The diagnostic must stop rather than ship if it perturbs guest behavior or
requires instrumentation in the generated/recompiled fast path.

## Results

Measured on the 9,000-frame `warp2p-green.txt` route, using fresh copies of the
same seed save and wireless slot 0. Two enabled runs emitted byte-identical
summaries. ARM7 executed 9,414,597 interpreted instructions across 9,414,597
Execute calls and 74 distinct entry PCs. The top 32 PCs account for 9,411,900
instructions (99.9714%). ARM9 reported zero calls, instructions, and entry PCs.
Both summaries have SHA-256
`06415A6FB381F8C467BFF311463ADB4DDDC11AE2D57744132AB91BDB7DEC9C2F`.

| CPU | Execute calls | Instructions | Distinct entry PCs | Top-32 instructions | Top-32 fraction |
| --- | ---: | ---: | ---: | ---: | ---: |
| ARM9 | 0 | 0 | 0 | 0 | 0.000000 |
| ARM7 | 9,414,597 | 9,414,597 | 74 | 9,411,900 | 0.999714 |

| ARM7 entry PC(s) | Calls and instructions per PC |
| --- | ---: |
| `00000008` | 427,763 |
| `00001080`–`000010A8`, step 4 | 427,763 |
| `00001154`–`0000116C`, step 4 | 427,763 |
| `00002020`, `00002024`, `00002028` | 427,761 |
| `000013C0`–`000013E4`, step 4 | 112 |

The first four rows are 22 hot PCs; the last row contains the remaining ten
top-32 entries. The other 42 entry PCs together account for 2,697 instructions.
No top-32 address has an exact name in `kq9e/config`; the report therefore
retains raw addresses. This is a short set of hot PCs, not evidence for 22
separate functions: Execute-entry PCs are not function boundaries, and the
ARM7 fallback can enter interpreted continuations.

The unset run took 87.245 s; enabled runs took 87.108 s and 87.389 s (mean
87.248 s). The ~3 ms mean difference is below run-to-run timing noise. With
the sink unset, scheduler ledger, state hashes, LCD ledger, WAV, and audio
buffers were byte-identical to the pre-change census-branch baseline.

| Artifact | SHA-256 |
| --- | --- |
| Scheduler ledger | `5ADA838189FD40E47CDB7844B0DB1F01901A8DD714D6BD5A8013D10451323A8C` |
| State hashes | `CE08BDB4C4E8126C062CF57BCD76F5F6EA27DA22B92A8CA06BC1369F38D4F4C5` |
| LCD ledger | `593BBB0E91D914138FD2EEFBB141326581213C8870E3B99047707A59771594BE` |
| WAV | `C5CC416F9AFB41548A0AEBE7827BCADDD3D4DAF4A16728554B2FFE170F64E4D9` |
| Audio buffers | `CA80934E89134249353D3D535F70415CE3609426D1682ACCCC8AFD4E3B20DAE0` |

The disabled specialization is compile-time untracked and has no per-
instruction counter or branch. The observer is selected once per Execute call
and is limited to Interpreter mode; JIT, debugger mode, and generated guest
code are not instrumented.

Verification: release CTest 10/10; ROM-free CTest 7/7; `python
tools/check_no_game_data.py` clean (1,044 files). The melonDS patch guard
reverse-checks against vendored baseline `48afbe4`.
