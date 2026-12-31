# Ally frontend compile performance

Investigation snapshot: 2026-12-29. Current `--emit` times: 2026-12-30. Both on Apple M1 Pro, macOS. Times are of `ally --emit`. `--emit` stops after C is generated, so `cc` is not included. Generated-program runtime is recorded in `docs/runtime-perf.md`.

The 2026-12-29 investigation used the native compiler as it stood that day: interleaved lexer and parser, analysis tables scanned linearly, and fixed caps `BIND_MAX` 2048, `AWAIT_CAP` 4096, `FUN_MAX` 2048. Repo sources were left unchanged during those measurements. Phase times come from a throwaway instrumented copy under `/tmp`. Wall times come from the uninstrumented `builds/ally`.

The remaining compile-time items from that list were applied after hashing landed. Current wall times below are the uninstrumented compiler after that work.

## Method

- Later measurements time each `ally --emit` once.
- The tables below were collected with one discarded launch, then the median of later `ally --emit` runs.
- Tiny, `tests/perf/bench.ally`, `tests/example/example.ally`, and `tests/clbg/nbody.ally`: median of 21.
- 40,000-line unique-name file: median of 5 after discard on 2026-12-30. The investigation used median of 3.
- Synthetic unique-name files: `import sys as {console}` plus `dec aN = N + 1.5 * 2` for the scaling series, and `dec aN = N + 1` for the 20,000 unique-name file.
- Reused-name file: one binding `dec a = 0`, then 20,000 assignments `a = a + 1`.
- Phase split: instrumented `--emit` from the 2026-12-29 investigation, median of 5 after one discard on the 20k and 40k files, median of 9 on the smaller files. Scan is lex+parse. Verify and const are the rest of `parse_program`.
- Sampling: `sample ally 2 -wait` from process start during one `--emit` of the 40k-line file. 789 main-thread samples. Each sample is about 1 ms.

The 40k-line source was 1,137,804 bytes. Investigation peak RSS of that `--emit` was 205,373,440 bytes. Current peak RSS is 161,841,152 bytes. Generated C was 3,498,423 bytes. `tests/perf/bench.ally` generated 52,389 bytes of C.

## Current wall time

Uninstrumented `./ally --emit`, 2026-12-30. `./ally --help` median was 2.583 ms, so small-file `--emit` is mostly process start.

| program | bytes | median `--emit` ms |
|---|---:|---:|
| tiny | 41 | 3.132 |
| `tests/perf/bench.ally` | 1787 | 3.376 |
| `tests/example/example.ally` | 1586 | 3.415 |
| `tests/clbg/nbody.ally` | 2790 | 5.656 |
| 20k reused name | 200034 | 55.946 |
| 20k unique names | 437804 | 51.452 |
| `bench.ally` × 50 | 89400 | 27.013 |
| 40k unique names | 1137804 | 180.682 |

The same compiler at HEAD, measured in the same session: tiny 3.975 ms, bench 3.618 ms, nbody 5.782 ms, 20k unique 59.695 ms, 40k unique 229.933 ms.

Current scaling of unique assignments, uninstrumented `--emit`:

| assignments | bytes | median ms | ms / kloc |
|---:|---:|---:|---:|
| 100 | 2304 | 2.936 | 29.360 |
| 500 | 12304 | 3.751 | 7.501 |
| 1000 | 24804 | 4.935 | 4.935 |
| 2000 | 51804 | 7.191 | 3.596 |
| 4000 | 105804 | 12.733 | 3.183 |
| 8000 | 213804 | 26.924 | 3.366 |
| 16000 | 441804 | 63.456 | 3.966 |
| 40000 | 1137804 | 180.402 | 4.510 |

`Node` is 216 bytes. `Text` is 24 bytes because ASCII source and generated C can keep a byte pointer beside the UTF-16 units.

## Investigation headline

On large files the compiler’s analysis passes dominated. Lexer and parser were a smaller slice.

`tests/perf/bench.ally --emit` was 6.159 ms. Tiny 41-byte `--emit` was 5.392 ms. Of a 40k-line compile, instrumented scan was 28.4 ms, verify+const 22.9 ms, and compiler work 916.8 ms. Inside the compiler, `await_analyze` was 396.5 ms and `bind_analyze` was 373.8 ms. Sampling sat in linear scans: `await_bind_of` 250 self samples, `bind_of` 229.

The same 20,000 assignments took 105.759 ms when they reused one name and 463.58 ms when every name was unique. Unique names grow the analysis tables. Reused names keep those tables tiny.

## Investigation wall time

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

Whole-process wall time includes process start. Instrumented sums are the Ally work after the process is running. Bench `--emit` wall time was 6.2 ms, of which about 2.5 ms is process start.

## Phase split of investigation `ally --emit`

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

On 20k assignments, reuse kept `await_analyze` at 4.8 ms and `bind_analyze` at 20.9 ms. Unique names raised those to 190.6 ms and 188.2 ms. C emit stayed near 34–39 ms either way.

On the 40k-line file, parse was 51.5 ms. Unique-name parse of 40k lines was 51 ms versus 16 ms when names were reused. Verify was 11.6 ms of the unique 40k run. `parse_lookup` walked the whole verify stack.

`await_analyze` looped `await_fn_n + await_bind_n + 2` full walks. `cf_program_ready` was 39.1 ms on the 40k-line file and 1.7 ms on nbody.

