// Ally runtime interface. Every generated program includes this file (#include "runtime.h") and links
// runtime.o, built once from runtime.c. Numbers are dec64 (https://www.crockford.com/dec64.html). Other
// values are nan-boxed inside the dec64 nan, see the value layer below.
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
// a fast path the generated code should contain inline rather than call
#define hot static inline __attribute__((always_inline))
// char32_t for string constants. macOS does not ship <uchar.h>, so the type is declared here.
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
// try/throw skips the signal mask. setjmp and longjmp restore it, which dominates the cost on macOS.
#define ally_setjmp(buf) _setjmp(buf)
#define ally_longjmp(buf, val) _longjmp(buf, val)
typedef i64 (*x64)(i64, p64, p64);

// tcc, which ally --tcc builds with, has no overflow builtins; these are the ones generated code uses
#ifdef __TINYC__
static inline int tcc_add_overflow (i64 a, i64 b, i64 *r) {
	*r = (i64)((u64)a + (u64)b);
	return ((a ^ *r) & (b ^ *r)) < 0;
}
static inline int tcc_sub_overflow (i64 a, i64 b, i64 *r) {
	*r = (i64)((u64)a - (u64)b);
	return ((a ^ b) & (a ^ *r)) < 0;
}
static inline int tcc_mul_overflow (i64 a, i64 b, i64 *r) {
	*r = (i64)((u64)a * (u64)b);
	if (a == 0 || b == 0) return 0;
	if ((a == -1 && b == INT64_MIN) || (b == -1 && a == INT64_MIN)) return 1;
	return *r / b != a;
}
#define __builtin_add_overflow(a, b, r) tcc_add_overflow(a, b, r)
#define __builtin_sub_overflow(a, b, r) tcc_sub_overflow(a, b, r)
#define __builtin_mul_overflow(a, b, r) tcc_mul_overflow(a, b, r)
#endif

// registers shared with generated code
extern i64 rax, rbx, rcx, rdx, rsi, rdi;
extern p64 pax, pbx, pcx, pdx;
extern p64 rsp, rdp;
extern i08 eax, ebx, ecx, edx;
extern i64 nop;
extern i64 rip;
extern j64 *ally_jmp;
extern i64 ally_err;
extern int _argc;
extern char **_argv;

// frame and stack
extern i64 arc;
extern p64 arv, art, ars, are, ars_end;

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
#define IS_FLT 0x0000000000000680LL // 64-bit IEEE-754 float (boxed double)

// create
#define any_to_nan(a,b) ((((i64)(b))<<12)|((i64)(a)))
#define nil_to_any(a) (any_to_nan(IS_NIL,a))
#define var_to_any(a) (any_to_nan(IS_VAR,a))
#define fun_to_any(a) (any_to_nan(IS_FUN,a))
#define str_to_any(a) (any_to_nan(IS_STR,a))
#define mem_to_any(a) (any_to_nan(IS_MEM,a))
#define sub_to_any(a) (any_to_nan(IS_SUB,a))
#define chr_to_any(a) (str_to_any(-((i64)(a))))
#define cof_to_dec(a) ((i64)((u64)(i64)(a)<<8))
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
#define any_is_flt(a) (any_is_nan(a)&&any_to_tag(a,i64)==IS_FLT)
#define any_is_obj(a) (any_is_nan(a)&&(any_to_tag(a,i64)==IS_MEM||any_to_tag(a,i64)==IS_SUB))
int any_is_gen (i64 v);
#define PROMISE_MARK 0x006573696d6f7250LL
#define any_is_promise(v) (any_is_sub(v)&&fun_to_get(any_to_val(v,p64),i64)==PROMISE_MARK)
#define any_is_chr(a) (any_is_str(a)&&any_to_val(a,i64)<0)
#define any_is_int(a) (any_to_exo(a)>=0)
#define flt_to_val(a) (*(f64*)any_to_val(a,p64))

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

// heap: bump allocation from 64 MB chunks, with a dedicated chunk for any block too large to share one,
// and a conservative mark-sweep collector that turns unreachable blocks back into room to bump through
// (runtime.c). Every block starts zeroed, header included: one taken below heap_dirty, where freed blocks
// were, is zeroed as it is made. Each block is preceded by a 16-byte header: [0] its usable size in bytes
// and [1] how many of those bytes a string buffer has handed out, so appends can extend it in place. Each
// block also sets its bit in the chunk's bitmap of block starts (heap_bits, from heap_base)
#define ALLY_CHUNK_BYTES (64LL << 20)
extern p08 heap_top, heap_end, heap_base, heap_dirty;
extern u64 *heap_bits;
p08 heap_alloc_slow (i64 need);

static inline p64 new_to_get (i64 count, i64 size) {
	i64 bytes = count * size;
	if (bytes < 32) bytes = 32;
	bytes = (bytes + 15) & ~15LL;
	i64 need = bytes + 16;
	p08 at;
	if (__builtin_expect(heap_end - heap_top >= need && need <= ALLY_CHUNK_BYTES / 4, 1)) {
		at = heap_top;
		heap_top += need;
		u64 i = (u64)(at + 16 - heap_base) >> 4;
		heap_bits[i >> 6] |= 1ULL << (i & 63);
	} else {
		at = heap_alloc_slow(need);
	}
	if (__builtin_expect(at < heap_dirty, 0)) memset(at, 0, (size_t)need);
	p64 block = (p64)(at + 16);
	block[-2] = bytes;
	return block;
}

// an object of n entries with its memory, taken with one bump as two blocks; its entries are all
// written as it is built, so only the words they leave are zeroed
static inline p64 sub_lit_new (i64 n, p64 *mem) {
	i64 bytes = n < 2 ? 32 : n * 16;
	i64 need = 48 + 16 + bytes;
	p64 obj, m;
	if (__builtin_expect(heap_end - heap_top >= need && need <= ALLY_CHUNK_BYTES / 4, 1)) {
		p08 at = heap_top;
		heap_top += need;
		u64 i = (u64)(at + 16 - heap_base) >> 4;
		heap_bits[i >> 6] |= 1ULL << (i & 63);
		i += 3;
		heap_bits[i >> 6] |= 1ULL << (i & 63);
		obj = (p64)(at + 16);
		m = (p64)(at + 64);
		obj[-2] = 32;
		obj[-1] = 0;
		fun_to_set(obj, 0);
		m[-2] = bytes;
		m[-1] = 0;
		if (n < 2) m[0] = m[1] = m[2] = m[3] = 0;
	} else {
		obj = new_to_get(0, 8);
		m = new_to_get(n * 2, 8);
	}
	mem_to_set(obj, m);
	len_to_set(obj, n);
	*mem = m;
	return obj;
}

// An object's memory block of S bytes holds its values in [0, S/16) and its keys from S/16, so entry i
// is value mem[i] with key sub_keys(mem)[i], and a key is appended without moving the others
#define sub_cap(o) (mem_to_get(o, p64) ? mem_to_get(o, p64)[-2] / 16 : 0)

// An object field can hold a raw f64 in place of a value, so writing a flt to it allocates nothing. Its
// key is then kept with the tag IS_FKY (a string key's IS_STR with bit 10 flipped): a site comparing
// keys misses and takes the wide path, which boxes the value. Bit 0 of mem[-1] marks an object whose
// fields are also addressed by position (a frame, or a literal with inner functions); it never holds one
#define IS_FKY 0x0000000000000780LL
#define key_is_flt(k) (((k)&0xFFF)==IS_FKY)
#define key_to_flt(k) ((k)^0x400)
#define key_raw(k) (key_is_flt(k)?key_to_flt(k):(k))
#define sub_closed(mem) ((mem)[-1]&1)
#define sub_close(o) do { p64 m_ = mem_to_get(o, p64); if (m_) m_[-1] |= 1; } while (0)

