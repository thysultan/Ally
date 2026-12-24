// Ally runtime. Every generated program includes this file (#include "runtime.c").
// Numbers are dec64 (https://www.crockford.com/dec64.html). Other values are
// nan-boxed inside the dec64 nan, see the value layer below.
#ifndef ally
#define ally

#include <math.h>     // pow, isnan, isinf
#include <stdio.h>    // snprintf, fprintf
#include <stdlib.h>   // malloc, realloc, free, exit, strtoll
#include <string.h>   // memset, memcpy, memcmp
#include <setjmp.h>   // jmp_buf
#include <stdint.h>
#include <time.h>     // time, seeds math.random
#include <errno.h>    // EEXIST
#include <sys/stat.h> // mkdir
#include <unistd.h>   // access

// typings
// char32_t for U"..." strings. macOS does not ship <uchar.h>, so the type is declared here.
typedef uint_least32_t char32_t;
typedef char32_t c32;
typedef char32_t* s32;
typedef char* p08;
typedef signed char i08;
typedef unsigned char u08;
typedef short i16;
typedef unsigned short u16;
typedef int i32;
typedef unsigned int u32;
typedef signed long long i64;
typedef unsigned long long u64;
typedef double f64;
typedef i64* p64;
typedef void* v64;
typedef jmp_buf j64;
typedef i64 (*x64)(i64, p64, p64);

// prototypes for functions the generated code calls
i64 fun_of_num(i64, p64, p64);
i64 fun_of_str(i64, p64, p64);
i64 fun_of_mem(i64, p64, p64);
i64 fun_of_sub(i64, p64, p64);

// registers shared with generated code
i64 rax, rbx, rcx, rdx, rsi, rdi;
p64 pax, pbx, pcx, pdx;
p64 rsp, rdp;
i08 eax, ebx, ecx, edx;
i64 nop;
i64 rip;
static j64 *ally_jmp = 0;
static i64 ally_err = 0;

// frame and stack
static i64 arc;
static p64 arv;
static p64 art;
static p64 ars;
static p64 are;

// value layer
// A value is one 64-bit word. Its low byte is the dec64 exponent. Exponent -128 is
// the dec64 reserved value (nan), so every tagged value is a dec64 nan. Bits 8..11
// hold the tag, bits 12..63 hold the payload (an object pointer or a char code).
// A plain number has a different exponent and its coefficient in bits 8..63.
#define IS_NIL 0x0000000000000080LL // null, also the dec64 nan
#define IS_VAR 0x0000000000000180LL // true/false
#define IS_FUN 0x0000000000000280LL // function
#define IS_STR 0x0000000000000380LL // string, or a character when the payload is negative
#define IS_MEM 0x0000000000000480LL // array
#define IS_SUB 0x0000000000000580LL // object

// create
#define any_to_nan(a,b) ((((i64)(b))<<12)|((i64)(a)))
#define nil_to_any(a) (any_to_nan(IS_NIL,a))
#define var_to_any(a) (any_to_nan(IS_VAR,a))
#define fun_to_any(a) (any_to_nan(IS_FUN,a))
#define str_to_any(a) (any_to_nan(IS_STR,a))
#define mem_to_any(a) (any_to_nan(IS_MEM,a))
#define sub_to_any(a) (any_to_nan(IS_SUB,a))
#define chr_to_any(a) (str_to_any(-((i64)(a))))
#define cof_to_dec(a) (((i64)(a))<<8)
#define exp_to_dec(a) (((i64)(a))&0xFF)
#define any_to_dec(a,b) (cof_to_dec(a)|exp_to_dec(b))

// decode
#define get_to_cof(a) (((i64)(a))>>8)
#define any_to_exo(a) ((i08)(a))
#define any_to_tag(a,b) ((i64)((a)&0xFFF))
#define any_to_val(a,b) ((b)(((i64)(a))>>12))
#define any_to_i64(a) ((i64)(a))
#define any_to_p64(a) ((p64)(a))
#define any_to_v64(a) ((v64)(a))
#define any_to_j64(a) ((j64)(a))
#define any_to_x64(a) ((x64)(a))

// typeof
#define any_is_nan(a) (any_to_exo(a)==-128)
#define any_is_nil(a) (any_is_nan(a)&&any_to_tag(a,i64)==IS_NIL)
#define any_is_var(a) (any_is_nan(a)&&any_to_tag(a,i64)==IS_VAR)
#define any_is_fun(a) (any_is_nan(a)&&any_to_tag(a,i64)==IS_FUN)
#define any_is_str(a) (any_is_nan(a)&&any_to_tag(a,i64)==IS_STR)
#define any_is_mem(a) (any_is_nan(a)&&any_to_tag(a,i64)==IS_MEM)
#define any_is_sub(a) (any_is_nan(a)&&any_to_tag(a,i64)==IS_SUB)
#define any_is_obj(a) (any_is_nan(a)&&any_to_tag(a,i64)>IS_STR)
#define any_is_chr(a) (any_is_str(a)&&any_to_val(a,i64)<0)
#define any_is_int(a) (any_to_exo(a)>=0)
#define any_is_flt(a) (any_to_exo(a)<0)

// object: [0] env, [1] mem, [2] len, [3] fun
#define env_to_set(a,b) (((p64)(a))[0]=((i64)(b)))
#define mem_to_set(a,b) (((p64)(a))[1]=((i64)(b)))
#define len_to_set(a,b) (((p64)(a))[2]=((i64)(b)))
#define fun_to_set(a,b) (((p64)(a))[3]=((i64)(b)))
#define env_to_get(a,b) ((b)(((p64)(a))[0]))
#define mem_to_get(a,b) ((b)(((p64)(a))[1]))
#define len_to_get(a,b) ((b)(((p64)(a))[2]))
#define fun_to_get(a,b) ((b)(((p64)(a))[3]))

// truthiness and booleans
#define any_to_bit(a,b) ((b)any_truthy(a))
#define null nil_to_any(0)
#define true var_to_any(1)
#define false var_to_any(0)

// heap: one bump allocator over a 64 MB block. Nothing is freed.
#define ALLY_HEAP_BYTES (64LL << 20)
static p08 heap_top = 0;
static p08 heap_end = 0;
static i64 dummy_slot;

static void ally_fail (const char *msg) {
	fprintf(stderr, "ally: %s\n", msg);
	exit(1);
}

p64 new_to_get (i64 count, i64 size) {
	i64 bytes = count * size;
	if (bytes < 32) bytes = 32;
	bytes = (bytes + 15) & ~15LL;
	if (!heap_top) {
		heap_top = malloc(ALLY_HEAP_BYTES);
		if (!heap_top) ally_fail("out of memory");
		heap_end = heap_top + ALLY_HEAP_BYTES;
	}
	if (heap_end - heap_top < bytes) ally_fail("out of memory");
	p64 block = (p64)heap_top;
	heap_top += bytes;
	memset(block, 0, bytes);
	return block;
}

p64 new_to_del (i64 rax, i64 rbx, p64 pax) {
	return pax;
}

// growable character buffer used to build strings
typedef struct { c32 *data; i64 len; i64 cap; } sbuf;

static void sb_push (sbuf *b, c32 ch) {
	if (b->len == b->cap) {
		b->cap = b->cap ? b->cap * 2 : 32;
		b->data = realloc(b->data, b->cap * sizeof(c32));
		if (!b->data) ally_fail("out of memory");
	}
	b->data[b->len++] = ch;
}

static void sb_ascii (sbuf *b, const char *s) {
	while (*s) sb_push(b, (c32)(unsigned char)*s++);
}

i64 fun_of_num (i64 arc, p64 arv, p64 are) { return IS_NIL; }
i64 fun_of_str (i64 arc, p64 arv, p64 are) { return IS_NIL; }
i64 fun_of_mem (i64 arc, p64 arv, p64 are) { return IS_NIL; }
i64 fun_of_sub (i64 arc, p64 arv, p64 are) { return IS_NIL; }

// string from characters: new object, copies the characters
static i64 mkstr (const c32 *chars, i64 len) {
	p64 obj = new_to_get(4, sizeof(i64));
	s32 mem = (s32)new_to_get(len + 1, sizeof(c32));
	if (len) memcpy(mem, chars, len * sizeof(c32));
	len_to_set(obj, len);
	mem_to_set(obj, mem);
	fun_to_set(obj, &fun_of_str);
	return str_to_any(obj);
}

static i64 mkcstr (const char *s) {
	sbuf b = {0};
	sb_ascii(&b, s);
	i64 r = mkstr(b.data, b.len);
	free(b.data);
	return r;
}

// array: new object holding n slots, filled with null
static p64 mkarr_obj (i64 n) {
	p64 obj = new_to_get(4, sizeof(i64));
	p64 mem = new_to_get(n, sizeof(i64));
	len_to_set(obj, n);
	mem_to_set(obj, mem);
	fun_to_set(obj, &fun_of_mem);
	return obj;
}

// dec64 core: a number is coefficient (56 bits) * 10^exponent (8 bits)
static __int128 dec_round10 (__int128 c) {
	__int128 q = c / 10, r = c % 10;
	if (r >= 5) q++;
	else if (r <= -5) q--;
	return q;
}

#define DEC_HI ((__int128)36028797018963967LL)
#define DEC_LO ((__int128)-36028797018963968LL)

// pack a coefficient and exponent into a number, normalizing as dec64 requires
static i64 dec_pack (__int128 c, i64 e) {
	if (c == 0) return 0;
	while (e < 0 && c % 10 == 0) { c /= 10; e++; } // drop trailing fraction zeros
	while (c > DEC_HI || c < DEC_LO) { c = dec_round10(c); e++; }
	while (e < -127) {
		c = dec_round10(c);
		e++;
		if (c == 0) return 0;
	}
	if (e > 127) return IS_NIL; // too large to represent: nan
	return (i64)(((u64)(i64)c << 8) | ((u64)e & 0xFF));
}

static __int128 dec_c (i64 v) { return (__int128)get_to_cof(v); }
static i64 dec_e (i64 v) { return (i64)(i08)(v & 0xFF); }

static __int128 dec_p10 (i64 d) {
	__int128 x = 1;
	for (i64 i = 0; i < d; i++) x *= 10;
	return x;
}

// dividing by an exact power of ten rounds once, where multiplying by an inexact 10^-k would round twice
static f64 dec_to_dbl (i64 v) {
	i64 e = dec_e(v);
	f64 c = (f64)dec_c(v);
	return e >= 0 ? c * pow(10.0, (f64)e) : c / pow(10.0, (f64)-e);
}

static i64 dbl_to_dec (f64 d) {
	if (isnan(d) || isinf(d)) return IS_NIL;
	if (d == 0) return 0;
	char buf[64];
	snprintf(buf, sizeof buf, "%.15e", d);
	__int128 c = 0;
	i64 sign = 1, e = 0, digits = 0;
	char *p = buf;
	if (*p == '-') { sign = -1; p++; }
	while (*p && *p != 'e') {
		if (*p >= '0' && *p <= '9') { c = c * 10 + (*p - '0'); digits++; }
		p++;
	}
	if (*p == 'e') e = strtoll(p + 1, NULL, 10);
	return dec_pack(sign * c, e - (digits - 1));
}

// bring two numbers to a common exponent; false when the gap is too wide to align
static int num_align (i64 a, i64 b, __int128 *x, __int128 *y, i64 *e) {
	i64 ea = dec_e(a), eb = dec_e(b);
	*x = dec_c(a);
	*y = dec_c(b);
	if (ea == eb) { *e = ea; return 1; }
	if (ea > eb) {
		if (ea - eb > 20) return 0;
		*x *= dec_p10(ea - eb);
		*e = eb;
		return 1;
	}
	if (eb - ea > 20) return 0;
	*y *= dec_p10(eb - ea);
	*e = ea;
	return 1;
}

static i64 num_add (i64 a, i64 b, i64 sign) {
	if (dec_c(a) == 0) return dec_pack(sign * dec_c(b), dec_e(b));
	if (dec_c(b) == 0) return dec_pack(dec_c(a), dec_e(a));
	__int128 x, y;
	i64 e;
	if (!num_align(a, b, &x, &y, &e)) {
		// the smaller term is below the precision of the larger one
		return dec_e(a) > dec_e(b) ? dec_pack(dec_c(a), dec_e(a)) : dec_pack(sign * dec_c(b), dec_e(b));
	}
	return dec_pack(x + sign * y, e);
}

static i64 num_mul (i64 a, i64 b) {
	return dec_pack(dec_c(a) * dec_c(b), dec_e(a) + dec_e(b));
}

static i64 num_div (i64 a, i64 b) {
	if (dec_c(b) == 0) return IS_NIL; // division by zero is nan
	if (dec_c(a) == 0) return 0;
	// scale the numerator by 10^18 so the quotient keeps 18 digits beyond the operands
	return dec_pack((dec_c(a) * dec_p10(18)) / dec_c(b), dec_e(a) - dec_e(b) - 18);
}

static i64 num_mod (i64 a, i64 b) {
	if (dec_c(b) == 0) return IS_NIL;
	__int128 x, y;
	i64 e;
	if (!num_align(a, b, &x, &y, &e)) return a;
	return dec_pack(x % y, e);
}

static i64 num_cmp (i64 a, i64 b) {
	__int128 x, y;
	i64 e;
	if (!num_align(a, b, &x, &y, &e)) {
		f64 da = dec_to_dbl(a), db = dec_to_dbl(b);
		return da < db ? -1 : da > db;
	}
	return x < y ? -1 : x > y;
}

