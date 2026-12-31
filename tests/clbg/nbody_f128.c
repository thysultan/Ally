/* N-body CLBG port in C, IEEE binary128 precision (113-bit significand).
   Apple clang on arm64 has no native 128-bit float, so this uses MPFR at that precision.
   Source decimals are parsed exactly, then rounded once into that precision. */
#include <mpfr.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

enum { PREC = 113, NB = 5 };

typedef struct {
	mpfr_t x, y, z, vx, vy, vz, mass;
} body;

static double now_ms (void) {
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
}

static void set_str (mpfr_t v, const char *s) {
	mpfr_set_str(v, s, 10, MPFR_RNDN);
}

static void body_init (body *b, mpfr_prec_t prec, const char *x, const char *y, const char *z,
	const char *vx, const char *vy, const char *vz, const char *mass,
	mpfr_t days, mpfr_t solar) {
	mpfr_inits2(prec, b->x, b->y, b->z, b->vx, b->vy, b->vz, b->mass, (mpfr_ptr)0);
	set_str(b->x, x); set_str(b->y, y); set_str(b->z, z);
	set_str(b->vx, vx); set_str(b->vy, vy); set_str(b->vz, vz); set_str(b->mass, mass);
	mpfr_mul(b->vx, b->vx, days, MPFR_RNDN);
	mpfr_mul(b->vy, b->vy, days, MPFR_RNDN);
	mpfr_mul(b->vz, b->vz, days, MPFR_RNDN);
	mpfr_mul(b->mass, b->mass, solar, MPFR_RNDN);
}

static void print_energy (mpfr_t e) {
	mpfr_printf("%.9Rf\n", e);
	mpfr_printf("energy-exact %.20Rg\n", e);
}