// An array can hold every element raw, as an f64 or as the coefficient of an integer with exponent 0, so
// flt reads and writes and a fast loop's int elements are plain loads and stores. It then shows length 0
// to everything else, so the generic element paths miss and take the wide path, and keeps its real
// length in header word 0 (unused by arrays) as len << 2 | 1 for f64s and len << 2 | 3 for integers. A
// flt write to an empty array or a fast loop over one makes it raw; any other use turns it back into an
// array of values first (arr_plain)
#define arr_is_raw(obj) (((p64)(obj))[0] & 1)
#define arr_is_f64(obj) ((((p64)(obj))[0] & 3) == 1)
#define arr_is_int(obj) ((((p64)(obj))[0] & 3) == 3)
#define arr_raw_len(obj) (((p64)(obj))[0] >> 2)
void arr_plain (p64 obj);
p64 any_to_plain (i64 v);

// fast paths the generated code contains inline; their slow paths live in runtime.c
i64 num_add_wide (i64 a, i64 b, i64 sign);
i64 num_cmp_wide (i64 a, i64 b);
i64 num_pack64_slow (i64 c, i64 e);

#define DEC_COF_MAX 36028797018963967LL
#define DEC_COF_MIN (-36028797018963968LL)

static const i64 dec_ten[19] = {
	1LL, 10LL, 100LL, 1000LL, 10000LL, 100000LL, 1000000LL, 10000000LL, 100000000LL,
	1000000000LL, 10000000000LL, 100000000000LL, 1000000000000LL, 10000000000000LL,
	100000000000000LL, 1000000000000000LL, 10000000000000000LL, 100000000000000000LL,
	1000000000000000000LL
};

// pack a 64-bit coefficient, leaving trailing zeros in place when the value already fits.
// tcc and the runtime keep the rounding call; generated cc builds contain it inline, below.
#if defined(__TINYC__) || defined(ALLY_RUNTIME)
static inline i64 num_pack64 (i64 c, i64 e) {
	if (!c) return 0;
	if (c >= DEC_COF_MIN && c <= DEC_COF_MAX && e >= -127 && e <= 127)
		return cof_to_dec(c) | exp_to_dec(e);
	return num_pack64_slow(c, e);
}
#endif

// 128-bit pack and mixed-exponent arithmetic, inlined into generated loops. tcc has no __int128, so
// those builds keep the out-of-line copies in runtime.c.
#ifndef __TINYC__
extern const __int128 dec_p10_table[39];
extern __int128 dec_round_at[2][20];
extern unsigned __int128 dec_recip[20];
extern int dec_recip_shift[20];
i64 dec_pack_slow (__int128 c, i64 e);

static inline __attribute__((always_inline)) i64 dec_digits128 (__int128 m) {
	unsigned __int128 u = (unsigned __int128)m;
	u64 hi = (u64)(u >> 64), lo = (u64)u;
	i64 bits = hi ? 128 - __builtin_clzll(hi) : lo ? 64 - __builtin_clzll(lo) : 1;
	i64 d = (((bits - 1) * 1233) >> 12) + 1;
	return d < 39 && m >= dec_p10_table[d] ? d + 1 : d;
}

static inline __attribute__((always_inline)) u64 dec_recip_div (unsigned __int128 m, i64 k, u64 *rem) {
	u64 m0 = (u64)m, m1 = (u64)(m >> 64), r0 = (u64)dec_recip[k], r1 = (u64)(dec_recip[k] >> 64);
	unsigned __int128 t = (unsigned __int128)m0 * r0;
	t = (unsigned __int128)m0 * r1 + (u64)(t >> 64);
	u64 a1 = (u64)t, a2 = (u64)(t >> 64);
	t = (unsigned __int128)m1 * r0 + a1;
	t = (unsigned __int128)m1 * r1 + a2 + (u64)(t >> 64);
	u64 q = (u64)(t >> (dec_recip_shift[k] - 128));
	*rem = (u64)(m - (unsigned __int128)q * (u64)dec_p10_table[k]);
	return q;
}

static inline __attribute__((always_inline)) i64 dec_round128 (__int128 m, i64 *exponent, int neg) {
	i64 k = dec_digits128(m) - 17;
	if (k < 0) k = 0;
	if (k > 18) return 0;
	k += m >= dec_round_at[neg][k];
	if (k == 0) return 0;
	i64 e = *exponent + k;
	if (e > 127) return 0;
	unsigned __int128 u = (unsigned __int128)m;
	u64 r, p = (u64)dec_p10_table[k];
	u64 s = dec_recip_div(u, k, &r);
	s += r >= p - r;
	*exponent = e;
	return (i64)s;
}

static inline __attribute__((always_inline)) i64 num_pack128 (__int128 c, i64 e) {
	if (c == 0) return 0;
	if (c <= 9223372036854775807LL && c >= (-9223372036854775807LL - 1)) {
		i64 s = (i64)c;
		if (s >= DEC_COF_MIN && s <= DEC_COF_MAX && e >= -127 && e <= 127) return cof_to_dec(s) | exp_to_dec(e);
	}
	if (e >= -127) {
		int neg = c < 0;
		i64 v = dec_round128(neg ? -c : c, &e, neg);
		if (v) return cof_to_dec(neg ? -v : v) | exp_to_dec(e);
	}
	return dec_pack_slow(c, e);
}

#ifndef ALLY_RUNTIME
// a 64-bit product that left 56 bits still rounds here; the call is only for an exponent this path cannot store
static inline __attribute__((always_inline)) i64 num_pack64 (i64 c, i64 e) {
	if (!c) return 0;
	if (c >= DEC_COF_MIN && c <= DEC_COF_MAX && e >= -127 && e <= 127)
		return cof_to_dec(c) | exp_to_dec(e);
	if (e >= -127) {
		int neg = c < 0;
		i64 v = dec_round128(neg ? -(__int128)c : (__int128)c, &e, neg);
		if (v) return cof_to_dec(neg ? -v : v) | exp_to_dec(e);
	}
	return num_pack64_slow(c, e);
}
#endif

// (u1 * 2^64 + u0) / v for u1 < v, so the quotient fits 64 bits
static inline __attribute__((always_inline)) u64 dec_divlu (u64 u1, u64 u0, u64 v, u64 *rem) {
	const u64 b = 1ULL << 32;
	int s = __builtin_clzll(v);
	v <<= s;
	u64 vn1 = v >> 32, vn0 = v & 0xFFFFFFFF;
	u64 un32 = s ? (u1 << s) | (u0 >> (64 - s)) : u1;
	u64 un10 = u0 << s;
	u64 un1 = un10 >> 32, un0 = un10 & 0xFFFFFFFF;
	u64 q1 = un32 / vn1, rhat = un32 - q1 * vn1;
	while (q1 >= b || q1 * vn0 > b * rhat + un1) {
		q1--;
		rhat += vn1;
		if (rhat >= b) break;
	}
	u64 un21 = un32 * b + un1 - q1 * v;
	u64 q0 = un21 / vn1;
	rhat = un21 - q0 * vn1;
	while (q0 >= b || q0 * vn0 > b * rhat + un0) {
		q0--;
		rhat += vn1;
		if (rhat >= b) break;
	}
	*rem = (un21 * b + un0 - q0 * v) >> s;
	return q1 * b + q0;
}
#endif
int str_order (i64 a, i64 b);
i64 any_to_seq (i64 a, i64 b);
f64 dec_to_f64 (i64 v);
i64 f64_to_dec (f64 v);
int flt_order (i64 a, i64 b);

