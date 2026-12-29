# Ally frontend compile performance

Measured 2026-12-29 on Apple M1 Pro, macOS. Times are of `ally --emit`. `--emit` stops after C is generated, so `cc` is not included. Generated-program runtime is recorded in `PERFORMANCE.md`.

Investigation used the native compiler as it stood that day: interleaved lexer and parser, analysis tables scanned linearly, and fixed caps `BIND_MAX` 2048, `AWAIT_CAP` 4096, `FUN_MAX` 2048. Repo sources were left unchanged during the measurements. Phase times come from a throwaway instrumented copy under `/tmp`. Wall times come from the uninstrumented `builds/ally`.

## Method

- Wall time: one discarded launch, then the median of later `ally --emit` runs.
- Tiny, `tests/perf/bench.ally`, `tests/example.ally`, and `tests/clbg/nbody.ally`: median of 21.
- 40,000-line unique-name file `/tmp/ally-large.ally`: median of 3 after discard, 998.973 ms. A later scaling loop on the same shape of file reported 1062.251 ms.
- Synthetic unique-name files: `import sys as {console}` plus `dec aN = N + 1.5 * 2` for the scaling series, and `dec aN = N + 1` for the 20,000 unique-name file.
- Reused-name file: one binding `dec a = 0`, then 20,000 assignments `a = a + 1`.
- Phase split: instrumented `--emit`, median of 5 after one discard on the 20k and 40k files, median of 9 on the smaller files. Scan is lex+parse. Verify and const are the rest of `parse_program`.
- Sampling: `sample ally 2 -wait` from process start during one `--emit` of the 40k-line file. 789 main-thread samples. Each sample is about 1 ms.

The 40k-line source was 1,137,804 bytes. Peak RSS of that `--emit` was 205,373,440 bytes. Generated C was 3,498,425 bytes. `tests/perf/bench.ally` generated 53,425 bytes of C.

## Headline

On large files the compiler’s analysis passes dominate. Lexer and parser are a smaller slice.

`tests/perf/bench.ally --emit` was 6.159 ms. Tiny 41-byte `--emit` was 5.392 ms. Of a 40k-line compile, instrumented scan was 28.4 ms, verify+const 22.9 ms, and compiler work 916.8 ms. Inside the compiler, `await_analyze` was 396.5 ms and `bind_analyze` was 373.8 ms. Sampling sat in linear scans: `await_bind_of` 250 self samples, `bind_of` 229.

The same 20,000 assignments took 105.759 ms when they reused one name and 463.58 ms when every name was unique. Unique names grow the analysis tables. Reused names keep those tables tiny.

## Wall time

| program | bytes | median `--emit` ms |
|---|---:|---:|
| tiny | 41 | 5.392 |
| `tests/perf/bench.ally` | 1787 | 6.159 |
| `tests/example.ally` | 1586 | 6.229 |
| `tests/clbg/nbody.ally` | 2790 | 9.062 |
| 20k reused name | 200034 | 105.759 |
| 20k unique names | 437804 | 463.58 |
| `bench.ally` × 50 | 89400 | 90.296 |
| 40k unique names | 1137804 | 998.973 |

Instrumented coarse split, median milliseconds:

| program | read | parse | compile | utf8 | sum |
|---|---:|---:|---:|---:|---:|
| tiny | 0.032 | 0.012 | 1.299 | 0.015 | 1.358 |
| bench | 0.024 | 0.102 | 1.879 | 0.051 | 2.056 |
| nbody | 0.028 | 0.142 | 4.480 | 0.090 | 4.740 |
| 2k unique assigns | 0.074 | 1.887 | 22.357 | 0.143 | 24.461 |
| 20k unique names | 0.417 | 23.393 | 430.865 | 1.247 | 455.922 |
| 20k reused name | 0.209 | 15.906 | 74.484 | 2.179 | 92.778 |
| 40k unique names | 1.055 | 51.502 | 916.849 | 2.514 | 971.920 |
| bench × 50 | 0.112 | 10.345 | 71.910 | 1.706 | 84.073 |

