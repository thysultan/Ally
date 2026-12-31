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
| binarytrees_flt | 56 | 38 | 1.48x | 73 | 80 |
| fannkuch_dec | 181 | 10093 | 0.02x | 2 | 70 |
| fannkuch_int | 207 | 201 | 1.03x | 2 | 58 |
| fasta_dec | 129 | 904 | 0.14x | 11 | 203 |
| fasta_flt | 58 | 92 | 0.63x | 70 | 188 |
| mandelbrot_dec | 228 | 39699 | 0.01x | 2 | 83 |
| mandelbrot_flt | 55 | 68 | 0.82x | 1 | 59 |
| nbody_dec | 4471 | 100625 | 0.04x | 2 | 173 |
| nbody_flt | 64 | 72 | 0.89x | 2 | 60 |
| spectralnorm_dec | 63 | 67224 | 0.00x | 2 | 86 |
| spectralnorm_flt | 41 | 55 | 0.76x | 2 | 60 |
| total | 5555 | 219071 | 0.03x | 168 | 1118 |

## array_alloc

| case | Ally ms | Node ms | Ally / Node |
|---|---:|---:|---:|
| short | 56.342 | 81.09966700000001 | 0.69x |
| fill8 | 102.111 | 137.184291 | 0.74x |
| idle | 0 | 4.481166999999999 | 0.00x |
| grow | 61.039 | 86.43062500000002 | 0.71x |
| total | 219.492 | 309.196 | 0.71x |

## await

| case | Ally ms | Node ms | Ally / Node |
|---|---:|---:|---:|
| call | 0 | 11.306792 | 0.00x |
| await | 9.388 | 621.916459 | 0.02x |
| object | 85.769 | 110.65429099999994 | 0.78x |
| await_object | 86.793 | 1153.495041 | 0.08x |
| await_fn | 0.005 | 0.46375000000011823 | 0.01x |
| total | 181.955 | 1897.836 | 0.10x |

## bench

| case | Ally ms | Node ms | Ally / Node |
|---|---:|---:|---:|
| loop | 28.253 | 151.340709 | 0.19x |
| decimal | 0 | 24.175083 | 0.00x |
| decimal03 | 0 | 10.163875000000019 | 0.00x |
| fib | 0.002 | 87.648541 | 0.00x |
| fibint | 52.597 | 88.24700000000001 | 0.60x |
| closure | 65.293 | 82.12216699999999 | 0.80x |
| array | 44.067 | 89.54050000000001 | 0.49x |
| object | 8.848 | 37.75025000000005 | 0.23x |
| string | 41.464 | 229.83675000000005 | 0.18x |
| math | 1.461 | 2.1822499999999536 | 0.67x |
| dictionary | 88.709 | 203.22179099999994 | 0.44x |
| total | 330.694 | 1006.229 | 0.33x |

## regex

| case | Ally ms | Node ms | Ally / Node |
|---|---:|---:|---:|
| literal | 2.498 | 6.787083000000003 | 0.37x |
| anchored | 4.221 | 4.820958000000001 | 0.88x |
| search | 0.646 | 3.1035420000000045 | 0.21x |
| miss | 0.63 | 3.0746250000000046 | 0.20x |
| ignorecase | 0.44 | 1.0123749999999987 | 0.43x |
| alternation | 0.293 | 1.6595420000000018 | 0.18x |
| digits | 0.468 | 5.036250000000003 | 0.09x |
| backref | 0.065 | 5.829166999999998 | 0.01x |
| replace | 6.571 | 10.975583 | 0.60x |
| split | 5.544 | 6.440542000000001 | 0.86x |
| backtrack | 0.038 | 4.784542000000002 | 0.01x |
| lookbehind | 0.074 | 0.1713749999999976 | 0.43x |
| total | 21.488 | 53.696 | 0.40x |

## static_site

| case | Ally ms | Node ms | Ally / Node |
|---|---:|---:|---:|
| rex_source | 4.957 | 12.919334 | 0.38x |
| rex_test | 23.37 | 41.744291 | 0.56x |
| rex_split | 42.933 | 53.518417 | 0.80x |
| rex_search | 4.127 | 9.936791999999997 | 0.42x |
| obj_const | 0 | 1.8476249999999936 | 0.00x |
| obj_runtime | 0 | 3.805125000000004 | 0.00x |
| rex_write | 0.139 | 2.6703329999999994 | 0.05x |
| obj_write | 0.352 | 3.5434169999999767 | 0.10x |
| rex_return | 1.029 | 2.831542000000013 | 0.36x |
| obj_return | 0.074 | 2.11695899999998 | 0.03x |
| total | 76.981 | 134.934 | 0.57x |

## Property access

| benchmark | Ally ms | Node ms | Ally / Node | Ally MB | Node MB |
|---|---:|---:|---:|---:|---:|
| call_read_flt | 19 | 118 | 0.16x | 1 | 59 |
| dynamic_key_read_flt | 44 | 77 | 0.58x | 2 | 57 |
| four_decimal_compound_write | 34 | 37 | 0.93x | 2 | 57 |
| four_decimal_write | 34 | 38 | 0.90x | 2 | 57 |
| megamorphic_read_flt | 41 | 69 | 0.60x | 2 | 57 |
| monomorphic_read_flt | 19 | 32 | 0.58x | 2 | 57 |
| monomorphic_write_flt | 23 | 33 | 0.68x | 2 | 57 |
| nested_chain_read_flt | 19 | 31 | 0.61x | 2 | 57 |
| object_create_read_flt | 30 | 38 | 0.80x | 73 | 59 |
| polymorphic_read_flt | 25 | 53 | 0.47x | 2 | 57 |
| polymorphic_write_flt | 33 | 71 | 0.47x | 2 | 58 |
| polymorphic_write_two_flt | 49 | 48 | 1.01x | 2 | 57 |