// bitcast between f64 and i64 for unboxed flt slots in frame arrays
hot i64 f64_to_bits (f64 v) { i64 u; memcpy(&u, &v, 8); return u; }
hot f64 bits_to_f64 (i64 u) { f64 v; memcpy(&v, &u, 8); return v; }

// box/unbox 64-bit IEEE-754 floats
hot i64 flt_to_any (f64 v) {
	p64 p = new_to_get(1, sizeof(f64));
	*(f64*)p = v;
	return any_to_nan(IS_FLT, p);
}

// An int is a 64-bit integer, held raw in typed slots. It boxes to an exact dec64 integer while it fits
// the 56-bit coefficient, otherwise to the nearest dec64. Anything else converts to it by truncation
// toward zero, saturating at the i64 range; values that are not numbers convert to 0
i64 int_to_any_wide (i64 v);
i64 any_to_int_wide (i64 v);
i64 int_div_zero (void);
hot i64 int_to_any (i64 v) {
	if (__builtin_expect(v == (i64)((u64)v << 8) >> 8, 1)) return cof_to_dec(v);
	return int_to_any_wide(v);
}
hot i64 any_to_int (i64 v) {
	if (__builtin_expect(any_to_exo(v) == 0, 1)) return get_to_cof(v);
	if (!any_is_nan(v)) {
		i64 e = any_to_exo(v), c = get_to_cof(v), r;
		// a trailing zero leaves a whole number at a negative exponent, as in 10 * 0.1
		if (e < 0 && e >= -18) return c / dec_ten[-e];
		if (e > 0 && e <= 18 && !__builtin_mul_overflow(c, dec_ten[e], &r)) return r;
	}
	return any_to_int_wide(v);
}
hot i64 f64_to_int (f64 x) {
	if (__builtin_expect(x >= -9223372036854775808.0 && x < 9223372036854775808.0, 1)) return (i64)x;
	return isnan(x) ? 0 : x > 0 ? INT64_MAX : INT64_MIN;
}
// C division and remainder, where INT64_MIN / -1 wraps and a zero divisor throws
hot i64 int_div (i64 a, i64 b) {
	if (__builtin_expect(b == 0 || b == -1, 0)) return b ? (i64)(0 - (u64)a) : int_div_zero();
	return a / b;
}
hot i64 int_mod (i64 a, i64 b) {
	if (__builtin_expect(b == 0 || b == -1, 0)) return b ? 0 : int_div_zero();
	return a % b;
}

#if !defined(__TINYC__) && !defined(ALLY_RUNTIME)
#define ally_math_sqrt(v) ally_math_sqrt_inline(v)
#else
i64 ally_math_sqrt (i64 v);
#endif

#ifndef __TINYC__
// square root rounded once into DEC64: scale the coefficient to 36 or 37 digits with an even exponent,
// take the integer root, append a sticky digit when the root is inexact, then round that once.
// Generated cc builds contain this body. tcc has no __int128, so those builds call the runtime copy.
hot i64 ally_sqrt_pack (unsigned __int128 m, i64 e) {
	unsigned __int128 top = 10000000000000000000ULL;
	u64 q, rem;
	int k;
	if (m < top) {
		u64 v = (u64)m;
		if (m >= (unsigned __int128)dec_round_at[0][2]) {
			k = 3;
			q = v / 1000;
			rem = v - q * 1000;
			q += rem >= 1000 - rem;
		} else {
			k = 2;
			q = v / 100;
			rem = v - q * 100;
			q += rem >= 100 - rem;
		}
	} else if (m >= (unsigned __int128)dec_round_at[0][3]) {
		k = 4;
		q = dec_recip_div(m, 4, &rem);
		q += rem >= 10000 - rem;
	} else {
		k = 3;
		q = dec_recip_div(m, 3, &rem);
		q += rem >= 1000 - rem;
	}
	e += k;
	if (e > 127 || e < -127 || q == 0 || q > (u64)DEC_COF_MAX) return num_pack128((__int128)m, e - k);
	return cof_to_dec((i64)q) | exp_to_dec(e);
}

hot i64 ally_sqrt_dec (i64 v) {
	i64 c = get_to_cof(v), e = any_to_exo(v);
	if (c < 0) return IS_NIL;
	if (c == 0) return 0;
	unsigned __int128 n = (unsigned __int128)c;
	unsigned __int128 low = (unsigned __int128)10000000000000000000ULL * 10000000000000000ULL;
	i64 bits = 64 - __builtin_clzll((u64)c);
	i64 digits = (((bits - 1) * 1233) >> 12) + 1;
	if (digits < 20 && (u64)c >= (u64)dec_p10_table[digits]) digits++;
	if (digits < 36) { n *= (unsigned __int128)dec_p10_table[36 - digits]; e -= 36 - digits; }
	while (n < low) { n *= 10; e--; }
	if (e & 1) { n *= 10; e--; }
	u64 rem;
	u64 r0 = (u64)sqrt((f64)(u64)(n >> 64) * 18446744073709551616.0 + (f64)(u64)n);
	unsigned __int128 r = ((unsigned __int128)r0 + dec_divlu((u64)(n >> 64), (u64)n, r0, &rem)) / 2;
	while (r * r > n) r--;
	while ((r + 1) * (r + 1) <= n) r++;
	unsigned __int128 sticky = r * 10 + (r * r != n);
	i64 root_e = e / 2 - 1;
	if (sticky >= 1000000000000000000ULL && sticky < (unsigned __int128)10000000000000000000ULL * 10)
		return ally_sqrt_pack(sticky, root_e);
	return num_pack128((__int128)sticky, root_e);
}

hot i64 ally_math_sqrt_inline (i64 v) {
	if (any_is_flt(v)) return flt_to_any(sqrt(flt_to_val(v)));
	if (any_is_nan(v)) return IS_NIL;
	return ally_sqrt_dec(v);
}
#endif

hot f64 any_to_f64 (i64 v) {
	if (any_is_flt(v)) return flt_to_val(v);
	if (any_to_exo(v) == 0) return (f64)get_to_cof(v);
	if (!any_is_nan(v)) return dec_to_f64(v);
	return NAN;
}
// any_to_f64(int_to_any(v)) without the box
hot f64 int_to_f64 (i64 v) {
	if (__builtin_expect(v == (i64)((u64)v << 8) >> 8, 1)) return (f64)v;
	return any_to_f64(int_to_any_wide(v));
}

i64 num_add_mixed (i64 a, i64 b, i64 sign);
i64 num_cmp_mixed (i64 a, i64 b);

#ifndef __TINYC__
// exponents more than 17 apart: align exactly through a gap of 20, otherwise keep 20 extra digits and a sticky digit
hot i64 num_add_far (i64 a, i64 b, i64 sign) {
	i64 ea = (i08)a, eb = (i08)b;
	i64 x = a >> 8, y = b >> 8;
	if (sign < 0) y = -y;
	i64 gap = ea > eb ? ea - eb : eb - ea;
	if (gap <= 20) {
		__int128 xa = x, yb = y;
		i64 e;
		if (ea > eb) { xa *= dec_p10_table[gap]; e = eb; }
		else { yb *= dec_p10_table[gap]; e = ea; }
		return num_pack128(xa + yb, e);
	}
	__int128 big = x, small = y;
	i64 ebig = ea, es = eb;
	if (es > ebig) {
		__int128 t = big; big = small; small = t;
		i64 u = ebig; ebig = es; es = u;
	}
	i64 s = ebig - 20 - es;
	i64 sm = (i64)small;
	__int128 hi = big * dec_p10_table[20];
	__int128 lo = s > 17 ? 0 : sm / (i64)dec_p10_table[s];
	int cut = s > 17 ? sm != 0 : sm % (i64)dec_p10_table[s] != 0;
	__int128 sum = (hi + lo) * 10 + (cut ? (small < 0 ? -5 : 5) : 0);
	return num_pack128(sum, ebig - 21);
}
#endif