// integer value of a number, truncated toward zero
static i64 dec_int (i64 v) {
	__int128 c = dec_c(v);
	i64 e = dec_e(v);
	for (i64 k = 0; k < e && k < 20 && c != 0; k++) c *= 10;
	while (e < 0) { c /= 10; e++; }
	return (i64)c;
}

// strings: characters are appended to a buffer, values are rendered by sb_value
static void sb_num (sbuf *b, i64 v) {
	if (dec_c(v) == 0) { sb_push(b, '0'); return; }
	__int128 c = dec_c(v);
	i64 e = dec_e(v);
	if (c < 0) { sb_push(b, '-'); c = -c; }
	char digits[48];
	int n = 0;
	do {
		digits[n++] = (char)('0' + (int)(c % 10));
		c /= 10;
	} while (c > 0);
	// digits[0] is the least significant digit
	if (e >= 0) {
		for (int i = n - 1; i >= 0; i--) sb_push(b, (c32)digits[i]);
		for (i64 k = 0; k < e; k++) sb_push(b, '0');
	} else {
		i64 frac = -e;
		if (n > frac) {
			for (i64 i = n - 1; i >= frac; i--) sb_push(b, (c32)digits[i]);
			sb_push(b, '.');
			for (i64 i = frac - 1; i >= 0; i--) sb_push(b, (c32)digits[i]);
		} else {
			sb_push(b, '0');
			sb_push(b, '.');
			for (i64 k = 0; k < frac - n; k++) sb_push(b, '0');
			for (i64 i = n - 1; i >= 0; i--) sb_push(b, (c32)digits[i]);
		}
	}
}

static void sb_value (sbuf *b, i64 v) {
	if (!any_is_nan(v)) { sb_num(b, v); return; }
	switch (any_to_tag(v, i64)) {
		case IS_STR: {
			if (any_is_chr(v)) { sb_push(b, (c32)(-any_to_val(v, i64))); return; }
			p64 obj = any_to_val(v, p64);
			i64 len = len_to_get(obj, i64);
			s32 mem = mem_to_get(obj, s32);
			for (i64 i = 0; i < len; i++) sb_push(b, mem[i]);
			return;
		}
		case IS_NIL:
			sb_ascii(b, "null");
			return;
		case IS_VAR:
			sb_ascii(b, any_to_val(v, i64) ? "true" : "false");
			return;
		case IS_MEM: {
			p64 obj = any_to_val(v, p64);
			i64 len = len_to_get(obj, i64);
			p64 mem = mem_to_get(obj, p64);
			sb_push(b, '[');
			for (i64 i = 0; i < len; i++) {
				if (i) sb_push(b, ',');
				sb_value(b, mem[i]);
			}
			sb_push(b, ']');
			return;
		}
		case IS_SUB: {
			p64 obj = any_to_val(v, p64);
			i64 len = len_to_get(obj, i64);
			p64 mem = mem_to_get(obj, p64);
			sb_push(b, '{');
			for (i64 i = 0; i < len; i++) {
				if (i) sb_push(b, ',');
				sb_value(b, mem[len + i]);
				sb_push(b, ':');
				sb_value(b, mem[i]);
			}
			sb_push(b, '}');
			return;
		}
		default:
			sb_ascii(b, "function");
			return;
	}
}

// string value of anything
i64 any_to_str (i64 v) {
	if (any_is_chr(v)) {
		c32 ch = (c32)(-any_to_val(v, i64));
		return mkstr(&ch, 1);
	}
	if (any_is_str(v)) return v;
	sbuf b = {0};
	sb_value(&b, v);
	i64 r = mkstr(b.data, b.len);
	free(b.data);
	return r;
}

// concatenation of two values as strings
i64 any_to_seq (i64 a, i64 b) {
	sbuf s = {0};
	sb_value(&s, a);
	sb_value(&s, b);
	i64 r = mkstr(s.data, s.len);
	free(s.data);
	return r;
}

// the object behind a string value; a character becomes a one-character string
static p64 str_obj (i64 v) {
	if (any_is_chr(v)) {
		c32 ch = (c32)(-any_to_val(v, i64));
		return any_to_val(mkstr(&ch, 1), p64);
	}
	return any_to_val(v, p64);
}

// number parsed from a string, null when it is not a number i.e '-12.5e3'
static i64 str_to_num (i64 v) {
	p64 obj = str_obj(v);
	i64 len = len_to_get(obj, i64), i = 0, e = 0, any = 0;
	s32 mem = mem_to_get(obj, s32);
	__int128 c = 0;
	int neg = 0;
	while (i < len && mem[i] <= 32) i++;
	if (i < len && (mem[i] == '-' || mem[i] == '+')) neg = mem[i++] == '-';
	for (; i < len && mem[i] >= '0' && mem[i] <= '9'; i++, any = 1) if (c < DEC_HI) c = c * 10 + (mem[i] - '0'); else e++;
	if (i < len && mem[i] == '.') for (i++; i < len && mem[i] >= '0' && mem[i] <= '9'; i++, any = 1) if (c < DEC_HI) { c = c * 10 + (mem[i] - '0'); e--; }
	if (any && i < len && (mem[i] == 'e' || mem[i] == 'E')) {
		i64 x = 0, xn = 0;
		if (++i < len && (mem[i] == '-' || mem[i] == '+')) xn = mem[i++] == '-';
		for (; i < len && mem[i] >= '0' && mem[i] <= '9'; i++) x = x * 10 + (mem[i] - '0');
		e += xn ? -x : x;
	}
	while (i < len && mem[i] <= 32) i++;
	if (!any || i != len) return IS_NIL;
	return dec_pack(neg ? -c : c, e);
}

// type casts i.e int(x), kind: 1 int, 2 chr, 3 dec, 4 flt, 5 str, 6 obj, 7 var
i64 any_to_cast (i64 v, i64 kind) {
	switch (kind) {
		case 1: case 2: case 3: case 4: {
			i64 n = v;
			if (any_is_nan(v)) {
				switch (any_to_tag(v, i64)) {
					case IS_VAR: n = dec_pack(any_to_val(v, i64) ? 1 : 0, 0); break;
					case IS_STR:
						if (kind == 2) {
							p64 s = str_obj(v);
							n = len_to_get(s, i64) ? dec_pack(mem_to_get(s, s32)[0], 0) : IS_NIL;
						} else {
							n = str_to_num(v);
						}
						break;
					default: return IS_NIL;
				}
				if (any_is_nan(n)) return n;
			}
			return kind <= 2 ? dec_pack(dec_int(n), 0) : n;
		}
		case 5: return any_to_str(v);
		case 6: {
			if (any_is_obj(v)) return v;
			if (any_is_nan(v)) return IS_NIL;
			i64 n = dec_int(v);
			p64 arr = mkarr_obj(n < 0 ? 0 : n);
			p64 mem = mem_to_get(arr, p64);
			for (i64 i = 0; i < n; i++) mem[i] = IS_NIL;
			return mem_to_any(arr);
		}
		default: return v;
	}
}

static int str_eq (i64 a, i64 b) {
	p64 x = str_obj(a), y = str_obj(b);
	i64 n = len_to_get(x, i64);
	if (n != len_to_get(y, i64)) return 0;
	return n == 0 || memcmp(mem_to_get(x, s32), mem_to_get(y, s32), n * sizeof(c32)) == 0;
}

static int val_order (i64 a, i64 b) {
	if (!any_is_nan(a) && !any_is_nan(b)) return (int)num_cmp(a, b);
	if (any_is_str(a) && any_is_str(b)) {
		p64 x = str_obj(a), y = str_obj(b);
		i64 nx = len_to_get(x, i64), ny = len_to_get(y, i64);
		s32 mx = mem_to_get(x, s32), my = mem_to_get(y, s32);
		for (i64 i = 0; i < nx && i < ny; i++) {
			if (mx[i] != my[i]) return mx[i] < my[i] ? -1 : 1;
		}
		return nx < ny ? -1 : (nx > ny);
	}
	return 0;
}

// equality: numbers by value, strings by content, everything else by identity
static int val_eq (i64 a, i64 b) {
	if (a == b) return 1;
	int na = any_is_nan(a), nb = any_is_nan(b);
	if (na || nb) return na && nb && any_is_str(a) && any_is_str(b) && str_eq(a, b);
	return num_cmp(a, b) == 0;
}

// deep equality: arrays and objects compare their contents
static int val_deq (i64 a, i64 b) {
	if (val_eq(a, b)) return 1;
	if (!any_is_nan(a) || !any_is_nan(b)) return 0;
	if (any_is_mem(a) && any_is_mem(b)) {
		p64 x = any_to_val(a, p64), y = any_to_val(b, p64);
		i64 n = len_to_get(x, i64);
		if (n != len_to_get(y, i64)) return 0;
		p64 mx = mem_to_get(x, p64), my = mem_to_get(y, p64);
		for (i64 i = 0; i < n; i++) {
			if (!val_deq(mx[i], my[i])) return 0;
		}
		return 1;
	}
	if (any_is_sub(a) && any_is_sub(b)) {
		p64 x = any_to_val(a, p64), y = any_to_val(b, p64);
		i64 n = len_to_get(x, i64);
		if (n != len_to_get(y, i64)) return 0;
		p64 mx = mem_to_get(x, p64), my = mem_to_get(y, p64);
		for (i64 i = 0; i < n; i++) {
			i64 j = 0;
			while (j < n && !val_eq(mx[n + i], my[n + j])) j++;
			if (j == n || !val_deq(mx[i], my[j])) return 0;
		}
		return 1;
	}
	return 0;
}

// truthiness: null and false are falsy, zero is falsy, everything else is truthy
i64 any_truthy (i64 v) {
	if (any_is_nan(v)) {
		switch (any_to_tag(v, i64)) {
			case IS_NIL: return 0;
			case IS_VAR: return any_to_val(v, i64) != 0;
			default: return 1;
		}
	}
	return dec_c(v) != 0;
}

// object for a value; primitives are boxed in a one-slot object
p64 any_to_box (i64 v, i64 kind) {
	p64 obj = new_to_get(4, sizeof(i64));
	p64 mem = new_to_get(1, sizeof(i64));
	mem[0] = v;
	len_to_set(obj, 1);
	mem_to_set(obj, mem);
	fun_to_set(obj, kind == IS_STR ? (i64)&fun_of_str : (i64)&fun_of_num);
	return obj;
}

p64 any_to_obj (i64 v, i64 writable) {
	if (any_is_nan(v)) {
		i64 tag = any_to_tag(v, i64);
		i64 val = any_to_val(v, i64);
		if (tag == IS_FUN || tag == IS_MEM || tag == IS_SUB || (tag == IS_STR && val >= 0)) return (p64)val;
		return any_to_box(v, tag);
	}
	return any_to_box(v, IS_NIL);
}

// operators: numbers
i64 any_to_add (i64 a, i64 b) {
	if (any_is_nan(a) || any_is_nan(b)) {
		if (any_is_str(a) || any_is_str(b)) return any_to_seq(a, b);
		return IS_NIL;
	}
	return num_add(a, b, 1);
}

i64 any_to_sub (i64 a, i64 b) {
	if (any_is_nan(a) || any_is_nan(b)) return IS_NIL;
	return num_add(a, b, -1);
}

i64 any_to_mul (i64 a, i64 b) {
	if (any_is_nan(a) || any_is_nan(b)) return IS_NIL;
	return num_mul(a, b);
}

i64 any_to_div (i64 a, i64 b) {
	if (any_is_nan(a) || any_is_nan(b)) return IS_NIL;
	return num_div(a, b);
}

i64 any_to_mod (i64 a, i64 b) {
	if (any_is_nan(a) || any_is_nan(b)) return IS_NIL;
	return num_mod(a, b);
}

i64 any_to_pow (i64 a, i64 b) {
	if (any_is_nan(a) || any_is_nan(b)) return IS_NIL;
	__int128 cb = dec_c(b);
	i64 eb = dec_e(b);
	while (eb < 0 && cb != 0 && cb % 10 == 0) { cb /= 10; eb++; }
	if (eb >= 0 && cb != 0) {
		// integer exponent: square and multiply
		i64 n = dec_int(b);
		int neg = n < 0;
		if (neg) n = -n;
		i64 result = any_to_dec(1, 0), base = a;
		while (n) {
			if (n & 1) result = num_mul(result, base);
			base = num_mul(base, base);
			n >>= 1;
		}
		return neg ? num_div(any_to_dec(1, 0), result) : result;
	}
	return dbl_to_dec(pow(dec_to_dbl(a), dec_to_dbl(b)));
}

// operators: bitwise on the integer part
static i64 shift_count (i64 b) {
	i64 s = dec_int(b);
	return (s < 0 || s > 63) ? -1 : s;
}

i64 any_to_nor (i64 a, i64 b) {
	if (any_is_nan(a) || any_is_nan(b)) return IS_NIL;
	return dec_pack(dec_int(a) | dec_int(b), 0);
}

i64 any_to_xor (i64 a, i64 b) {
	if (any_is_nan(a) || any_is_nan(b)) return IS_NIL;
	return dec_pack(dec_int(a) ^ dec_int(b), 0);
}

i64 any_to_and (i64 a, i64 b) {
	if (any_is_nan(a) || any_is_nan(b)) return IS_NIL;
	return dec_pack(dec_int(a) & dec_int(b), 0);
}

