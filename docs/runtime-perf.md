# Performance versus Node

Measured 2027-01-01 on Apple M1 Pro, macOS, Apple clang 21.0.0, Node v26.11.1.

Ally builds used the driver default: `ally -O2 --lto`. A ratio below 1.00x means Ally is faster than Node. HEAD is origin/HEAD `1dfa847`, measured in the same session with the same suite. Ally / HEAD above 1.00x means the current tree is slower than HEAD.

## Method

- Full suite: unfiltered `npm run perf`. That command runs CLBG, the microbenchmarks, and the property-access suite. Each program runs once.
- CLBG: each program prints `clbg-elapsed-ms` from `performance.now()`. The table is that internal time, rounded to whole milliseconds by the runner. Peak memory is from `/usr/bin/time -l`. A `_dec` port compares with a `bigdecimal.js` Node program. A `_flt` or `_int` port compares with the matching IEEE or Number Node program. The total row sums those internal times.
- Microbenchmarks: each case prints its own `performance.now()` time. The total row is the sum of those case times. The suite includes `array_alloc`, `await`, `bench`, `regex`, and `static_site`.
- Property access: each program prints `props-elapsed-ms` from `performance.now()`. The table is that internal time, rounded to whole milliseconds by the runner. Peak memory is from `/usr/bin/time -l`.

Every Ally output matched its reference file. Node output may differ in the last digits on decimal cases.

Problem sizes for CLBG are the ones in `tests/clbg`: binarytrees N=14, fannkuch N=10, fasta N=250000, mandelbrot N=1000, nbody N=1000000, spectralnorm N=1000.

## CLBG

| benchmark | Ally ms | HEAD ms | Ally / HEAD | Node ms | Ally / Node | Ally MB | Node MB |
|---|---:|---:|---:|---:|---:|---:|---:|
| binarytrees_flt | 57 | 99 | 0.58x | 38 | 1.48x | 73 | 80 |
| fannkuch_dec | 183 | 220 | 0.83x | 13041 | 0.01x | 2 | 67 |
| fannkuch_int | 206 | 249 | 0.83x | 199 | 1.03x | 2 | 57 |
| fasta_dec | 130 | 176 | 0.74x | 893 | 0.15x | 11 | 203 |
| fasta_flt | 58 | 107 | 0.54x | 93 | 0.62x | 70 | 188 |
| mandelbrot_dec | 228 | 264 | 0.86x | 39511 | 0.01x | 2 | 78 |
| mandelbrot_flt | 55 | 89 | 0.62x | 67 | 0.82x | 1 | 59 |
| nbody_dec | 4407 | 4431 | 0.99x | 99193 | 0.04x | 2 | 168 |
| nbody_flt | 65 | 65 | 1.00x | 71 | 0.91x | 2 | 60 |
| spectralnorm_dec | 61 | 95 | 0.64x | 68086 | 0.00x | 2 | 86 |
| spectralnorm_flt | 41 | 79 | 0.52x | 53 | 0.78x | 2 | 60 |
| total | 5490 | 5874 | 0.93x | 221246 | 0.02x | 168 | 1105 |

## array_alloc

| case | Ally ms | HEAD ms | Ally / HEAD | Node ms | Ally / Node |
|---|---:|---:|---:|---:|---:|
| short | 55.238 | 103.296 | 0.53x | 80.150666 | 0.69x |
| fill8 | 102.669 | 103.233 | 0.99x | 136.368292 | 0.75x |
| idle | 0 | 0 | n/a | 4.6542920000000265 | 0.00x |
| grow | 60.736 | 59.921 | 1.01x | 85.65433300000001 | 0.71x |
| total | 218.643 | 266.450 | 0.82x | 306.828 | 0.71x |

## await

| case | Ally ms | HEAD ms | Ally / HEAD | Node ms | Ally / Node |
|---|---:|---:|---:|---:|---:|
| call | 0.001 | 0 | n/a | 11.141958000000002 | 0.00x |
| await | 9.376 | 35.941 | 0.26x | 621.742417 | 0.02x |
| object | 95.575 | 98.138 | 0.97x | 110.51241700000003 | 0.86x |
| await_object | 88.922 | 85.06 | 1.05x | 1121.294625 | 0.08x |
| await_fn | 0.007 | 0.005 | 1.40x | 0.476709000000028 | 0.01x |
| total | 193.881 | 219.144 | 0.88x | 1865.168 | 0.10x |

## bench