## Investigation scaling of unique assignments

Uninstrumented `builds/ally --emit`. Horizontal count is assignment lines. Growth turned superlinear once the binding tables filled.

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

## Sample of investigation 40k-line `--emit`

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

At investigation time `Node` was 248 bytes and `Text` was 16 bytes. The 256 MB arena `calloc` was lazy on this OS: about 0.01 ms.

## Applied optimizations

These are the remaining items as of the investigation, and what landed.

| pri | change | status |
|---|---|---|
| P0 | Hash-index `bind_of`, `await_bind_of`, `fun_lookup`, `const_decl_of`, `string_slot`, `predict_key`, `call_ready`, `flow_known` | Applied. Keys stay `(frame, slot)` or the function/text pointer. |
| P0 | Stop `await_analyze` from using pass count = functions + bindings + 2. Keep a real fixpoint, and skip the pass when the tree has no `await` | Applied. |
| P0 | Grow `BIND_MAX` 2048, `AWAIT_CAP` 4096, `FUN_MAX` 2048 instead of dropping records at the cap | Applied. Analysis tables grow with the program. |
| P0 | Hash `parse_lookup` by name hash instead of walking the whole verify stack | Applied. Shadowing and `parse_declaring` stay exact. |
| P1 | Integer lexer: drop the double API, sticky NaN `state_token`, and per-character function chain | Applied as an ASCII byte scanner with character-class tables. Token hashes still use the same double sum the `TOKEN_H` table compares against. `state_token` stays 0 after a past-end read. Number scanning keeps the JavaScript lookahead, including signed exponents such as `e-03`. |
| P1 | ASCII/UTF-8 scan path; keep UTF-16 only when the source needs it | Applied. ASCII files stay as bytes. Identifiers still allow any unit above 127 on the UTF-16 path. |
| P1 | Intern identifier slices; stop copying every name into a fresh `Text` | Applied. ASCII names intern by source bytes and widen to UTF-16 on first sighting. The byte pointer lives as long as the source buffer. |
| P1 | Parse number spellings once instead of `lexer_number` plus `lexer_exact_number` / `lexer_integer_number` | Applied. `lexer_number` records the exact DEC64 pack and integer fields; `parse_number` reads that cache. |
| P2 | Emit C as bytes, not UTF-16 widened from ASCII; faster integer formatting than `snprintf` | Applied. Generated C is a byte buffer. Integers are written from the coefficient digits. The build key hashes those bytes. |
| P2 | Fewer intermediate `Text` allocations in `compile_dispatch`; append into one buffer per function | Applied. Nested compiles append into the parent buffer. |
| P2 | Shrink `Node` (248 B) and skip unused compile-only fields on token nodes | `Node` is 216 bytes. A further packing slowed 40k-line `parse_constants` tree walks and was left out. |
| P2 | Certified-float readiness: `cf_program_ready` retries whole-program tries, then scans top-level statements with nested function collection | Applied. Programs without a `toFixed` print skip the tries. Auxiliary clock discovery runs only when a clock was imported. nbody and nbody_flt goldens stay the same. |
| P2 | `cap_analyze` forward-scans later statements per assignment; `dead_used` walks the frame per unused literal; `fast_suffix` calls `frame_has` per statement | Applied. One forward pass sizes a block. Live objects hash once a block has eight of them. Dead-literal refs are hashed, and one gather covers a block. `fast_suffix` walks the trailing statements once. |
| P2 | `bind_resolve` and `bind_share_aliases` iterate up to `bind_n` passes; `fun_cycle_analyze` walks every function body then fills reachability | Applied. Alias stability and escape sharing are worklists. Function reachability and memo edges use adjacency lists. Enter-time of a function is a worklist over callers. |
| P3 | Build the ally binary itself with `-O3 -flto`; Makefile was `-O2` | Applied. |
| P3 | Character-class tables, pointer whitespace/comment skip, on-demand line/column | Applied. Newlines are indexed at `lexer_open`. |
| P3 | Skip `bind_analyze` fixed cost on tiny files; tiny bind was 1.35 ms of a 1.3 ms compile phase | Bind records are still required for inlining and shapes. After hashing, tiny `--emit` is 3.1 ms against a 2.6 ms `--help` launch, so the remaining compile work is a few tenths of a millisecond. `fun_n == 0` skips function, memo, and inline walks. |
| P3 | Save and restore line/column on import instead of `locate_index` from the start of the parent file; skip the extra `text_make` of imported UTF-16 | Applied. |
| P3 | Iterative whitespace/comment skip instead of recursive `parse_node`; bulk scan of units ≤ 32 | Applied. `lexer_whitespace` walks the run in a loop. |

Lexer work still matters on large files. It barely moves `bench.ally`, where scan was 0.07 ms at investigation time. Small `--emit` time is mostly process start.

## Generated-program runtime

Compile-time work above leaves CLBG times unchanged. Remaining generated-code gaps, after the fast paths already in `compile.c`, are general DEC64 arithmetic, CSE/LICM, unboxed property reads on the general path, caches beyond four shapes, and call indirection when direct/inline paths miss. Those belong to a separate runtime slice. Current Ally-versus-Node runtime numbers live in `docs/runtime-perf.md`. Historical CLBG wall times live in `docs/clbg-perf.md`.
