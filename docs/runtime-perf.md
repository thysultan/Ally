# Performance versus Node

Measured 2026-12-30 on Apple M1 Pro, macOS, Apple clang 21.0.0, Node v26.11.1.

Ally builds used the driver default: `ally -O2 --lto`. A ratio below 1.00x means Ally is faster than Node.

## Method

- CLBG: `npm run clbg`. Each program prints `clbg-elapsed-ms` from `performance.now()`. The first launch is discarded. The table is the best of the next three internal times, rounded to whole milliseconds by the runner. Peak memory is from `/usr/bin/time -l`. A `_flt` or `_int` port is compared with the same Node program as the decimal port.
- Microbenchmarks: `npm run perf`. Each case prints its own best internal time. The total row is whole-process wall time after one discarded launch. The suite includes `array_alloc`, `await`, `bench`, `regex`, and `static_site`.
- Property access: included by an unfiltered `npm run perf`. Times are whole-process wall milliseconds, best of three after one discarded launch.

Every Ally output matched its reference file. Node output may differ in the last digits on decimal cases.

Problem sizes for CLBG are the ones in `tests/clbg`: binarytrees N=14, fannkuch N=10, fasta N=250000, mandelbrot N=1000, nbody N=1000000, spectralnorm N=1000.

## CLBG

| benchmark | Ally ms | Node ms | Ally / Node | Ally MB | Node MB |
|---|---:|---:|---:|---:|---:|
| binarytrees | 35 | 37 | 0.95x | 72 | 80 |
| fannkuch | 178 | 198 | 0.90x | 2 | 57 |
| fannkuch_int | 204 | 198 | 1.03x | 2 | 57 |
| fasta | 123 | 91 | 1.36x | 11 | 188 |
| fasta_flt | 57 | 91 | 0.63x | 70 | 188 |
| mandelbrot | 349 | 67 | 5.24x | 2 | 59 |
| mandelbrot_flt | 55 | 67 | 0.83x | 1 | 59 |
| nbody | 4392 | 70 | 62.61x | 2 | 60 |
| nbody_flt | 63 | 70 | 0.90x | 2 | 60 |
| spectralnorm | 61 | 53 | 1.16x | 2 | 60 |
| spectralnorm_flt | 41 | 53 | 0.77x | 2 | 60 |

## array_alloc

| case | Ally ms | Node ms | Ally / Node |
|---|---:|---:|---:|
| short | 55.740 | 80.780 | 0.69x |
| fill8 | 101.172 | 137.125 | 0.74x |
| idle | 0.000 | 4.626 | 0.00x |
| grow | 60.361 | 84.683 | 0.71x |
| total | 222 | 345 | 0.64x |

## await

| case | Ally ms | Node ms | Ally / Node |
|---|---:|---:|---:|
| call | 9.374 | 11.207 | 0.84x |
| await | 9.366 | 612.586 | 0.02x |
| object | 84.911 | 109.597 | 0.77x |
| await_object | 85.364 | 1121.454 | 0.08x |
| await_fn | 0.005 | 0.469 | 0.01x |
| total | 194 | 1889 | 0.10x |

## bench

| case | Ally ms | Node ms | Ally / Node |
|---|---:|---:|---:|
| loop | 28.136 | 150.396 | 0.19x |
| decimal | 0.002 | 23.838 | 0.00x |
| decimal03 | 0.000 | 9.978 | 0.00x |
| fib | 0.002 | 87.197 | 0.00x |
| fibint | 50.833 | 87.143 | 0.58x |
| closure | 65.150 | 81.560 | 0.80x |
| array | 45.864 | 90.095 | 0.51x |
| object | 8.862 | 35.980 | 0.25x |
| string | 46.480 | 217.494 | 0.21x |
| math | 1.417 | 2.058 | 0.69x |
| dictionary | 94.419 | 199.079 | 0.47x |
| total | 347 | 1031 | 0.34x |

## regex

| case | Ally ms | Node ms | Ally / Node |
|---|---:|---:|---:|
| literal | 2.481 | 5.899 | 0.42x |
| anchored | 4.782 | 4.534 | 1.05x |
| search | 0.641 | 3.029 | 0.21x |
| miss | 0.605 | 3.019 | 0.20x |
| ignorecase | 0.324 | 0.923 | 0.35x |
| alternation | 0.287 | 1.573 | 0.18x |
| digits | 0.474 | 4.863 | 0.10x |
| backref | 0.063 | 5.595 | 0.01x |
| replace | 5.865 | 10.024 | 0.59x |
| split | 5.960 | 5.737 | 1.04x |
| backtrack | 0.046 | 4.643 | 0.01x |
| lookbehind | 0.072 | 0.071 | 1.02x |
| total | 136 | 341 | 0.40x |

## static_site

| case | Ally ms | Node ms | Ally / Node |
|---|---:|---:|---:|
| rex_source | 4.976 | 11.575 | 0.43x |
| rex_test | 47.151 | 40.761 | 1.16x |
| rex_split | 50.176 | 52.598 | 0.95x |
| rex_search | 3.616 | 9.484 | 0.38x |
| obj_const | 0.000 | 1.007 | 0.00x |
| obj_runtime | 0.000 | 2.193 | 0.00x |
| rex_write | 0.124 | 0.434 | 0.29x |
| obj_write | 0.318 | 2.194 | 0.14x |
| rex_return | 0.993 | 2.472 | 0.40x |
| obj_return | 0.073 | 0.446 | 0.16x |
| total | 656 | 789 | 0.83x |

## Property access

| benchmark | Ally ms | Node ms | Ally / Node | Ally MB | Node MB |
|---|---:|---:|---:|---:|---:|
| call_read_flt | 80 | 147 | 0.54x | 73 | 58 |
| dynamic_key_read_flt | 48 | 108 | 0.45x | 2 | 57 |
| four_decimal_compound_write | 55 | 70 | 0.78x | 2 | 57 |
| four_decimal_write | 52 | 69 | 0.76x | 2 | 57 |
| megamorphic_read_flt | 49 | 102 | 0.49x | 2 | 57 |
| monomorphic_read_flt | 24 | 66 | 0.36x | 2 | 57 |
| monomorphic_write_flt | 26 | 65 | 0.41x | 2 | 57 |
| nested_chain_read_flt | 40 | 63 | 0.64x | 2 | 57 |
| object_create_read_flt | 36 | 69 | 0.53x | 73 | 59 |
| polymorphic_read_flt | 29 | 84 | 0.34x | 2 | 57 |
| polymorphic_write_flt | 37 | 104 | 0.36x | 2 | 57 |
| polymorphic_write_two_flt | 53 | 81 | 0.65x | 2 | 57 |
