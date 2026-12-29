# Decimal pack, round, multiply, and divide investigation

Measured 2026-12-28 on Apple M1 Pro, macOS, Apple clang 21.0.0. Verdict binaries used `ally -O3 --lto`. Each binary was launched once and that launch was discarded. The wall time is the best of the next three runs, in milliseconds. The spread is the slowest of those three runs minus the fastest.

The result oracle is the current Ally runtime. GitHub `douglascrockford/DEC64` at master `9f1c9a797d4845463ad4ae7002741fba959b1b8b` is the implementation reference. When the two disagree, this note keeps the Ally result.

A later decision reopened that result constraint. Ally now emits fused multiply-divide and multiply-add, and the fused printed results are accepted. The measurements below still describe the separate operations that this investigation timed.

The current compiler treats a function declaration as a constant call. A primitive or object name that is never reassigned is compiled as a constant: the primitive is inlined, and the object keeps its literal shape. The timed programs and their renamed copies used that compiler. The renamed copies kept the same bindings, so they took the same constant path.

## Characterization

`tests/numbers/decimal_paths.ally` records the current printed results.

| case | expression | printed |
|---|---|---|
| fitting exponent-zero product | `12 * 34` | `408` |
| fitting fractional pack | `1.25 * 8` | `10` |
| 128-bit product | `36028797018963967 * 36028797018963967` | `1.2980742146337068e33` |
| product that rounds | `12345678901234567 * 89.01234567890123` | `1098917837997408800` |
| inexact integer divide | `123456789 / 7` | `17636684.142857143` |
| exact integer divide | `100 / 4` | `25` |
| repeating divide | `1 / 3` | `0.33333333333333333` |
| fractional add | `0.1 + 0.2` | `0.3` |
| fitting add | `1.25 + 1.25` | `2.5` |
| pack past the top coefficient | `36028797018963967 + 1` | `36028797018963970` |
| zero | `0` | `0` |
| negative zero | `-0.0` | `0` |
| nan | `0 / 0` | `null` |
| division by zero | `1 / 0` | `null` |
| negative division by zero | `-1 / 0` | `null` |
| fitting fractional multiply | `1.5 * 2.0` | `3` |
| fitting fractional divide | `2.5 / 2.0` | `1.25` |
| small fractional product | `0.125 * 0.125` | `0.015625` |
| pack that drops digits | `9999999999999999 * 1.0000000000000002` | `10000000000000001` |
| half-away-from-zero tie | `36028797018963967 * 5` | `180143985094819840` |
| negative tie | `-36028797018963967 * 5` | `-180143985094819840` |

The tie drops one digit from `180143985094819835`. The remainder is exactly 5, and the printed result rounds away from zero.

These fixtures still matched their current `.out` files on the same native build: `tests/values/decimal`, `tests/numbers/division_precision`, `tests/values/arithmetic`, `tests/clbg/nbody`, `tests/clbg/mandelbrot`, `tests/clbg/spectralnorm`, and `tests/clbg/fannkuch`.

Separate multiply then divide keeps the Ally result:

- `36028797018963967 * 36028797018963967` prints `1.2980742146337068e33`
- that product divided by `36028797018963967` prints `36028797018963966`

## GitHub reference

Master `9f1c9a79` still uses the DEC64 layout: coefficient in bits 63..8, exponent in the low byte. `dec64.obj.html` states the reference rounding rule: nearest value, ties away from zero. Ally uses the same tie rule.

Ally already differs from the reference pack. `dec64_new` in `dec64.s` shrinks a coefficient by dividing by 10 until it fits, then rounds the last remainder. Ally `dec_pack` counts the excess digits and drops them in one reciprocal division. A later tightening has to beat that Ally path. Copying the digit-at-a-time shrink would not.

GitHub `dec64_multiply_divide` and `dec64_multiply_add` do not round the product. The reference test expects `maxint * maxint / maxint` to equal `maxint`. Ally's separate multiply and divide print `36028797018963966`. Those fused operations were ineligible while this investigation required the separately rounded printed results.

A result-preserving cost that the samples actually show is the current one-step round: digit count, reciprocal divide by a power of ten, and the pack that calls that round. A later plan may try to reach the same rounded coefficient with less of that work. This investigation does not implement that change.

## Measurement method

The verdict wall times come from the uninstrumented `ally -O3 --lto` binaries.

A sample of those binaries could not name pack, round, multiply, or divide, because the `-O3 --lto` build inlined them into the program. Timed probes were tried next. They kept the printed results, and they slowed nbody from about 4.2 s to about 11.2 s. Those probe shares were discarded. The probes were removed, and `etc/runtime.c` and `etc/runtime.h` were restored to the sources present before the probes.