i64 any_to_sal (i64 a, i64 b) {
	i64 s = shift_count(b);
	if (any_is_nan(a) || s < 0) return IS_NIL;
	return dec_pack((i64)(int32_t)((uint32_t)(int32_t)dec_int(a) << (s & 31)), 0);
}

i64 any_to_sar (i64 a, i64 b) {
	i64 s = shift_count(b);
	if (any_is_nan(a) || s < 0) return IS_NIL;
	return dec_pack((i64)((int32_t)dec_int(a) >> (s & 31)), 0);
}

i64 any_to_sll (i64 a, i64 b) {
	return any_to_sal(a, b);
}

i64 any_to_slr (i64 a, i64 b) {
	i64 s = shift_count(b);
	if (any_is_nan(a) || s < 0) return IS_NIL;
	return dec_pack((i64)((uint32_t)(int32_t)dec_int(a) >> (s & 31)), 0);
}

i64 any_to_not (i64 a, i64 b) {
	if (any_is_nan(a)) return IS_NIL;
	return dec_pack(~dec_int(a), 0);
}

// comparisons return booleans
i64 any_to_cmp (i64 a, i64 b) { return var_to_any(val_eq(a, b)); }
i64 any_to_ump (i64 a, i64 b) { return var_to_any(!val_eq(a, b)); }
i64 any_to_cmq (i64 a, i64 b) { return var_to_any(val_deq(a, b)); }
i64 any_to_umq (i64 a, i64 b) { return var_to_any(!val_deq(a, b)); }
i64 any_to_ltn (i64 a, i64 b) { return var_to_any(val_order(a, b) < 0); }
i64 any_to_gtn (i64 a, i64 b) { return var_to_any(val_order(a, b) > 0); }
i64 any_to_lte (i64 a, i64 b) { return var_to_any(val_order(a, b) <= 0); }
i64 any_to_gte (i64 a, i64 b) { return var_to_any(val_order(a, b) >= 0); }

// sizeof, keyof, typeof
// size of an array, object, string or the parameter count of a function, nan for anything else
i64 any_to_len (i64 a, i64 b) {
	i64 tag = any_is_nan(b) ? any_to_tag(b, i64) : 0;
	if (tag != IS_FUN && tag != IS_MEM && tag != IS_SUB && tag != IS_STR) return IS_NIL;
	return any_to_dec(len_to_get(any_to_obj(b, 1), i64), 0);
}

i64 any_to_map (i64 a, i64 b) {
	if (any_is_sub(a)) {
		p64 obj = any_to_val(a, p64);
		i64 n = len_to_get(obj, i64);
		p64 mem = mem_to_get(obj, p64);
		p64 out = mkarr_obj(n);
		for (i64 i = 0; i < n; i++) mem_to_get(out, p64)[i] = mem[n + i];
		return mem_to_any(out);
	}
	if (any_is_mem(a)) {
		i64 n = len_to_get(any_to_val(a, p64), i64);
		p64 out = mkarr_obj(n);
		for (i64 i = 0; i < n; i++) mem_to_get(out, p64)[i] = any_to_dec(i, 0);
		return mem_to_any(out);
	}
	return IS_NIL;
}

i64 any_to_tof (i64 a, i64 b) {
	const char *name = "number";
	if (any_is_nan(a)) {
		switch (any_to_tag(a, i64)) {
			case IS_NIL: name = "null"; break;
			case IS_VAR: name = "boolean"; break;
			case IS_FUN: name = "function"; break;
			case IS_STR: name = "string"; break;
			case IS_MEM: name = "array"; break;
			case IS_SUB: name = "object"; break;
		}
	}
	return mkcstr(name);
}

// membership and classes
i64 any_to_has (i64 a, i64 b) {
	if (any_is_str(b)) {
		if (!any_is_str(a)) return var_to_any(0);
		p64 hay = str_obj(b), needle = str_obj(a);
		i64 nh = len_to_get(hay, i64), nn = len_to_get(needle, i64);
		s32 h = mem_to_get(hay, s32), n = mem_to_get(needle, s32);
		for (i64 i = 0; i + nn <= nh; i++) {
			i64 k = 0;
			while (k < nn && h[i + k] == n[k]) k++;
			if (k == nn) return var_to_any(1);
		}
		return var_to_any(0);
	}
	if (any_is_mem(b)) {
		p64 obj = any_to_val(b, p64);
		i64 n = len_to_get(obj, i64);
		p64 mem = mem_to_get(obj, p64);
		for (i64 i = 0; i < n; i++) if (val_eq(a, mem[i])) return var_to_any(1);
		return var_to_any(0);
	}
	if (any_is_sub(b)) {
		p64 obj = any_to_val(b, p64);
		i64 n = len_to_get(obj, i64);
		p64 mem = mem_to_get(obj, p64);
		for (i64 i = 0; i < n; i++) if (val_eq(a, mem[n + i])) return var_to_any(1);
		return var_to_any(0);
	}
	return var_to_any(0);
}

static i64 class_of (i64 v) {
	return fun_to_get(any_to_obj(v, 0), i64);
}

// parent-class table for instanceof inheritance checks (one entry per subclass)
typedef struct { i64 sub, sup; } class_edge;
static class_edge *class_edges = 0;
static i64 class_edges_len = 0, class_edges_cap = 0;

static void class_link (i64 sub, i64 sup) {
	if (!sub || !sup || sub == sup) return;
	for (i64 i = 0; i < class_edges_len; i++) {
		if (class_edges[i].sub == sub) { class_edges[i].sup = sup; return; }
	}
	if (class_edges_len == class_edges_cap) {
		class_edges_cap = class_edges_cap ? class_edges_cap * 2 : 16;
		class_edges = realloc(class_edges, (size_t)class_edges_cap * sizeof(class_edge));
	}
	class_edges[class_edges_len++] = (class_edge){sub, sup};
}

static i64 class_parent (i64 cls) {
	for (i64 i = 0; i < class_edges_len; i++) {
		if (class_edges[i].sub == cls) return class_edges[i].sup;
	}
	return 0;
}

// walk the inheritance chain so subclass instances match their parent classes
i64 any_to_iof (i64 a, i64 b) {
	i64 target = class_of(b);
	for (i64 c = class_of(a); c; c = class_parent(c)) {
		if (c == target) return var_to_any(1);
	}
	return var_to_any(0);
}

// copy inherited properties from sup_val into sub that sub does not already define
void any_to_ext (p64 sub, i64 sup_val) {
	class_link(fun_to_get(sub, i64), class_of(sup_val));
	p64 sup = any_to_obj(sup_val, 0);
	i64 n = len_to_get(sub, i64);
	i64 m = len_to_get(sup, i64);
	if (!m) return;
	p64 smem = mem_to_get(sub, p64);
	p64 pmem = mem_to_get(sup, p64);
	i64 add = 0;
	for (i64 j = 0; j < m; j++) {
		int found = 0;
		for (i64 i = 0; i < n; i++) {
			if (val_eq(pmem[m + j], smem[n + i])) { found = 1; break; }
		}
		if (!found) add++;
	}
	if (!add) return;
	i64 total = n + add;
	p64 nmem = new_to_get(total * 2, sizeof(i64));
	for (i64 i = 0; i < n; i++) {
		nmem[i] = smem[i];
		nmem[total + i] = smem[n + i];
	}
	i64 k = n;
	for (i64 j = 0; j < m; j++) {
		int found = 0;
		for (i64 i = 0; i < n; i++) {
			if (val_eq(pmem[m + j], smem[n + i])) { found = 1; break; }
		}
		if (!found) {
			nmem[k] = pmem[j];
			nmem[total + k] = pmem[m + j];
			k++;
		}
	}
	mem_to_set(sub, nmem);
	len_to_set(sub, total);
}

// set key to val on an object, appending the key when it is new; returns the object length
static i64 obj_put (p64 obj, i64 key, i64 val) {
	i64 n = len_to_get(obj, i64);
	p64 mem = mem_to_get(obj, p64);
	for (i64 i = 0; i < n; i++) {
		if (val_eq(key, mem[n + i])) {
			mem[i] = val;
			return n;
		}
	}
	p64 grown = new_to_get((n + 1) * 2, sizeof(i64));
	for (i64 i = 0; i < n; i++) {
		grown[i] = mem[i];
		grown[n + 1 + i] = mem[n + i];
	}
	grown[n] = val;
	grown[n + 1 + n] = key;
	mem_to_set(obj, grown);
	len_to_set(obj, n + 1);
	return n + 1;
}

// dictionary entry [key, value] of an object literal
i64 any_to_dic (p64 obj, i64 pair) {
	p64 src = any_to_obj(pair, 0);
	i64 m = len_to_get(src, i64);
	p64 smem = mem_to_get(src, p64);
	return obj_put(obj, m > 0 ? smem[0] : IS_NIL, m > 1 ? smem[1] : IS_NIL);
}

// property of an object, by key; pos receives the property index or -1
// when writable is non-zero and the key is absent, appends the key with null and points *slot at it
i64 any_to_key (i64 key, i64 container, p64 *slot, p64 obj, i64 *pos, i64 unused_rsi, i64 writable) {
	if (!obj) obj = any_to_obj(container, 1);
	i64 n = len_to_get(obj, i64);
	p64 mem = mem_to_get(obj, p64);
	for (i64 i = 0; i < n; i++) {
		if (val_eq(key, mem[n + i])) {
			*pos = i;
			*slot = &mem[i];
			return mem[i];
		}
	}
	if (writable) {
		i64 len = obj_put(obj, key, IS_NIL);
		p64 grown = mem_to_get(obj, p64);
		*pos = len - 1;
		*slot = &grown[len - 1];
		return IS_NIL;
	}
	*pos = -1;
	*slot = &dummy_slot;
	return IS_NIL;
}

// index into an array, string, or object
i64 any_to_idx (i64 index, i64 container, p64 *slot, p64 writable) {
	if (any_is_str(container)) {
		p64 obj = str_obj(container);
		i64 n = len_to_get(obj, i64);
		i64 i = dec_int(index);
		if (i < 0) i += n;
		*slot = &dummy_slot;
		if (i < 0 || i >= n) return IS_NIL;
		return chr_to_any((i64)mem_to_get(obj, s32)[i]);
	}
	p64 obj = any_to_obj(container, 1);
	// objects are indexed by key i.e dict[key]; writes add a missing key
	if (any_is_sub(container)) {
		i64 pos;
		return any_to_key(index, container, slot, obj, &pos, 0, writable != 0);
	}
	i64 n = len_to_get(obj, i64);
	i64 i = dec_int(index);
	if (i < 0) i += n;
	if (i < 0) {
		*slot = &dummy_slot;
		return IS_NIL;
	}
	if (i >= n) {
		if (!writable || !any_is_mem(container)) {
			*slot = &dummy_slot;
			return IS_NIL;
		}
		p64 old = mem_to_get(obj, p64);
		p64 grown = new_to_get(i + 1, sizeof(i64));
		for (i64 k = 0; k < n; k++) grown[k] = old[k];
		for (i64 k = n; k <= i; k++) grown[k] = IS_NIL;
		mem_to_set(obj, grown);
		len_to_set(obj, i + 1);
	}
	p64 mem = mem_to_get(obj, p64);
	*slot = &mem[i];
	return mem[i];
}

// array of the arguments from start onward, for rest parameters
i64 any_to_pat (i64 start, i64 count, p64 args) {
	i64 n = count > start ? count - start : 0;
	p64 obj = mkarr_obj(n);
	p64 mem = mem_to_get(obj, p64);
	for (i64 i = 0; i < n; i++) mem[i] = args[start + i];
	return mem_to_any(obj);
}

// range a..b, inclusive, in either direction
i64 any_to_gen (i64 a, i64 b) {
	i64 span = dec_int(num_add(b, a, -1));
	i64 step = span >= 0 ? 1 : -1;
	i64 n = (span < 0 ? -span : span) + 1;
	p64 obj = mkarr_obj(n);
	p64 mem = mem_to_get(obj, p64);
	i64 cur = a;
	for (i64 i = 0; i < n; i++) {
		mem[i] = cur;
		cur = num_add(cur, any_to_dec(1, 0), step);
	}
	return mem_to_any(obj);
}

// array spread: splice elements of src into arr_obj at pos, growing its backing store
i64 any_to_mat (i64 src, i64 unused, p64 arr_obj, p64 old_mem, i64 pos, i64 old_len) {
	p64 s = any_to_obj(src, 0);
	i64 m = len_to_get(s, i64);
	p64 smem = mem_to_get(s, p64);
	// call arguments live on the stack and the elements after pos are not written yet
	if (!arr_obj) {
		for (i64 i = 0; i < m; i++) old_mem[pos + i] = smem[i];
		return m;
	}
	i64 new_len = old_len + m - 1;
	if (new_len < 0) new_len = 0;
	p64 new_mem = new_len ? new_to_get(new_len, sizeof(i64)) : 0;
	for (i64 i = 0; i < pos && i < new_len; i++) new_mem[i] = old_mem[i];
	for (i64 i = 0; i < m; i++) new_mem[pos + i] = smem[i];
	if (arr_obj) {
		mem_to_set(arr_obj, new_mem);
		len_to_set(arr_obj, new_len);
	}
	return m;
}