// equal exponents, the usual case for integers, add the coefficients in place: the exponent byte is
// masked off, so the i64 sum overflows exactly when the coefficient leaves 56 bits
hot i64 num_add (i64 a, i64 b, i64 sign) {
	if (__builtin_expect(((a ^ b) & 0xFF) == 0, 1)) {
		i64 r;
		int over = sign > 0 ? __builtin_add_overflow(a & ~0xFFLL, b & ~0xFFLL, &r)
			: __builtin_sub_overflow(a & ~0xFFLL, b & ~0xFFLL, &r);
		if (__builtin_expect(!over, 1)) return r ? r | (a & 0xFF) : 0;
	}
#ifndef __TINYC__
	i64 ea = (i08)a, eb = (i08)b;
	if (ea != -128 && eb != -128) {
		i64 x = a >> 8, y = b >> 8;
		if (sign < 0) y = -y;
		if (x == 0) return sign < 0 ? num_pack128(- (b >> 8), eb) : b;
		if (y == 0) return a;
		if (ea > eb) {
			i64 gap = ea - eb;
			if (gap <= 17) return num_pack128((__int128)x * dec_ten[gap] + y, eb);
		} else {
			i64 gap = eb - ea;
			if (gap <= 17) return num_pack128((__int128)y * dec_ten[gap] + x, ea);
		}
		return num_add_far(a, b, sign);
	}
#endif
	return num_add_mixed(a, b, sign);
}

// equal exponents compare as plain integers, since the exponent byte is the same
hot i64 num_cmp (i64 a, i64 b) {
	if (__builtin_expect(((a ^ b) & 0xFF) == 0, 1)) return a < b ? -1 : a > b;
#ifndef __TINYC__
	i64 ea = (i08)a, eb = (i08)b;
	if (ea != -128 && eb != -128) {
		i64 x = a >> 8, y = b >> 8, scaled;
		if (x == 0) return y < 0 ? 1 : y > 0 ? -1 : 0;
		if (y == 0) return x < 0 ? -1 : 1;
		if (ea > eb) {
			i64 gap = ea - eb;
			if (gap >= 17) return x < 0 ? -1 : 1;
			if (!__builtin_mul_overflow(x, dec_ten[gap], &scaled)) return scaled < y ? -1 : scaled > y;
			__int128 wide = (__int128)x * dec_ten[gap];
			return wide < y ? -1 : wide > y;
		} else {
			i64 gap = eb - ea;
			if (gap >= 17) return y < 0 ? 1 : -1;
			if (!__builtin_mul_overflow(y, dec_ten[gap], &scaled)) return x < scaled ? -1 : x > scaled;
			__int128 wide = (__int128)y * dec_ten[gap];
			return x < wide ? -1 : x > wide;
		}
	}
#endif
	return num_cmp_mixed(a, b);
}

hot int val_order (i64 a, i64 b) {
	if (!any_is_nan(a) && !any_is_nan(b)) return (int)num_cmp(a, b);
	if (any_is_flt(a) || any_is_flt(b)) return flt_order(a, b);
	return str_order(a, b);
}

// truthiness: null and false are falsy, zero is falsy, everything else is truthy
hot i64 any_truthy (i64 v) {
	if (any_is_nan(v)) {
		switch (any_to_tag(v, i64)) {
			case IS_NIL: return 0;
			case IS_VAR: return any_to_val(v, i64) != 0;
			case IS_FLT: { f64 x = flt_to_val(v); return x != 0.0 && !isnan(x); }
			default: return 1;
		}
	}
	return get_to_cof(v) != 0;
}

// operators: numbers
hot i64 any_to_add (i64 a, i64 b) {
	if (__builtin_expect(any_is_nan(a) || any_is_nan(b), 0)) {
		if (any_is_str(a) || any_is_str(b)) return any_to_seq(a, b);
		if ((any_is_flt(a) || !any_is_nan(a)) && (any_is_flt(b) || !any_is_nan(b)))
			return flt_to_any(any_to_f64(a) + any_to_f64(b));
		return IS_NIL;
	}
	return num_add(a, b, 1);
}

hot i64 any_to_sub (i64 a, i64 b) {
	if (__builtin_expect(any_is_nan(a) || any_is_nan(b), 0)) {
		if ((any_is_flt(a) || !any_is_nan(a)) && (any_is_flt(b) || !any_is_nan(b)))
			return flt_to_any(any_to_f64(a) - any_to_f64(b));
		return IS_NIL;
	}
	return num_add(a, b, -1);
}

// comparisons return booleans
hot i64 any_to_ltn (i64 a, i64 b) { return var_to_any(val_order(a, b) < 0); }
hot i64 any_to_gtn (i64 a, i64 b) { return var_to_any(val_order(a, b) > 0); }
hot i64 any_to_lte (i64 a, i64 b) { return var_to_any(val_order(a, b) <= 0); }
hot i64 any_to_gte (i64 a, i64 b) { return var_to_any(val_order(a, b) >= 0); }

int str_eq (i64 a, i64 b);
p64 any_to_box (i64 v, i64 kind);
i64 any_to_mul_wide (i64 a, i64 b);
i64 any_to_div_wide (i64 a, i64 b);
// generated cc builds contain this inline. runtime.c and tcc builds call the copy exported from the runtime:
// tcc has no __int128, and runtime.c is compiled by cc, so the inline body is not the linked symbol.
#if !defined(__TINYC__) && !defined(ALLY_RUNTIME)
hot i64 num_div_finish (u64 q, i64 e, int neg) {
	__int128 c = neg ? -(__int128)q : (__int128)q;
	if (q <= (u64)DEC_COF_MAX && e >= -127 && e <= 127) return cof_to_dec((i64)c) | exp_to_dec(e);
	if (e >= -127) {
		i64 v = dec_round128((__int128)q, &e, neg);
		if (v) return cof_to_dec(neg ? -v : v) | exp_to_dec(e);
	}
	return dec_pack_slow(c, e);
}
#else
i64 num_div_finish (u64 q, i64 e, int neg);
#endif
i64 num_div_slow (i64 a, i64 b);
i64 any_to_mod_wide (i64 a, i64 b);
i64 any_to_key_wide (i64 key, i64 container, p64 *slot, p64 obj, i64 *pos, i64 hint, i64 writable);
i64 any_to_idx_wide (i64 index, i64 container, p64 *slot, p64 writable);

// equality: numbers by value, strings by content, everything else by identity
hot int val_eq (i64 a, i64 b) {
	if (a == b) return 1;
	int na = any_is_nan(a), nb = any_is_nan(b);
	if (na || nb) {
		if ((any_is_flt(a) || !na) && (any_is_flt(b) || !nb)) return any_to_f64(a) == any_to_f64(b);
		return na && nb && any_is_str(a) && any_is_str(b) && str_eq(a, b);
	}
	return num_cmp(a, b) == 0;
}

hot i64 any_to_cmp (i64 a, i64 b) { return var_to_any(val_eq(a, b)); }
hot i64 any_to_ump (i64 a, i64 b) { return var_to_any(!val_eq(a, b)); }

