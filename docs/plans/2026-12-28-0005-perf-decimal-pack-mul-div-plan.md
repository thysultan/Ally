---
title: Decimal Pack Multiply Divide Investigation - Plan
type: perf
date: 2026-12-28
topic: decimal-pack-mul-div
artifact_contract: ce-unified-plan/v1
product_contract_source: ce-plan-bootstrap
execution: code
---

# Decimal Pack Multiply Divide Investigation - Plan

## Goal Capsule

- **Objective:** Know whether cheaper decimal pack, round, multiply, and divide would speed general decimal programs while every current printed decimal result stays the same.
- **Means:** Measure the current cost of those four operations, then record a go or no-go (KTD1, KTD2).
- **Product authority:** the user. The Product Contract wins on behavior. The Key Technical Decisions win on how the investigation is run.
- **Stop conditions:** stop and ask if a useful speedup needs a changed decimal result, a format other than DEC64, a path keyed to a benchmark name, or a change to mixed-exponent add or square root.
- **Open blockers:** none.
- **Execution profile:** characterization and measurement first. No production arithmetic change lands in this plan.
- **Who finishes:** the investigation writes the verdict under `docs/`. Runtime sources stay unchanged unless a later plan is opened after a go.
- **Later decision:** the result constraint was reopened after this plan. Fused multiply-divide and multiply-add are now emitted, and their printed results are accepted. This plan remains the record of the earlier result-preserving investigation.

---

## Product Contract

### Summary

Measure whether the current decimal pack, round, multiply, and divide paths dominate general decimal programs. Keep DEC64 and the current printed results. Stop at a go or no-go. Do not implement a tightening in this plan.

### Problem Frame

Equal-exponent arithmetic is already the cheap decimal path. Mixed fractional work multiplies coefficients, divides, and packs, and it may round. Whole-program times in `docs/clbg-perf.md` show decimal nbody far behind Node, while integer-leaning kernels sit much closer. Those times do not say which operation owns the gap. Mixed-exponent add and square root are also on that slow path, and they are outside this investigation. A tightening of pack, round, multiply, and divide is worth a later plan only if those four operations are a large enough share of the time.

The DEC64 website page is dated 2020-06-09. The reference repository `https://github.com/douglascrockford/DEC64` at master `9f1c9a79` (2026-12-27) is newer. Its rounding rule matches the one Ally already uses: nearest value, ties away from zero. Its new fused multiply-divide and multiply-add operations round once and can return a different value from a separate multiply followed by a separate divide or add.

### Key Decisions

- **Keep DEC64 and current printed decimal results.** (session-settled: user-approved — chosen over switching number formats or adopting a newer reference result: the investigation asks whether the current decimal paths can be cheaper.) Governs R1, R2, R3.
- **Speed work stays general.** (session-settled: user-approved — chosen over a path keyed to a benchmark name: a renamed program that does the same work must take the same path.) Governs R4.
- **Measure before changing arithmetic.** (session-settled: user-approved — chosen over implementing pack, round, multiply, and divide tightenings now: whole-program times do not show that those four operations dominate.) Governs R5, R6, R7.
- **Leave mixed-exponent add and square root out of the speed change.** (session-settled: user-approved — chosen over widening this investigation to alignment and roots: those paths stay named, and their time is still measured.) Governs R8.

### Requirements

- R1. The investigation keeps `dec` as DEC64 and does not change the coefficient-and-exponent layout.
- R2. Every characterization and measurement run prints the same decimal results the current runtime prints, including `tests/numbers/division_precision.out` and the decimal `tests/clbg/*.out` files.
- R3. A candidate tightening is eligible only when it rounds once and keeps half-away-from-zero ties. GitHub `dec64_multiply_divide` and `dec64_multiply_add` are ineligible here, because they can change the separately rounded result.
- R4. Measurement and any later speed path apply to any program that does the same decimal work, including a renamed copy. No probe or conclusion may depend on a benchmark filename, identifier set, literal size, or printed output.
- R5. The investigation records the time share of pack, round, multiply, and divide on general decimal programs before any arithmetic change.
- R6. The investigation ends in one written go, no-go, or inconclusive verdict. A go requires that pack, round, multiply, and divide are a large enough exclusive time share that a result-preserving tightening would be visible, and that mixed-exponent add plus square root do not own more of the time than those four operations.
- R7. This plan does not change production pack, round, multiply, or divide.
- R8. Mixed-exponent add and square root are not optimized here. Their measured share is recorded so the go or no-go can see them.