// object spread: set each entry of src on obj; returns the object length
i64 any_to_sat (i64 src, p64 obj) {
	if (!any_is_sub(src)) return len_to_get(obj, i64);
	p64 s = any_to_val(src, p64);
	i64 m = len_to_get(s, i64);
	p64 smem = mem_to_get(s, p64);
	for (i64 i = 0; i < m; i++) obj_put(obj, smem[m + i], smem[i]);
	return len_to_get(obj, i64);
}

// object rest: a copy of src without the n given keys
i64 any_to_rst (i64 src, p64 keys, i64 n) {
	p64 out = new_to_get(4, sizeof(i64));
	len_to_set(out, 0);
	if (any_is_sub(src)) {
		p64 s = any_to_val(src, p64);
		i64 m = len_to_get(s, i64);
		p64 smem = mem_to_get(s, p64);
		for (i64 i = 0; i < m; i++) {
			i64 skip = 0;
			for (i64 k = 0; k < n; k++) if (val_eq(smem[m + i], keys[k])) skip = 1;
			if (!skip) obj_put(out, smem[m + i], smem[i]);
		}
	}
	return sub_to_any(out);
}

i64 any_to_jmp (i64 a, i64 b) {
	ally_fail("yield and await are not supported yet");
	return a;
}

// no reclamation, so separating a shared object is the identity for now
i64 any_to_sep (i64 a, i64 b) {
	return a;
}

// for-in yields the keys of an object or the indexes of an array, for-of yields the values
i64 key_in_obj (p64 obj, i64 i, i64 v) {
	return any_is_sub(v) ? mem_to_get(obj, p64)[len_to_get(obj, i64) + i] : any_to_dec(i, 0);
}

i64 key_of_obj (p64 obj, i64 i, i64 v) {
	return mem_to_get(obj, p64)[i];
}

// builtin sys module: console.print, console.write and console.clear write to standard output
// UTF-8 for UTF-16 units: a surrogate pair becomes one character, a lone surrogate becomes U+FFFD.
// buf must hold at least 4 bytes per two units; returns the number of bytes written
static size_t units_to_utf8 (const c32 *u, i64 n, char *buf) {
	size_t len = 0;
	for (i64 i = 0; i < n; i++) {
		c32 cp = u[i];
		if (cp >= 0xD800 && cp <= 0xDBFF && i + 1 < n && u[i + 1] >= 0xDC00 && u[i + 1] <= 0xDFFF) {
			cp = 0x10000 + ((cp - 0xD800) << 10) + (u[i + 1] - 0xDC00);
			i++;
		} else if (cp >= 0xD800 && cp <= 0xDFFF) {
			cp = 0xFFFD;
		}
		if (cp < 0x80) {
			buf[len++] = (char)cp;
		} else if (cp < 0x800) {
			buf[len++] = (char)(0xC0 | (cp >> 6));
			buf[len++] = (char)(0x80 | (cp & 0x3F));
		} else if (cp < 0x10000) {
			buf[len++] = (char)(0xE0 | (cp >> 12));
			buf[len++] = (char)(0x80 | ((cp >> 6) & 0x3F));
			buf[len++] = (char)(0x80 | (cp & 0x3F));
		} else {
			buf[len++] = (char)(0xF0 | (cp >> 18));
			buf[len++] = (char)(0x80 | ((cp >> 12) & 0x3F));
			buf[len++] = (char)(0x80 | ((cp >> 6) & 0x3F));
			buf[len++] = (char)(0x80 | (cp & 0x3F));
		}
	}
	return len;
}


static void out_value (i64 v) {
	sbuf b = {0};
	sb_value(&b, v);
	char *buf = malloc((size_t)b.len * 4 + 1);
	size_t len = units_to_utf8(b.data, b.len, buf);
	fwrite(buf, 1, len, stdout);
	free(buf);
	free(b.data);
}

void ally_throw (i64 val) {
	if (ally_jmp) {
		ally_err = val;
		longjmp(*ally_jmp, 1);
	}
	sbuf b = {0};
	sb_value(&b, val);
	fprintf(stderr, "ally: uncaught throw: ");
	for (i64 i = 0; i < b.len; i++) fputc((int)(b.data[i] < 128 ? b.data[i] : '?'), stderr);
	fputc('\n', stderr);
	free(b.data);
	exit(1);
}

static i64 con_print (i64 arc, p64 arv, p64 art) {
	for (i64 i = 0; i < arc; i++) {
		if (i) putchar(' ');
		out_value(arv[i]);
	}
	putchar('\n');
	return IS_NIL;
}

static i64 con_write (i64 arc, p64 arv, p64 art) {
	for (i64 i = 0; i < arc; i++) {
		if (i) putchar(' ');
		out_value(arv[i]);
	}
	return IS_NIL;
}

static i64 con_clear (i64 arc, p64 arv, p64 art) {
	return IS_NIL;
}

// function object wrapping a native function
static i64 fun_native (x64 native) {
	p64 f = new_to_get(4, sizeof(i64));
	fun_to_set(f, native);
	return fun_to_any(f);
}

// the console object, created once: keys are the member names
i64 sys_console (void) {
	static i64 console = 0;
	if (console) return console;
	p64 obj = new_to_get(4, sizeof(i64));
	p64 mem = new_to_get(6, sizeof(i64));
	mem[0] = fun_native(con_print);
	mem[1] = fun_native(con_write);
	mem[2] = fun_native(con_clear);
	mem[3] = mkcstr("print");
	mem[4] = mkcstr("write");
	mem[5] = mkcstr("clear");
	len_to_set(obj, 3);
	mem_to_set(obj, mem);
	fun_to_set(obj, &fun_of_sub);
	console = sub_to_any(obj);
	return console;
}

static int _argc = 0;
static char **_argv = NULL;

static i64 mkutf8 (const unsigned char *bytes, size_t count) {
	sbuf b = {0};
	size_t i = 0;
	while (i < count) {
		unsigned char c = bytes[i];
		c32 cp = 0xFFFD;
		if (c < 0x80) {
			cp = c;
			i += 1;
		} else if ((c & 0xE0) == 0xC0 && i + 1 < count) {
			cp = ((c32)(c & 0x1F) << 6) | (c32)(bytes[i + 1] & 0x3F);
			i += 2;
		} else if ((c & 0xF0) == 0xE0 && i + 2 < count) {
			cp = ((c32)(c & 0x0F) << 12) | ((c32)(bytes[i + 1] & 0x3F) << 6) | (c32)(bytes[i + 2] & 0x3F);
			i += 3;
		} else if ((c & 0xF8) == 0xF0 && i + 3 < count) {
			cp = ((c32)(c & 0x07) << 18) | ((c32)(bytes[i + 1] & 0x3F) << 12) | ((c32)(bytes[i + 2] & 0x3F) << 6) | (c32)(bytes[i + 3] & 0x3F);
			i += 4;
		} else {
			i += 1;
		}
		if (cp >= 0x10000) {
			cp -= 0x10000;
			sb_push(&b, (c32)(0xD800 + (cp >> 10)));
			sb_push(&b, (c32)(0xDC00 + (cp & 0x3FF)));
		} else {
			sb_push(&b, cp);
		}
	}
	i64 r = mkstr(b.data, b.len);
	free(b.data);
	return r;
}

static char *str_to_utf8 (i64 v, size_t *out_len) {
	if (!any_is_str(v)) return NULL;
	p64 obj = str_obj(v);
	i64 n = len_to_get(obj, i64);
	s32 mem = mem_to_get(obj, s32);
	while (n > 0 && mem[n - 1] == 0) n--;
	char *buf = malloc((size_t)n * 4 + 1);
	size_t len = units_to_utf8(mem, n, buf);
	buf[len] = 0;
	if (out_len) *out_len = len;
	return buf;
}

static i64 sys_args (void) {
	i64 n = _argc > 1 ? _argc - 1 : 0;
	p64 obj = mkarr_obj(n);
	p64 mem = mem_to_get(obj, p64);
	for (i64 i = 0; i < n; i++) {
		const unsigned char *arg = (const unsigned char *)_argv[i + 1];
		mem[i] = mkutf8(arg, strlen(_argv[i + 1]));
	}
	return mem_to_any(obj);
}

static i64 sys_read (i64 arc, p64 arv, p64 self) {
	(void)self;
	if (arc < 1) return IS_NIL;
	char *path = str_to_utf8(arv[0], NULL);
	if (!path) return IS_NIL;
	FILE *f = fopen(path, "rb");
	free(path);
	if (!f) return IS_NIL;
	fseek(f, 0, SEEK_END);
	long size = ftell(f);
	if (size < 0) { fclose(f); return IS_NIL; }
	rewind(f);
	unsigned char *buf = malloc((size_t)size + 1);
	size_t got = size > 0 ? fread(buf, 1, (size_t)size, f) : 0;
	fclose(f);
	i64 res = mkutf8(buf, got);
	free(buf);
	return res;
}

static i64 sys_write (i64 arc, p64 arv, p64 self) {
	(void)self;
	if (arc < 2) return var_to_any(0);
	char *path = str_to_utf8(arv[0], NULL);
	if (!path) return var_to_any(0);
	size_t len = 0;
	char *data = str_to_utf8(arv[1], &len);
	if (!data) { free(path); return var_to_any(0); }
	FILE *f = fopen(path, "wb");
	free(path);
	if (!f) { free(data); return var_to_any(0); }
	size_t wrote = len > 0 ? fwrite(data, 1, len, f) : 0;
	fclose(f);
	free(data);
	return var_to_any(wrote == len);
}

static i64 sys_exit (i64 arc, p64 arv, p64 self) {
	(void)self;
	int code = (arc > 0 && !any_is_nan(arv[0])) ? (int)dec_int(arv[0]) : 0;
	exit(code);
}

static i64 sys_exists (i64 arc, p64 arv, p64 self) {
	(void)self;
	if (arc < 1) return var_to_any(0);
	char *path = str_to_utf8(arv[0], NULL);
	if (!path) return var_to_any(0);
	int ok = access(path, F_OK) == 0;
	free(path);
	return var_to_any(ok);
}

static i64 sys_mkdir (i64 arc, p64 arv, p64 self) {
	(void)self;
	if (arc < 1) return var_to_any(0);
	char *path = str_to_utf8(arv[0], NULL);
	if (!path) return var_to_any(0);
	int ok = mkdir(path, 0777) == 0 || errno == EEXIST;
	free(path);
	return var_to_any(ok);
}

static i64 sys_run (i64 arc, p64 arv, p64 self) {
	(void)self;
	if (arc < 1) return any_to_dec(-1, 0);
	char *cmd = str_to_utf8(arv[0], NULL);
	if (!cmd) return any_to_dec(-1, 0);
	int status = system(cmd);
	free(cmd);
	if (status == -1) return any_to_dec(-1, 0);
	return any_to_dec(WIFEXITED(status) ? WEXITSTATUS(status) : status, 0);
}

// builtin module objects: import X as ... binds from mod_X()
i64 mod_sys (void) {
	static i64 module = 0;
	if (module) return module;
	p64 obj = new_to_get(4, sizeof(i64));
	p64 mem = new_to_get(16, sizeof(i64));
	mem[0] = sys_console();
	mem[1] = sys_args();
	mem[2] = fun_native(&sys_read);
	mem[3] = fun_native(&sys_write);
	mem[4] = fun_native(&sys_exit);
	mem[5] = fun_native(&sys_exists);
	mem[6] = fun_native(&sys_mkdir);
	mem[7] = fun_native(&sys_run);
	mem[8] = mkcstr("console");
	mem[9] = mkcstr("args");
	mem[10] = mkcstr("read");
	mem[11] = mkcstr("write");
	mem[12] = mkcstr("exit");
	mem[13] = mkcstr("exists");
	mem[14] = mkcstr("mkdir");
	mem[15] = mkcstr("run");
	len_to_set(obj, 8);
	mem_to_set(obj, mem);
	fun_to_set(obj, &fun_of_sub);
	module = sub_to_any(obj);
	return module;
}

// an object of n native functions keyed by name
static i64 mod_object (i64 n, const char **names, x64 *natives) {
	p64 obj = new_to_get(4, sizeof(i64));
	p64 mem = new_to_get(n * 2, sizeof(i64));
	for (i64 i = 0; i < n; i++) {
		mem[i] = fun_native(natives[i]);
		mem[n + i] = mkcstr(names[i]);
	}
	len_to_set(obj, n);
	mem_to_set(obj, mem);
	fun_to_set(obj, &fun_of_sub);
	return sub_to_any(obj);
}

// builtin math module: numbers are converted to doubles, a non-number argument gives nan
static i64 math_unary (i64 arc, p64 arv, f64 (*op)(f64)) {
	if (arc < 1 || any_is_nan(arv[0])) return IS_NIL;
	return dbl_to_dec(op(dec_to_dbl(arv[0])));
}

static f64 dbl_sign (f64 d) { return d > 0 ? 1 : d < 0 ? -1 : 0; }
static f64 dbl_round (f64 d) { return floor(d + 0.5); }