// integers (exponent 0) multiply, divide exactly and take remainders on the coefficients directly. With
// b's exponent byte zero, a's coefficient times b is the product shifted into place, and it overflows
// i64 exactly when the product leaves 56 bits. Other products that still fit i64 pack in place.
hot i64 any_to_mul (i64 a, i64 b) {
	i64 r;
	if (((a | b) & 0xFF) == 0 && !__builtin_mul_overflow(a >> 8, b, &r)) return r;
	if (!any_is_nan(a) && !any_is_nan(b)) {
		i64 ca = a >> 8, cb = b >> 8;
		if (cb == 1) return num_pack64(ca, (i64)(i08)a + (i64)(i08)b);
		if (cb == -1) return num_pack64(-ca, (i64)(i08)a + (i64)(i08)b);
		if (ca == 1) return num_pack64(cb, (i64)(i08)a + (i64)(i08)b);
		if (ca == -1) return num_pack64(-cb, (i64)(i08)a + (i64)(i08)b);
	}
	if (!any_is_nan(a) && !any_is_nan(b)
		&& !__builtin_mul_overflow(a >> 8, b >> 8, &r))
		return num_pack64(r, (i64)(i08)a + (i08)b);
#ifndef __TINYC__
	if (!any_is_nan(a) && !any_is_nan(b))
		return num_pack128((__int128)(a >> 8) * (b >> 8), (i64)(i08)a + (i08)b);
#endif
	return any_to_mul_wide(a, b);
}

static inline i64 dec_udigits64 (u64 m) {
	i64 bits = m ? 64 - __builtin_clzll(m) : 1;
	i64 d = (((bits - 1) * 1233) >> 12) + 1;
	return d < 19 && m >= (u64)dec_ten[d] ? d + 1 : d;
}

// scale into 64 bits and divide there; a 128-bit dividend covers the rest that still fits
hot i64 num_div_fast (i64 a, i64 b) {
	if (any_is_nan(a) || any_is_nan(b)) return any_to_div_wide(a, b);
	i64 xa = a >> 8, xb = b >> 8;
	if (xb == 0) return IS_NIL;
	if (xa == 0) return 0;
	int neg = (xa < 0) != (xb < 0);
	u64 ca = xa < 0 ? 0 - (u64)xa : (u64)xa;
	u64 cb = xb < 0 ? 0 - (u64)xb : (u64)xb;
	i64 s = dec_udigits64(cb) + 18 - dec_udigits64(ca);
	i64 e = (i64)(i08)a - (i64)(i08)b - s;
	if (s >= 1 && s <= 18) {
		u64 p = (u64)dec_ten[s];
		if (ca <= ~(u64)0 / p) return num_div_finish((ca * p) / cb, e, neg);
	}
#ifndef __TINYC__
	if (s >= 1 && s <= 38) {
		unsigned __int128 n = (unsigned __int128)ca * (unsigned __int128)dec_p10_table[s];
		u64 q, r;
		if ((u64)(n >> 64) == 0) q = (u64)n / cb;
		else if ((u64)(n >> 64) < cb) q = dec_divlu((u64)(n >> 64), (u64)n, cb, &r);
		else return num_div_slow(a, b);
		if (q <= (u64)DEC_COF_MAX && e >= -127 && e <= 127) {
			i64 c = neg ? -(i64)q : (i64)q;
			return cof_to_dec(c) | exp_to_dec(e);
		}
		if (e >= -127) {
			i64 v = dec_round128(q, &e, neg);
			if (v) return cof_to_dec(neg ? -v : v) | exp_to_dec(e);
		}
		return dec_pack_slow(neg ? -(__int128)q : (__int128)q, e);
	}
#endif
	return num_div_slow(a, b);
}

hot i64 any_to_div (i64 a, i64 b) {
	if (((a | b) & 0xFF) == 0 && b != 0) {
		i64 x = a >> 8, y = b >> 8;
		if (y != -1 && x % y == 0) return cof_to_dec(x / y);
	}
	return num_div_fast(a, b);
}

hot i64 any_to_mod (i64 a, i64 b) {
	if (((a | b) & 0xFF) == 0 && b != 0) return cof_to_dec((a >> 8) % (b >> 8));
	return any_to_mod_wide(a, b);
}

// the object behind a value: functions, arrays, objects and strings are one already, other values are boxed
hot p64 any_to_obj (i64 v, i64 writable) {
	(void)writable;
	if (any_is_nan(v)) {
		i64 tag = any_to_tag(v, i64), val = any_to_val(v, i64);
		if (tag == IS_MEM && arr_is_raw((p64)val)) arr_plain((p64)val);
		if (tag == IS_FUN || tag == IS_MEM || tag == IS_SUB || (tag == IS_STR && val >= 0)) return (p64)val;
		return any_to_box(v, tag);
	}
	return any_to_box(v, IS_NIL);
}

// a property site passes the position its key was found at last time, read from *pos, so a hit (the same
// key object there) leaves *pos as it is
hot i64 any_to_key (i64 key, i64 container, p64 *slot, p64 obj, i64 *pos, i64 hint, i64 writable) {
	if (obj && hint >= 0 && hint < len_to_get(obj, i64)) {
		p64 mem = mem_to_get(obj, p64);
		if (mem[mem[-2] / 16 + hint] == key) {
			*slot = &mem[hint];
			return mem[hint];
		}
	}
	return any_to_key_wide(key, container, slot, obj, pos, hint, writable);
}

// a named call keeps the function it resolved last time; the receiver still holds it at that slot
hot int call_kept (i64 recv, i64 fun, i64 pos) {
	if (!fun || pos < 0 || !any_is_sub(recv)) return 0;
	p64 obj = any_to_val(recv, p64);
	p64 mem = mem_to_get(obj, p64);
	return mem && pos < len_to_get(obj, i64) && mem[pos] == fun;
}

// remember fun and its slot when the lookup found an own function of recv
hot i64 call_keep (i64 fun, p64 slot, i64 recv, i64 *held, i64 *pos) {
	if (any_is_fun(fun) && slot && any_is_sub(recv)) {
		p64 mem = mem_to_get(any_to_val(recv, p64), p64);
		i64 n = len_to_get(any_to_val(recv, p64), i64);
		if (mem && slot >= mem && slot < mem + n) {
			*held = fun;
			*pos = slot - mem;
		}
	}
	return fun;
}

// Remember a pure function's result for whole-number arguments, so a later call with the same
// arguments returns the stored value. The tables are plain malloc memory, outside the collector.
#define MEMO_FIDS 4096
#define MEMO_CAP 65536
typedef struct { i64 dim, arity; i64 *val; u64 *fill; } MemoTab;
extern MemoTab memo_tabs[MEMO_FIDS];
hot int memo_load (i64 fid, i64 a, i64 b, i64 arity, i64 *out) {
	i64 ia, ib = 0;
	if (fid < 0 || fid >= MEMO_FIDS || (arity != 1 && arity != 2) || (a & 0xFF) != 0) return 0;
	ia = a >> 8;
	if (ia < 0 || ia >= MEMO_CAP) return 0;
	if (arity == 2) {
		if ((b & 0xFF) != 0) return 0;
		ib = b >> 8;
		if (ib < 0 || ib >= MEMO_CAP) return 0;
	}
	MemoTab *t = &memo_tabs[fid];
	if (!t->val || ia >= t->dim || (arity == 2 && ib >= t->dim)) return 0;
	i64 slot = arity == 2 ? ia * t->dim + ib : ia;
	if (!(t->fill[slot >> 6] & (1ULL << (slot & 63)))) return 0;
	*out = t->val[slot];
	return 1;
}
void memo_save (i64 fid, i64 a, i64 b, i64 arity, i64 value);

// A constructed object without inner functions keeps its shape in header word 0: an interned list of its
// keys, raw flags included, tagged with bit 0 (a frame keeps its environment there, which is never
// tagged), or 0 until a wide access computes it. Any change to its keys or their flags clears it, so
// objects with the same shape have each key at the same position, held the same way.
// A flt site caches the shape it saw last, with that key's position and whether it is raw: a hit is one
// compare and one load. A site starts with shape -1, which no object has
typedef struct { i64 shape, pos, raw; } fsite;
#define sub_reshape(obj) do { if (((p64)(obj))[0] & 1) ((p64)(obj))[0] = 0; } while (0)

