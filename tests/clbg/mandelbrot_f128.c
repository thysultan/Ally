/* Mandelbrot CLBG port in C, IEEE binary128 precision (113-bit significand).
   Apple clang on arm64 has no native 128-bit float, so this uses MPFR at that precision. */
#include <mpfr.h>
#include <stdio.h>
#include <time.h>

enum { PREC = 113 };

static double now_ms (void) {
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
}

int main (void) {
	double benchStart = now_ms();
	const int N = 1000;
	mpfr_t cr, ci, zr, zi, tr, ti, tmp, two, four, n, x, y;
	mpfr_inits2(PREC, cr, ci, zr, zi, tr, ti, tmp, two, four, n, x, y, (mpfr_ptr)0);
	mpfr_set_si(two, 2, MPFR_RNDN);
	mpfr_set_si(four, 4, MPFR_RNDN);
	mpfr_set_si(n, N, MPFR_RNDN);

	long sum = 0, bytes = 0;
	for (int yi = 0; yi < N; yi++) {
		mpfr_set_si(y, yi, MPFR_RNDN);
		mpfr_mul(ci, two, y, MPFR_RNDN);
		mpfr_div(ci, ci, n, MPFR_RNDN);
		mpfr_sub_si(ci, ci, 1, MPFR_RNDN);
		int bits = 0, bit = 128;
		for (int xi = 0; xi < N; xi++) {
			mpfr_set_si(x, xi, MPFR_RNDN);
			mpfr_mul(cr, two, x, MPFR_RNDN);
			mpfr_div(cr, cr, n, MPFR_RNDN);
			mpfr_sub_d(cr, cr, 1.5, MPFR_RNDN);
			mpfr_set_si(zr, 0, MPFR_RNDN);
			mpfr_set_si(zi, 0, MPFR_RNDN);
			mpfr_set_si(tr, 0, MPFR_RNDN);
			mpfr_set_si(ti, 0, MPFR_RNDN);
			int i = 0;
			while (i < 50) {
				mpfr_add(tmp, tr, ti, MPFR_RNDN);
				if (mpfr_cmp(tmp, four) > 0) break;
				mpfr_mul(zi, zr, zi, MPFR_RNDN);
				mpfr_mul(zi, two, zi, MPFR_RNDN);
				mpfr_add(zi, zi, ci, MPFR_RNDN);
				mpfr_sub(zr, tr, ti, MPFR_RNDN);
				mpfr_add(zr, zr, cr, MPFR_RNDN);
				mpfr_mul(tr, zr, zr, MPFR_RNDN);
				mpfr_mul(ti, zi, zi, MPFR_RNDN);
				i++;
			}
			mpfr_add(tmp, tr, ti, MPFR_RNDN);
			if (mpfr_cmp(tmp, four) <= 0) bits |= bit;
			bit >>= 1;
			if (bit == 0 || xi == N - 1) {
				sum = (sum * 31 + bits) % 1000000007;
				bytes++;
				bits = 0;
				bit = 128;
			}
		}
	}
	printf("%ld %ld\n", bytes, sum);
	printf("clbg-elapsed-ms %.3f\n", now_ms() - benchStart);
	mpfr_clears(cr, ci, zr, zi, tr, ti, tmp, two, four, n, x, y, (mpfr_ptr)0);
	return 0;
}