### Success Criteria

- A written verdict names go, no-go, or inconclusive, and cites the measured shares.
- Current decimal characterization results match the pre-investigation runtime.
- The decimal programs used for the verdict still match their current `.out` files.

### Scope Boundaries

In scope:

- Current pack, round, multiply, and divide behavior.
- Measurement of those four operations, and of the out-of-scope mixed-exponent add and square root shares.
- Comparison with the current GitHub DEC64 implementation as an algorithm and result reference.

Out of scope:

- Changing mixed-exponent add or square root.
- Certified float, `flt` ports, and `int` ports, except as controls that show a timed binary left the decimal path.
- Switching off DEC64.
- Adopting fused multiply-add or multiply-divide.

#### Deferred to Follow-Up Work

- A later plan may tighten pack, round, multiply, or divide only after a go.
- A later decision may consider GitHub fused operations if the result constraint is reopened.
- A later plan may take mixed-exponent add or square root if the measurement shows those paths dominate.

### Sources

- `docs/dec64-arithmetic.md`
- `docs/clbg-perf.md`
- `docs/wide-perf.md`
- `.cursor/rules/dec64-numbers.mdc`
- `.cursor/rules/no-benchmark-special-cases.mdc`
- `https://www.crockford.com/dec64.html`
- `https://github.com/douglascrockford/DEC64` at `9f1c9a79`

---

## Planning Contract

### Key Technical Decisions

- KTD1. Run a measurement investigation and stop at a verdict. (session-settled: user-approved — chosen over implementing a tightening in this plan: the cost share is unknown.) Implements R5, R6, R7.
- KTD2. The go rule is fixed before the timings. Shares are exclusive wall-time fractions. Pack and round count wherever they run, including inside multiply, divide, mixed-exponent add, or square root. Multiply, divide, mixed-exponent add, and square root count only the time outside that nested pack and round. The four-operation share is pack plus round plus exclusive multiply plus exclusive divide. The hypothetical cut is the uninstrumented wall time multiplied by that share. The spread is the difference between the slowest and fastest of the three timed runs after the discarded launch. A program passes only when that cut is larger than the spread, mixed-exponent add plus square root do not own more exclusive time than the four operations, and the renamed copy also passes. The written verdict is go only when at least one timed general decimal program that multiplies and divides fractional values passes, `tests/numbers/fraction_kernel.ally` alone cannot decide go, and U3 names a result-preserving tightening for the operations that own the passing time. The verdict names every measured program that passed and every one that failed. If no general program passes, the verdict is no-go. If a probe changes printed results or a share cannot be attributed, the verdict is inconclusive. Implements R4, R6, R8.
- KTD3. The result oracle is the current Ally runtime. The GitHub repository is the current DEC64 implementation reference. When the two disagree, this investigation keeps the Ally result. Implements R2, R3.
- KTD4. Time the same native `ally -O3 --lto` build and the same discard-one, best-of-three rule used in `docs/clbg-perf.md`. Record whether the timed binary stayed on decimal arithmetic. Implements R5.
- KTD5. The shares used by KTD2 are exclusive time shares from samples or timed probes. Invocation counts may be recorded beside them and are not the share multiplied by wall time. Probes stay out of the verdict binaries. Report uninstrumented wall time beside the attributed shares. Implements R2, R5.
- KTD6. Do not copy the reference `dec64_new` digit-at-a-time divide into Ally. Ally already drops excess digits in one reciprocal division. A later tightening has to beat the current Ally path. Implements R3, R7.

### High-Level Technical Design

```mermaid
flowchart TD
  start[Characterize current decimal results] --> measure[Measure wall time and operation shares]
  measure --> oracle{Printed results unchanged?}
  oracle -->|no| inconclusive[Verdict: inconclusive]
  oracle -->|yes| share{A general program and its renamed copy pass KTD2?}
  share -->|no| nogo[Verdict: no-go]
  share -->|yes| eligible{U3 names a result-preserving tightening?}
  eligible -->|no| nogo
  eligible -->|yes| go[Verdict: go for the programs that passed]
```