// The shared property cache, for sites that see more shapes than they keep and for keys known only when
// the program runs: the position of a key in a shape as pos << 1 | raw, or -1 when the shape lacks it.
// Shapes never change, so an entry stays right until another (shape, key) takes its slot
typedef struct { i64 shape, key, at; } pcache_e;
#define PCACHE_BITS 12
#define pc_slot(shape, key) (((u64)(shape) * 0x9E3779B97F4A7C15ULL ^ (u64)(key) * 0xC2B2AE3D27D4EB4FULL) >> (64 - PCACHE_BITS))
extern pcache_e pcache[1 << PCACHE_BITS];
i64 pc_fill (i64 shape, i64 key);
hot i64 pc_find (i64 shape, i64 key) {
	pcache_e *e = &pcache[pc_slot(shape, key)];
	if (e->shape == shape && e->key == key) return e->at;
	return pc_fill(shape, key);
}
// the position of key in shape while it holds a raw f64, else -1
hot i64 pc_flt (i64 shape, i64 key) {
	i64 at = pc_find(shape, key);
	return at >= 0 && (at & 1) ? at >> 1 : -1;
}
// for a fast block, a link of a chain like o.a.b: the field key of v when v is an object holding a value
// there, else null; it never throws, so a chain that breaks only fails the block's guard
i64 fast_link_wide (i64 v, i64 key);
hot i64 fast_link (i64 v, i64 key) {
	if (any_is_sub(v)) {
		p64 obj = any_to_val(v, p64);
		if (obj[0] & 1) {
			i64 at = pc_find(obj[0], key);
			return at >= 0 && !(at & 1) ? mem_to_get(obj, p64)[at >> 1] : IS_NIL;
		}
	}
	return fast_link_wide(v, key);
}
// the same for one link of one chain, caching the last shape it saw with the key's position in site
i64 fast_link_fill (i64 v, i64 key, p64 site);
hot i64 fast_link_at (i64 v, i64 key, p64 site) {
	if (any_is_sub(v)) {
		p64 obj = any_to_val(v, p64);
		if (obj[0] == site[0]) return mem_to_get(obj, p64)[site[1]];
	}
	return fast_link_fill(v, key, site);
}
// shaped objects keep a key at one position. The site remembers that shape and position; any other
// receiver takes the general lookup so a missing key or a raw float field stays correct
hot i64 fast_field_get (i64 v, i64 key, p64 site) {
	if (any_is_sub(v)) {
		p64 obj = any_to_val(v, p64);
		i64 shape = obj[0];
		if (shape == site[0]) return mem_to_get(obj, p64)[site[1]];
		if (shape & 1) {
			i64 at = pc_find(shape, key);
			if (at >= 0 && !(at & 1)) {
				site[0] = shape;
				site[1] = at >> 1;
				return mem_to_get(obj, p64)[site[1]];
			}
		}
	}
	p64 slot = 0;
	i64 pos = -1;
	return any_to_key(key, v, &slot, any_to_obj(v, 1), &pos, pos, 0);
}
hot void fast_field_set (i64 v, i64 key, i64 val, p64 site) {
	if (any_is_sub(v)) {
		p64 obj = any_to_val(v, p64);
		i64 shape = obj[0];
		if (shape == site[0]) { mem_to_get(obj, p64)[site[1]] = val; return; }
		if (shape & 1) {
			i64 at = pc_find(shape, key);
			if (at >= 0 && !(at & 1)) {
				site[0] = shape;
				site[1] = at >> 1;
				mem_to_get(obj, p64)[site[1]] = val;
				return;
			}
		}
	}
	p64 slot = 0;
	i64 pos = -1;
	any_to_key(key, v, &slot, any_to_obj(v, 1), &pos, pos, 1);
	*slot = val;
}
f64 key_get_f64_wide (i64 key, i64 container, fsite *site);
i64 fast_learn (i64 v, i64 key, i64 *pos);
i64 sub_shape_new (p64 obj);
void key_set_f64_wide (i64 key, i64 container, fsite *site, f64 v);
hot f64 key_get_f64 (i64 key, i64 container, fsite *site) {
	if (any_is_sub(container)) {
		p64 obj = any_to_val(container, p64);
		if (obj[0] == site->shape) {
			i64 v = mem_to_get(obj, p64)[site->pos];
			return site->raw ? bits_to_f64(v) : any_to_f64(v);
		}
	}
	return key_get_f64_wide(key, container, site);
}
hot void key_set_f64 (i64 key, i64 container, fsite *site, f64 v) {
	if (any_is_sub(container)) {
		p64 obj = any_to_val(container, p64);
		if (obj[0] == site->shape && site->raw) {
			mem_to_get(obj, p64)[site->pos] = f64_to_bits(v);
			return;
		}
	}
	key_set_f64_wide(key, container, site, v);
}

// an array element at an integer index within its length, or a write just past it while the array's
// block has room (an array's memory is always a heap block, or null when it never had any)
hot i64 any_to_idx (i64 index, i64 container, p64 *slot, p64 writable) {
	i64 at = (index & 0xFF) == 0 ? index >> 8 : any_is_nan(index) ? -1 : any_to_int(index);
	if (any_is_mem(container) && at >= 0) {
		p64 obj = any_to_val(container, p64);
		if (arr_is_raw(obj)) arr_plain(obj);
		p64 mem = mem_to_get(obj, p64);
		u64 i = (u64)at, n = (u64)len_to_get(obj, i64);
		if (i < n) {
			*slot = &mem[i];
			return mem[i];
		}
		if (writable && i == n && mem && n < (u64)mem[-2] / sizeof(i64)) {
			mem[n] = IS_NIL;
			len_to_set(obj, n + 1);
			*slot = &mem[n];
			return IS_NIL;
		}
	}
	return any_to_idx_wide(index, container, slot, writable);
}

// the same fast paths as calls, for code that runs once, where inlining them only costs compile time.
// Generated code switches to them with #include "cold.h" and back with #include "hot.h".
i64 num_add_cold (i64 a, i64 b, i64 sign);
i64 num_cmp_cold (i64 a, i64 b);
int val_order_cold (i64 a, i64 b);
i64 any_truthy_cold (i64 v);
i64 any_to_add_cold (i64 a, i64 b);
i64 any_to_sub_cold (i64 a, i64 b);
i64 any_to_ltn_cold (i64 a, i64 b);
i64 any_to_gtn_cold (i64 a, i64 b);
i64 any_to_lte_cold (i64 a, i64 b);
i64 any_to_gte_cold (i64 a, i64 b);
int val_eq_cold (i64 a, i64 b);
i64 any_to_cmp_cold (i64 a, i64 b);
i64 any_to_ump_cold (i64 a, i64 b);
i64 any_to_mul_cold (i64 a, i64 b);
i64 any_to_div_cold (i64 a, i64 b);
i64 any_to_mod_cold (i64 a, i64 b);
p64 any_to_obj_cold (i64 v, i64 writable);
i64 any_to_key_cold (i64 key, i64 container, p64 *slot, p64 obj, i64 *pos, i64 hint, i64 writable);
i64 any_to_idx_cold (i64 index, i64 container, p64 *slot, p64 writable);

// the same with an int index, which needs no conversion
hot i64 any_to_idx_i (i64 i, i64 container, p64 *slot, p64 writable) {
	if (any_is_mem(container)) {
		p64 obj = any_to_val(container, p64);
		if (arr_is_raw(obj)) arr_plain(obj);
		p64 mem = mem_to_get(obj, p64);
		u64 n = (u64)len_to_get(obj, i64);
		if ((u64)i < n) {
			*slot = &mem[i];
			return mem[i];
		}
		if (writable && (u64)i == n && mem && n < (u64)mem[-2] / sizeof(i64)) {
			mem[n] = IS_NIL;
			len_to_set(obj, n + 1);
			*slot = &mem[n];
			return IS_NIL;
		}
	}
	return any_to_idx_wide(int_to_any(i), container, slot, writable);
}

