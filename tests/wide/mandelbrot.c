/* mandelbrot checksum at a requested significand width. argv[1] is 128, 256 or 512.
   Uses _Float128 when the compiler has it and the width is 128; otherwise MPFR. */
#include <stdio.h>
#include <stdlib.h>

#if defined(__FLT128_MANT_DIG__)
#define HAVE_F128 1
#include <quadmath.h>
#else
#define HAVE_F128 0
#endif

#include <mpfr.h>

enum { N = 1000 };

static void die (const char *msg) {
	fprintf(stderr, "%s\n", msg);
	exit(1);
}

#if HAVE_F128
static void mandel_f128 (void) {
	long long sum = 0, bytes = 0;
	for (int y = 0; y < N; y++) {
		_Float128 ci = 2 * (_Float128)y / N - 1;
		int bits = 0, bit = 128;
		for (int x = 0; x < N; x++) {
			_Float128 cr = 2 * (_Float128)x / N - 1.5;
			_Float128 zr = 0, zi = 0, tr = 0, ti = 0;
			int i = 0;
			while (i < 50 && tr + ti <= 4) {
				zi = 2 * zr * zi + ci;
				zr = tr - ti + cr;
				tr = zr * zr;
				ti = zi * zi;
				i++;
			}
			if (tr + ti <= 4) bits |= bit;
			bit >>= 1;
			if (bit == 0 || x == N - 1) {
				sum = (sum * 31 + bits) % 1000000007;
				bytes++;
				bits = 0;
				bit = 128;
			}
		}
	}
	printf("%lld %lld\n", bytes, sum);
}
#endif

static void mandel_mpfr (int bits_width) {
	mpfr_prec_t prec = bits_width;
	mpfr_t ci, cr, zr, zi, tr, ti, tmp, two, four;
	mpfr_inits2(prec, ci, cr, zr, zi, tr, ti, tmp, two, four, (mpfr_ptr)0);
	mpfr_set_ui(two, 2, MPFR_RNDN);
	mpfr_set_ui(four, 4, MPFR_RNDN);
	long long sum = 0, bytes = 0;
	for (int y = 0; y < N; y++) {
		mpfr_mul_ui(ci, two, (unsigned)y, MPFR_RNDN);
		mpfr_div_ui(ci, ci, N, MPFR_RNDN);
		mpfr_sub_ui(ci, ci, 1, MPFR_RNDN);
		int bits = 0, bit = 128;
		for (int x = 0; x < N; x++) {
			mpfr_mul_ui(cr, two, (unsigned)x, MPFR_RNDN);
			mpfr_div_ui(cr, cr, N, MPFR_RNDN);
			mpfr_sub_d(cr, cr, 1.5, MPFR_RNDN);
			mpfr_set_zero(zr, 1); mpfr_set_zero(zi, 1);
			mpfr_set_zero(tr, 1); mpfr_set_zero(ti, 1);
			int i = 0;
			while (i < 50) {
				mpfr_add(tmp, tr, ti, MPFR_RNDN);
				if (!mpfr_lessequal_p(tmp, four)) break;
				mpfr_mul(zi, zr, zi, MPFR_RNDN);
				mpfr_mul(zi, zi, two, MPFR_RNDN);
				mpfr_add(zi, zi, ci, MPFR_RNDN);
				mpfr_sub(zr, tr, ti, MPFR_RNDN);
				mpfr_add(zr, zr, cr, MPFR_RNDN);
				mpfr_mul(tr, zr, zr, MPFR_RNDN);
				mpfr_mul(ti, zi, zi, MPFR_RNDN);
				i++;
			}
			mpfr_add(tmp, tr, ti, MPFR_RNDN);
			if (mpfr_lessequal_p(tmp, four)) bits |= bit;
			bit >>= 1;
			if (bit == 0 || x == N - 1) {
				sum = (sum * 31 + bits) % 1000000007;
				bytes++;
				bits = 0;
				bit = 128;
			}
		}
	}
	printf("%lld %lld\n", bytes, sum);
}

int main (int argc, char **argv) {
	int bits = argc > 1 ? atoi(argv[1]) : 128;
	if (bits != 128 && bits != 256 && bits != 512) die("width must be 128, 256 or 512");
#if HAVE_F128
	if (bits == 128) {
		mandel_f128();
		return 0;
	}
#endif
	mandel_mpfr(bits);
	return 0;
}