static i64 math_abs (i64 arc, p64 arv, p64 art) { return math_unary(arc, arv, fabs); }
static i64 math_ceil (i64 arc, p64 arv, p64 art) { return math_unary(arc, arv, ceil); }
static i64 math_floor (i64 arc, p64 arv, p64 art) { return math_unary(arc, arv, floor); }
static i64 math_round (i64 arc, p64 arv, p64 art) { return math_unary(arc, arv, dbl_round); }
static i64 math_sign (i64 arc, p64 arv, p64 art) { return math_unary(arc, arv, dbl_sign); }
static i64 math_trunc (i64 arc, p64 arv, p64 art) { return math_unary(arc, arv, trunc); }
static i64 math_sqrt (i64 arc, p64 arv, p64 art) { return math_unary(arc, arv, sqrt); }
static i64 math_cbrt (i64 arc, p64 arv, p64 art) { return math_unary(arc, arv, cbrt); }
static i64 math_log (i64 arc, p64 arv, p64 art) { return math_unary(arc, arv, log); }
static i64 math_cos (i64 arc, p64 arv, p64 art) { return math_unary(arc, arv, cos); }
static i64 math_cosh (i64 arc, p64 arv, p64 art) { return math_unary(arc, arv, cosh); }
static i64 math_sin (i64 arc, p64 arv, p64 art) { return math_unary(arc, arv, sin); }
static i64 math_tan (i64 arc, p64 arv, p64 art) { return math_unary(arc, arv, tan); }

static i64 math_random (i64 arc, p64 arv, p64 art) {
	static int seeded = 0;
	if (!seeded) { srand48((long)time(NULL) ^ (long)(intptr_t)&seeded); seeded = 1; }
	return dbl_to_dec(drand48());
}

// max (sign 1) or min (sign -1) of the arguments, nan without arguments or with a non-number
static i64 math_extreme (i64 arc, p64 arv, int sign) {
	if (arc < 1) return IS_NIL;
	i64 best = arv[0];
	for (i64 i = 0; i < arc; i++) {
		if (any_is_nan(arv[i])) return IS_NIL;
		if (num_cmp(arv[i], best) * sign > 0) best = arv[i];
	}
	return best;
}

static i64 math_max (i64 arc, p64 arv, p64 art) { return math_extreme(arc, arv, 1); }
static i64 math_min (i64 arc, p64 arv, p64 art) { return math_extreme(arc, arv, -1); }

static i64 math_hypot (i64 arc, p64 arv, p64 art) {
	f64 sum = 0;
	for (i64 i = 0; i < arc; i++) {
		if (any_is_nan(arv[i])) return IS_NIL;
		f64 d = dec_to_dbl(arv[i]);
		sum += d * d;
	}
	return dbl_to_dec(sqrt(sum));
}

// math helpers: a DEC64 number goes to a double and the result comes back (an out-of-range result is nan)
static f64 dbl_fround (f64 d) { return (f64)(float)d; }

// ToInt32 of a finite double: the value modulo 2^32, as a signed 32-bit number
static int32_t dbl_int32 (f64 d) {
	if (isnan(d) || isinf(d)) return 0;
	f64 m = fmod(trunc(d), 4294967296.0);
	if (m < 0) m += 4294967296.0;
	return (int32_t)(uint32_t)m;
}

static i64 math_binary (i64 arc, p64 arv, f64 (*op)(f64, f64)) {
	if (arc < 2 || any_is_nan(arv[0]) || any_is_nan(arv[1])) return IS_NIL;
	return dbl_to_dec(op(dec_to_dbl(arv[0]), dec_to_dbl(arv[1])));
}

static i64 math_acos (i64 arc, p64 arv, p64 art) { return math_unary(arc, arv, acos); }
static i64 math_acosh (i64 arc, p64 arv, p64 art) { return math_unary(arc, arv, acosh); }
static i64 math_asin (i64 arc, p64 arv, p64 art) { return math_unary(arc, arv, asin); }
static i64 math_asinh (i64 arc, p64 arv, p64 art) { return math_unary(arc, arv, asinh); }
static i64 math_atan (i64 arc, p64 arv, p64 art) { return math_unary(arc, arv, atan); }
static i64 math_atanh (i64 arc, p64 arv, p64 art) { return math_unary(arc, arv, atanh); }
static i64 math_exp (i64 arc, p64 arv, p64 art) { return math_unary(arc, arv, exp); }
static i64 math_expm1 (i64 arc, p64 arv, p64 art) { return math_unary(arc, arv, expm1); }
static i64 math_fround (i64 arc, p64 arv, p64 art) { return math_unary(arc, arv, dbl_fround); }
static i64 math_log1p (i64 arc, p64 arv, p64 art) { return math_unary(arc, arv, log1p); }
static i64 math_log2 (i64 arc, p64 arv, p64 art) { return math_unary(arc, arv, log2); }
static i64 math_log10 (i64 arc, p64 arv, p64 art) { return math_unary(arc, arv, log10); }
static i64 math_sinh (i64 arc, p64 arv, p64 art) { return math_unary(arc, arv, sinh); }
static i64 math_tanh (i64 arc, p64 arv, p64 art) { return math_unary(arc, arv, tanh); }
static i64 math_atan2 (i64 arc, p64 arv, p64 art) { return math_binary(arc, arv, atan2); }
static i64 math_pow (i64 arc, p64 arv, p64 art) { return math_binary(arc, arv, pow); }

// the number of leading zero bits of ToUint32(x), 32 for zero
static i64 math_clz32 (i64 arc, p64 arv, p64 art) {
	if (arc < 1 || any_is_nan(arv[0])) return IS_NIL;
	uint32_t x = (uint32_t)dbl_int32(dec_to_dbl(arv[0]));
	return any_to_dec(x == 0 ? 32 : __builtin_clz(x), 0);
}

// 32-bit integer multiplication: the low 32 bits of the product, signed
static i64 math_imul (i64 arc, p64 arv, p64 art) {
	if (arc < 2 || any_is_nan(arv[0]) || any_is_nan(arv[1])) return IS_NIL;
	uint32_t r = (uint32_t)dbl_int32(dec_to_dbl(arv[0])) * (uint32_t)dbl_int32(dec_to_dbl(arv[1]));
	return dbl_to_dec((f64)(int32_t)r);
}

// the constants of the math module, as DEC64 numbers (each rounded to 16 significant digits)
static const f64 math_constants[] = {
	2.718281828459045,   // E
	2.302585092994046,   // LN10
	0.6931471805599453,  // LN2
	0.4342944819032518,  // LOG10E
	1.4426950408889634,  // LOG2E
	3.141592653589793,   // PI
	0.7071067811865476,  // SQRT1_2
	1.4142135623730951,  // SQRT2
};

i64 mod_math (void) {
	static i64 module = 0;
	if (module) return module;
	static const char *names[] = {
		"random", "abs", "ceil", "floor", "round", "sign", "trunc", "sqrt", "cbrt", "log", "cos", "cosh", "sin", "tan", "max", "min", "hypot",
		"acos", "acosh", "asin", "asinh", "atan", "atanh", "atan2", "clz32", "exp", "expm1", "fround", "imul", "log1p", "log2", "log10", "pow", "sinh", "tanh",
		"E", "LN10", "LN2", "LOG10E", "LOG2E", "PI", "SQRT1_2", "SQRT2",
	};
	static x64 natives[] = {
		math_random, math_abs, math_ceil, math_floor, math_round, math_sign, math_trunc, math_sqrt, math_cbrt, math_log, math_cos, math_cosh, math_sin, math_tan, math_max, math_min, math_hypot,
		math_acos, math_acosh, math_asin, math_asinh, math_atan, math_atanh, math_atan2, math_clz32, math_exp, math_expm1, math_fround, math_imul, math_log1p, math_log2, math_log10, math_pow, math_sinh, math_tanh,
	};
	i64 fns = (i64)(sizeof natives / sizeof natives[0]);
	i64 consts = (i64)(sizeof math_constants / sizeof math_constants[0]);
	i64 n = fns + consts;
	p64 obj = new_to_get(4, sizeof(i64));
	p64 mem = new_to_get(n * 2, sizeof(i64));
	for (i64 i = 0; i < fns; i++) mem[i] = fun_native(natives[i]);
	for (i64 i = 0; i < consts; i++) mem[fns + i] = dbl_to_dec(math_constants[i]);
	for (i64 i = 0; i < n; i++) mem[n + i] = mkcstr(names[i]);
	len_to_set(obj, n);
	mem_to_set(obj, mem);
	fun_to_set(obj, &fun_of_sub);
	module = sub_to_any(obj);
	return module;
}

// builtin net module: stringify writes a value as JSON, functions are left out
static void sb_json_str (sbuf *b, i64 v) {
	sbuf s = {0};
	sb_value(&s, v);
	sb_push(b, '"');
	for (i64 i = 0; i < s.len; i++) {
		c32 ch = s.data[i];
		switch (ch) {
			case '"': sb_ascii(b, "\\\""); break;
			case '\\': sb_ascii(b, "\\\\"); break;
			case '\n': sb_ascii(b, "\\n"); break;
			case '\r': sb_ascii(b, "\\r"); break;
			case '\t': sb_ascii(b, "\\t"); break;
			default:
				if (ch < 32) {
					char hex[8];
					snprintf(hex, sizeof hex, "\\u%04x", (unsigned)ch);
					sb_ascii(b, hex);
				} else {
					sb_push(b, ch);
				}
		}
	}
	sb_push(b, '"');
	free(s.data);
}

static void sb_json (sbuf *b, i64 v, int depth) {
	if (!any_is_nan(v)) { sb_num(b, v); return; }
	if (depth > 512) { sb_ascii(b, "null"); return; }
	switch (any_to_tag(v, i64)) {
		case IS_STR:
			sb_json_str(b, v);
			return;
		case IS_NIL:
		case IS_VAR:
			sb_value(b, v);
			return;
		case IS_MEM: {
			p64 obj = any_to_val(v, p64);
			i64 len = len_to_get(obj, i64);
			p64 mem = mem_to_get(obj, p64);
			sb_push(b, '[');
			for (i64 i = 0; i < len; i++) {
				if (i) sb_push(b, ',');
				if (any_is_nan(mem[i]) && any_to_tag(mem[i], i64) == IS_FUN) sb_ascii(b, "null");
				else sb_json(b, mem[i], depth + 1);
			}
			sb_push(b, ']');
			return;
		}
		case IS_SUB: {
			p64 obj = any_to_val(v, p64);
			i64 len = len_to_get(obj, i64);
			p64 mem = mem_to_get(obj, p64);
			int first = 1;
			sb_push(b, '{');
			for (i64 i = 0; i < len; i++) {
				if (any_is_nan(mem[i]) && any_to_tag(mem[i], i64) == IS_FUN) continue;
				if (!first) sb_push(b, ',');
				first = 0;
				sb_json_str(b, mem[len + i]);
				sb_push(b, ':');
				sb_json(b, mem[i], depth + 1);
			}
			sb_push(b, '}');
			return;
		}
		default:
			sb_ascii(b, "null");
	}
}

static i64 net_stringify (i64 arc, p64 arv, p64 art) {
	sbuf b = {0};
	sb_json(&b, arc > 0 ? arv[0] : IS_NIL, 0);
	i64 s = mkstr(b.data, b.len);
	free(b.data);
	return s;
}

i64 mod_net (void) {
	static i64 module = 0;
	if (module) return module;
	static const char *names[] = {"stringify"};
	static x64 natives[] = {net_stringify};
	module = mod_object(1, names, natives);
	return module;
}

// type helper methods: str.name(...) compiles to a direct call of typ_str_name(arc, arv), and each
// checks its argument types first, returning null when they do not match

// integer argument at, or fallback when it is missing or null; 0 when it is not a number
static int typ_index (i64 arc, p64 arv, i64 at, i64 fallback, i64 *out) {
	if (arc <= at || any_is_nil(arv[at])) {
		*out = fallback;
		return 1;
	}
	if (any_is_nan(arv[at])) return 0;
	*out = dec_int(arv[at]);
	return 1;
}

static i64 typ_clamp (i64 i, i64 n) {
	if (i < 0) i += n;
	return i < 0 ? 0 : i > n ? n : i;
}

// str.charCodeAt(s, i = 0): the character code at i, null when out of range
i64 typ_str_charCodeAt (i64 arc, p64 arv) {
	i64 i;
	if (arc < 1 || !any_is_str(arv[0]) || !typ_index(arc, arv, 1, 0, &i)) return IS_NIL;
	p64 obj = str_obj(arv[0]);
	if (i < 0 || i >= len_to_get(obj, i64)) return IS_NIL;
	return any_to_dec(mem_to_get(obj, s32)[i], 0);
}

// str.fromCharCode(c, ...): a string of the given character codes
i64 typ_str_fromCharCode (i64 arc, p64 arv) {
	c32 *chars = malloc((size_t)(arc > 0 ? arc : 1) * sizeof(c32));
	for (i64 i = 0; i < arc; i++) {
		if (any_is_nan(arv[i])) {
			free(chars);
			return IS_NIL;
		}
		chars[i] = (c32)dec_int(arv[i]);
	}
	i64 r = mkstr(chars, arc);
	free(chars);
	return r;
}

// str.slice(s, start = 0, end = length): negative positions count from the end
i64 typ_str_slice (i64 arc, p64 arv) {
	if (arc < 1 || !any_is_str(arv[0])) return IS_NIL;
	p64 obj = str_obj(arv[0]);
	i64 n = len_to_get(obj, i64), a, b;
	if (!typ_index(arc, arv, 1, 0, &a) || !typ_index(arc, arv, 2, n, &b)) return IS_NIL;
	a = typ_clamp(a, n);
	b = typ_clamp(b, n);
	return mkstr(mem_to_get(obj, s32) + a, b > a ? b - a : 0);
}

