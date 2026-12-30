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
| binarytrees | 36 | 36 | 1.02x | 72 | 80 |
| fannkuch | 179 | 199 | 0.90x | 2 | 57 |
| fannkuch_int | 204 | 199 | 1.03x | 2 | 57 |
| fasta | 124 | 91 | 1.36x | 11 | 188 |
| fasta_flt | 58 | 91 | 0.64x | 70 | 188 |
| mandelbrot | 349 | 67 | 5.24x | 2 | 59 |
| mandelbrot_flt | 54 | 67 | 0.82x | 1 | 59 |
| nbody | 4946 | 70 | 70.54x | 2 | 60 |
| nbody_flt | 64 | 70 | 0.91x | 2 | 60 |
| spectralnorm | 61 | 53 | 1.15x | 2 | 60 |
| spectralnorm_flt | 41 | 53 | 0.77x | 2 | 60 |

## array_alloc

| case | Ally ms | Node ms | Ally / Node |
|---|---:|---:|---:|
| short | 55.962 | 78.799 | 0.71x |
| fill8 | 101.047 | 135.902 | 0.74x |
| idle | 0.000 | 4.548 | 0.00x |
| grow | 60.654 | 85.714 | 0.71x |
| total | 222 | 339 | 0.66x |

## await

| case | Ally ms | Node ms | Ally / Node |
|---|---:|---:|---:|
| call | 9.486 | 11.104 | 0.85x |
| await | 9.423 | 617.864 | 0.02x |
| object | 104.322 | 111.452 | 0.94x |
| await_object | 90.974 | 1116.487 | 0.08x |
| await_fn | 0.005 | 0.521 | 0.01x |
| total | 219 | 1892 | 0.12x |

## bench

| case | Ally ms | Node ms | Ally / Node |
|---|---:|---:|---:|
| loop | 28.028 | 151.195 | 0.19x |
| decimal | 0.002 | 25.429 | 0.00x |
| decimal03 | 0.000 | 10.863 | 0.00x |
| fib | 0.002 | 178.574 | 0.00x |
| fibint | 50.602 | 87.890 | 0.58x |
| closure | 65.031 | 83.328 | 0.78x |
| array | 42.479 | 91.029 | 0.47x |
| object | 8.713 | 36.129 | 0.24x |
| string | 44.391 | 226.832 | 0.20x |
| math | 1.414 | 2.072 | 0.68x |
| dictionary | 94.206 | 209.955 | 0.45x |
| total | 341 | 1150 | 0.30x |

## regex

| case | Ally ms | Node ms | Ally / Node |
|---|---:|---:|---:|
| literal | 2.483 | 5.789 | 0.43x |
| anchored | 4.794 | 4.529 | 1.06x |
| search | 0.640 | 2.968 | 0.22x |
| miss | 0.605 | 2.943 | 0.21x |
| ignorecase | 0.324 | 0.918 | 0.35x |
| alternation | 0.288 | 1.578 | 0.18x |
| digits | 0.476 | 4.901 | 0.10x |
| backref | 0.066 | 5.576 | 0.01x |
| replace | 5.895 | 10.235 | 0.58x |
| split | 5.888 | 5.734 | 1.03x |
| backtrack | 0.046 | 4.639 | 0.01x |
| lookbehind | 0.073 | 0.071 | 1.03x |
| total | 137 | 338 | 0.41x |

## static_site

| case | Ally ms | Node ms | Ally / Node |
|---|---:|---:|---:|
| rex_source | 5.058 | 11.817 | 0.43x |
| rex_test | 48.423 | 41.503 | 1.17x |
| rex_split | 51.868 | 53.927 | 0.96x |
| rex_search | 3.705 | 9.728 | 0.38x |
| obj_const | 0.000 | 1.038 | 0.00x |
| obj_runtime | 0.000 | 2.265 | 0.00x |
| rex_write | 0.127 | 0.447 | 0.28x |
| obj_write | 0.327 | 2.262 | 0.14x |
| rex_return | 2.940 | 2.501 | 1.18x |
| obj_return | 2.274 | 0.452 | 5.04x |
| total | 790 | 814 | 0.97x |

## Property access

| benchmark | Ally ms | Node ms | Ally / Node | Ally MB | Node MB |
|---|---:|---:|---:|---:|---:|
| call_read_flt | 88 | 148 | 0.60x | 73 | 58 |
| dynamic_key_read_flt | 48 | 107 | 0.45x | 2 | 57 |
| four_decimal_compound_write | 55 | 69 | 0.80x | 2 | 57 |
| four_decimal_write | 52 | 70 | 0.74x | 2 | 57 |
| megamorphic_read_flt | 48 | 100 | 0.47x | 2 | 57 |
| monomorphic_read_flt | 25 | 67 | 0.38x | 1 | 57 |
| monomorphic_write_flt | 27 | 65 | 0.42x | 2 | 57 |
| nested_chain_read_flt | 40 | 62 | 0.65x | 2 | 57 |
| object_create_read_flt | 42 | 70 | 0.60x | 73 | 59 |
| polymorphic_read_flt | 29 | 85 | 0.34x | 2 | 57 |
| polymorphic_write_flt | 37 | 103 | 0.36x | 2 | 57 |
| polymorphic_write_two_flt | 53 | 80 | 0.66x | 2 | 57 |