// the general element paths for a fast loop, past the length it has cached
hot i64 idx_get_i (i64 container, i64 i) {
	p64 slt;
	return any_to_idx_i(i, container, &slt, 0);
}
void idx_put_i (i64 container, i64 i, i64 v);
int arr_int_ready (i64 v);
int idx_put_raw_i (i64 container, i64 i, i64 v);

// a flt site reads and writes an array element as f64, raw when the array holds them so
f64 idx_get_f64_wide (i64 index, i64 container);
void idx_set_f64_wide (i64 index, i64 container, f64 v);
hot f64 idx_get_f64 (i64 index, i64 container) {
	i64 at = (index & 0xFF) == 0 ? index >> 8 : any_is_nan(index) ? -1 : any_to_int(index);
	if (any_is_mem(container) && at >= 0) {
		p64 obj = any_to_val(container, p64), mem = mem_to_get(obj, p64);
		u64 i = (u64)at;
		if (arr_is_f64(obj) && i < (u64)arr_raw_len(obj)) return bits_to_f64(mem[i]);
		if (i < (u64)len_to_get(obj, i64)) return any_to_f64(mem[i]);
	}
	return idx_get_f64_wide(index, container);
}
hot void idx_set_f64 (i64 index, i64 container, f64 v) {
	i64 at = (index & 0xFF) == 0 ? index >> 8 : any_is_nan(index) ? -1 : any_to_int(index);
	if (any_is_mem(container) && at >= 0) {
		p64 obj = any_to_val(container, p64), mem = mem_to_get(obj, p64);
		i64 h = obj[0];
		u64 i = (u64)at, n = (u64)(h >> 2);
		if ((h & 3) == 1) {
			if (i < n) {
				mem[i] = f64_to_bits(v);
				return;
			}
			if (i == n && mem && n < (u64)mem[-2] / sizeof(i64)) {
				mem[n] = f64_to_bits(v);
				obj[0] = h + 4;
				return;
			}
		}
	}
	idx_set_f64_wide(index, container, v);
}

// the runtime functions generated code calls
p64 frame_to_heap (p64 frame);
p64 new_to_del (i64 rax, i64 rbx, p64 pax);
i64 fun_of_num (i64 arc, p64 arv, p64 are);
i64 fun_of_str (i64 arc, p64 arv, p64 are);
i64 fun_of_mem (i64 arc, p64 arv, p64 are);
i64 fun_of_sub (i64 arc, p64 arv, p64 are);
i64 any_to_str (i64 v);
i64 any_to_seq (i64 a, i64 b);
i64 any_to_cast (i64 v, i64 kind);
p64 any_to_box (i64 v, i64 kind);
i64 any_to_pow (i64 a, i64 b);
i64 any_to_nor_wide (i64 a, i64 b);
i64 any_to_xor_wide (i64 a, i64 b);
i64 any_to_and_wide (i64 a, i64 b);
i64 any_to_sal_wide (i64 a, i64 b);
i64 any_to_sar_wide (i64 a, i64 b);
i64 any_to_slr_wide (i64 a, i64 b);
i64 any_to_not_wide (i64 a, i64 b);
// bitwise operators use the integer part; whole numbers skip the conversion
hot i64 any_to_nor (i64 a, i64 b) {
	if (((a | b) & 0xFF) == 0) return cof_to_dec((a >> 8) | (b >> 8));
	return any_to_nor_wide(a, b);
}
hot i64 any_to_xor (i64 a, i64 b) {
	if (((a | b) & 0xFF) == 0) return cof_to_dec((a >> 8) ^ (b >> 8));
	return any_to_xor_wide(a, b);
}
hot i64 any_to_and (i64 a, i64 b) {
	if (((a | b) & 0xFF) == 0) return cof_to_dec((a >> 8) & (b >> 8));
	return any_to_and_wide(a, b);
}
hot i64 any_to_sar (i64 a, i64 b) {
	if (((a | b) & 0xFF) == 0) {
		i64 s = b >> 8;
		if (s < 0 || s > 63) return IS_NIL;
		return cof_to_dec((i64)((int32_t)(a >> 8) >> (s & 31)));
	}
	return any_to_sar_wide(a, b);
}
hot i64 any_to_sal (i64 a, i64 b) {
	if (((a | b) & 0xFF) == 0) {
		i64 s = b >> 8;
		if (s < 0 || s > 63) return IS_NIL;
		return cof_to_dec((i64)(int32_t)((uint32_t)(int32_t)(a >> 8) << (s & 31)));
	}
	return any_to_sal_wide(a, b);
}
hot i64 any_to_sll (i64 a, i64 b) { return any_to_sal(a, b); }
hot i64 any_to_slr (i64 a, i64 b) {
	if (((a | b) & 0xFF) == 0) {
		i64 s = b >> 8;
		if (s < 0 || s > 63) return IS_NIL;
		return cof_to_dec((i64)((uint32_t)(int32_t)(a >> 8) >> (s & 31)));
	}
	return any_to_slr_wide(a, b);
}
hot i64 any_to_not (i64 a, i64 b) {
	(void)b;
	if ((a & 0xFF) == 0) return cof_to_dec(~(a >> 8));
	return any_to_not_wide(a, b);
}
i64 any_to_cmq (i64 a, i64 b);
i64 any_to_umq (i64 a, i64 b);
i64 any_to_len (i64 a, i64 b);
i64 any_to_map (i64 a, i64 b);
i64 any_to_tof (i64 a, i64 b);
i64 any_to_has (i64 a, i64 b);
i64 any_to_iof (i64 a, i64 b);
void any_to_ext (p64 sub, i64 sup_val);
i64 any_to_dic (p64 obj, i64 pair);
i64 any_to_pat (i64 start, i64 count, p64 args);
i64 any_to_gen (i64 a, i64 b);
i64 any_to_mat (i64 src, i64 unused, p64 arr_obj, p64 old_mem, i64 pos, i64 old_len);
i64 any_to_sat (i64 src, p64 obj);
i64 any_to_rst (i64 src, p64 keys, i64 n);
i64 any_to_jmp (i64 a, i64 b);
i64 any_to_await (i64 value);
i64 any_to_yield (i64 value);
i64 ally_async (x64 body, i64 arc, p64 arv, p64 art);
i64 ally_gen (x64 body, i64 arc, p64 arv, p64 art);
i64 gen_to_step (i64 gen, i64 *out);
void ally_main (x64 body);
i64 any_to_sep (i64 a, i64 b);
i64 key_in_obj (p64 obj, i64 i, i64 v);
i64 key_of_obj (p64 obj, i64 i, i64 v);
void ally_throw (i64 val);
void ally_loop_drain (void);
i64 sys_console (void);
i64 mod_sys (void);
i64 mod_math (void);
i64 mod_net (void);
i64 mod_date (void);
i64 mod_performance (void);
i64 typ_str_charCodeAt (i64 arc, p64 arv);
i64 typ_str_fromCharCode (i64 arc, p64 arv);
i64 typ_str_slice (i64 arc, p64 arv);
i64 typ_str_indexOf (i64 arc, p64 arv);
i64 typ_str_join (i64 arc, p64 arv);
i64 typ_str_trim (i64 arc, p64 arv);
i64 typ_str_trimStart (i64 arc, p64 arv);
i64 typ_str_trimEnd (i64 arc, p64 arv);
i64 typ_str_at (i64 arc, p64 arv);
i64 typ_str_charAt (i64 arc, p64 arv);
i64 typ_str_codePointAt (i64 arc, p64 arv);
i64 typ_str_fromCodePoint (i64 arc, p64 arv);
i64 typ_str_includes (i64 arc, p64 arv);
i64 typ_str_lastIndexOf (i64 arc, p64 arv);
i64 typ_str_startsWith (i64 arc, p64 arv);
i64 typ_str_endsWith (i64 arc, p64 arv);
i64 typ_str_split (i64 arc, p64 arv);
i64 typ_str_replace (i64 arc, p64 arv);
i64 typ_str_replaceAll (i64 arc, p64 arv);
i64 typ_str_substring (i64 arc, p64 arv);
i64 typ_str_substr (i64 arc, p64 arv);
i64 typ_str_toLowerCase (i64 arc, p64 arv);
i64 typ_str_toUpperCase (i64 arc, p64 arv);
i64 typ_str_toLocaleLowerCase (i64 arc, p64 arv);
i64 typ_str_toLocaleUpperCase (i64 arc, p64 arv);
i64 typ_str_padStart (i64 arc, p64 arv);
i64 typ_str_padEnd (i64 arc, p64 arv);
i64 typ_str_repeat (i64 arc, p64 arv);
i64 typ_str_concat (i64 arc, p64 arv);
i64 typ_str_localeCompare (i64 arc, p64 arv);
i64 typ_str_normalize (i64 arc, p64 arv);
i64 typ_str_toString (i64 arc, p64 arv);
i64 typ_str_valueOf (i64 arc, p64 arv);
i64 typ_str_isWellFormed (i64 arc, p64 arv);
i64 typ_str_toWellFormed (i64 arc, p64 arv);
i64 typ_num_EPSILON (i64 arc, p64 arv);
i64 typ_num_MAX_SAFE_INTEGER (i64 arc, p64 arv);
i64 typ_num_MIN_SAFE_INTEGER (i64 arc, p64 arv);
i64 typ_num_MAX_VALUE (i64 arc, p64 arv);
i64 typ_num_MIN_VALUE (i64 arc, p64 arv);
i64 typ_num_NaN (i64 arc, p64 arv);
i64 typ_num_POSITIVE_INFINITY (i64 arc, p64 arv);
i64 typ_num_NEGATIVE_INFINITY (i64 arc, p64 arv);
i64 typ_num_isNaN (i64 arc, p64 arv);
i64 typ_num_isFinite (i64 arc, p64 arv);
i64 typ_num_isInteger (i64 arc, p64 arv);
i64 typ_num_isSafeInteger (i64 arc, p64 arv);
i64 typ_num_parseFloat (i64 arc, p64 arv);
i64 typ_num_parseInt (i64 arc, p64 arv);
i64 typ_num_valueOf (i64 arc, p64 arv);
i64 typ_num_toExponential (i64 arc, p64 arv);
i64 typ_num_toFixed (i64 arc, p64 arv);
i64 typ_num_toPrecision (i64 arc, p64 arv);
i64 typ_num_toString (i64 arc, p64 arv);
i64 typ_num_toScientific (i64 arc, p64 arv);
i64 typ_num_toEngineering (i64 arc, p64 arv);
i64 typ_num_format (i64 arc, p64 arv);
i64 typ_num_fromString (i64 arc, p64 arv);
i64 typ_num_toLocaleString (i64 arc, p64 arv);