// str.indexOf(s, needle, from = 0): position of needle in s, -1 when absent
i64 typ_str_indexOf (i64 arc, p64 arv) {
	i64 from;
	if (arc < 2 || !any_is_str(arv[0]) || !any_is_str(arv[1]) || !typ_index(arc, arv, 2, 0, &from)) return IS_NIL;
	p64 hay = str_obj(arv[0]), needle = str_obj(arv[1]);
	i64 n = len_to_get(hay, i64), m = len_to_get(needle, i64);
	s32 h = mem_to_get(hay, s32), k = mem_to_get(needle, s32);
	if (from < 0) from = 0;
	if (from > n) from = n;
	for (i64 i = from; i + m <= n; i++) {
		if (m == 0 || memcmp(h + i, k, (size_t)m * sizeof(c32)) == 0) return any_to_dec(i, 0);
	}
	return any_to_dec(-1, 0);
}

// str.join(arr, sep = ""): joins array elements into one string in O(n)
i64 typ_str_join (i64 arc, p64 arv) {
	if (arc < 1 || !any_is_mem(arv[0])) return IS_NIL;
	s32 sep = NULL;
	i64 seplen = 0;
	if (arc >= 2 && any_is_str(arv[1])) {
		p64 sobj = str_obj(arv[1]);
		sep = mem_to_get(sobj, s32);
		seplen = len_to_get(sobj, i64);
	}
	p64 arr = any_to_obj(arv[0], 0);
	i64 n = len_to_get(arr, i64);
	p64 items = mem_to_get(arr, p64);
	sbuf b = {0};
	for (i64 i = 0; i < n; i++) {
		if (i > 0 && seplen > 0) {
			for (i64 k = 0; k < seplen; k++) sb_push(&b, sep[k]);
		}
		sb_value(&b, items[i]);
	}
	i64 r = mkstr(b.data, b.len);
	free(b.data);
	return r;
}

// str.trim(s): removes leading and trailing whitespace (see typ_space)
// whitespace as JavaScript defines it: ASCII controls and spaces, plus the Unicode space separators
static int typ_space (c32 c) {
	return c == ' ' || (c >= '\t' && c <= '\r') || c == 0xA0 || c == 0x1680 || (c >= 0x2000 && c <= 0x200A) ||
		c == 0x2028 || c == 0x2029 || c == 0x202F || c == 0x205F || c == 0x3000 || c == 0xFEFF;
}

static i64 typ_trim (i64 arc, p64 arv, int start, int end) {
	if (arc < 1 || !any_is_str(arv[0])) return IS_NIL;
	p64 obj = str_obj(arv[0]);
	i64 n = len_to_get(obj, i64);
	s32 mem = mem_to_get(obj, s32);
	i64 a = 0, b = n;
	if (start) {
		while (a < b && typ_space(mem[a])) a++;
	}
	if (end) {
		while (b > a && typ_space(mem[b - 1])) b--;
	}
	return mkstr(mem + a, b - a);
}

// str.trim(s): removes leading and trailing whitespace
i64 typ_str_trim (i64 arc, p64 arv) { return typ_trim(arc, arv, 1, 1); }

// str.trimStart(s) and str.trimEnd(s): one side only
i64 typ_str_trimStart (i64 arc, p64 arv) { return typ_trim(arc, arv, 1, 0); }
i64 typ_str_trimEnd (i64 arc, p64 arv) { return typ_trim(arc, arv, 0, 1); }

// the string helpers below share these pieces

// characters of a string value, and their count
static s32 typ_units (i64 v, i64 *n) {
	p64 obj = str_obj(v);
	*n = len_to_get(obj, i64);
	return mem_to_get(obj, s32);
}

// clamps i into [0, n]
static i64 typ_bound (i64 i, i64 n) {
	return i < 0 ? 0 : i > n ? n : i;
}

// position of needle k (m units) in h (n units), searching from `from`; -1 when absent
static i64 typ_find (s32 h, i64 n, s32 k, i64 m, i64 from) {
	from = typ_bound(from, n);
	for (i64 i = from; i + m <= n; i++) {
		if (m == 0 || memcmp(h + i, k, (size_t)m * sizeof(c32)) == 0) return i;
	}
	return -1;
}

static void typ_put (sbuf *b, s32 src, i64 n) {
	for (i64 i = 0; i < n; i++) sb_push(b, src[i]);
}

// finishes a buffer into a string value and frees it
static i64 typ_done (sbuf *b) {
	i64 r = mkstr(b->data, b->len);
	free(b->data);
	return r;
}

// true when the n units of s spell the ASCII text
static int typ_is (s32 s, i64 n, const char *text) {
	i64 m = (i64)strlen(text);
	if (n != m) return 0;
	for (i64 i = 0; i < n; i++) {
		if (s[i] != (c32)(unsigned char)text[i]) return 0;
	}
	return 1;
}

// the upper bound on the units a single string method may build
#define TYP_MAX_UNITS (1LL << 26)

// str.at(s, i): the character at i, a negative i counts from the end; null when out of range
i64 typ_str_at (i64 arc, p64 arv) {
	i64 i, n;
	if (arc < 1 || !any_is_str(arv[0]) || !typ_index(arc, arv, 1, 0, &i)) return IS_NIL;
	s32 mem = typ_units(arv[0], &n);
	if (i < 0) i += n;
	if (i < 0 || i >= n) return IS_NIL;
	return chr_to_any((i64)mem[i]);
}

// str.charAt(s, i = 0): the character at i, or "" when out of range (negative i is not from the end)
i64 typ_str_charAt (i64 arc, p64 arv) {
	i64 i, n;
	if (arc < 1 || !any_is_str(arv[0]) || !typ_index(arc, arv, 1, 0, &i)) return IS_NIL;
	s32 mem = typ_units(arv[0], &n);
	if (i < 0 || i >= n) return mkstr(mem, 0);
	return mkstr(mem + i, 1);
}

// str.codePointAt(s, i = 0): the code point starting at i (a surrogate pair counts as one), null when out of range
i64 typ_str_codePointAt (i64 arc, p64 arv) {
	i64 i, n;
	if (arc < 1 || !any_is_str(arv[0]) || !typ_index(arc, arv, 1, 0, &i)) return IS_NIL;
	s32 mem = typ_units(arv[0], &n);
	if (i < 0 || i >= n) return IS_NIL;
	c32 hi = mem[i];
	if (hi >= 0xD800 && hi <= 0xDBFF && i + 1 < n && mem[i + 1] >= 0xDC00 && mem[i + 1] <= 0xDFFF) {
		return any_to_dec(0x10000 + ((i64)(hi - 0xD800) << 10) + (mem[i + 1] - 0xDC00), 0);
	}
	return any_to_dec(hi, 0);
}

// str.fromCodePoint(cp, ...): a string of the given code points; null when one is not 0 to 0x10FFFF
i64 typ_str_fromCodePoint (i64 arc, p64 arv) {
	sbuf b = {0};
	for (i64 i = 0; i < arc; i++) {
		if (any_is_nan(arv[i])) {
			free(b.data);
			return IS_NIL;
		}
		i64 cp = dec_int(arv[i]);
		if (cp < 0 || cp > 0x10FFFF) {
			free(b.data);
			return IS_NIL;
		}
		if (cp >= 0x10000) {
			cp -= 0x10000;
			sb_push(&b, (c32)(0xD800 + (cp >> 10)));
			sb_push(&b, (c32)(0xDC00 + (cp & 0x3FF)));
		} else {
			sb_push(&b, (c32)cp);
		}
	}
	return typ_done(&b);
}

// str.includes(s, needle, from = 0): true when needle occurs in s at or after from
i64 typ_str_includes (i64 arc, p64 arv) {
	i64 from, n, m;
	if (arc < 2 || !any_is_str(arv[0]) || !any_is_str(arv[1]) || !typ_index(arc, arv, 2, 0, &from)) return IS_NIL;
	s32 h = typ_units(arv[0], &n);
	s32 k = typ_units(arv[1], &m);
	return var_to_any(typ_find(h, n, k, m, from) >= 0);
}

// str.lastIndexOf(s, needle, from = length): the last position of needle at or before from, -1 when absent
i64 typ_str_lastIndexOf (i64 arc, p64 arv) {
	i64 from, n, m;
	if (arc < 2 || !any_is_str(arv[0]) || !any_is_str(arv[1]) || !typ_index(arc, arv, 2, INT64_MAX, &from)) return IS_NIL;
	s32 h = typ_units(arv[0], &n);
	s32 k = typ_units(arv[1], &m);
	for (i64 i = typ_bound(from, n - m); i >= 0; i--) {
		if (m == 0 || memcmp(h + i, k, (size_t)m * sizeof(c32)) == 0) return any_to_dec(i, 0);
	}
	return any_to_dec(-1, 0);
}

// str.startsWith(s, prefix, pos = 0): true when s has prefix at pos
i64 typ_str_startsWith (i64 arc, p64 arv) {
	i64 pos, n, m;
	if (arc < 2 || !any_is_str(arv[0]) || !any_is_str(arv[1]) || !typ_index(arc, arv, 2, 0, &pos)) return IS_NIL;
	s32 h = typ_units(arv[0], &n);
	s32 k = typ_units(arv[1], &m);
	pos = typ_bound(pos, n);
	return var_to_any(pos + m <= n && (m == 0 || memcmp(h + pos, k, (size_t)m * sizeof(c32)) == 0));
}

// str.endsWith(s, suffix, end = length): true when s has suffix ending at end
i64 typ_str_endsWith (i64 arc, p64 arv) {
	i64 end, n, m;
	if (arc < 2 || !any_is_str(arv[0]) || !any_is_str(arv[1]) || !typ_index(arc, arv, 2, INT64_MAX, &end)) return IS_NIL;
	s32 h = typ_units(arv[0], &n);
	s32 k = typ_units(arv[1], &m);
	end = typ_bound(end, n);
	i64 start = end - m;
	return var_to_any(start >= 0 && (m == 0 || memcmp(h + start, k, (size_t)m * sizeof(c32)) == 0));
}

// pieces of h split by the separator k, at most limit of them; with out == NULL only counts them
static i64 typ_split (s32 h, i64 n, s32 k, i64 m, i64 limit, p64 out) {
	i64 count = 0;
	if (m == 0) {
		for (i64 i = 0; i < n && count < limit; i++, count++) {
			if (out) out[count] = mkstr(h + i, 1);
		}
		return count;
	}
	i64 start = 0;
	while (count < limit) {
		i64 at = typ_find(h, n, k, m, start);
		i64 end = at < 0 ? n : at;
		if (out) out[count] = mkstr(h + start, end - start);
		count++;
		if (at < 0) break;
		start = at + m;
	}
	return count;
}

// str.split(s, sep, limit): the pieces of s between sep; with no string sep the whole string is one piece
i64 typ_str_split (i64 arc, p64 arv) {
	i64 n, limit;
	if (arc < 1 || !any_is_str(arv[0]) || !typ_index(arc, arv, 2, 4294967295LL, &limit)) return IS_NIL;
	limit = (i64)(uint32_t)limit;
	s32 h = typ_units(arv[0], &n);
	if (arc < 2 || !any_is_str(arv[1])) {
		p64 one = mkarr_obj(limit > 0 ? 1 : 0);
		if (limit > 0) mem_to_get(one, p64)[0] = mkstr(h, n);
		return mem_to_any(one);
	}
	i64 m;
	s32 k = typ_units(arv[1], &m);
	i64 count = typ_split(h, n, k, m, limit, NULL);
	p64 obj = mkarr_obj(count);
	typ_split(h, n, k, m, limit, mem_to_get(obj, p64));
	return mem_to_any(obj);
}

// str.replace(s, needle, with): replaces the first occurrence of needle; s unchanged when absent
i64 typ_str_replace (i64 arc, p64 arv) {
	i64 n, m, wn;
	if (arc < 3 || !any_is_str(arv[0]) || !any_is_str(arv[1]) || !any_is_str(arv[2])) return IS_NIL;
	s32 h = typ_units(arv[0], &n);
	s32 k = typ_units(arv[1], &m);
	s32 w = typ_units(arv[2], &wn);
	i64 at = typ_find(h, n, k, m, 0);
	if (at < 0) return mkstr(h, n);
	sbuf b = {0};
	typ_put(&b, h, at);
	typ_put(&b, w, wn);
	typ_put(&b, h + at + m, n - at - m);
	return typ_done(&b);
}

// str.replaceAll(s, needle, with): replaces every occurrence; an empty needle goes between every character
i64 typ_str_replaceAll (i64 arc, p64 arv) {
	i64 n, m, wn;
	if (arc < 3 || !any_is_str(arv[0]) || !any_is_str(arv[1]) || !any_is_str(arv[2])) return IS_NIL;
	s32 h = typ_units(arv[0], &n);
	s32 k = typ_units(arv[1], &m);
	s32 w = typ_units(arv[2], &wn);
	sbuf b = {0};
	i64 last = 0, start = 0;
	for (;;) {
		i64 at = typ_find(h, n, k, m, start);
		if (at < 0) break;
		typ_put(&b, h + last, at - last);
		typ_put(&b, w, wn);
		last = at + m;
		start = m == 0 ? at + 1 : at + m;
		if (start > n) break;
	}
	typ_put(&b, h + last, n - last);
	return typ_done(&b);
}

