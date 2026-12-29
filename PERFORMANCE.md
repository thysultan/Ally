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
| binarytrees | 49 | 39 | 1.27x | 73 | 80 |
| fannkuch | 190 | 206 | 0.92x | 2 | 58 |
| fannkuch_int | 214 | 206 | 1.04x | 2 | 58 |
| fasta | 140 | 95 | 1.47x | 73 | 188 |
| fasta_flt | 72 | 95 | 0.75x | 73 | 188 |
| mandelbrot | 369 | 69 | 5.36x | 2 | 59 |
| mandelbrot_flt | 56 | 69 | 0.82x | 1 | 59 |
| nbody | 4848 | 72 | 66.99x | 2 | 60 |
| nbody_flt | 65 | 72 | 0.89x | 2 | 60 |
| spectralnorm | 140 | 55 | 2.53x | 2 | 60 |
| spectralnorm_flt | 65 | 55 | 1.18x | 2 | 60 |

## await

| case | Ally ms | Node ms | Ally / Node |
|---|---:|---:|---:|
| call | 9.607 | 12.184 | 0.79x |
| await | 9.705 | 660.049 | 0.01x |
| object | 109.336 | 119.554 | 0.91x |
| await_object | 103.292 | 1189.462 | 0.09x |
| await_fn | 0.005 | 0.511 | 0.01x |
| total | 237 | 2028 | 0.12x |

## bench

| case | Ally ms | Node ms | Ally / Node |
|---|---:|---:|---:|
| loop | 28.983 | 154.764 | 0.19x |
| decimal | 0.005 | 25.369 | 0.00x |
| decimal03 | 30.505 | 10.453 | 2.92x |
| fib | 0.008 | 90.360 | 0.00x |
| fibint | 54.197 | 91.514 | 0.59x |
| closure | 67.584 | 85.055 | 0.79x |
| array | 44.727 | 100.792 | 0.44x |
| object | 24.198 | 42.957 | 0.56x |
| string | 64.635 | 301.075 | 0.21x |
| math | 1.436 | 2.240 | 0.64x |
| dictionary | 110.235 | 371.585 | 0.30x |
| total | 431 | 1335 | 0.32x |

## regex

| case | Ally ms | Node ms | Ally / Node |
|---|---:|---:|---:|
| literal | 6.289 | 5.964 | 1.05x |
| anchored | 5.002 | 4.668 | 1.07x |
| search | 0.655 | 3.031 | 0.22x |
| miss | 0.637 | 2.997 | 0.21x |
| ignorecase | 0.331 | 0.936 | 0.35x |
| alternation | 0.294 | 1.602 | 0.18x |
| digits | 0.491 | 5.011 | 0.10x |
| backref | 0.065 | 5.746 | 0.01x |
| replace | 5.982 | 10.299 | 0.58x |
| split | 5.604 | 5.899 | 0.95x |
| backtrack | 0.048 | 4.711 | 0.01x |
| lookbehind | 0.071 | 0.071 | 1.00x |
| total | 167 | 355 | 0.47x |

## Property access

| benchmark | Ally ms | Node ms | Ally / Node | Ally MB | Node MB |
|---|---:|---:|---:|---:|---:|
| call_read_flt | 97 | 155 | 0.63x | 73 | 58 |
| dynamic_key_read_flt | 53 | 119 | 0.44x | 2 | 57 |
| four_decimal_compound_write | 58 | 78 | 0.74x | 2 | 57 |
| four_decimal_write | 56 | 74 | 0.76x | 2 | 57 |
| megamorphic_read_flt | 49 | 105 | 0.47x | 2 | 57 |
| monomorphic_read_flt | 26 | 68 | 0.39x | 2 | 57 |
| monomorphic_write_flt | 29 | 69 | 0.42x | 2 | 57 |
| nested_chain_read_flt | 42 | 66 | 0.64x | 2 | 57 |
| object_create_read_flt | 50 | 84 | 0.59x | 73 | 59 |
| polymorphic_read_flt | 33 | 94 | 0.36x | 2 | 57 |
| polymorphic_write_flt | 43 | 113 | 0.38x | 2 | 57 |
| polymorphic_write_two_flt | 57 | 88 | 0.65x | 2 | 57 |
