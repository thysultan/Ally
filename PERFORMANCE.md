# Performance versus Node

Measured 2026-12-29 on Apple M1 Pro, macOS, Apple clang 21.0.0, Node v26.11.1.

Ally builds used the driver default: `ally -O2 --lto`. A ratio below 1.00x means Ally is faster than Node.

## Method

- CLBG: `npm run clbg`. Each program prints `clbg-elapsed-ms` from `performance.now()`. The first launch is discarded. The table is the best of the next three internal times, rounded to whole milliseconds by the runner. Peak memory is from `/usr/bin/time -l`. A `_flt` or `_int` port is compared with the same Node program as the decimal port.
- Microbenchmarks: `npm run perf`. Each case prints its own best internal time. The total row is whole-process wall time after one discarded launch.
- Property access: included by an unfiltered `npm run perf`. Times are whole-process wall milliseconds, best of three after one discarded launch.

Every Ally output matched its reference file. Node output may differ in the last digits on decimal cases.

Problem sizes for CLBG are the ones in `tests/clbg`: binarytrees N=14, fannkuch N=10, fasta N=250000, mandelbrot N=1000, nbody N=1000000, spectralnorm N=1000.

## CLBG

| benchmark | Ally ms | Node ms | Ally / Node | Ally MB | Node MB |
|---|---:|---:|---:|---:|---:|
| binarytrees | 41 | 36 | 1.14x | 82 | 80 |
| fannkuch | 177 | 198 | 0.89x | 2 | 57 |
| fannkuch_int | 193 | 198 | 0.98x | 2 | 57 |
| fasta | 137 | 95 | 1.44x | 73 | 188 |
| fasta_flt | 82 | 95 | 0.86x | 79 | 188 |
| mandelbrot | 353 | 66 | 5.31x | 2 | 59 |
| mandelbrot_flt | 55 | 66 | 0.83x | 1 | 59 |
| nbody | 4343 | 71 | 61.03x | 2 | 60 |
| nbody_flt | 65 | 71 | 0.91x | 2 | 60 |
| spectralnorm | 123 | 52 | 2.35x | 2 | 59 |
| spectralnorm_flt | 62 | 52 | 1.19x | 2 | 59 |

## await

| case | Ally ms | Node ms | Ally / Node |
|---|---:|---:|---:|
| call | 9.376 | 11.301 | 0.83x |
| await | 9.419 | 613.771 | 0.02x |
| object | 99.782 | 111.884 | 0.89x |
| await_object | 94.172 | 1127.384 | 0.08x |
| await_fn | 0.005 | 0.508 | 0.01x |
| total | 218 | 1901 | 0.11x |

## bench

| case | Ally ms | Node ms | Ally / Node |
|---|---:|---:|---:|
| loop | 28.220 | 154.969 | 0.18x |
| decimal | 0.001 | 24.419 | 0.00x |
| decimal03 | 28.831 | 10.059 | 2.87x |
| fib | 0.005 | 89.282 | 0.00x |
| fibint | 48.979 | 89.926 | 0.54x |
| closure | 64.790 | 88.791 | 0.73x |
| array | 93.315 | 92.197 | 1.01x |
| object | 22.334 | 36.527 | 0.61x |
| string | 62.816 | 282.095 | 0.22x |
| math | 1.430 | 2.275 | 0.63x |
| dictionary | 88.289 | 308.031 | 0.29x |
| total | 444 | 1231 | 0.36x |

## regex

| case | Ally ms | Node ms | Ally / Node |
|---|---:|---:|---:|
| literal | 4.952 | 5.838 | 0.85x |
| anchored | 3.860 | 4.540 | 0.85x |
| search | 1.595 | 3.012 | 0.53x |
| miss | 1.612 | 2.932 | 0.55x |
| ignorecase | 0.800 | 0.918 | 0.87x |
| alternation | 0.685 | 1.575 | 0.43x |
| digits | 0.905 | 4.907 | 0.18x |
| backref | 0.125 | 5.609 | 0.02x |
| replace | 6.464 | 10.344 | 0.62x |
| split | 5.353 | 5.913 | 0.91x |
| backtrack | 0.034 | 4.647 | 0.01x |
| lookbehind | 0.057 | 0.069 | 0.83x |
| total | 185 | 346 | 0.53x |

## Property access

| benchmark | Ally ms | Node ms | Ally / Node | Ally MB | Node MB |
|---|---:|---:|---:|---:|---:|
| call_read_flt | 103 | 156 | 0.66x | 80 | 59 |
| dynamic_key_read_flt | 50 | 109 | 0.45x | 2 | 57 |
| four_decimal_compound_write | 55 | 69 | 0.80x | 2 | 57 |
| four_decimal_write | 52 | 70 | 0.75x | 2 | 57 |
| megamorphic_read_flt | 50 | 102 | 0.49x | 2 | 57 |
| monomorphic_read_flt | 26 | 67 | 0.38x | 1 | 57 |
| monomorphic_write_flt | 27 | 65 | 0.41x | 2 | 57 |
| nested_chain_read_flt | 43 | 68 | 0.62x | 2 | 57 |
| object_create_read_flt | 45 | 74 | 0.61x | 80 | 59 |
| polymorphic_read_flt | 30 | 87 | 0.34x | 2 | 57 |
| polymorphic_write_flt | 39 | 103 | 0.38x | 2 | 57 |
| polymorphic_write_two_flt | 56 | 83 | 0.67x | 2 | 57 |
