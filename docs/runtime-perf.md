# Performance versus Node

Measured 2026-12-31 on Apple M1 Pro, macOS, Apple clang 21.0.0, Node v26.11.1.

Ally builds used the driver default: `ally -O2 --lto`. A ratio below 1.00x means Ally is faster than Node.

## Method

- Full suite: unfiltered `npm run perf`. That command runs CLBG, the microbenchmarks, and the property-access suite. Each program runs once.
- CLBG: each program prints `clbg-elapsed-ms` from `performance.now()`. The table is that internal time, rounded to whole milliseconds by the runner. Peak memory is from `/usr/bin/time -l`. A `_dec` port compares with a `bigdecimal.js` Node program. A `_flt` or `_int` port compares with the matching IEEE or Number Node program. The total row sums those internal times.
- Microbenchmarks: each case prints its own `performance.now()` time. The total row is the sum of those case times. The suite includes `array_alloc`, `await`, `bench`, `regex`, and `static_site`.
- Property access: each program prints `props-elapsed-ms` from `performance.now()`. The table is that internal time, rounded to whole milliseconds by the runner. Peak memory is from `/usr/bin/time -l`.

Every Ally output matched its reference file. Node output may differ in the last digits on decimal cases.

Problem sizes for CLBG are the ones in `tests/clbg`: binarytrees N=14, fannkuch N=10, fasta N=250000, mandelbrot N=1000, nbody N=1000000, spectralnorm N=1000.

## CLBG

| benchmark | Ally ms | Node ms | Ally / Node | Ally MB | Node MB |
|---|---:|---:|---:|---:|---:|
| binarytrees_flt | 42 | 38 | 1.11x | 72 | 80 |
| fannkuch_dec | 181 | 13496 | 0.01x | 2 | 69 |
| fannkuch_int | 210 | 202 | 1.04x | 2 | 58 |
| fasta_dec | 130 | 909 | 0.14x | 11 | 202 |
| fasta_flt | 58 | 92 | 0.63x | 70 | 188 |
| mandelbrot_dec | 232 | 40778 | 0.01x | 2 | 76 |
| mandelbrot_flt | 57 | 69 | 0.82x | 1 | 59 |
| nbody_dec | 4589 | 105566 | 0.04x | 2 | 165 |
| nbody_flt | 65 | 73 | 0.89x | 2 | 60 |
| spectralnorm_dec | 62 | 69376 | 0.00x | 2 | 82 |
| spectralnorm_flt | 42 | 54 | 0.77x | 2 | 60 |
| total | 5668 | 230653 | 0.02x | 167 | 1099 |

## array_alloc

| case | Ally ms | Node ms | Ally / Node |
|---|---:|---:|---:|
| short | 57.463 | 82.058584 | 0.70x |
| fill8 | 104.005 | 140.640458 | 0.74x |
| idle | 0 | 4.588375000000013 | 0.00x |
| grow | 61.851 | 86.85483299999999 | 0.71x |
| total | 223.319 | 314.142 | 0.71x |

## await

| case | Ally ms | Node ms | Ally / Node |
|---|---:|---:|---:|
| call | 0 | 11.458458 | 0.00x |
| await | 9.416 | 629.735417 | 0.01x |
| object | 89.326 | 113.08299999999997 | 0.79x |
| await_object | 88.725 | 1157.5396660000001 | 0.08x |
| await_fn | 0.005 | 0.5153749999999491 | 0.01x |
| total | 187.472 | 1912.332 | 0.10x |

## bench

| case | Ally ms | Node ms | Ally / Node |
|---|---:|---:|---:|
| loop | 28.694 | 152.64541699999998 | 0.19x |
| decimal | 0 | 24.224583999999993 | 0.00x |
| decimal03 | 0 | 10.212125000000015 | 0.00x |
| fib | 0.003 | 88.50362500000003 | 0.00x |
| fibint | 53.447 | 88.30395799999997 | 0.61x |
| closure | 66.399 | 82.86879199999998 | 0.80x |
| array | 44.805 | 95.00254199999995 | 0.47x |
| object | 8.944 | 37.648041000000035 | 0.24x |
| string | 41.61 | 243.54279100000008 | 0.17x |
| math | 1.421 | 2.5335420000000113 | 0.56x |
| dictionary | 90.048 | 239.54041700000005 | 0.38x |
| total | 335.371 | 1065.026 | 0.31x |

## regex

| case | Ally ms | Node ms | Ally / Node |
|---|---:|---:|---:|
| literal | 2.486 | 6.944540999999999 | 0.36x |
| anchored | 4.032 | 5.051875000000003 | 0.80x |
| search | 0.643 | 3.1419999999999995 | 0.20x |
| miss | 0.63 | 3.173375 | 0.20x |
| ignorecase | 0.351 | 1.038249999999998 | 0.34x |
| alternation | 0.364 | 1.649124999999998 | 0.22x |
| digits | 0.505 | 4.960708999999994 | 0.10x |
| backref | 0.069 | 5.726834000000004 | 0.01x |
| replace | 6.598 | 11.275334 | 0.59x |
| split | 5.749 | 6.719833000000008 | 0.86x |
| backtrack | 0.039 | 4.916416999999996 | 0.01x |
| lookbehind | 0.091 | 0.2628750000000082 | 0.35x |
| total | 21.557 | 54.861 | 0.39x |

## static_site

| case | Ally ms | Node ms | Ally / Node |
|---|---:|---:|---:|
| rex_source | 5.03 | 13.201583 | 0.38x |
| rex_test | 23.305 | 42.388833999999996 | 0.55x |
| rex_split | 43.402 | 54.43875000000001 | 0.80x |
| rex_search | 4.225 | 10.212083000000007 | 0.41x |
| obj_const | 0 | 2.3086250000000064 | 0.00x |
| obj_runtime | 0 | 3.992166999999995 | 0.00x |
| rex_write | 0.134 | 2.5740410000000224 | 0.05x |
| obj_write | 0.34 | 3.5759579999999858 | 0.10x |
| rex_return | 0.992 | 2.9625830000000235 | 0.33x |
| obj_return | 0.073 | 2.162292000000008 | 0.03x |
| total | 77.501 | 137.817 | 0.56x |

## Property access

| benchmark | Ally ms | Node ms | Ally / Node | Ally MB | Node MB |
|---|---:|---:|---:|---:|---:|
| call_read_flt | 125 | 119 | 1.05x | 73 | 59 |
| dynamic_key_read_flt | 44 | 77 | 0.57x | 2 | 58 |
| four_decimal_compound_write | 51 | 38 | 1.35x | 2 | 58 |
| four_decimal_write | 49 | 38 | 1.28x | 2 | 57 |
| megamorphic_read_flt | 44 | 70 | 0.63x | 2 | 57 |
| monomorphic_read_flt | 20 | 33 | 0.61x | 2 | 58 |
| monomorphic_write_flt | 23 | 34 | 0.68x | 2 | 57 |
| nested_chain_read_flt | 37 | 32 | 1.17x | 2 | 57 |
| object_create_read_flt | 32 | 38 | 0.84x | 73 | 59 |
| polymorphic_read_flt | 26 | 55 | 0.47x | 2 | 58 |
| polymorphic_write_flt | 34 | 72 | 0.47x | 2 | 57 |
| polymorphic_write_two_flt | 49 | 49 | 1.00x | 2 | 58 |