Exclusive shares below come from a measurement build of the same generated C and the restored runtime, compiled so the arithmetic functions stayed out of line. Each measurement binary printed the same text as the verdict binary. A 1 ms sample recorded the top of the stack. Pack is `num_pack128` and the other pack entries. Round is `dec_round128`, `dec_digits128`, `dec_recip_div`, and `ally_sqrt_pack`, including those calls made from multiply, divide, add, or square root. Multiply, divide, add, and square root count only the samples whose top frame is that operation. `dec_divlu` samples under square root count as square root. `dec_divlu` samples under divide count as divide. The add share is `num_add`, `any_to_add`, and `any_to_sub`. That add share is an upper bound on mixed-exponent add, because the sample does not split the equal-exponent return inside `num_add`.

The four-operation share is pack plus round plus exclusive multiply plus exclusive divide. The hypothetical cut is the verdict best time multiplied by that share.

## Wall times and paths

| program | best ms | spread ms | runs ms | path |
|---|---:|---:|---|---|
| nbody | 4330.0 | 225.6 | 4330.0, 4435.0, 4555.6 | decimal `any_to_mul`, `any_to_div`, `ally_math_sqrt` |
| orbit_energy, renamed nbody | 4311.6 | 55.1 | 4366.6, 4347.7, 4311.6 | same decimal path; printed `tests/clbg/nbody.out` |
| mandelbrot | 372.4 | 3.0 | 375.4, 372.4, 374.7 | certified float on the sampled hot path |
| escape_count, renamed mandelbrot | 373.5 | 0.5 | 374.0, 373.5, 373.9 | certified float; printed `tests/clbg/mandelbrot.out` |
| spectralnorm | 121.4 | 1.9 | 123.3, 122.4, 121.4 | certified float |
| power_norm, renamed spectralnorm | 122.6 | 3.5 | 126.0, 122.6, 126.1 | certified float; printed `tests/clbg/spectralnorm.out` |
| fannkuch | 183.6 | 2.7 | 183.6, 185.8, 186.3 | integer control |
| fraction_kernel | 1176.8 | 12.5 | 1189.3, 1185.9, 1176.8 | decimal multiply, divide, and add |

nbody and the fraction kernel stayed on decimal arithmetic. Mandelbrot and spectralnorm printed their current decimal results, and the sampled time sat in certified float. Those two wall times are not evidence about decimal pack, round, multiply, or divide. The earlier instrumented fannkuch run entered no pack, round, multiply, divide, mixed add, or square root.

## Exclusive shares

| program | pack | round | mul | div | four ops | add | sqrt | add + sqrt | four-op cut ms |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| nbody | 18.6% | 41.6% | 5.1% | 5.0% | 70.3% | 9.1% | 8.9% | 18.0% | 3045 |
| orbit_energy | 20.1% | 40.1% | 6.2% | 4.9% | 71.3% | 9.1% | 8.6% | 17.7% | 3074 |
| fraction_kernel | 17.5% | 50.9% | 4.0% | 17.7% | 90.0% | 7.3% | 0.0% | 7.3% | 1060 |
| mandelbrot | 0% | 0% | 0% | 0% | 0% | 0% | 0% | 0% | not a decimal share |
| escape_count | 0% | 0% | 0% | 0% | 0% | 0.7% | 0% | 0.7% | not a decimal share |
| spectralnorm | 0% | 0% | 0% | 0% | 0% | 0% | 0% | 0% | not a decimal share |
| power_norm | 0% | 0% | 0% | 0% | 0% | 0% | 0% | 0% | not a decimal share |

On nbody, orbit_energy, and the fraction kernel, pack and round are most of the four-operation share. Exclusive multiply and divide are smaller. Mixed-exponent add plus square root stay below the four operations even when the whole `num_add` share is counted as mixed add.

## Verdict

**Go** for decimal nbody and its renamed copy `orbit_energy`.

nbody passes: the four-operation cut of 3045 ms is larger than the 225.6 ms spread, and add plus square root own 18.0%, less than the 70.3% four-operation share. The renamed copy passes the same checks: cut 3074 ms against a 55.1 ms spread, and add plus square root at 17.7% against 71.3%.

The fraction kernel also passes those checks. It does not decide the verdict by itself.

These programs failed the decimal go rule because the timed run left decimal arithmetic: mandelbrot, escape_count, spectralnorm, and power_norm. fannkuch is the integer control, and it did not spend the run in the four decimal operations.

The result-preserving tightening a later plan may pursue is the one-step pack and round that owns most of the passing time: digit counting, the reciprocal divide by a power of ten, and the pack that calls that round. GitHub fused multiply-divide and multiply-add stayed ineligible for this investigation. Production pack, round, multiply, and divide were left unchanged by the investigation itself.
