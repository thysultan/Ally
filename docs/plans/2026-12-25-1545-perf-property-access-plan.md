---
title: Property Access Faster Than Node - Plan
type: perf
date: 2026-12-25
topic: property-access
artifact_contract: ce-unified-plan/v1
product_contract_source: ce-brainstorm
execution: code
---

# Property Access Faster Than Node - Plan

## Goal Capsule

- **Objective:** Ally programs that read, write, create, and look up object properties run at least as fast as the same programs on Node and stay within Node's memory, measured by the `tests/props` suite.
- **Means:** ahead-of-time compiled C with polymorphic and shared shape caches, unboxed float paths, shapes known at compile time, and a conservative non-moving garbage collector (KTD1–KTD7).
- **Product authority:** the user. The Product Contract below wins on behavior; the Key Technical Decisions win on mechanism.
- **Stop conditions:** stop and ask if a requirement turns out to need a runtime JIT, a moving collector, or a change to how untyped DEC64 programs behave.
- **Open blockers:** none.
- **Who finishes:** work happens in the `/tmp/clbg/head` worktree on branch `perf/decimal-fractions`, uncommitted unless the user asks.

---

## Product Contract

Product Contract preservation: changed: added R14 (memory reclamation) and its Key Decision — user brought GC into scope during planning; the GC outstanding question is resolved by R14.

### Summary

Make every benchmark in `tests/props` run at or under Node's wall time with Node-range peak memory, using ahead-of-time compiled C plus runtime caches. The work covers multi-shape caches at property-access sites, wider fast-path coverage, removing float boxing on hot paths, cached dynamic-key lookups, and reclaiming memory that is no longer reachable.

### Problem Frame

Monomorphic float reads already beat Node (47 ms against 66 ms), but every other property-access pattern is 1.5x to 13x slower, and four of the seven benchmarks peak between 0.9 and 2 GB of memory where Node stays near 57 MB. Measured on 2026-12-25:

| Benchmark | Ally ms | Node ms | Ratio | Ally MB |
|---|---:|---:|---:|---:|
| `monomorphic_read_flt` | 47 | 66 | 0.71x | 1 |
| `dynamic_key_read_flt` | 171 | 113 | 1.51x | 1 |
| `nested_chain_read_flt` | 194 | 67 | 2.90x | 2 |
| `megamorphic_read_flt` | 695 | 103 | 6.76x | 917 |
| `monomorphic_write_flt` | 540 | 67 | 8.10x | 1947 |
| `object_create_read_flt` | 490 | 44 | 11.14x | 1223 |
| `polymorphic_read_flt` | 1180 | 89 | 13.20x | 1833 |

The generated C shows four separate causes. A site that sees more than one shape fails its single learned guard and re-learns on every iteration. Writes whose right side mixes a field with a numeric literal (`o.x = o.x + 1`), property chains (`o.a.b.x`), and freshly created objects never reach the fast path and fall back to string-key lookup and DEC64 arithmetic. The general path boxes every float it reads onto the heap. Dynamic keys (`obj[k]`) always go through string lookup.

The runtime also never frees memory: `new_to_get` bump-allocates from 64 MB chunks and nothing is reclaimed, so every boxed float and every short-lived object stays resident until exit.

### Key Decisions