### Assumptions

- The native compiler build is the timing target. tcc builds lack the `__int128` inline paths and are outside the timing gate.
- Existing CLBG decimal times are context only. The investigation remeasures before the verdict.
- `docs/solutions/` has no prior learning for these four operations. The only performance learning there is about signal-mask restore, and it supports measuring the primitive before changing semantics.

### Sequencing

Characterize results, then measure, then write the verdict. Do not start a production arithmetic change from this plan.

### Risks & Dependencies

- An instrumented binary can change both time and printed results. KTD5 keeps probes out of the verdict binaries, and a changed print makes the verdict inconclusive.
- A decimal program can enter certified float. The measurement records the path, and a float run is not evidence about decimal pack, round, multiply, or divide.
- GitHub fused operations can look like a speed win and still fail R3, because they can change the separately rounded result.
- The current GitHub master can move after `9f1c9a79`. The investigation note records the commit it actually read.

---

## Implementation Units

### U1. Characterize current pack, round, multiply, and divide results

**Goal:** Record the decimal results the current runtime prints for the paths this investigation may later touch.

**Requirements:** R1, R2, R3.

**Dependencies:** none.

**Files:**
- `tests/numbers/division_precision.ally`
- `tests/numbers/division_precision.out`
- `tests/numbers/decimal_paths.ally`
- `tests/numbers/decimal_paths.out`
- `tests/clbg/mandelbrot.out`
- `tests/clbg/nbody.out`
- `tests/clbg/spectralnorm.out`
- `docs/decimal-arithmetic-investigation.md`

**Approach:**
1. Run the current native build against the existing decimal fixtures above and record that the printed output matches.
2. Add `tests/numbers/decimal_paths.ally` covering a fitting exponent-zero product, a product that must round, a 128-bit product, an exact integer divide, an inexact divide, a fitting pack, a pack that drops digits, a half-away-from-zero tie, zero, nan, and division by zero. Record the current printed output in `tests/numbers/decimal_paths.out`.
3. Copy those results into the investigation note. Do not change runtime code.

**Execution note:** Finish this characterization before any timing probe is added.

**Patterns to follow:** one-step rounding in `dec_pack` and `dec_round`; exponent-zero multiply and exact divide in `any_to_mul` and `any_to_div`.

**Test scenarios:**
- `tests/numbers/decimal_paths.ally` prints the recorded `tests/numbers/decimal_paths.out`.
- `tests/numbers/division_precision.ally` still prints `tests/numbers/division_precision.out`.
- Decimal mandelbrot, nbody, and spectralnorm still print their current `.out` files.
- A tie that currently rounds away from zero still prints that same result.
- Division by zero still prints the current nan result.

**Verification:** the investigation note lists the characterization cases and their current printed results, and the existing fixtures still match.

### U2. Measure operation shares on general decimal programs

**Goal:** Attribute exclusive wall time among pack, round, multiply, divide, mixed-exponent add, and square root.

**Requirements:** R4, R5, R8.

**Dependencies:** U1.

**Files:**
- `tests/numbers/fraction_kernel.ally`
- `docs/decimal-arithmetic-investigation.md`
- temporary measurement probes, removed before the verdict binaries are timed

**Approach:**
1. Time decimal mandelbrot, nbody, and spectralnorm with the KTD4 rule.
2. Time a renamed copy of each of those programs.
3. Time fannkuch as the integer-leaning control, and `tests/numbers/fraction_kernel.ally`, a fractional multiply-and-divide loop that is not a published benchmark.
4. Attribute the exclusive time shares defined in KTD2, with probes that do not key off program names. Keep those probes out of the verdict binaries.
5. Record whether each timed binary stayed on decimal arithmetic.

**Patterns to follow:** discard one launch, then best of the next three, as in `docs/clbg-perf.md`.

**Test scenarios:**
- A renamed copy of decimal nbody prints the same numbers as `tests/clbg/nbody.out`.
- An instrumented run that changes printed output is discarded.
- The integer control shows whether exponent-zero multiply and exact divide stay cheap while fractional programs do not.
- The measurement note records exclusive mixed-exponent add and square root shares beside the four in-scope operations.
- Pack and round called from square root count as pack and round, and the square root share excludes that nested time.