// str.substring(s, start = 0, end = length): the part between two positions, out-of-range positions are clamped
i64 typ_str_substring (i64 arc, p64 arv) {
	i64 n, a, b;
	if (arc < 1 || !any_is_str(arv[0])) return IS_NIL;
	s32 h = typ_units(arv[0], &n);
	if (!typ_index(arc, arv, 1, 0, &a) || !typ_index(arc, arv, 2, n, &b)) return IS_NIL;
	a = typ_bound(a, n);
	b = typ_bound(b, n);
	if (a > b) {
		i64 t = a;
		a = b;
		b = t;
	}
	return mkstr(h + a, b - a);
}

// str.substr(s, start = 0, length = rest): length characters from start, a negative start counts from the end
i64 typ_str_substr (i64 arc, p64 arv) {
	i64 n, a, len;
	if (arc < 1 || !any_is_str(arv[0])) return IS_NIL;
	s32 h = typ_units(arv[0], &n);
	if (!typ_index(arc, arv, 1, 0, &a) || !typ_index(arc, arv, 2, n, &len)) return IS_NIL;
	a = typ_bound(a < 0 ? n + a : a, n);
	len = typ_bound(len, n - a);
	return mkstr(h + a, len);
}

// case mapping for Latin-1, Latin Extended-A, Greek and Cyrillic; other characters are unchanged
static c32 typ_lower (c32 c) {
	if (c >= 'A' && c <= 'Z') return c + 32;
	if (c < 0x80) return c;
	if (c >= 0xC0 && c <= 0xDE && c != 0xD7) return c + 32;
	if (c >= 0x100 && c <= 0x12F && c % 2 == 0) return c + 1;
	if (c >= 0x132 && c <= 0x137 && c % 2 == 0) return c + 1;
	if (c >= 0x139 && c <= 0x148 && c % 2 == 1) return c + 1;
	if (c >= 0x14A && c <= 0x177 && c % 2 == 0) return c + 1;
	if (c == 0x178) return 0xFF;
	if (c >= 0x179 && c <= 0x17E && c % 2 == 1) return c + 1;
	if (c >= 0x391 && c <= 0x3A9 && c != 0x3A2) return c + 32;
	if (c >= 0x400 && c <= 0x40F) return c + 80;
	if (c >= 0x410 && c <= 0x42F) return c + 32;
	return c;
}

static c32 typ_upper (c32 c) {
	if (c >= 'a' && c <= 'z') return c - 32;
	if (c < 0x80) return c;
	if (c >= 0xE0 && c <= 0xFE && c != 0xF7) return c - 32;
	if (c == 0xFF) return 0x178;
	if (c == 0xB5) return 0x39C;
	if (c == 0x131) return 'I';
	if (c == 0x17F) return 'S';
	if (c >= 0x101 && c <= 0x12F && c % 2 == 1) return c - 1;
	if (c >= 0x133 && c <= 0x137 && c % 2 == 1) return c - 1;
	if (c >= 0x13A && c <= 0x148 && c % 2 == 0) return c - 1;
	if (c >= 0x14B && c <= 0x177 && c % 2 == 1) return c - 1;
	if (c >= 0x17A && c <= 0x17E && c % 2 == 0) return c - 1;
	if (c == 0x3C2) return 0x3A3;
	if (c >= 0x3B1 && c <= 0x3C9) return c - 32;
	if (c >= 0x430 && c <= 0x44F) return c - 32;
	if (c >= 0x450 && c <= 0x45F) return c - 80;
	return c;
}

static i64 typ_map (i64 arc, p64 arv, int upper) {
	i64 n;
	if (arc < 1 || !any_is_str(arv[0])) return IS_NIL;
	s32 h = typ_units(arv[0], &n);
	sbuf b = {0};
	for (i64 i = 0; i < n; i++) {
		if (upper && h[i] == 0xDF) {
			sb_push(&b, 'S');
			sb_push(&b, 'S');
		} else {
			sb_push(&b, upper ? typ_upper(h[i]) : typ_lower(h[i]));
		}
	}
	return typ_done(&b);
}

// str.toLowerCase(s), str.toUpperCase(s) and their locale variants (the same mapping for every locale)
i64 typ_str_toLowerCase (i64 arc, p64 arv) { return typ_map(arc, arv, 0); }
i64 typ_str_toUpperCase (i64 arc, p64 arv) { return typ_map(arc, arv, 1); }
i64 typ_str_toLocaleLowerCase (i64 arc, p64 arv) { return typ_map(arc, arv, 0); }
i64 typ_str_toLocaleUpperCase (i64 arc, p64 arv) { return typ_map(arc, arv, 1); }

// str.padStart(s, length, fill = " ") and str.padEnd(s, length, fill = " ")
static i64 typ_pad (i64 arc, p64 arv, int start) {
	i64 n, target, fm = 1;
	if (arc < 1 || !any_is_str(arv[0])) return IS_NIL;
	s32 h = typ_units(arv[0], &n);
	if (!typ_index(arc, arv, 1, 0, &target)) return IS_NIL;
	static c32 space[1] = {' '};
	s32 fill = space;
	if (arc >= 3 && !any_is_nil(arv[2])) {
		if (!any_is_str(arv[2])) return IS_NIL;
		fill = typ_units(arv[2], &fm);
	}
	if (target <= n || fm == 0) return mkstr(h, n);
	i64 need = target - n;
	if (need > TYP_MAX_UNITS) return IS_NIL;
	sbuf b = {0};
	if (!start) typ_put(&b, h, n);
	for (i64 i = 0; i < need; i++) sb_push(&b, fill[i % fm]);
	if (start) typ_put(&b, h, n);
	return typ_done(&b);
}

i64 typ_str_padStart (i64 arc, p64 arv) { return typ_pad(arc, arv, 1); }
i64 typ_str_padEnd (i64 arc, p64 arv) { return typ_pad(arc, arv, 0); }

// str.repeat(s, count): s joined with itself count times; null when count is negative or too large
i64 typ_str_repeat (i64 arc, p64 arv) {
	i64 n, times;
	if (arc < 1 || !any_is_str(arv[0]) || !typ_index(arc, arv, 1, 0, &times)) return IS_NIL;
	if (times < 0) return IS_NIL;
	s32 h = typ_units(arv[0], &n);
	if (n == 0) return mkstr(h, 0);
	if (times > TYP_MAX_UNITS / n) return IS_NIL;
	sbuf b = {0};
	for (i64 i = 0; i < times; i++) typ_put(&b, h, n);
	return typ_done(&b);
}

// str.concat(s, ...): s followed by every argument; null when an argument is not a string
i64 typ_str_concat (i64 arc, p64 arv) {
	if (arc < 1) return IS_NIL;
	sbuf b = {0};
	for (i64 i = 0; i < arc; i++) {
		if (!any_is_str(arv[i])) {
			free(b.data);
			return IS_NIL;
		}
		i64 n;
		s32 h = typ_units(arv[i], &n);
		typ_put(&b, h, n);
	}
	return typ_done(&b);
}

// str.localeCompare(a, b): -1, 0 or 1 by comparing code units (not locale collation)
i64 typ_str_localeCompare (i64 arc, p64 arv) {
	i64 n, m;
	if (arc < 2 || !any_is_str(arv[0]) || !any_is_str(arv[1])) return IS_NIL;
	s32 a = typ_units(arv[0], &n);
	s32 b = typ_units(arv[1], &m);
	for (i64 i = 0; i < n && i < m; i++) {
		if (a[i] != b[i]) return any_to_dec(a[i] < b[i] ? -1 : 1, 0);
	}
	return any_to_dec(n < m ? -1 : n > m ? 1 : 0, 0);
}

// str.normalize(s, form = "NFC"): form must be NFC, NFD, NFKC or NFKD; s is returned unchanged
// (no Unicode decomposition tables yet, so non-ASCII text is not normalized)
i64 typ_str_normalize (i64 arc, p64 arv) {
	i64 n, fm;
	if (arc < 1 || !any_is_str(arv[0])) return IS_NIL;
	s32 h = typ_units(arv[0], &n);
	if (arc >= 2 && !any_is_nil(arv[1])) {
		if (!any_is_str(arv[1])) return IS_NIL;
		s32 f = typ_units(arv[1], &fm);
		if (!typ_is(f, fm, "NFC") && !typ_is(f, fm, "NFD") && !typ_is(f, fm, "NFKC") && !typ_is(f, fm, "NFKD")) return IS_NIL;
	}
	return mkstr(h, n);
}

// str.toString(s) and str.valueOf(s): s itself
i64 typ_str_toString (i64 arc, p64 arv) {
	if (arc < 1 || !any_is_str(arv[0])) return IS_NIL;
	return arv[0];
}

i64 typ_str_valueOf (i64 arc, p64 arv) { return typ_str_toString(arc, arv); }

// str.isWellFormed(s): true when no surrogate is unpaired
i64 typ_str_isWellFormed (i64 arc, p64 arv) {
	i64 n;
	if (arc < 1 || !any_is_str(arv[0])) return IS_NIL;
	s32 h = typ_units(arv[0], &n);
	for (i64 i = 0; i < n; i++) {
		if (h[i] >= 0xD800 && h[i] <= 0xDBFF) {
			if (i + 1 < n && h[i + 1] >= 0xDC00 && h[i + 1] <= 0xDFFF) {
				i++;
				continue;
			}
			return var_to_any(0);
		}
		if (h[i] >= 0xDC00 && h[i] <= 0xDFFF) return var_to_any(0);
	}
	return var_to_any(1);
}

// str.toWellFormed(s): replaces every unpaired surrogate with U+FFFD
i64 typ_str_toWellFormed (i64 arc, p64 arv) {
	i64 n;
	if (arc < 1 || !any_is_str(arv[0])) return IS_NIL;
	s32 h = typ_units(arv[0], &n);
	sbuf b = {0};
	for (i64 i = 0; i < n; i++) {
		if (h[i] >= 0xD800 && h[i] <= 0xDBFF) {
			if (i + 1 < n && h[i + 1] >= 0xDC00 && h[i + 1] <= 0xDFFF) {
				sb_push(&b, h[i]);
				sb_push(&b, h[i + 1]);
				i++;
			} else {
				sb_push(&b, 0xFFFD);
			}
		} else if (h[i] >= 0xDC00 && h[i] <= 0xDFFF) {
			sb_push(&b, 0xFFFD);
		} else {
			sb_push(&b, h[i]);
		}
	}
	return typ_done(&b);
}

// ---- number helpers: int, flt and dec are the number types. All operations follow DEC64 directly
// (56-bit signed coefficient in [-2^55, 2^55 - 1], 8-bit signed exponent in [-127, 127], nan = 0x80).
// There are no infinities; overflow produces nan (null). Rounding is half-away-from-zero.

// the static properties: DEC64's own limits
i64 typ_num_EPSILON (i64 arc, p64 arv) { (void)arc; (void)arv; return dec_pack(1, -16); }
i64 typ_num_MAX_SAFE_INTEGER (i64 arc, p64 arv) { (void)arc; (void)arv; return dec_pack(DEC_HI, 0); }
i64 typ_num_MIN_SAFE_INTEGER (i64 arc, p64 arv) { (void)arc; (void)arv; return dec_pack(DEC_LO, 0); }
i64 typ_num_MAX_VALUE (i64 arc, p64 arv) { (void)arc; (void)arv; return dec_pack(DEC_HI, 127); }
i64 typ_num_MIN_VALUE (i64 arc, p64 arv) { (void)arc; (void)arv; return dec_pack(1, -127); }
i64 typ_num_NaN (i64 arc, p64 arv) { (void)arc; (void)arv; return IS_NIL; }
i64 typ_num_POSITIVE_INFINITY (i64 arc, p64 arv) { (void)arc; (void)arv; return IS_NIL; }
i64 typ_num_NEGATIVE_INFINITY (i64 arc, p64 arv) { (void)arc; (void)arv; return IS_NIL; }

// Number.isNaN: only the nan value itself (null), so a string is not nan
i64 typ_num_isNaN (i64 arc, p64 arv) { return var_to_any(arc >= 1 && any_is_nil(arv[0])); }

// Number.isFinite: any DEC64 number (there are no infinities)
i64 typ_num_isFinite (i64 arc, p64 arv) { return var_to_any(arc >= 1 && !any_is_nan(arv[0])); }

static int typ_integer (i64 v) {
	if (any_is_nan(v)) return 0;
	__int128 c = dec_c(v);
	i64 e = dec_e(v);
	if (c == 0 || e >= 0) return 1;
	while (e < 0 && c % 10 == 0) { c /= 10; e++; }
	return e >= 0;
}

i64 typ_num_isInteger (i64 arc, p64 arv) { return var_to_any(arc >= 1 && typ_integer(arv[0])); }

// true when v is an exact integer in DEC64's 56-bit signed coefficient range [-2^55, 2^55 - 1]
i64 typ_num_isSafeInteger (i64 arc, p64 arv) {
	if (arc < 1 || any_is_nan(arv[0])) return var_to_any(0);
	__int128 c = dec_c(arv[0]);
	i64 e = dec_e(arv[0]);
	if (c == 0) return var_to_any(1);
	while (e < 0 && c % 10 == 0) { c /= 10; e++; }
	if (e < 0) return var_to_any(0);
	while (e > 0) {
		c *= 10;
		e--;
		if (c > DEC_HI || c < DEC_LO) return var_to_any(0);
	}
	return var_to_any(c >= DEC_LO && c <= DEC_HI);
}