Whole-process wall time includes process start. Instrumented sums are the Ally work after the process is running. Bench `--emit` wall time is 6.2 ms, of which about 2.5 ms is process start.

## Phase split of `ally --emit`

Median milliseconds from the instrumented compiler.

| program | scan | verify | const | dead | predict | await | bind | cf | emit | asm |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| tiny | 0.010 | 0.001 | 0.002 | 0.003 | 0.000 | 0.011 | 1.351 | 0.010 | 0.054 | 0.006 |
| bench | 0.070 | 0.009 | 0.027 | 0.010 | 0.005 | 0.034 | 1.118 | 0.015 | 0.663 | 0.034 |
| nbody | 0.093 | 0.013 | 0.039 | 0.010 | 0.006 | 0.047 | 1.163 | 1.738 | 1.459 | 0.032 |
| 2k unique assigns | 1.372 | 0.111 | 0.363 | 0.113 | 0.058 | 5.258 | 13.765 | 0.318 | 2.621 | 0.036 |
| 20k reused name | 7.026 | 2.965 | 5.310 | 1.466 | 0.812 | 4.782 | 20.915 | 11.046 | 34.250 | 0.655 |
| 20k unique names | 11.062 | 3.321 | 8.924 | 3.191 | 1.931 | 190.559 | 188.249 | 8.534 | 39.229 | 0.373 |
| 40k unique names | 28.417 | 11.598 | 11.306 | 6.809 | 9.690 | 396.548 | 373.842 | 39.078 | 92.058 | 0.711 |
| bench × 50 | 2.419 | 0.428 | 7.574 | 0.302 | 0.193 | 8.165 | 23.686 | 0.403 | 37.252 | 1.206 |

On 20k assignments, reuse keeps `await_analyze` at 4.8 ms and `bind_analyze` at 20.9 ms. Unique names raise those to 190.6 ms and 188.2 ms. C emit stays near 34–39 ms either way.

On the 40k-line file, parse was 51.5 ms. Unique-name parse of 40k lines was 51 ms versus 16 ms when names were reused. Verify was 11.6 ms of the unique 40k run. `parse_lookup` walked the whole verify stack.

`await_analyze` looped `await_fn_n + await_bind_n + 2` full walks. `cf_program_ready` was 39.1 ms on the 40k-line file and 1.7 ms on nbody.

## Scaling of unique assignments

Uninstrumented `builds/ally --emit`. Horizontal count is assignment lines. Growth turns superlinear once the binding tables fill.

| assignments | bytes | median ms | ms / kloc |
|---:|---:|---:|---:|
| 100 | 2304 | 6.859 | 68.594 |
| 500 | 12304 | 8.940 | 17.881 |
| 1000 | 24804 | 14.321 | 14.321 |
| 2000 | 51804 | 29.591 | 14.795 |
| 4000 | 105804 | 75.573 | 18.893 |
| 8000 | 213804 | 185.968 | 23.246 |
| 16000 | 441804 | 406.691 | 25.418 |
| 40000 | 1137804 | 1062.251 | 26.556 |

## Sample of 40k-line `--emit`

Top of stack, self samples:

| function | self samples |
|---|---:|
| `await_bind_of` | 250 |
| `bind_of` | 229 |
| `await_collect` | 40 |
| `prim_mark` | 40 |
| `hold_escape` | 39 |
| `init_mark_binding` | 39 |

Lexer and parser symbols did not appear in the collapsed self-time list.

## Already applied at investigation time

