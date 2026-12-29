# DEC64 equal-exponent arithmetic

Ally's `dec` type is [DEC64](https://www.crockford.com/dec64.html): a 56-bit signed coefficient times `10^exponent`, with the exponent in `-127..127` and exponent `-128` reserved as nan. The word layout is:

```
bits 63..8  signed coefficient
bits  7..0  exponent
value       coefficient × 10^exponent
```

Unpacking the coefficient is an arithmetic shift. The integer `7` is coefficient `7` and exponent `0`, so the stored word is `7 << 8`. A compile-time constant whose value is an integer that fits the coefficient is stored at exponent `0`, so `1e2` is coefficient `100`. When two compile-time constants meet, the compiler folds that operation to the result word.

Equal-exponent arithmetic is the cheap DEC64 case: the two numbers already share the same `10^e` scale, so the CPU can treat the coefficients as ordinary integers.

Glossary names for these terms live in `docs/CONCEPTS.md`.

## Same exponent: add the coefficients

When two values share an exponent, they already count units of the same power of ten. If both values have exponent `-2`, they are both counts of hundredths:

```
1.25 = 125 × 10^-2
0.50 =  50 × 10^-2
```

Then `1.25 + 0.50` is `175 × 10^-2`, which is `1.75`. The coefficients add as integers. The exponent stays `-2`. Rounding is needed only when the sum leaves the 56-bit coefficient range.

Ally's add path checks that case first (`etc/runtime.h`, `num_add`):

```c
hot i64 num_add (i64 a, i64 b, i64 sign) {
	if (__builtin_expect(((a ^ b) & 0xFF) == 0, 1)) {
		i64 r;
		int over = sign > 0 ? __builtin_add_overflow(a & ~0xFFLL, b & ~0xFFLL, &r)
			: __builtin_sub_overflow(a & ~0xFFLL, b & ~0xFFLL, &r);
		if (__builtin_expect(!over, 1)) return r ? r | (a & 0xFF) : 0;
	}
	// ...
}
```

`(a ^ b) & 0xFF == 0` means the low exponent bytes match. The coefficients sit in the high bits, so masking off the exponent and adding the words adds the coefficients. Overflow of that 64-bit add is the same event as the coefficient leaving the 56-bit range.

Comparison uses the same fact (`etc/runtime.h`, `num_cmp`):

```c
hot i64 num_cmp (i64 a, i64 b) {
	if (__builtin_expect(((a ^ b) & 0xFF) == 0, 1)) return a < b ? -1 : a > b;
	// ...
}
```

Equal exponents compare as signed integers on the whole words. Loop counters, array indices, and fixed-scale amounts stay on this path.

## Exponent zero: integers stay integers

Exponent `0` is the integer case of equal-exponent arithmetic. Multiply, exact divide, and remainder can run on the coefficients (`etc/runtime.h`, `any_to_mul`):

```c
if (((a | b) & 0xFF) == 0 && !__builtin_mul_overflow(a >> 8, b, &r)) return r;
```

If both exponents are `0`, `b` is already `coefficient << 8`. Multiplying `a`'s coefficient by that word produces the product already shifted into DEC64 form. `12 / 3` is an integer divide of the coefficients. `12 % 5` is an integer remainder (`any_to_div`, `any_to_mod`).

While values stay whole numbers inside 56 bits, DEC64 arithmetic is integer arithmetic plus a layout check.

## Unequal exponents: align, then pack

`1.25 + 0.5` looks simple in decimal, and it is cheap only when both values were stored at the same scale. If one is `125 × 10^-2` and the other is `5 × 10^-1`, the runtime aligns them:

1. Compute the exponent gap.
2. Multiply the coarser coefficient by `10^gap`.
3. Add, using 128 bits when the scaled coefficient needs it.
4. Pack, and round once if the result no longer fits.

Multiply of two fractions multiplies the coefficients, adds the exponents, then packs. Division almost always scales, divides, and rounds.

The cheap path is same-scale integer work. The expensive path is different scales, powers of ten, and rounding.

## Fused multiply-divide and multiply-add

A multiply whose product is used immediately by a divide, add, or subtract can keep that product unrounded and round once. The compiler emits that form for `(a * b) / c`, `a * b + c`, `a * b - c`, `a - b * c`, and for `+=` or `-=` when the right side is a multiply. The runtime calls are `any_mul_div`, `any_mul_add`, `any_mul_sub`, and `any_sub_mul`.

Separate multiply, divide, and add stay on the paths above. Those operations already match the GitHub separate results, and a lone multiply, divide, or add stays on the faster separate path.

The fused value can differ from the separately rounded value, because the product is not packed before the next operation. With `maxint` equal to `36028797018963967`:

```
maxint * maxint / maxint
```

prints `36028797018963967` when the product stays unrounded, and `36028797018963966` when the product is packed first. Both results use the same tie rule: nearest value, ties away from zero.

The fused multiply-add keeps an exact 128-bit sum when the aligned product and addend fit. A sum outside that range uses the GitHub alignment path, which drops digits with a sticky remainder and then rounds once. A fused call whose operand is not a decimal number uses the separate operations.

## Why mixed fractional kernels stay on the slow path

A kernel such as nbody is full of mixed fractional values: positions, velocities, `dt`, square roots, and divisions. Those operands rarely share an exponent, and they are not integers. Equal-exponent arithmetic barely fires. The program lives on alignment, multiply, divide, and pack. That is why decimal nbody is tens of times slower than the float port.

Integer-heavy programs, such as a counter loop or fannkuch, do hit the cheap path. That is why those kernels stay closer to ordinary integer speed.

## Why the DEC64 layout matters

The exponent is a separate low byte, so "same scale?" is one mask. IEEE decimal64 hides the exponent inside a combination field, so even the same-scale case starts with a decode. That layout is why Ally keeps DEC64 for the default number, and why a different 64-bit decimal encoding does not by itself make mixed-scale work as cheap as integer work.