- **Ahead-of-time only; no runtime JIT.** Caches live in the generated C and the runtime. (session-settled: user-approved — chosen over allowing a JIT if AOT caches fall short: keeps the compiler model unchanged.) Governs R1–R12.
- **One effort for all seven benchmarks.** (session-settled: user-directed — chosen over doing polymorphic caches, coverage, or boxing alone first: the goal is beating Node across the whole suite.) Governs R13.
- **Typed (`flt`/`int`) programs only.** The untyped DEC64 variants are not targets. (session-settled: user-approved — chosen over also including the untyped variants.)
- **Memory reclamation is in scope.** (session-settled: user-directed — chosen over escape analysis for non-escaping literals and over exempting allocating benchmarks from R9: without reclamation `object_create_read_flt` cannot match Node's memory.) Governs R9, R14.

### Requirements

**Shapes seen at one access site**

- R1. A property-access site that sees up to 4 distinct object shapes keeps a fast path for each of them, without re-learning when the shape alternates between iterations.
- R2. A site that sees more than 4 shapes resolves fields through a shared (shape, key) cache instead of learning on every access.
- R3. Adding a new shape to a site never makes previously cached shapes at that site slower.

**Fast-path coverage**

- R4. A numeric literal used in float arithmetic with a `flt` field stays on the float fast path, so `o.x = o.x + 1` compiles like `o.x = o.x + 1.0` with a `flt` constant.
- R5. Reads and writes through a property chain (`o.a.b.x`) reach the fast path, with each intermediate object guarded by its shape.
- R6. An object literal whose shape is known at compile time is created directly with that shape and its float fields stored raw, so reading it right after creation needs no learning and no boxing.

**Allocation and memory**

- R7. A float field read whose value feeds float arithmetic or a `flt` variable allocates nothing, on both the fast and the general path.
- R8. Loops in `tests/props` that create no objects in the source allocate nothing per iteration.
- R9. Peak memory of each `tests/props` benchmark is at most Node's peak memory for the same program.
- R14. Heap memory that no live value can reach is reclaimed and reused, so a program that creates short-lived objects in a loop runs in memory bounded by its live data rather than by its total allocation.

**Dynamic keys**

- R10. `obj[k]` with a string key reuses a cached position for a (shape, key) pair it has seen before instead of searching the shape's keys.

**Correctness**

- R11. Every guarded fast path falls back to the general path with identical observable results when its guard fails, including on shape changes made mid-loop.
- R12. `node tests/run.mjs` passes, `node tests/parity/check.mjs` reports no differences other than regenerated goldens, and every `tests/props` and `tests/clbg` program prints the same output as Node.

**Outcome**

- R13. Every benchmark in `tests/props` runs at or under Node's best wall time over 3 runs (ratio ≤ 1.00x in `node tests/props.mjs`), and no `tests/clbg` typed benchmark gets slower than its 2026-12-25 time beyond 3% run-to-run noise.

### Acceptance Examples

- AE1. **Covers R1, R3.** In `polymorphic_read_flt`, a loop reads `o.x + o.y` from 4 objects whose keys are in different orders. Each iteration takes the fast path for its object's shape, and no `fast_learn` call runs after the first pass over the 4 shapes.
- AE2. **Covers R2.** In `megamorphic_read_flt`, the site sees 8 shapes. Field reads go through the shared (shape, key) cache. No per-iteration learning happens, and the benchmark does not allocate.
- AE3. **Covers R11.** A loop reading `o.x` from objects of one shape is followed, mid-loop, by an assignment that adds a key to one of them. The next read of that object takes the general path, returns the right value, and later reads of unchanged objects stay on the fast path.
- AE4. **Covers R6, R7.** In `object_create_read_flt`, `make(x, y, z)` returns `{x: x, y: y, z: z}` and the caller immediately reads `o.x + o.y + o.z`. The read takes the fast path on the first iteration, and the only allocation per iteration is the object itself.
- AE5. **Covers R10.** In `dynamic_key_read_flt`, `rec[k]` cycles through 4 keys on one object. After the first 4 lookups, each lookup is a cache hit with no key search.
- AE6. **Covers R14, R9.** `object_create_read_flt` creates 5,000,000 objects that each die after one iteration. Peak memory stays at or under Node's 59 MB, and the printed sum is unchanged.
- AE7. **Covers R14, R11.** An object reachable only from a closure, a C local in a fast loop copy, or a typed function's raw-pointer local survives every collection, and its fields read back unchanged after the collection.

### Scope Boundaries

- Untyped DEC64 benchmark variants (`nbody`, `mandelbrot`, `spectralnorm`, `fannkuch`, `fasta`) are not speed targets, though they must keep passing.
- No runtime code generation or JIT.
- New property-access language features (getters, setters, proxies) are out of scope.
- Benchmarks outside `tests/props` and `tests/clbg` are not success criteria.

#### Deferred to Follow-Up Work

- Escape analysis and scalar replacement of non-escaping literals (R14 meets R9 without it).
- A generational or moving collector, and multi-threaded collection.
- Hashing for objects used as dictionaries with many keys (beyond the shared cache of R10).

### Sources / Research

- `tests/props/` holds the 7 benchmark pairs (`.ally` and `.js`); `tests/props.mjs` runs them against Node.
- [V8: Fast properties](https://v8.dev/blog/fast-properties) for hidden classes, inline caches, and megamorphic stub caches.

---

## Planning Contract

### Key Technical Decisions

- KTD1. **Site caches hold up to 4 (shape, positions) entries, checked in order.** A fast block's per-object guard becomes a compare against each filled entry, selecting that entry's positions. Entries are only appended, never replaced, which satisfies R3; a fifth shape marks the site megamorphic. Rationale: matches V8's polymorphic inline cache limit, and appending keeps already-cached shapes on their existing compare.
- KTD2. **A single process-wide (shape, key) → position cache backs megamorphic sites and dynamic keys.** It is a direct-mapped table indexed by a hash of the shape pointer and key value, filled on miss from `obj_find`. Shapes are interned and never change once created, so entries never go stale; the table is a collector root (U7), so the shapes and key values it holds stay alive. R2 and R10 share it.
- KTD3. **Predicted constant offsets stay for entry 0 only.** The current `predict_key` constant-offset path keeps working for the first learned shape. Extra entries use loaded positions. Rationale: keeps `nbody_flt`'s 69 ms intact (R13's no-regression clause).
- KTD4. **Float context makes numeric literals `flt` at compile time.** In a fast block, a literal next to a `flt` operand compiles as a C double constant (the existing `%a` emission), so no DEC64 path is taken (R4).
- KTD5. **Object literals with a compile-time key list get a precomputed shape.** The compiler emits a static shape key list per literal site; the runtime interns it once (lazily) and the literal stores `obj[0]` directly and writes float fields raw with flt-flagged keys. This makes the first `fast_learn` succeed immediately and lets the prediction pre-pass match (R6).
- KTD6. **Garbage collection is conservative, non-moving mark-sweep.** (session-settled: user-approved — chosen over a precise or moving collector: generated code holds raw and interior pointers, `pax`, `_fm`, and `_lc` locals, that cannot be relocated or enumerated.) Roots are scanned conservatively; heap block contents are also scanned conservatively since blocks carry no type tag. Governs R14.
- KTD7. **Freed blocks are reused through size-class free lists, zeroed on reuse.** The inline `new_to_get` fast path first pops the size-class free list, then falls back to bumping. Existing code depends on zeroed blocks (`runtime.h` heap comment), so reused blocks are cleared. Collection runs only inside the allocation slow path, once allocation since the last collection exceeds the live heap after it (with a floor of one 64 MB chunk).

### High-Level Technical Design

Site cache states (KTD1, KTD2). A site never moves backwards, so a cached shape never loses its fast compare.

```mermaid
stateDiagram-v2
    [*] --> Empty
    Empty --> Mono: first shape learned
    Mono --> Poly: new shape, entries < 4
    Poly --> Poly: new shape, entries < 4
    Poly --> Mega: fifth shape
    Mono --> Mono: hit
    Poly --> Poly: hit on any entry
    Mega --> Mega: shared (shape, key) cache lookup
```

Collection cycle (KTD6, KTD7). It runs only from the allocation slow path, so fast loop copies, which never allocate, are never interrupted.

```mermaid
flowchart LR
    A[allocation slow path] --> B{allocated since last GC > threshold?}
    B -- no --> Z[bump allocate]
    B -- yes --> C[setjmp to spill registers]
    C --> D[scan C stack, _rs used range, runtime globals, shape table]
    D --> E[mark: decode NaN-boxed, tagged and interior pointers to block starts]
    E --> F[trace marked blocks conservatively]
    F --> G[sweep: unmarked blocks to size-class free lists]
    G --> H[set threshold from live bytes]
    H --> Z
```

Pointer decoding for a conservative word `w` (directional): try `w` itself, `w` arithmetically shifted right by 12 bits (NaN-boxed values and flt-flagged keys store the pointer shifted left by 12 with the tag in bits 0–11, matching `any_to_val` in `etc/runtime.h`), and `w` with bit 0 cleared (shape tags and the `mem[-1]` index word). Map each candidate inside a heap chunk to its block start through a per-chunk block-start bitmap, so interior pointers such as `&mem[i]` keep their block alive.

### Assumptions

- The runtime is single-threaded; no other thread holds heap pointers (no `pthread` use in `etc/runtime.c`).
- Generated C never hides a heap pointer in a form other than raw, NaN-boxed, bit-0-tagged, or interior (for example, no XOR or offset-past-end tricks). Clang at `-O2` can form one-past-end pointers in loops; the block-start lookup must treat a pointer equal to a block's end as belonging to it.
- Raw f64 bits and DEC64 numbers that happen to look like heap addresses only cause leaks, never crashes.

### Sequencing

U1 → U2 → U3 → U4 → U5 → U6 → U7 → U8. Allocation paths are removed first (U1–U3) so the collector (U7) is tuned against the allocation that remains. U4–U6 change the fast-block guard shape, so they land in order on the same code.

---

## Implementation Units

### U1. Unboxed float reads and writes on the general path

**Goal:** a float field read that feeds float math or a `flt` variable never calls `flt_to_any`, on either loop copy.

**Requirements:** R7, R8, R11.

**Dependencies:** none.

**Files:**
- `src/compiler.c`
- `etc/runtime.h`
- `etc/runtime.c`
- `tests/numbers/flt_general_reads.ally`, `tests/numbers/flt_general_reads.out`

**Approach:**
1. In the general (else) branch of `compile_fast_block`, compile member reads and writes in float context through `key_get_f64` / `key_set_f64` with an `fsite`, instead of the `any`-valued path that boxes.
2. Keep `fast_learn` calls in that branch but run them only when the block's guard failed because the learned header is `-1` or mismatched, not on every general iteration.
3. Make `key_get_f64_wide` return the raw bits for a flt-flagged key without going through `any_to_key_wide`'s boxing scratch slot (`flt_scratch`).

**Patterns to follow:** `key_get_f64` / `fsite_fill` in `etc/runtime.h` and `etc/runtime.c`; `compile_flt_expr` for float-context compilation.

**Test scenarios:**
- A loop summing `o.x` over objects of two shapes prints the same sum as before, and `/usr/bin/time -l` shows peak memory under 5 MB for 10 million iterations.
- A field holding a boxed (non-raw) float is read in float context and returns the same value, then reads as raw after `fast_learn` converts it.
- A field holding a non-number (string) read in float context produces the same result as today's `any_to_f64` conversion.
- Covers AE3. A key is added to one object mid-loop; the next read returns the right value through the general path.

**Verification:** `polymorphic_read_flt` and `megamorphic_read_flt` peak memory drops below 10 MB, and their output is unchanged.

### U2. Literal coercion in float context

**Goal:** `o.x = o.x + 1` and similar mixes of `flt` fields with numeric literals compile entirely on the fast path.

**Requirements:** R4, R11.

**Dependencies:** U1.

**Files:**
- `src/compiler.c`
- `tests/numbers/flt_literal_operands.ally`, `tests/numbers/flt_literal_operands.out`

**Approach:**
1. In `fast_collect` (the fast-block eligibility pass), treat an integer or decimal literal as a float operand when the other operand of its arithmetic operator is a fast field or `flt` value (KTD4).
2. Emit the literal with the existing `%a` path in `compile_flt_expr`.
3. Keep DEC64 semantics for literals outside float context; untyped programs must not change output.

**Patterns to follow:** number literal handling in `compile_flt_expr`.

**Test scenarios:**
- `o.x = o.x + 1` on a `flt` field compiles with no `any_to_add` in the generated C and produces the same values as `o.x = o.x + 1.0`.
- `o.x * 0.1` keeps binary float semantics (prints the same as Node), while an untyped `0.1 + 0.2` still prints `0.3`.
- A literal next to an untyped variable keeps the DEC64 path.
- Large integer literals beyond 2^53 used in float context round as Node does.

**Verification:** `monomorphic_write_flt` peak memory drops to near 1 MB and its time to Node's range.

### U3. Precomputed shapes for object literals

**Goal:** an object literal with a fixed key list is created with its shape set and float fields stored raw.

**Requirements:** R6, R7, R11.

**Dependencies:** U1.

**Files:**
- `src/compiler.c`
- `etc/runtime.c`, `etc/runtime.h`
- `tests/objects/literal_shapes.ally`, `tests/objects/literal_shapes.out`

**Approach:**
1. For a literal whose keys are all identifiers and that has no spread or inner functions, emit a static key list and a lazily filled static shape word (KTD5).
2. Add a runtime entry that interns a key list into a shape once (reusing `sub_shape`'s table), returning the tagged shape.
3. At creation, write `obj[0]` with that shape, store `flt`-typed values as raw bits, and set their keys to the flt-flagged form, so the shape includes the raw flags exactly as `fast_learn` would produce them.
4. Literals that later gain keys still clear the shape through the existing `sub_reshape`.

**Patterns to follow:** `sub_shape` and `shape_insert` in `etc/runtime.c`; the prediction pre-pass (`predict_collect`) for literal key order.

**Test scenarios:**
- Covers AE4. `make(x, y, z)` returning `{x: x, y: y, z: z}` followed by `o.x + o.y + o.z` takes the fast path on the first iteration (no `fast_learn` call recorded).
- Two literals with the same keys in the same order share one shape; a literal with the keys in another order gets a different shape.
- A literal with a non-`flt` value (string, nested object) keeps that field boxed and the shape still matches what a wide access would compute.
- Adding a key to a literal-created object afterwards produces correct reads of old and new keys.
- `for in` / `Object.keys`-style iteration over a literal-created object lists keys in source order.

**Verification:** `object_create_read_flt` time drops to bump-allocation cost; its only allocation per iteration is the object.

### U4. Polymorphic site caches

**Goal:** fast blocks and `fsite` reads keep up to 4 shapes per object guard.

**Requirements:** R1, R3, R11.

**Dependencies:** U1.

**Files:**
- `src/compiler.c`
- `etc/runtime.h`, `etc/runtime.c`
- `tests/numbers/polymorphic_sites.ally`, `tests/numbers/polymorphic_sites.out`

**Approach:**
1. Replace each fast block object's single `_fh` header and `_fq` positions with up to 4 entries (KTD1); the guard compares the object header against filled entries and selects that entry's positions.
2. Learning in the general branch appends a new entry when the object's shape is not yet cached and fewer than 4 are filled.
3. In versioned-loop fast copies, keep the hoisted invariant guard for entry 0 and the predicted constant offsets (KTD3); other entries load positions per iteration.
4. Extend `fsite` to the same 4-entry form for `key_get_f64` / `key_set_f64`.

**Patterns to follow:** current `_fh`/`_fq`/`_fk` statics and `vl_loads` hoisting in `compile_fast_block`.

**Test scenarios:**
- Covers AE1. Reading `o.x + o.y` over 4 objects with key orders `{x,y}`, `{y,x}`, `{a,x,y}`, `{x,b,y}` prints the same sum as Node, and after the first 4 iterations no learning call runs (count via a debug counter in a test build or by instruction count).
- Covers AE3. A shape change mid-loop to one object falls back correctly while the other 3 shapes stay fast.
- A site that sees shape A, then B, then A again does not re-learn A.
- Entry 0's predicted constant offsets are still used: `nbody_flt` time does not regress.

**Verification:** `polymorphic_read_flt` at or under Node's time; `nbody_flt` within 2 ms of 69 ms.

### U5. Shared (shape, key) cache for megamorphic sites and dynamic keys

**Goal:** sites past 4 shapes and `obj[k]` lookups resolve positions through one process-wide cache.

**Requirements:** R2, R10, R11.

**Dependencies:** U4.

**Files:**
- `etc/runtime.c`, `etc/runtime.h`
- `src/compiler.c`
- `tests/objects/megamorphic_and_dynamic_keys.ally`, `tests/objects/megamorphic_and_dynamic_keys.out`

**Approach:**
1. Add the direct-mapped (shape, key) → position table (KTD2), filled on miss from `obj_find`, with the raw flag stored alongside the position.
2. A megamorphic fast-block guard reads each key's position from the table instead of `_fq`.
3. Dynamic string-key reads and writes (`any_to_key` with a non-constant key) check the table before `any_to_key_wide`.
4. Key identity: compare key values by their interned string value, so a key string from an array literal matches the same identifier key.

**Patterns to follow:** `shape_hash` for hashing; `any_to_key`'s hint fast path.

**Test scenarios:**
- Covers AE2. 8 shapes read through one site print Node's sum with no per-iteration learning and peak memory under 5 MB.
- Covers AE5. `rec[k]` cycling through 4 keys hits the cache after the first 4 lookups.
- A key absent from the object returns `null` (Ally's missing-key result) through the cache path without caching a bogus position.
- A dynamic write to an existing key updates the value; a write to a new key adds it and later reads find it.
- Two different strings with equal contents used as keys find the same field.

**Verification:** `megamorphic_read_flt` and `dynamic_key_read_flt` at or under Node's time.

### U6. Property chains in fast blocks

**Goal:** `o.a.b.x` reads and writes compile on the fast path with a shape guard per intermediate object.

**Requirements:** R5, R11.

**Dependencies:** U4.

**Files:**
- `src/compiler.c`
- `tests/numbers/property_chains.ally`, `tests/numbers/property_chains.out`

**Approach:**
1. Let `fast_collect` accept a member chain whose intermediate links are object-valued fields; each intermediate becomes a fast-block object whose value is loaded from its parent's field.
2. Guard each intermediate's shape in order; a failure at any link takes the general branch.
3. Intermediates loaded from an invariant root are hoisted with it in versioned loops only when no assignment in the loop can change the parent field.

**Patterns to follow:** fast-block object collection (`fast_find_obj`) and invariant hoisting (`vl_invariant`).

**Test scenarios:**
- `o.a.b.x + o.a.b.y` over 8 objects prints Node's sum and compiles with no `any_to_key` in the loop.
- Replacing `o.a` with a different-shaped object mid-loop gives correct values on the next iteration.
- `o.a` being `null` mid-chain produces the same error or result as the general path today.
- A write `o.a.b.x = 1.5` updates the nested field visible through another reference to `o.a.b`.

**Verification:** `nested_chain_read_flt` at or under Node's time.

### U7. Conservative mark-sweep collector

**Goal:** unreachable heap blocks are reclaimed and reused, keeping peak memory bounded by live data.

**Requirements:** R14, R9, R11.

**Dependencies:** U1, U2, U3.

**Files:**
- `etc/runtime.c`, `etc/runtime.h`
- `src/compiler.c` (only to export `_rs`, `_re` and their bounds, and the static shape words and site caches, to the runtime as roots)
- `tests/gc/short_lived_objects.ally`, `tests/gc/short_lived_objects.out`
- `tests/gc/roots.ally`, `tests/gc/roots.out`

**Approach:**
1. Add a per-chunk block-start bitmap maintained by `new_to_get` and `heap_alloc_slow`, plus a mark bitmap (KTD6).
2. Root scan: `setjmp` to spill registers, then:
   - the C stack from the current frame to the stack base recorded at startup;
   - the active part of `_rs` only. Generated functions shadow `arv` and `rsp` locally, so no global marks the top today; U7 adds a high-water bound (maintained by generated calls, or derived from `_rs` pointers found on the C stack plus the frame stride). Scanning all 64 MB would touch untouched pages and break R9.
   - the generated `_re` module array with its length;
   - the runtime's register globals (`rax`…`pdx`, `flt_scratch`, `math_module` and the other math statics);
   - the five function-local `static` module caches in `etc/runtime.c` (console and the sys, math, net and date modules), promoted to file scope so they can be scanned;
   - the shape table, the KTD2 shared cache, and the generated static shape words (U3) and site caches.
3. Mark with an explicit mark stack; decode candidates as in the High-Level Technical Design; trace each marked block's payload words and its `block[-1]` header word (bit 0 cleared), which holds the hash index of objects with many keys (`obj_index`).
4. Sweep into size-class free lists (KTD7); large dedicated chunks are freed back to the OS when unmarked.
5. Change the inline `new_to_get` fast path to pop the matching free list first and zero both the payload and `block[-1]`, so no stale index pointer, `sub_closed` flag or string byte count carries over; keep the bump path as fallback.
6. Strings that grow in place (`block[1]` handed-out bytes) keep their whole block.

**Execution note:** start with the roots test (AE7) against a collector forced to run on every allocation slow path, before tuning the threshold.

**Patterns to follow:** `heap_size` chunk lookup in `etc/runtime.c`; heap block header layout in `etc/runtime.h`.

**Test scenarios:**
- Covers AE6. 5,000,000 short-lived 3-field objects run in under 59 MB peak memory and print the same sum.
- Covers AE7. An object held only by a closure survives a forced collection and reads back unchanged.
- Covers AE7. An object held only in a fast loop copy's C local (`_lc`) or a typed function's raw pointer survives a collection triggered from inside the loop body's general path.
- An array that is grown by `push` across collections keeps all elements.
- A string built by repeated appends in place survives collections with full content.
- Objects reachable only through `_rs` argument slots of an active call survive.
- An object with 10 keys (large enough to get a hash index) survives several collections, and every key still reads back its value.
- A module object (`math`, `console`) used after many collections still works.
- `binarytrees` output is unchanged and its peak memory drops below its current 297 MB.
- With the collector forced on every slow-path allocation, `node tests/run.mjs` still passes.

**Verification:** every `tests/props` benchmark's peak memory at or under Node's, and the full test suite passes with the collector forced on every slow-path allocation.

### U8. Benchmark gate and regression sweep

**Goal:** confirm R13 across `tests/props` and `tests/clbg`, and record the results.

**Requirements:** R12, R13.

**Dependencies:** U1–U7.

**Files:**
- `tests/props/*.out`, `tests/clbg/*.out` (only if output legitimately changes; it should not)
- `tests/parity/golden/**` (regenerated)

**Approach:**
1. Run the props and CLBG suites and compare against the 2026-12-25 numbers in the Problem Frame and in the CLBG table (binarytrees 55, fannkuch_int 197, fasta_flt 95, mandelbrot_flt 58, nbody_flt 69, spectralnorm_flt 78 ms).
2. Where a benchmark misses its target, profile with `/usr/bin/time -l` instruction counts and fix within the owning unit rather than adding a new mechanism.

**Test expectation:** none — this unit runs the gates defined in the Verification Contract.

**Verification:** every row of `node tests/props.mjs` shows ratio ≤ 1.00x and `same as node: yes`.

---

## Verification Contract

- Build: `make -C src` with no warnings.
- Correctness: `node tests/run.mjs` passes all programs, including the new tests listed in U1–U7.
- Parity: `node tests/parity/check.mjs` reports 0 differences after `node tests/parity/check.mjs --generate`, and the regenerated goldens only change generated C, never program output.
- Collector stress: the full test suite also passes with the collector forced to run on every allocation slow path (a runtime environment switch or build flag added in U7).
- Property benchmarks: `ALLY=./builds/ally node tests/props.mjs` shows ratio ≤ 1.00x, `ref ok`, and `same as node yes` for all 7 benchmarks, and ally MB ≤ node MB.
- CLBG: `ALLY=./builds/ally node tests/clbg.mjs` shows every typed benchmark at or under its 2026-12-25 time (within 3% run-to-run noise) and all outputs matching references.

## Definition of Done

- Every requirement R1–R14 holds, shown by the Verification Contract gates.
- Every unit's test scenarios exist as `.ally`/`.out` pairs under `tests/` and pass.
- No code from abandoned approaches remains in `src/compiler.c` or `etc/runtime.*` (for example, unused single-entry site code once U4 lands).
- Backups and scratch files used during the work (`/tmp/compiler_*.c`, hand-edited C) are not part of the diff.