| area | what was already there |
|---|---|
| Memory | Bump arena, 16-byte alignment, lists grow by doubling. Codegen `Buf`s live on the heap so growth is not kept for the whole compile. |
| Lexer/parser | Interleaved scan with one-token pushback. Token hashes are compile-time constants. Number literals keep an exact DEC64 pack. Line/column live on every `Node`. |
| Driver | Runtime object cached, TCC path, parallel C parts, build-key reuse of an existing executable. |
| Generated code | Inlining, typed `flt`/`int` paths, versioned loops, shape prediction, constant fold, tail calls, certified float regions. Those buy runtime speed. Compile time is a separate track. |

`Node` was 248 bytes. `Text` was 16 bytes. The 256 MB arena `calloc` was lazy on this OS: about 0.01 ms.

## Remaining optimizations, ranked

These are the remaining items as of the investigation.

| pri | change | where | expected buy | risk |
|---|---|---|---|---|
| P0 | Hash-index `bind_of`, `await_bind_of`, `fun_lookup`, `const_decl_of`, `string_slot`, `predict_key`, `call_ready`, `flow_known` | `compile.c`, `parser.c` | Large unique-name files: await+bind 770 ms toward the reused-name cost of ~26 ms. Likely several-fold on 40k-line `--emit`. | Low if keys stay `(frame, slot)` |
| P0 | Stop `await_analyze` from using pass count = functions + bindings + 2. Keep a real fixpoint, and skip the pass when the tree has no `await` | `compile.c` `await_analyze` | On 40k unique names, await is 397 ms. A 2-walk fixpoint plus skip would remove most of that even before hashing. | Promise tracking for programs that do `await` must stay |
| P0 | Grow `BIND_MAX` 2048, `AWAIT_CAP` 4096, `FUN_MAX` 2048 instead of dropping records at the cap | `compile.c` | Scans currently stop growing at the cap, which hides some cost and drops optimizations. Needed with hashing so large files stay correct and fast. | `fun_edge` is `FUN_MAX²`; grow that table carefully |
| P0 | Hash `parse_lookup` by name hash instead of walking the whole verify stack | `parser.c` `parse_lookup` | 40k unique parse is 51 ms vs 16 ms reused. Verify is 11.6 ms of the unique 40k run. Smaller than analysis, still quadratic today. | Shadowing and `parse_declaring` must stay exact |
| P1 | Integer lexer: drop the double API, sticky NaN `state_token`, and per-character function chain | `lexer.c` | Scan of 40k unique lines is 28 ms. A tight integer scanner can plausibly cut that by 2×. On `bench.ally` scan is 0.07 ms, so small files barely move. | JS-port edge cases the tests lock |
| P1 | ASCII/UTF-8 scan path; keep UTF-16 only when the source needs it | `lexer.c`, `main.c` | Every file is decoded to UTF-16 first. 40k-line read is 1.1 ms; the later UTF-16 walk is inside the 28 ms scan. | Identifiers currently allow any unit > 127 |
| P1 | Intern identifier slices; stop copying every name into a fresh `Text` | `lexer.c` `text_make` | Cuts arena traffic and later `text_equal` work. Helps emit and shape compares more than scan. | Lifetime is already arena-wide |
| P1 | Parse number spellings once instead of `lexer_number` plus `lexer_exact_number` / `lexer_integer_number` | `parser.c` | Small constant on numeric-heavy files. | Exact DEC64 rounding must stay |
| P2 | Emit C as bytes, not UTF-16 widened from ASCII; faster integer formatting than `snprintf` | `compile.c` `put` / `put_i64` | 40k-line C emit is 92 ms, assemble+UTF-8 of 3.5 MB is ~3 ms. Byte buffers help emit. Analysis stays 770 ms. | Generated C is ASCII today |
| P2 | Fewer intermediate `Text` allocations in `compile_dispatch`; append into one buffer per function | `compile.c` | Emit is 92 ms on 40k lines and 0.66 ms on bench. Secondary after analysis. | Golden C must stay identical unless goldens are regenerated |
| P2 | Shrink `Node` (248 B) and skip unused compile-only fields on token nodes | `shared.h` | 40k-line peak RSS was 205 MB. Memory win first; time win is cache locality in the many tree walks. | Parser, verify, and compiler all share `Node` |
| P2 | Certified-float readiness: `cf_program_ready` retries whole-program tries, then scans top-level statements with nested function collection | `compile-float.c` | Measured 39 ms on the 40k-line file and 1.7 ms on nbody. Secondary to await/bind, still worth a linear rewrite after P0. | Certified regions must keep the same accept/reject set |
| P2 | `cap_analyze` forward-scans later statements per assignment; `dead_used` walks the frame per unused literal; `fast_suffix` calls `frame_has` per statement | `compile.c` | Quadratic in block length. Cheap on bench; grows on large statement lists. | Capacity hints and dead-literal removal are observable in generated C |
| P2 | `bind_resolve` and `bind_share_aliases` iterate up to `bind_n` passes; `fun_cycle_analyze` walks every function body then fills reachability | `compile.c` | O(`bind_n`²) and O(`fun_n`² × body) once hashing makes `bind_of` cheap. Caps currently hide some of this. | Stability and tail-cycle results must stay identical |
| P3 | Build the ally binary itself with `-O3 -flto`; Makefile was `-O2` | `Makefile` | Possible 5–15% on analysis-heavy compiles. Measure after P0. | None for behavior |
| P3 | Character-class tables, pointer whitespace/comment skip, on-demand line/column | `lexer.c` | Part of the P1 lexer rewrite. `locate_index` currently rescans from the start on a non-adjacent jump. | Error positions must stay 1-based |
| P3 | Skip `bind_analyze` fixed cost on tiny files; tiny bind is 1.35 ms of a 1.3 ms compile phase | `compile.c` `bind_analyze` | `bench.ally --emit` wall is 6.2 ms, of which ~2.5 ms is process start. Saving 1 ms matters for the test loop. | Inlining and shape analysis need bind records |
| P3 | Save and restore line/column on import instead of `locate_index` from the start of the parent file; skip the extra `text_make` of imported UTF-16 | `parser.c`, `main.c` | Matters for multi-file compiles. Single-file `--emit` of the large file never hits this path. | Error positions after import must stay correct |
| P3 | Iterative whitespace/comment skip instead of recursive `parse_node`; bulk scan of units ≤ 32 | `parser.c`, `lexer.c` | Removes stack depth on long whitespace runs. Time win is part of the integer lexer rewrite. | ASI-style newline detection for `yield` / `return` / `throw` uses `lexer_whitespace` |

