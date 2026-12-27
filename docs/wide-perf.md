# Wide-float C versus Ally and Node

Measured 2026-12-27 on Apple M1 Pro, macOS, Apple clang 21.0.0, Node v26.11.1, MPFR from Homebrew.

Apple clang on this machine has no 128-bit, 256-bit, or 512-bit float type: `long double` is 64-bit, `_Float128` is undeclared, and `__float128` is unsupported. The C ports therefore use MPFR significands of 128, 256, and 512 bits. On a compiler that provides `_Float128`, the 128-bit column uses that type. C has no native 256-bit or 512-bit float.

The ports are `tests/wide/nbody.c` and `tests/wide/mandelbrot.c`, at the same problem sizes as `tests/clbg`. Ally builds used `ally -O3 --lto`. Each program was launched once and that launch was discarded. The time below is the best wall time of the next three runs, in milliseconds. Rerun with `npm run wide`.

Every printed result matched: nbody `-0.169075164` then `-0.169086185`, mandelbrot `125000 796911324`.

| benchmark | Ally ms | Node ms | C 128 ms | C 256 ms | C 512 ms |
|---|---:|---:|---:|---:|---:|
| nbody | 4233.7 | 105.8 | 7200.0 | 10315.6 | 15672.6 |
| mandelbrot | 377.7 | 101.4 | 3676.9 | 5516.0 | 8002.7 |
