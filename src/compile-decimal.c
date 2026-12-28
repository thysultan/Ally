/* Compile-time DEC64 evaluation. The compiler links the same runtime the generated programs use,
   so a folded constant is the word that runtime operation would have produced. */
#include "../etc/runtime.h"

/* Pack a coefficient and exponent as the DEC64 word any_to_dec would store. */
int64_t dec_fold_word (int64_t coef, int64_t exp) {
	return any_to_dec(coef, exp);
}

/* Rewrite a finite word so a whole number sits at exponent 0 when that fits.
   Nan and values that would overflow the 56-bit coefficient stay as they are. */
int64_t dec_fold_norm (int64_t word) {
	if ((word & 0xFF) == 0x80) return word;
	int64_t c = word >> 8, e = (signed char)word;
	if (!c) return 0;
	if (e > 0) {
		while (e > 0) {
			int64_t next;
			if (__builtin_mul_overflow(c, 10, &next)) return word;
			if (next < -36028797018963968LL || next > 36028797018963967LL) return word;
			c = next;
			e--;
		}
	} else if (e < 0) {
		while (e < 0 && c % 10 == 0) { c /= 10; e++; }
		if (e != 0) return word;
	} else return word;
	if (c < -36028797018963968LL || c > 36028797018963967LL) return word;
	return any_to_dec(c, 0);
}

/* Fold +, -, *, /, % through the runtime operators. Unknown ops become nan. */
int64_t dec_fold_bin (int64_t op, int64_t a, int64_t b) {
	if (op == 1) return any_to_add(a, b);
	if (op == 2) return any_to_sub(a, b);
	if (op == 3) return any_to_mul(a, b);
	if (op == 4) return any_to_div(a, b);
	if (op == 5) return any_to_mod(a, b);
	return any_to_dec(0, -128);
}

/* Fold a comparison. Ops 10..15 are <, <=, >, >=, ==, !=. */
int dec_fold_cmp (int64_t op, int64_t a, int64_t b) {
	int order = val_order(a, b);
	if (op == 10) return order < 0;
	if (op == 11) return order <= 0;
	if (op == 12) return order > 0;
	if (op == 13) return order >= 0;
	if (op == 14) return val_eq(a, b);
	if (op == 15) return !val_eq(a, b);
	return 0;
}

/* Fold a * b / c, rounding once. */
int64_t dec_fold_mul_div (int64_t a, int64_t b, int64_t c) { return any_mul_div(a, b, c); }
/* Fold a * b + c, rounding once. */
int64_t dec_fold_mul_add (int64_t a, int64_t b, int64_t c) { return any_mul_add(a, b, c); }
/* Fold a * b - c, rounding once. */
int64_t dec_fold_mul_sub (int64_t a, int64_t b, int64_t c) { return any_mul_sub(a, b, c); }
/* Fold a - b * c, rounding once. */
int64_t dec_fold_sub_mul (int64_t a, int64_t b, int64_t c) { return any_sub_mul(a, b, c); }

/* Unpack a finite word into coefficient and exponent. Returns 0 for nan. */
int dec_fold_coef (int64_t word, int64_t *coef, int64_t *exp) {
	if ((word & 0xFF) == 0x80) return 0;
	*coef = word >> 8;
	*exp = (signed char)word;
	return 1;
}
