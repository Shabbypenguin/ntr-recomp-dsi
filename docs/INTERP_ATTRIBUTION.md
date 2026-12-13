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

## Plan

### Task 1: Collector and summary contract

Add `InterpCensus::record_execute(cpu, entry_pc, instructions)` and
deterministic `write_summary(out, error)`. Count Execute calls even when zero
instructions were dispatched. Add ROM-free tests for CPU separation, totals,
zero-instruction calls, deterministic ties, top-32 ranking/fraction, zero-use
CPUs, and write failures. Add the test source to the existing `test_input`
target so CTest remains 10/10 and 7/7.

### Task 2: Optional observer lifecycle

Add a nullable observer to the melonDS `NDS` instance. `RuntimeImpl` creates
the collector and installs its callback only when `NTR_INTERP_CENSUS` is set
to a nonempty path; write the summary at teardown and fail loudly on sink
errors.

### Task 3: Interpreter-loop accounting

In `third_party/melonDS/src/ARM.cpp`, dispatch interpreter Execute calls to
compile-time tracked or untracked loop specializations. The untracked loop
has no counter or per-instruction branch; the tracked loop counts completed
interpreter instruction dispatches locally and reports once per Execute call.
Sample entry PC as `R[15] - (Thumb ? 2 : 4)`. Count Interpreter mode only, not
JIT or debugger modes. Regenerate `third_party/melonds-local.patch` with
`git diff 48afbe4 -- third_party/melonDS --output=third_party/melonds-local.patch`.

### Task 4: Baseline and measured acceptance

Before source changes, capture scheduler, state, LCD, WAV, and audio-buffer
baselines from the census branch using the required route, slot, and fresh
save copy. Build and run attribution twice serially; compare summaries and
measure elapsed time. Use 3,000 frames only if 9,000 proves unreasonably slow,
and document why. Compare sink-unset artifacts against the saved baseline.
Annotate exact available function/config names and leave others as raw
addresses. Record that Execute-entry PCs are not guaranteed function
boundaries, especially for recompiled fallbacks that enter interpreted
continuations. Finish with release CTest 10/10, ROM-free CTest 7/7, and
`python tools/check_no_game_data.py`.