| case | Ally ms | HEAD ms | Ally / HEAD | Node ms | Ally / Node |
|---|---:|---:|---:|---:|---:|
| loop | 28.089 | 75.693 | 0.37x | 151.01058400000002 | 0.19x |
| decimal | 0 | 0 | n/a | 23.90745799999999 | 0.00x |
| decimal03 | 0 | 0 | n/a | 9.838333000000006 | 0.00x |
| fib | 0.002 | 0.003 | 0.67x | 87.36445800000001 | 0.00x |
| fibint | 52.155 | 56.86 | 0.92x | 87.729375 | 0.59x |
| closure | 65.377 | 65.471 | 1.00x | 82.70795799999996 | 0.79x |
| array | 44.057 | 44.339 | 0.99x | 89.43395800000008 | 0.49x |
| object | 8.718 | 8.682 | 1.00x | 36.138417000000004 | 0.24x |
| string | 44.211 | 41.34 | 1.07x | 222.43829199999993 | 0.20x |
| math | 1.467 | 1.423 | 1.03x | 2.0543749999999363 | 0.71x |
| dictionary | 86.381 | 88.9 | 0.97x | 201.674084 | 0.43x |
| total | 330.457 | 382.711 | 0.86x | 994.297 | 0.33x |

## regex

| case | Ally ms | HEAD ms | Ally / HEAD | Node ms | Ally / Node |
|---|---:|---:|---:|---:|---:|
| literal | 2.518 | 6.424 | 0.39x | 6.801292 | 0.37x |
| anchored | 3.986 | 9.572 | 0.42x | 4.8216670000000015 | 0.83x |
| search | 0.646 | 1.426 | 0.45x | 3.117124999999998 | 0.21x |
| miss | 0.633 | 1.336 | 0.47x | 3.060707999999998 | 0.21x |
| ignorecase | 0.333 | 0.697 | 0.48x | 1.0105000000000004 | 0.33x |
| alternation | 0.293 | 0.617 | 0.47x | 1.654167000000001 | 0.18x |
| digits | 0.468 | 0.91 | 0.51x | 4.9559580000000025 | 0.09x |
| backref | 0.065 | 0.12 | 0.54x | 5.645541999999999 | 0.01x |
| replace | 6.363 | 11.304 | 0.56x | 10.413583000000003 | 0.61x |
| split | 5.497 | 7.665 | 0.72x | 6.056666999999997 | 0.91x |
| backtrack | 0.038 | 0.056 | 0.68x | 5.164083000000005 | 0.01x |
| lookbehind | 0.076 | 0.11 | 0.69x | 0.23987500000001205 | 0.32x |
| total | 20.916 | 40.237 | 0.52x | 52.941 | 0.40x |

## static_site

| case | Ally ms | HEAD ms | Ally / HEAD | Node ms | Ally / Node |
|---|---:|---:|---:|---:|---:|
| rex_source | 4.973 | 23.03 | 0.22x | 13.125792 | 0.38x |
| rex_test | 23.82 | 40.701 | 0.59x | 41.4675 | 0.57x |
| rex_split | 42.76 | 51.156 | 0.84x | 53.35041699999999 | 0.80x |
| rex_search | 4.066 | 3.997 | 1.02x | 9.925374999999988 | 0.41x |
| obj_const | 0 | 0 | n/a | 1.813416000000018 | 0.00x |
| obj_runtime | 0 | 0 | n/a | 3.8904999999999745 | 0.00x |
| rex_write | 0.127 | 0.124 | 1.02x | 2.303457999999978 | 0.06x |
| obj_write | 0.324 | 0.318 | 1.02x | 3.640874999999994 | 0.09x |
| rex_return | 1.026 | 1.001 | 1.02x | 2.9726670000000013 | 0.35x |
| obj_return | 0.075 | 0.073 | 1.03x | 2.058334000000002 | 0.04x |
| total | 77.171 | 120.400 | 0.64x | 134.548 | 0.57x |

## Property access

| benchmark | Ally ms | HEAD ms | Ally / HEAD | Node ms | Ally / Node | Ally MB | Node MB |
|---|---:|---:|---:|---:|---:|---:|---:|
| call_read_flt | 19 | 42 | 0.45x | 117 | 0.16x | 1 | 58 |
| dynamic_key_read_flt | 44 | 90 | 0.49x | 76 | 0.58x | 2 | 57 |
| four_decimal_compound_write | 34 | 71 | 0.48x | 37 | 0.90x | 2 | 57 |
| four_decimal_write | 34 | 72 | 0.47x | 38 | 0.91x | 2 | 57 |
| megamorphic_read_flt | 41 | 93 | 0.44x | 68 | 0.61x | 2 | 57 |
| monomorphic_read_flt | 19 | 50 | 0.38x | 32 | 0.58x | 2 | 57 |
| monomorphic_write_flt | 23 | 59 | 0.39x | 33 | 0.70x | 2 | 58 |
| nested_chain_read_flt | 19 | 23 | 0.83x | 30 | 0.62x | 2 | 57 |
| object_create_read_flt | 31 | 61 | 0.51x | 37 | 0.82x | 73 | 59 |
| polymorphic_read_flt | 25 | 68 | 0.37x | 52 | 0.48x | 2 | 57 |
| polymorphic_write_flt | 33 | 74 | 0.45x | 71 | 0.47x | 2 | 57 |
| polymorphic_write_two_flt | 49 | 88 | 0.56x | 48 | 1.03x | 2 | 57 |
