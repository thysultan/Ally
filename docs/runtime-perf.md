# Performance versus Node

Measured 2026-12-31 on Apple M1 Pro, macOS, Apple clang 21.0.0, Node v26.11.1.

Ally builds used the driver default: `ally -O2 --lto`. A ratio below 1.00x means Ally is faster than Node.

## Method

- Full suite: unfiltered `npm run perf`. That command runs CLBG, the microbenchmarks, and the property-access suite. Each program runs once.
- CLBG: each program prints `clbg-elapsed-ms` from `performance.now()`. The table is that internal time, rounded to whole milliseconds by the runner. Peak memory is from `/usr/bin/time -l`. A `_dec` port compares with a `bigdecimal.js` Node program. A `_flt` or `_int` port compares with the matching IEEE or Number Node program. The total row sums those internal times.
- Microbenchmarks: each case prints its own internal time. The total row is whole-process wall time of that launch. The suite includes `array_alloc`, `await`, `bench`, `regex`, and `static_site`.
- Property access: times are whole-process wall milliseconds of that launch.

Every Ally output matched its reference file. Node output may differ in the last digits on decimal cases.

Problem sizes for CLBG are the ones in `tests/clbg`: binarytrees N=14, fannkuch N=10, fasta N=250000, mandelbrot N=1000, nbody N=1000000, spectralnorm N=1000.

## CLBG

| benchmark | Ally ms | Node ms | Ally / Node | Ally MB | Node MB |
|---|---:|---:|---:|---:|---:|
| binarytrees_dec | 66 | 37 | 1.77x | 72 | 80 |
| fannkuch_dec | 248 | 10361 | 0.02x | 2 | 70 |
| fannkuch_int | 234 | 205 | 1.14x | 2 | 58 |
| fasta_dec | 170 | 906 | 0.19x | 11 | 202 |
| fasta_flt | 95 | 93 | 1.02x | 70 | 188 |
| mandelbrot_dec | 397 | 40642 | 0.01x | 1 | 84 |
| mandelbrot_flt | 83 | 70 | 1.18x | 1 | 59 |
| nbody_dec | 4705 | 105280 | 0.04x | 2 | 167 |
| nbody_flt | 65 | 73 | 0.90x | 2 | 60 |
| spectralnorm_dec | 93 | 68263 | 0.00x | 2 | 86 |
| spectralnorm_flt | 90 | 54 | 1.68x | 2 | 60 |
| total | 6246 | 225984 | 0.03x | 167 | 1114 |

## array_alloc

| case | Ally ms | Node ms | Ally / Node |
|---|---:|---:|---:|
| short | 97.04 | 79.258 | 1.22x |
| fill8 | 103.905 | 136.315 | 0.76x |
| idle | 0.000 | 4.622 | 0.00x |
| grow | 60.261 | 86.208 | 0.70x |
| total | 963 | 343 | 2.80x |

## await

| case | Ally ms | Node ms | Ally / Node |
|---|---:|---:|---:|
| call | 29.25 | 11.427 | 2.56x |
| await | 18.323 | 625.730 | 0.03x |
| object | 105.636 | 112.669 | 0.94x |
| await_object | 91.104 | 1129.491 | 0.08x |
| await_fn | 0.006 | 0.469 | 0.01x |
| total | 945 | 1917 | 0.49x |

## bench

| case | Ally ms | Node ms | Ally / Node |
|---|---:|---:|---:|
| loop | 69.252 | 151.975 | 0.46x |
| decimal | 0.028 | 24.038 | 0.00x |
| decimal03 | 0.000 | 10.012 | 0.00x |
| fib | 0.005 | 88.266 | 0.00x |
| fibint | 55.545 | 88.325 | 0.63x |
| closure | 64.887 | 82.188 | 0.79x |
| array | 42.18 | 90.657 | 0.47x |
| object | 8.904 | 36.251 | 0.25x |
| string | 44.819 | 246.871 | 0.18x |
| math | 1.42 | 2.116 | 0.67x |
| dictionary | 95.297 | 222.927 | 0.43x |
| total | 1085 | 1095 | 0.99x |

## regex

| case | Ally ms | Node ms | Ally / Node |
|---|---:|---:|---:|
| literal | 2.534 | 7.296 | 0.35x |
| anchored | 5.882 | 4.960 | 1.19x |
| search | 0.74 | 3.171 | 0.23x |
| miss | 0.634 | 3.091 | 0.21x |
| ignorecase | 0.356 | 1.039 | 0.34x |
| alternation | 0.308 | 1.702 | 0.18x |
| digits | 0.595 | 5.145 | 0.12x |
| backref | 0.065 | 5.841 | 0.01x |
| replace | 6.345 | 11.207 | 0.57x |
| split | 6.215 | 6.150 | 1.01x |
| backtrack | 0.047 | 5.636 | 0.01x |
| lookbehind | 0.076 | 0.383 | 0.20x |
| total | 28 | 98 | 0.29x |

## static_site

| case | Ally ms | Node ms | Ally / Node |
|---|---:|---:|---:|
| rex_source | 5.07 | 12.719 | 0.40x |
| rex_test | 23.455 | 42.322 | 0.55x |
| rex_split | 51.426 | 54.155 | 0.95x |
| rex_search | 4.042 | 9.970 | 0.41x |
| obj_const | 0.000 | 1.893 | 0.00x |
| obj_runtime | 0.000 | 3.714 | 0.00x |
| rex_write | 0.126 | 2.266 | 0.06x |
| obj_write | 0.326 | 3.626 | 0.09x |
| rex_return | 2.915 | 2.814 | 1.04x |
| obj_return | 2.48 | 2.191 | 1.13x |
| total | 95 | 173 | 0.55x |

## Property access

| benchmark | Ally ms | Node ms | Ally / Node | Ally MB | Node MB |
|---|---:|---:|---:|---:|---:|
| call_read_flt | 813 | 153 | 5.32x | 73 | 58 |
| dynamic_key_read_flt | 777 | 116 | 6.70x | 2 | 57 |
| four_decimal_compound_write | 784 | 72 | 10.85x | 2 | 57 |
| four_decimal_write | 781 | 73 | 10.67x | 2 | 57 |
| megamorphic_read_flt | 793 | 122 | 6.48x | 2 | 57 |
| monomorphic_read_flt | 742 | 71 | 10.43x | 1 | 57 |
| monomorphic_write_flt | 731 | 86 | 8.53x | 2 | 57 |
| nested_chain_read_flt | 781 | 65 | 11.98x | 1 | 57 |
| object_create_read_flt | 778 | 75 | 10.43x | 73 | 59 |
| polymorphic_read_flt | 765 | 93 | 8.18x | 1 | 57 |
| polymorphic_write_flt | 763 | 106 | 7.17x | 2 | 57 |
| polymorphic_write_two_flt | 789 | 82 | 9.60x | 2 | 57 |
