# CLBG timings versus Node

Measured 2026-12-27 on Apple M1 Pro, macOS, Apple clang 21.0.0, Node v26.11.1.

These historical measurements include whole-process time. The current `tests/clbg.mjs` reports the time each program measures internally with `performance.now()`.

Ally builds used the most aggressive driver setting: `ally -O3 --lto`. Each binary was launched once and that launch was discarded. The time below is the best wall time of the next three runs, in milliseconds. Node ran the matching `tests/clbg/<name>.js` with the same discard and best-of-three rule. A `_flt` or `_int` port is compared with the same Node program as the decimal port.

Problem sizes are the ones in `tests/clbg`: binarytrees N=14, fannkuch N=10, fasta N=250000, mandelbrot N=1000, nbody N=1000000, spectralnorm N=1000.

Every Ally output matched its `tests/clbg/<name>.out` reference and the Node output.

nbody was measured again after the later decimal changes, with the same discard and best-of-three rule. The other rows are from the full run above.

| benchmark | Ally ms | Node ms | Ally / Node |
|---|---:|---:|---:|
| binarytrees | 54.8 | 95.6 | 0.57x |
| fannkuch | 181.4 | 256.6 | 0.71x |
| fannkuch_int | 197.9 | 253.8 | 0.78x |
| fasta | 162.4 | 167.9 | 0.97x |
| fasta_flt | 83.9 | 168.2 | 0.50x |
| mandelbrot | 372.5 | 122.3 | 3.05x |
| mandelbrot_flt | 58.6 | 122.6 | 0.48x |
| nbody | 4223.0 | 125.6 | 33.62x |
| nbody_flt | 67.4 | 126.8 | 0.53x |
| spectralnorm | 122.0 | 108.1 | 1.13x |
| spectralnorm_flt | 92.6 | 109.7 | 0.84x |
