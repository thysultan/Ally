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
extern p64 arv, art, ars, are;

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

// heap: bump allocation from 64 MB chunks, with a dedicated chunk for any block too large to share one.
// Nothing is freed or reused, and chunks come zeroed, so every block starts zeroed. Each block is
// preceded by a 16-byte header: [0] its usable size in bytes and [1] how many of those bytes a string
// buffer has handed out, so appends can extend it in place.
#define ALLY_CHUNK_BYTES (64LL << 20)
extern p08 heap_top, heap_end;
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
	} else {
		at = heap_alloc_slow(need);
	}
	p64 block = (p64)(at + 16);
	block[-2] = bytes;
	return block;
}

// An object's memory block of S bytes holds its values in [0, S/16) and its keys from S/16, so entry i
// is value mem[i] with key sub_keys(mem)[i], and a key is appended without moving the others
#define sub_cap(o) (mem_to_get(o, p64) ? mem_to_get(o, p64)[-2] / 16 : 0)

// fast paths the generated code contains inline; their slow paths live in runtime.c
i64 num_add_wide (i64 a, i64 b, i64 sign);
i64 num_cmp_wide (i64 a, i64 b);
int str_order (i64 a, i64 b);
i64 any_to_seq (i64 a, i64 b);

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
	return str_order(a, b);
}

// truthiness: null and false are falsy, zero is falsy, everything else is truthy
hot i64 any_truthy (i64 v) {
	if (any_is_nan(v)) {
		switch (any_to_tag(v, i64)) {
			case IS_NIL: return 0;
			case IS_VAR: return any_to_val(v, i64) != 0;
			default: return 1;
		}
	}
	return get_to_cof(v) != 0;
}

// operators: numbers
hot i64 any_to_add (i64 a, i64 b) {
	if (__builtin_expect(any_is_nan(a) || any_is_nan(b), 0)) {
		if (any_is_str(a) || any_is_str(b)) return any_to_seq(a, b);
		return IS_NIL;
	}
	return num_add(a, b, 1);
}

hot i64 any_to_sub (i64 a, i64 b) {
	if (any_is_nan(a) || any_is_nan(b)) return IS_NIL;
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
	if (na || nb) return na && nb && any_is_str(a) && any_is_str(b) && str_eq(a, b);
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
i64 any_to_sep (i64 a, i64 b);
i64 key_in_obj (p64 obj, i64 i, i64 v);
i64 key_of_obj (p64 obj, i64 i, i64 v);
void ally_throw (i64 val);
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