// Number.parseFloat(s): parses the longest leading decimal number directly into DEC64
i64 typ_num_parseFloat (i64 arc, p64 arv) {
	if (arc < 1) return IS_NIL;
	if (!any_is_str(arv[0])) return any_is_nan(arv[0]) ? IS_NIL : arv[0];
	i64 n;
	s32 h = typ_units(arv[0], &n);
	i64 i = 0;
	while (i < n && typ_space(h[i])) i++;
	int neg = 0;
	if (i < n && (h[i] == '+' || h[i] == '-')) neg = h[i++] == '-';
	__int128 c = 0;
	i64 e = 0, digits = 0, sig = 0;
	int seen_dot = 0;
	while (i < n) {
		c32 ch = h[i];
		if (ch >= '0' && ch <= '9') {
			digits++;
			if (c != 0 || ch != '0') {
				if (sig < 20) {
					c = c * 10 + (ch - '0');
					sig++;
					if (seen_dot) e--;
				} else if (!seen_dot) {
					e++;
				}
			} else if (seen_dot) {
				// leading fractional zero before any significant digit
			}
			i++;
		} else if (ch == '.' && !seen_dot) {
			seen_dot = 1;
			i++;
		} else {
			break;
		}
	}
	if (digits == 0) return IS_NIL;
	if (i < n && (h[i] == 'e' || h[i] == 'E')) {
		i64 j = i + 1;
		int eneg = 0;
		if (j < n && (h[j] == '+' || h[j] == '-')) eneg = h[j++] == '-';
		i64 ev = 0, ed = 0;
		while (j < n && h[j] >= '0' && h[j] <= '9') {
			if (ev < 1000000) ev = ev * 10 + (h[j] - '0');
			ed++;
			j++;
		}
		if (ed > 0) e += eneg ? -ev : ev;
	}
	return dec_pack(neg ? -c : c, e);
}

static int typ_digit (c32 c) {
	if (c >= '0' && c <= '9') return c - '0';
	if (c >= 'a' && c <= 'z') return c - 'a' + 10;
	if (c >= 'A' && c <= 'Z') return c - 'A' + 10;
	return 99;
}

// Number.parseInt(s, radix = 0): parses directly into __int128 and packs to DEC64
i64 typ_num_parseInt (i64 arc, p64 arv) {
	if (arc < 1) return IS_NIL;
	if (!any_is_str(arv[0])) return any_is_nan(arv[0]) ? IS_NIL : dec_pack(dec_int(arv[0]), 0);
	i64 radix = 0;
	if (arc >= 2 && !any_is_nan(arv[1])) radix = dec_int(arv[1]);
	i64 n;
	s32 h = typ_units(arv[0], &n);
	i64 i = 0;
	while (i < n && typ_space(h[i])) i++;
	int neg = 0;
	if (i < n && (h[i] == '+' || h[i] == '-')) neg = h[i++] == '-';
	int hex = i + 1 < n && h[i] == '0' && (h[i + 1] == 'x' || h[i + 1] == 'X');
	if (radix == 0) radix = hex ? 16 : 10;
	if (radix == 16 && hex) i += 2;
	if (radix < 2 || radix > 36) return IS_NIL;
	__int128 v = 0;
	i64 count = 0;
	int overflow = 0;
	f64 fv = 0;
	for (; i < n; i++) {
		int d = typ_digit(h[i]);
		if (d >= radix) break;
		if (!overflow) {
			if (v > (DEC_HI / radix)) {
				overflow = 1;
				fv = (f64)v * (f64)radix + d;
			} else {
				v = v * radix + d;
			}
		} else {
			fv = fv * (f64)radix + d;
		}
		count++;
	}
	if (count == 0) return IS_NIL;
	if (overflow) return dbl_to_dec(neg ? -fv : fv);
	return dec_pack(neg ? -v : v, 0);
}

i64 typ_num_valueOf (i64 arc, p64 arv) {
	if (arc < 1 || any_is_nan(arv[0])) return IS_NIL;
	return arv[0];
}

// extracts the exact decimal digits of |v| into m (NUL-terminated) and sets *ex so |v| = m[0].m[1]... * 10^(*ex)
static int typ_dec_digits (i64 v, char *m, i64 *ex, int *neg) {
	__int128 c = dec_c(v);
	i64 e = dec_e(v);
	*neg = c < 0;
	if (c < 0) c = -c;
	if (c == 0) {
		m[0] = '0';
		m[1] = 0;
		*ex = 0;
		return 1;
	}
	char tmp[32];
	int len = 0;
	while (c > 0) {
		tmp[len++] = (char)('0' + (int)(c % 10));
		c /= 10;
	}
	for (int i = 0; i < len; i++) m[i] = tmp[len - 1 - i];
	m[len] = 0;
	*ex = e + len - 1;
	return len;
}

// rounds m (length len) to n significant digits (padding with '0' if needed); a tie rounds up
static void typ_round_sig (char *m, int len, i64 *ex, int n) {
	if (len <= n) {
		for (int i = len; i < n; i++) m[i] = '0';
		m[n] = 0;
		return;
	}
	if (m[n] >= '5') {
		int i = n, carry = 1;
		while (carry && i > 0) {
			i--;
			if (m[i] == '9') {
				m[i] = '0';
			} else {
				m[i]++;
				carry = 0;
			}
		}
		if (carry) {
			m[0] = '1';
			(*ex)++;
		}
	}
	m[n] = 0;
}

// formats n significant digits in m as exponential text
static i64 typ_exp_build (int neg, const char *m, i64 ex, int n) {
	sbuf b = {0};
	if (neg) sb_push(&b, '-');
	sb_push(&b, (c32)m[0]);
	if (n > 1) {
		sb_push(&b, '.');
		for (int i = 1; i < n; i++) sb_push(&b, (c32)m[i]);
	}
	sb_push(&b, 'e');
	sb_push(&b, ex < 0 ? '-' : '+');
	char eb[24];
	snprintf(eb, sizeof eb, "%lld", (long long)(ex < 0 ? -ex : ex));
	sb_ascii(&b, eb);
	return typ_done(&b);
}

i64 typ_num_toString (i64 arc, p64 arv);

i64 typ_num_toExponential (i64 arc, p64 arv) {
	if (arc < 1 || any_is_nan(arv[0])) return IS_NIL;
	char m[128];
	i64 ex = 0;
	int neg = 0;
	int len = typ_dec_digits(arv[0], m, &ex, &neg);
	if (arc < 2 || any_is_nil(arv[1])) {
		while (len > 1 && m[len - 1] == '0') len--;
		return typ_exp_build(neg, m, ex, len);
	}
	i64 digits = 0;
	if (!typ_index(arc, arv, 1, 0, &digits) || digits < 0 || digits > 100) return IS_NIL;
	typ_round_sig(m, len, &ex, (int)digits + 1);
	return typ_exp_build(neg, m, ex, (int)digits + 1);
}

// formats v in fixed-point with `digits` fractional places directly from DEC64
static void typ_dec_fixed (i64 v, int digits, sbuf *b) {
	char m[160];
	i64 ex = 0;
	int neg = 0;
	int len = typ_dec_digits(v, m, &ex, &neg);
	if (neg) sb_push(b, '-');
	i64 sig = ex + 1 + digits;
	if (sig <= 0) {
		int up = (sig == 0 && m[0] >= '5');
		if (digits == 0) {
			sb_push(b, up ? '1' : '0');
		} else {
			sb_ascii(b, "0.");
			for (int i = 0; i < digits - 1; i++) sb_push(b, '0');
			sb_push(b, up ? '1' : '0');
		}
		return;
	}
	typ_round_sig(m, len, &ex, (int)sig);
	// if rounding carried out of the leading digit, ex grew by 1, so we have sig + 1 digits total
	// Wait: typ_round_sig kept `sig` digits and bumped `ex`; re-compute integer digit count:
	i64 ilen = ex + 1;
	if (ilen <= 0) {
		sb_ascii(b, "0.");
		for (i64 i = 0; i < -ilen; i++) sb_push(b, '0');
		for (int i = 0; i < (int)sig; i++) sb_push(b, (c32)m[i]);
	} else {
		for (i64 i = 0; i < ilen; i++) sb_push(b, i < sig ? (c32)m[i] : '0');
		if (digits > 0) {
			sb_push(b, '.');
			for (int i = 0; i < digits; i++) {
				i64 idx = ilen + i;
				sb_push(b, idx < sig ? (c32)m[idx] : '0');
			}
		}
	}
}

i64 typ_num_toFixed (i64 arc, p64 arv) {
	if (arc < 1 || any_is_nan(arv[0])) return IS_NIL;
	i64 digits = 0;
	if (!typ_index(arc, arv, 1, 0, &digits) || digits < 0 || digits > 100) return IS_NIL;
	char m[32];
	i64 ex = 0;
	int neg = 0;
	int len = typ_dec_digits(arv[0], m, &ex, &neg);
	if (ex >= 21) {
		while (len > 1 && m[len - 1] == '0') len--;
		return typ_exp_build(neg, m, ex, len);
	}
	sbuf b = {0};
	typ_dec_fixed(arv[0], (int)digits, &b);
	return typ_done(&b);
}

i64 typ_num_toPrecision (i64 arc, p64 arv) {
	if (arc < 1 || any_is_nan(arv[0])) return IS_NIL;
	if (arc < 2 || any_is_nil(arv[1])) return typ_num_toString(1, arv);
	i64 p = 0;
	if (!typ_index(arc, arv, 1, 0, &p) || p < 1 || p > 100) return IS_NIL;
	char m[128];
	i64 ex = 0;
	int neg = 0;
	int len = typ_dec_digits(arv[0], m, &ex, &neg);
	typ_round_sig(m, len, &ex, (int)p);
	if (ex < -6 || ex >= p) return typ_exp_build(neg, m, ex, (int)p);
	sbuf b = {0};
	if (neg) sb_push(&b, '-');
	if (ex >= 0) {
		for (i64 i = 0; i <= ex; i++) sb_push(&b, (c32)m[i]);
		if (p > ex + 1) {
			sb_push(&b, '.');
			for (i64 i = ex + 1; i < p; i++) sb_push(&b, (c32)m[i]);
		}
	} else {
		sb_ascii(&b, "0.");
		for (i64 i = 0; i < -ex - 1; i++) sb_push(&b, '0');
		for (i64 i = 0; i < p; i++) sb_push(&b, (c32)m[i]);
	}
	return typ_done(&b);
}

// digits of a value in radix 2 to 36: the integer part exactly, the fraction up to 52 digits
static i64 typ_radix_text (f64 d, int radix) {
	static const char digits[] = "0123456789abcdefghijklmnopqrstuvwxyz";
	sbuf b = {0};
	if (d < 0) {
		sb_push(&b, '-');
		d = -d;
	}
	f64 ip = floor(d), fp = d - ip;
	char tmp[1200];
	int n = 0;
	do {
		f64 q = floor(ip / radix);
		int r = (int)(ip - q * radix);
		if (r < 0) r = 0;
		if (r >= radix) r = radix - 1;
		tmp[n++] = digits[r];
		ip = q;
	} while (ip >= 1);
	while (n > 0) sb_push(&b, (c32)tmp[--n]);
	if (fp > 0) {
		sb_push(&b, '.');
		for (int k = 0; k < 52 && fp > 0; k++) {
			fp *= radix;
			int r = (int)floor(fp);
			sb_push(&b, (c32)digits[r]);
			fp -= r;
		}
	}
	return typ_done(&b);
}

// the number as text in radix 10, or in another radix from 2 to 36
i64 typ_num_toString (i64 arc, p64 arv) {
	if (arc < 1 || any_is_nan(arv[0])) return IS_NIL;
	i64 radix = 10;
	if (arc >= 2 && !any_is_nil(arv[1])) {
		if (any_is_nan(arv[1])) return IS_NIL;
		radix = dec_int(arv[1]);
	}
	if (radix == 10) {
		sbuf b = {0};
		sb_num(&b, arv[0]);
		return typ_done(&b);
	}
	if (radix < 2 || radix > 36) return IS_NIL;
	return typ_radix_text(dec_to_dbl(arv[0]), (int)radix);
}

// en-US grouping with at most three fraction digits: 1234.5 is "1,234.5"
i64 typ_num_toLocaleString (i64 arc, p64 arv) {
	if (arc < 1 || any_is_nan(arv[0])) return IS_NIL;
	sbuf raw = {0};
	typ_dec_fixed(arv[0], 3, &raw);
	i64 start = (raw.len > 0 && raw.data[0] == '-') ? 1 : 0;
	i64 dot = raw.len;
	for (i64 i = start; i < raw.len; i++) {
		if (raw.data[i] == '.') { dot = i; break; }
	}
	i64 end = raw.len;
	if (dot < raw.len) {
		while (end > dot + 1 && raw.data[end - 1] == '0') end--;
		if (end == dot + 1) end = dot;
	}
	sbuf b = {0};
	if (start) sb_push(&b, '-');
	i64 ilen = dot - start;
	for (i64 i = 0; i < ilen; i++) {
		if (i && (ilen - i) % 3 == 0) sb_push(&b, ',');
		sb_push(&b, raw.data[start + i]);
	}
	for (i64 i = dot; i < end; i++) sb_push(&b, raw.data[i]);
	free(raw.data);
	return typ_done(&b);
}

#endif