int main (int argc, char **argv) {
	mpfr_prec_t prec = PREC;
	if (argc > 1) prec = atoi(argv[1]);
	double benchStart = now_ms();

	mpfr_t pi, solar, days, dt, e, px, py, pz, dx, dy, dz, d2, mag, bim, bjm, tmp, half;
	mpfr_inits2(prec, pi, solar, days, dt, e, px, py, pz, dx, dy, dz, d2, mag, bim, bjm, tmp, half, (mpfr_ptr)0);
	mpfr_const_pi(pi, MPFR_RNDN);
	mpfr_mul(solar, pi, pi, MPFR_RNDN);
	mpfr_mul_si(solar, solar, 4, MPFR_RNDN);
	mpfr_set_str(days, "365.24", 10, MPFR_RNDN);
	mpfr_set_str(dt, "0.01", 10, MPFR_RNDN);
	mpfr_set_d(half, 0.5, MPFR_RNDN);

	body bodies[NB];
	body_init(&bodies[0], prec, "0", "0", "0", "0", "0", "0", "1", days, solar);
	body_init(&bodies[1], prec,
		"4.84143144246472090e0", "-1.16032004402742839e0", "-1.03622044471123109e-01",
		"1.66007664274403694e-03", "7.69901118419740425e-03", "-6.90460016972063023e-05",
		"9.54791938424326609e-04", days, solar);
	body_init(&bodies[2], prec,
		"8.34336671824457987e0", "4.12479856412430479e0", "-4.03523417114321381e-01",
		"-2.76742510726862411e-03", "4.99852801234917238e-03", "2.30417297573763929e-05",
		"2.85885980666130812e-04", days, solar);
	body_init(&bodies[3], prec,
		"1.28943695621391310e1", "-1.51111514016986312e1", "-2.23307578892655734e-01",
		"2.96460137564761618e-03", "2.37847173959480950e-03", "-2.96589568540237556e-05",
		"4.36624404335156298e-05", days, solar);
	body_init(&bodies[4], prec,
		"1.53796971148509165e1", "-2.59193146099879641e1", "1.79258772950371181e-01",
		"2.68067772490389322e-03", "1.62824170038242295e-03", "-9.51592254519715870e-05",
		"5.15138902046611451e-05", days, solar);

	mpfr_set_si(px, 0, MPFR_RNDN);
	mpfr_set_si(py, 0, MPFR_RNDN);
	mpfr_set_si(pz, 0, MPFR_RNDN);
	for (int i = 0; i < NB; i++) {
		mpfr_mul(tmp, bodies[i].vx, bodies[i].mass, MPFR_RNDN); mpfr_add(px, px, tmp, MPFR_RNDN);
		mpfr_mul(tmp, bodies[i].vy, bodies[i].mass, MPFR_RNDN); mpfr_add(py, py, tmp, MPFR_RNDN);
		mpfr_mul(tmp, bodies[i].vz, bodies[i].mass, MPFR_RNDN); mpfr_add(pz, pz, tmp, MPFR_RNDN);
	}
	mpfr_div(bodies[0].vx, px, solar, MPFR_RNDN); mpfr_neg(bodies[0].vx, bodies[0].vx, MPFR_RNDN);
	mpfr_div(bodies[0].vy, py, solar, MPFR_RNDN); mpfr_neg(bodies[0].vy, bodies[0].vy, MPFR_RNDN);
	mpfr_div(bodies[0].vz, pz, solar, MPFR_RNDN); mpfr_neg(bodies[0].vz, bodies[0].vz, MPFR_RNDN);

	mpfr_set_si(e, 0, MPFR_RNDN);
	for (int i = 0; i < NB; i++) {
		mpfr_mul(tmp, bodies[i].vx, bodies[i].vx, MPFR_RNDN);
		mpfr_mul(mag, bodies[i].vy, bodies[i].vy, MPFR_RNDN); mpfr_add(tmp, tmp, mag, MPFR_RNDN);
		mpfr_mul(mag, bodies[i].vz, bodies[i].vz, MPFR_RNDN); mpfr_add(tmp, tmp, mag, MPFR_RNDN);
		mpfr_mul(tmp, tmp, bodies[i].mass, MPFR_RNDN);
		mpfr_mul(tmp, tmp, half, MPFR_RNDN);
		mpfr_add(e, e, tmp, MPFR_RNDN);
		for (int j = i + 1; j < NB; j++) {
			mpfr_sub(dx, bodies[i].x, bodies[j].x, MPFR_RNDN);
			mpfr_sub(dy, bodies[i].y, bodies[j].y, MPFR_RNDN);
			mpfr_sub(dz, bodies[i].z, bodies[j].z, MPFR_RNDN);
			mpfr_mul(d2, dx, dx, MPFR_RNDN);
			mpfr_mul(tmp, dy, dy, MPFR_RNDN); mpfr_add(d2, d2, tmp, MPFR_RNDN);
			mpfr_mul(tmp, dz, dz, MPFR_RNDN); mpfr_add(d2, d2, tmp, MPFR_RNDN);
			mpfr_sqrt(d2, d2, MPFR_RNDN);
			mpfr_mul(tmp, bodies[i].mass, bodies[j].mass, MPFR_RNDN);
			mpfr_div(tmp, tmp, d2, MPFR_RNDN);
			mpfr_sub(e, e, tmp, MPFR_RNDN);
		}
	}
	print_energy(e);

	for (int n = 0; n < 1000000; n++) {
		for (int i = 0; i < NB; i++) {
			for (int j = i + 1; j < NB; j++) {
				mpfr_sub(dx, bodies[i].x, bodies[j].x, MPFR_RNDN);
				mpfr_sub(dy, bodies[i].y, bodies[j].y, MPFR_RNDN);
				mpfr_sub(dz, bodies[i].z, bodies[j].z, MPFR_RNDN);
				mpfr_mul(d2, dx, dx, MPFR_RNDN);
				mpfr_mul(tmp, dy, dy, MPFR_RNDN); mpfr_add(d2, d2, tmp, MPFR_RNDN);
				mpfr_mul(tmp, dz, dz, MPFR_RNDN); mpfr_add(d2, d2, tmp, MPFR_RNDN);
				mpfr_sqrt(tmp, d2, MPFR_RNDN);
				mpfr_mul(tmp, d2, tmp, MPFR_RNDN);
				mpfr_div(mag, dt, tmp, MPFR_RNDN);
				mpfr_mul(bim, bodies[i].mass, mag, MPFR_RNDN);
				mpfr_mul(bjm, bodies[j].mass, mag, MPFR_RNDN);
				mpfr_mul(tmp, dx, bjm, MPFR_RNDN); mpfr_sub(bodies[i].vx, bodies[i].vx, tmp, MPFR_RNDN);
				mpfr_mul(tmp, dy, bjm, MPFR_RNDN); mpfr_sub(bodies[i].vy, bodies[i].vy, tmp, MPFR_RNDN);
				mpfr_mul(tmp, dz, bjm, MPFR_RNDN); mpfr_sub(bodies[i].vz, bodies[i].vz, tmp, MPFR_RNDN);
				mpfr_mul(tmp, dx, bim, MPFR_RNDN); mpfr_add(bodies[j].vx, bodies[j].vx, tmp, MPFR_RNDN);
				mpfr_mul(tmp, dy, bim, MPFR_RNDN); mpfr_add(bodies[j].vy, bodies[j].vy, tmp, MPFR_RNDN);
				mpfr_mul(tmp, dz, bim, MPFR_RNDN); mpfr_add(bodies[j].vz, bodies[j].vz, tmp, MPFR_RNDN);
			}
		}
		for (int i = 0; i < NB; i++) {
			mpfr_mul(tmp, dt, bodies[i].vx, MPFR_RNDN); mpfr_add(bodies[i].x, bodies[i].x, tmp, MPFR_RNDN);
			mpfr_mul(tmp, dt, bodies[i].vy, MPFR_RNDN); mpfr_add(bodies[i].y, bodies[i].y, tmp, MPFR_RNDN);
			mpfr_mul(tmp, dt, bodies[i].vz, MPFR_RNDN); mpfr_add(bodies[i].z, bodies[i].z, tmp, MPFR_RNDN);
		}
	}

	mpfr_set_si(e, 0, MPFR_RNDN);
	for (int i = 0; i < NB; i++) {
		mpfr_mul(tmp, bodies[i].vx, bodies[i].vx, MPFR_RNDN);
		mpfr_mul(mag, bodies[i].vy, bodies[i].vy, MPFR_RNDN); mpfr_add(tmp, tmp, mag, MPFR_RNDN);
		mpfr_mul(mag, bodies[i].vz, bodies[i].vz, MPFR_RNDN); mpfr_add(tmp, tmp, mag, MPFR_RNDN);
		mpfr_mul(tmp, tmp, bodies[i].mass, MPFR_RNDN);
		mpfr_mul(tmp, tmp, half, MPFR_RNDN);
		mpfr_add(e, e, tmp, MPFR_RNDN);
		for (int j = i + 1; j < NB; j++) {
			mpfr_sub(dx, bodies[i].x, bodies[j].x, MPFR_RNDN);
			mpfr_sub(dy, bodies[i].y, bodies[j].y, MPFR_RNDN);
			mpfr_sub(dz, bodies[i].z, bodies[j].z, MPFR_RNDN);
			mpfr_mul(d2, dx, dx, MPFR_RNDN);
			mpfr_mul(tmp, dy, dy, MPFR_RNDN); mpfr_add(d2, d2, tmp, MPFR_RNDN);
			mpfr_mul(tmp, dz, dz, MPFR_RNDN); mpfr_add(d2, d2, tmp, MPFR_RNDN);
			mpfr_sqrt(d2, d2, MPFR_RNDN);
			mpfr_mul(tmp, bodies[i].mass, bodies[j].mass, MPFR_RNDN);
			mpfr_div(tmp, tmp, d2, MPFR_RNDN);
			mpfr_sub(e, e, tmp, MPFR_RNDN);
		}
	}
	print_energy(e);
	printf("clbg-elapsed-ms %.3f\n", now_ms() - benchStart);
	return 0;
}