## Generated-program runtime

Compile-time work above leaves CLBG times unchanged. Remaining generated-code gaps, after the fast paths already in `compile.c`, are general DEC64 arithmetic, CSE/LICM, unboxed property reads on the general path, caches beyond four shapes, and call indirection when direct/inline paths miss. Those belong to a separate runtime slice. Current Ally-versus-Node runtime numbers live in `PERFORMANCE.md`. Historical CLBG wall times live in `docs/clbg-perf.md`.

## Suggested first work

| step | work | done when |
|---|---|---|
| 1 | Hash maps for bind/await/fun/const lookups, plus a real await fixpoint and skip-if-no-await | 40k unique `--emit` drops sharply; goldens and tests still pass |
| 2 | Grow analysis caps; hash `parse_lookup` | Unique-name parse/verify is no longer quadratic; large files keep optimizations past 2048 bindings |
| 3 | Lexer/parser integer scanner, identifier intern, single number parse | Scan time falls on large files and tokens stay the same |
| 4 | C emit as bytes and fewer `Text` temps | Emit time falls; generated C stays equivalent |

Lexer work still matters on large files, where scan is 28 ms. It barely moves `bench.ally`, where scan is 0.07 ms. Small `--emit` time is mostly process start plus a ~1.3 ms `bind_analyze` fixed cost. Rewriting the lexer before hashing analysis tables would optimize 28 ms of a ~999 ms compile.