**Verification:** the investigation note contains wall times, attributed shares, renamed-copy results, and the path each timed binary used.

### U3. Compare eligible tightenings with the current GitHub reference

**Goal:** List only result-preserving ways the four operations might get cheaper, using the current GitHub implementation as a reference.

**Requirements:** R2, R3, R7.

**Dependencies:** U1.

**Files:**
- `docs/decimal-arithmetic-investigation.md`

**Approach:**
1. Read master `9f1c9a79` of `https://github.com/douglascrockford/DEC64`, including `dec64.s`, `dec64.h`, and `dec64.obj.html`.
2. Record where Ally already differs: one-step pack, reciprocal divide by a power of ten, and separate multiply then divide.
3. Mark fused multiply-divide and multiply-add ineligible under R3, and quote the reference result difference for `maxint * maxint / maxint`.
4. Keep any eligible candidate at the level of a named cost, such as a variable divide or an extra pack, without implementing it.

**Test scenarios:**
- The note states the GitHub rounding rule and the Ally tie rule.
- The note states that fused reference operations can change the separately rounded result.
- No candidate in the note changes a U1 characterization result.

**Verification:** the investigation note separates eligible cost reductions from result-changing reference operations.

### U4. Write the go or no-go verdict

**Goal:** Apply KTD2 to the measurements and stop.

**Requirements:** R4, R6, R7, R8.

**Dependencies:** U2, U3.

**Files:**
- `docs/decimal-arithmetic-investigation.md`

**Approach:**
1. Apply KTD2 to each fractional program and its renamed copy.
2. Write one go, no-go, or inconclusive verdict under the KTD2 combination rule, and name the programs that passed and failed.
3. Leave production runtime sources unchanged.
4. If the verdict is go, name the eligible costs a later plan may pursue. Do not implement them here.

**Test scenarios:**
- The verdict cites the renamed-copy shares, not only the original benchmark names.
- A result in which mixed-exponent add plus square root own more exclusive time than the four operations fails that program under KTD2.
- `tests/numbers/fraction_kernel.ally` passing KTD2 does not by itself make the verdict go.
- The runtime diff for this investigation is empty.

**Verification:** `docs/decimal-arithmetic-investigation.md` contains the verdict, and production pack, round, multiply, and divide sources are unchanged.

---

## Verification Contract

- `tests/numbers/decimal_paths.ally` prints `tests/numbers/decimal_paths.out`.
- Characterization and decimal CLBG fixtures still match their current printed results.
- Timing uses the native `ally -O3 --lto` build, one discarded launch, and the best of the next three runs.
- The verdict note records wall time, exclusive time shares, renamed copies, the programs that passed and failed, and whether the binary stayed on decimal arithmetic.
- `npm test` still passes on the unchanged runtime.
- Production sources under `etc/runtime.c`, `etc/runtime.h`, and `src/compile.c` stay unchanged.

---

## Definition of Done

- U1 through U4 are complete.
- `tests/numbers/decimal_paths.out` records the characterization results.
- `docs/decimal-arithmetic-investigation.md` records characterization results, measurements, the GitHub comparison, and the verdict.
- Current decimal printed results are unchanged.
- Temporary probes are absent from the sources left in the tree.
- No production arithmetic change, and no abandoned experiment, remains in the diff.

---

## Appendix

### Current paths

Decimal loops emit `any_to_mul` and `any_to_div`. Pack returns immediately when the coefficient and exponent fit. Otherwise round drops excess digits in one reciprocal division. Multiply has an exponent-zero fast path, a 64-bit pack, and a 128-bit pack. Divide has an exact exponent-zero path, then a scaled quotient that packs or rounds once.

### Why the website is not enough

`https://www.crockford.com/dec64.html` is dated 2020-06-09. It still describes the DEC64 layout. It does not describe the 2026 reference changes: add now rounds dropped digits, divide keeps a remainder so pack can round, Arm64 multiply has a zero-exponent fast path, and fused multiply-add and multiply-divide round once. Those fused operations are the result change this investigation must not adopt.