// Certified float: a decimal value and a bound on how far the float is from that decimal.
// Used only when a later observation is proven to match the decimal result.
typedef struct { f64 v, e; } cfv;

hot f64 cf_unit (void) { return 0x1p-51; }
hot f64 cf_derr (f64 x) { return fabs(x) * 2e-15 + 1e-28; }

hot cfv cf_make (f64 v, f64 e) {
	cfv r;
	r.v = v;
	r.e = e;
	return r;
}

hot cfv cf_dec (i64 d) {
	f64 v = any_to_f64(d);
	if (!isfinite(v)) return cf_make(v, 1e300);
	return cf_make(v, fabs(v) * cf_unit() + cf_derr(v));
}

hot cfv cf_add (cfv a, cfv b) {
	f64 v = a.v + b.v;
	return cf_make(v, a.e + b.e + fabs(v) * cf_unit() + cf_derr(v));
}

hot cfv cf_sub (cfv a, cfv b) {
	f64 v = a.v - b.v;
	return cf_make(v, a.e + b.e + fabs(v) * cf_unit() + cf_derr(v));
}

hot cfv cf_mul (cfv a, cfv b) {
	f64 v = a.v * b.v;
	f64 e = fabs(a.v) * b.e + fabs(b.v) * a.e + a.e * b.e + fabs(v) * cf_unit() + cf_derr(v);
	return cf_make(v, e);
}

hot cfv cf_div (cfv a, cfv b) {
	f64 den = fabs(b.v) - b.e;
	if (!(den > 0) || !isfinite(a.v) || !isfinite(b.v)) return cf_make(0, 1e300);
	f64 v = a.v / b.v;
	f64 e = (a.e + fabs(v) * b.e) / den + fabs(v) * cf_unit() + cf_derr(v);
	return cf_make(v, e);
}

hot cfv cf_neg (cfv a) { return cf_make(-a.v, a.e); }

hot cfv cf_sqrt (cfv a) {
	if (!(a.v - a.e > 0) || !isfinite(a.v)) return cf_make(0, 1e300);
	f64 v = sqrt(a.v);
	f64 e = a.e / (2 * v) + fabs(v) * cf_unit() + cf_derr(v) + 1e-16;
	return cf_make(v, e);
}

/* The interval holds exactly one integer, so a comparison of two such values is exact. */
hot int cf_whole (cfv a, i64 *k) {
	if (!isfinite(a.v) || !isfinite(a.e) || a.e >= 0.5) return 0;
	f64 lo = a.v - a.e, hi = a.v + a.e;
	i64 n = (i64)llround(a.v);
	if ((f64)n < lo || (f64)n > hi) return 0;
	if ((f64)(n - 1) >= lo || (f64)(n + 1) <= hi) return 0;
	*k = n;
	return 1;
}

// 1 when the decimal comparison is true, 0 when it is false, -1 when the bound cannot tell
hot int cf_le (cfv a, cfv b) {
	i64 ia, ib;
	if (cf_whole(a, &ia) && cf_whole(b, &ib)) return ia <= ib;
	if (!isfinite(a.v) || !isfinite(b.v) || !isfinite(a.e) || !isfinite(b.e) || a.e > 1e-3 || b.e > 1e-3) return -1;
	if (a.v + a.e <= b.v - b.e) return 1;
	if (a.v - a.e > b.v + b.e) return 0;
	return -1;
}
hot int cf_lt (cfv a, cfv b) {
	i64 ia, ib;
	if (cf_whole(a, &ia) && cf_whole(b, &ib)) return ia < ib;
	if (!isfinite(a.v) || !isfinite(b.v) || !isfinite(a.e) || !isfinite(b.e) || a.e > 1e-3 || b.e > 1e-3) return -1;
	if (a.v + a.e < b.v - b.e) return 1;
	if (a.v - a.e >= b.v + b.e) return 0;
	return -1;
}
hot int cf_ge (cfv a, cfv b) { return cf_le(b, a); }
hot int cf_gt (cfv a, cfv b) { return cf_lt(b, a); }

// Print the Ally toFixed text when every value in [lo, hi] formats to the same decimal text.
// Returns 0 when the interval is too wide, so the caller runs the decimal program.
int cf_fixed_print (f64 lo, f64 hi, int digits);
int ally_threads (void);
void ally_parallel_for (i64 n, void (*fn)(i64 i0, i64 i1, void *ctx), void *ctx);

#endif
