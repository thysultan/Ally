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

// whether m is the math module with its built-in sqrt still in place, so math.sqrt(x) on a flt may
// compile to the hardware square root
extern i64 math_module, math_sqrt_fun, math_sqrt_key, math_sqrt_at;

hot int math_sqrt_native (i64 m) {
	if (m != math_module || !m) return 0;
	p64 obj = any_to_val(m, p64), mem = mem_to_get(obj, p64);
	return math_sqrt_at < len_to_get(obj, i64) && mem[math_sqrt_at] == math_sqrt_fun
		&& mem[mem[-2] / 16 + math_sqrt_at] == math_sqrt_key;
}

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

// equal exponents, the usual case for integers, add the coefficients in place: the exponent byte is
// masked off, so the i64 sum overflows exactly when the coefficient leaves 56 bits
hot i64 num_add (i64 a, i64 b, i64 sign) {
	if (((a ^ b) & 0xFF) == 0) {
		i64 r;
		int over = sign > 0 ? __builtin_add_overflow(a & ~0xFFLL, b & ~0xFFLL, &r)
			: __builtin_sub_overflow(a & ~0xFFLL, b & ~0xFFLL, &r);
		if (!over) {
			if (r == 0) return 0;
			i64 e = (i08)(a & 0xFF);
			if (e >= 0) return r | (a & 0xFF);
			// a fraction sum drops its trailing zeros, as dec_pack does
			i64 c = r >> 8;
			while (e < 0 && c % 10 == 0) { c /= 10; e++; }
			return cof_to_dec(c) | exp_to_dec(e);
		}
	}
	return num_add_wide(a, b, sign);
}

// equal exponents compare as plain integers, since the exponent byte is the same
hot i64 num_cmp (i64 a, i64 b) {
	if (((a ^ b) & 0xFF) == 0) return a < b ? -1 : a > b;
	return num_cmp_wide(a, b);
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
// i64 exactly when the product leaves 56 bits
hot i64 any_to_mul (i64 a, i64 b) {
	i64 r;
	if (((a | b) & 0xFF) == 0 && !__builtin_mul_overflow(a >> 8, b, &r)) return r;
	return any_to_mul_wide(a, b);
}

hot i64 any_to_div (i64 a, i64 b) {
	if (((a | b) & 0xFF) == 0 && b != 0) {
		i64 x = a >> 8, y = b >> 8;
		if (y != -1 && x % y == 0) return cof_to_dec(x / y);
	}
	return any_to_div_wide(a, b);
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
	if (any_is_mem(container) && (index & 0xFF) == 0) {
		p64 obj = any_to_val(container, p64), mem = mem_to_get(obj, p64);
		u64 i = (u64)(index >> 8), n = (u64)len_to_get(obj, i64);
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
		p64 obj = any_to_val(container, p64), mem = mem_to_get(obj, p64);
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
	if (any_is_mem(container) && (index & 0xFF) == 0) {
		p64 obj = any_to_val(container, p64), mem = mem_to_get(obj, p64);
		u64 i = (u64)(index >> 8);
		if (arr_is_f64(obj) && i < (u64)arr_raw_len(obj)) return bits_to_f64(mem[i]);
		if (i < (u64)len_to_get(obj, i64)) return any_to_f64(mem[i]);
	}
	return idx_get_f64_wide(index, container);
}
hot void idx_set_f64 (i64 index, i64 container, f64 v) {
	if (any_is_mem(container) && (index & 0xFF) == 0) {
		p64 obj = any_to_val(container, p64), mem = mem_to_get(obj, p64);
		i64 h = obj[0];
		u64 i = (u64)(index >> 8), n = (u64)(h >> 2);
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
i64 any_to_nor (i64 a, i64 b);
i64 any_to_xor (i64 a, i64 b);
i64 any_to_and (i64 a, i64 b);
i64 any_to_sal (i64 a, i64 b);
i64 any_to_sar (i64 a, i64 b);
i64 any_to_sll (i64 a, i64 b);
i64 any_to_slr (i64 a, i64 b);
i64 any_to_not (i64 a, i64 b);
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

#endif
