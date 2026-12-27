/* nbody at a requested significand width. argv[1] is 128, 256 or 512.
   Uses _Float128 when the compiler has it and the width is 128; otherwise MPFR. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__FLT128_MANT_DIG__)
#define HAVE_F128 1
#include <quadmath.h>
#else
#define HAVE_F128 0
#endif

#include <mpfr.h>

enum { NB = 5 };

static void die (const char *msg) {
	fprintf(stderr, "%s\n", msg);
	exit(1);
}

#if HAVE_F128
static void nbody_f128 (void) {
	typedef _Float128 F;
	F x[NB], y[NB], z[NB], vx[NB], vy[NB], vz[NB], mass[NB];
	const F pi = 3.14159265358979323846264338327950280F128;
	const F solar = 4 * pi * pi;
	const F days = 365.24F128;
	const F dt = 0.01F128;
	const char *raw[NB][7] = {
		{"0", "0", "0", "0", "0", "0", "1"},
		{"4.84143144246472090", "-1.16032004402742839", "-0.103622044471123109", "0.00166007664274403694", "0.00769901118419740425", "-0.0000690460016972063023", "0.000954791938424326609"},
		{"8.34336671824457987", "4.12479856412430479", "-0.403523417114321381", "-0.00276742510726862411", "0.00499852801234917238", "0.0000230417297573763929", "0.000285885980666130812"},
		{"12.8943695621391310", "-15.1111514016986312", "-0.223307578892655734", "0.00296460137564761618", "0.00237847173959480950", "-0.0000296589568540237556", "0.0000436624404335156298"},
		{"15.3796971148509165", "-25.9193146099879641", "0.179258772950371181", "0.00268067772490389322", "0.00162824170038242295", "-0.0000951592254519715870", "0.0000515138902046611451"}
	};
	for (int i = 0; i < NB; i++) {
		x[i] = strtof128(raw[i][0], NULL);
		y[i] = strtof128(raw[i][1], NULL);
		z[i] = strtof128(raw[i][2], NULL);
		vx[i] = strtof128(raw[i][3], NULL) * days;
		vy[i] = strtof128(raw[i][4], NULL) * days;
		vz[i] = strtof128(raw[i][5], NULL) * days;
		mass[i] = strtof128(raw[i][6], NULL) * solar;
	}
	F px = 0, py = 0, pz = 0;
	for (int i = 0; i < NB; i++) {
		px += vx[i] * mass[i];
		py += vy[i] * mass[i];
		pz += vz[i] * mass[i];
	}
	vx[0] = -px / solar;
	vy[0] = -py / solar;
	vz[0] = -pz / solar;
	F e = 0;
	for (int pass = 0; pass < 2; pass++) {
		e = 0;
		for (int i = 0; i < NB; i++) {
			e += 0.5F128 * mass[i] * (vx[i] * vx[i] + vy[i] * vy[i] + vz[i] * vz[i]);
			for (int j = i + 1; j < NB; j++) {
				F dx = x[i] - x[j], dy = y[i] - y[j], dz = z[i] - z[j];
				e -= mass[i] * mass[j] / sqrtf128(dx * dx + dy * dy + dz * dz);
			}
		}
		char buf[64];
		quadmath_snprintf(buf, sizeof buf, "%.9Qf", e);
		puts(buf);
		if (pass) break;
		for (int n = 0; n < 1000000; n++) {
			for (int i = 0; i < NB; i++) {
				for (int j = i + 1; j < NB; j++) {
					F dx = x[i] - x[j], dy = y[i] - y[j], dz = z[i] - z[j];
					F d2 = dx * dx + dy * dy + dz * dz;
					F mag = dt / (d2 * sqrtf128(d2));
					F bim = mass[i] * mag, bjm = mass[j] * mag;
					vx[i] -= dx * bjm; vy[i] -= dy * bjm; vz[i] -= dz * bjm;
					vx[j] += dx * bim; vy[j] += dy * bim; vz[j] += dz * bim;
				}
			}
			for (int i = 0; i < NB; i++) {
				x[i] += dt * vx[i];
				y[i] += dt * vy[i];
				z[i] += dt * vz[i];
			}
		}
	}
}
#endif

static void nbody_mpfr (int bits) {
	mpfr_prec_t prec = bits;
	mpfr_t bx[NB], by[NB], bz[NB], bvx[NB], bvy[NB], bvz[NB], bmass[NB];
	mpfr_t solar, days, dt, half, tmp, tmp2, dx, dy, dz, d2, mag, bim, bjm, e, pi;
	mpfr_inits2(prec, solar, days, dt, half, tmp, tmp2, dx, dy, dz, d2, mag, bim, bjm, e, pi, (mpfr_ptr)0);
	for (int i = 0; i < NB; i++) mpfr_inits2(prec, bx[i], by[i], bz[i], bvx[i], bvy[i], bvz[i], bmass[i], (mpfr_ptr)0);
	mpfr_set_str(pi, "3.141592653589793", 10, MPFR_RNDN);
	mpfr_mul(solar, pi, pi, MPFR_RNDN);
	mpfr_mul_ui(solar, solar, 4, MPFR_RNDN);
	mpfr_set_str(days, "365.24", 10, MPFR_RNDN);
	mpfr_set_str(dt, "0.01", 10, MPFR_RNDN);
	mpfr_set_str(half, "0.5", 10, MPFR_RNDN);
	const char *raw[NB][7] = {
		{"0", "0", "0", "0", "0", "0", "1"},
		{"4.84143144246472090", "-1.16032004402742839", "-0.103622044471123109", "0.00166007664274403694", "0.00769901118419740425", "-0.0000690460016972063023", "0.000954791938424326609"},
		{"8.34336671824457987", "4.12479856412430479", "-0.403523417114321381", "-0.00276742510726862411", "0.00499852801234917238", "0.0000230417297573763929", "0.000285885980666130812"},
		{"12.8943695621391310", "-15.1111514016986312", "-0.223307578892655734", "0.00296460137564761618", "0.00237847173959480950", "-0.0000296589568540237556", "0.0000436624404335156298"},
		{"15.3796971148509165", "-25.9193146099879641", "0.179258772950371181", "0.00268067772490389322", "0.00162824170038242295", "-0.0000951592254519715870", "0.0000515138902046611451"}
	};
	for (int i = 0; i < NB; i++) {
		mpfr_set_str(bx[i], raw[i][0], 10, MPFR_RNDN);
		mpfr_set_str(by[i], raw[i][1], 10, MPFR_RNDN);
		mpfr_set_str(bz[i], raw[i][2], 10, MPFR_RNDN);
		mpfr_set_str(bvx[i], raw[i][3], 10, MPFR_RNDN);
		mpfr_set_str(bvy[i], raw[i][4], 10, MPFR_RNDN);
		mpfr_set_str(bvz[i], raw[i][5], 10, MPFR_RNDN);
		mpfr_set_str(bmass[i], raw[i][6], 10, MPFR_RNDN);
		mpfr_mul(bvx[i], bvx[i], days, MPFR_RNDN);
		mpfr_mul(bvy[i], bvy[i], days, MPFR_RNDN);
		mpfr_mul(bvz[i], bvz[i], days, MPFR_RNDN);
		mpfr_mul(bmass[i], bmass[i], solar, MPFR_RNDN);
	}
	mpfr_t px, py, pz;
	mpfr_inits2(prec, px, py, pz, (mpfr_ptr)0);
	mpfr_set_zero(px, 1); mpfr_set_zero(py, 1); mpfr_set_zero(pz, 1);
	for (int i = 0; i < NB; i++) {
		mpfr_mul(tmp, bvx[i], bmass[i], MPFR_RNDN); mpfr_add(px, px, tmp, MPFR_RNDN);
		mpfr_mul(tmp, bvy[i], bmass[i], MPFR_RNDN); mpfr_add(py, py, tmp, MPFR_RNDN);
		mpfr_mul(tmp, bvz[i], bmass[i], MPFR_RNDN); mpfr_add(pz, pz, tmp, MPFR_RNDN);
	}
	mpfr_div(bvx[0], px, solar, MPFR_RNDN); mpfr_neg(bvx[0], bvx[0], MPFR_RNDN);
	mpfr_div(bvy[0], py, solar, MPFR_RNDN); mpfr_neg(bvy[0], bvy[0], MPFR_RNDN);
	mpfr_div(bvz[0], pz, solar, MPFR_RNDN); mpfr_neg(bvz[0], bvz[0], MPFR_RNDN);
	for (int pass = 0; pass < 2; pass++) {
		mpfr_set_zero(e, 1);
		for (int i = 0; i < NB; i++) {
			mpfr_mul(tmp, bvx[i], bvx[i], MPFR_RNDN);
			mpfr_mul(tmp2, bvy[i], bvy[i], MPFR_RNDN); mpfr_add(tmp, tmp, tmp2, MPFR_RNDN);
			mpfr_mul(tmp2, bvz[i], bvz[i], MPFR_RNDN); mpfr_add(tmp, tmp, tmp2, MPFR_RNDN);
			mpfr_mul(tmp, tmp, bmass[i], MPFR_RNDN);
			mpfr_mul(tmp, tmp, half, MPFR_RNDN);
			mpfr_add(e, e, tmp, MPFR_RNDN);
			for (int j = i + 1; j < NB; j++) {
				mpfr_sub(dx, bx[i], bx[j], MPFR_RNDN);
				mpfr_sub(dy, by[i], by[j], MPFR_RNDN);
				mpfr_sub(dz, bz[i], bz[j], MPFR_RNDN);
				mpfr_mul(d2, dx, dx, MPFR_RNDN);
				mpfr_mul(tmp, dy, dy, MPFR_RNDN); mpfr_add(d2, d2, tmp, MPFR_RNDN);
				mpfr_mul(tmp, dz, dz, MPFR_RNDN); mpfr_add(d2, d2, tmp, MPFR_RNDN);
				mpfr_sqrt(tmp, d2, MPFR_RNDN);
				mpfr_mul(tmp2, bmass[i], bmass[j], MPFR_RNDN);
				mpfr_div(tmp, tmp2, tmp, MPFR_RNDN);
				mpfr_sub(e, e, tmp, MPFR_RNDN);
			}
		}
		mpfr_printf("%.9Rf\n", e);
		if (pass) break;
		for (int n = 0; n < 1000000; n++) {
			for (int i = 0; i < NB; i++) {
				for (int j = i + 1; j < NB; j++) {
					mpfr_sub(dx, bx[i], bx[j], MPFR_RNDN);
					mpfr_sub(dy, by[i], by[j], MPFR_RNDN);
					mpfr_sub(dz, bz[i], bz[j], MPFR_RNDN);
					mpfr_mul(d2, dx, dx, MPFR_RNDN);
					mpfr_mul(tmp, dy, dy, MPFR_RNDN); mpfr_add(d2, d2, tmp, MPFR_RNDN);
					mpfr_mul(tmp, dz, dz, MPFR_RNDN); mpfr_add(d2, d2, tmp, MPFR_RNDN);
					mpfr_sqrt(tmp, d2, MPFR_RNDN);
					mpfr_mul(tmp, d2, tmp, MPFR_RNDN);
					mpfr_div(mag, dt, tmp, MPFR_RNDN);
					mpfr_mul(bim, bmass[i], mag, MPFR_RNDN);
					mpfr_mul(bjm, bmass[j], mag, MPFR_RNDN);
					mpfr_mul(tmp, dx, bjm, MPFR_RNDN); mpfr_sub(bvx[i], bvx[i], tmp, MPFR_RNDN);
					mpfr_mul(tmp, dy, bjm, MPFR_RNDN); mpfr_sub(bvy[i], bvy[i], tmp, MPFR_RNDN);
					mpfr_mul(tmp, dz, bjm, MPFR_RNDN); mpfr_sub(bvz[i], bvz[i], tmp, MPFR_RNDN);
					mpfr_mul(tmp, dx, bim, MPFR_RNDN); mpfr_add(bvx[j], bvx[j], tmp, MPFR_RNDN);
					mpfr_mul(tmp, dy, bim, MPFR_RNDN); mpfr_add(bvy[j], bvy[j], tmp, MPFR_RNDN);
					mpfr_mul(tmp, dz, bim, MPFR_RNDN); mpfr_add(bvz[j], bvz[j], tmp, MPFR_RNDN);
				}
			}
			for (int i = 0; i < NB; i++) {
				mpfr_mul(tmp, dt, bvx[i], MPFR_RNDN); mpfr_add(bx[i], bx[i], tmp, MPFR_RNDN);
				mpfr_mul(tmp, dt, bvy[i], MPFR_RNDN); mpfr_add(by[i], by[i], tmp, MPFR_RNDN);
				mpfr_mul(tmp, dt, bvz[i], MPFR_RNDN); mpfr_add(bz[i], bz[i], tmp, MPFR_RNDN);
			}
		}
	}
}

int main (int argc, char **argv) {
	int bits = argc > 1 ? atoi(argv[1]) : 128;
	if (bits != 128 && bits != 256 && bits != 512) die("width must be 128, 256 or 512");
#if HAVE_F128
	if (bits == 128) {
		nbody_f128();
		return 0;
	}
#endif
	nbody_mpfr(bits);
	return 0;
}
