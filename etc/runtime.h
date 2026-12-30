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
#include <stdint.h>   // uint_least32_t, uint64_t, int64_t
#include <time.h>     // time, seeds math.random
#include <errno.h>    // EEXIST
#include <sys/stat.h> // mkdir
#include <unistd.h>   // access

// typings
// a small fast path the generated code should contain inline rather than call
#define hot static inline __attribute__((always_inline))
// a fast path whose body is too large to force inline at every call site
#define warm static inline
// Unicode scalar for case maps, regex atoms, and character values.
// String storage is UTF-8 bytes; s32 is a pointer to those bytes.
typedef uint_least32_t char32_t;
typedef char32_t c32;
typedef unsigned char* s32;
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
// clang turns a tail call into a jump. tcc accepts the attribute and still grows the stack, so tcc
// returns through ally_enter instead.
#if defined(__clang__) && !defined(__TINYC__)
#define ally_musttail __attribute__((musttail))
#else
#define ally_musttail
#endif
#define ALLY_TAIL_CAP 64
// Argument area for the next tail call. The runtime owns it, so a tcc program does not touch thread-local symbols.
p64 ally_tail_buf (void);
// Record the next tail call. The current body then returns, and ally_enter runs that call.
void ally_tail_start (i64 arc, p64 art, i64 (*fn)(i64, p64, p64));
// The next tail target is a public wrapper. The wrapper runs the body and leaves the loop to ally_enter.
void ally_tail_via (void);
// True when this wrapper was reached from a tail call. Clears the flag.
int ally_tail_body (void);
// Run a function body and keep applying a pending tail call in the same frame.
i64 ally_enter (i64 (*body)(i64, p64, p64), i64 arc, p64 arv, p64 art);
// Finish a tail chain the body left pending, and return the final value. clang jumps instead, so a body calls this on tcc.
i64 ally_tail_finish (i64 result);
typedef i64 (*x64)(i64, p64, p64);

// tcc, which ally --tcc builds with, has no overflow builtins; these are the ones generated code uses
#ifdef __TINYC__
// Add a and b, store the wrapped sum in *r, and return 1 when that sum overflowed.
static inline int tcc_add_overflow (i64 a, i64 b, i64 *r) {
	*r = (i64)((u64)a + (u64)b);
	return ((a ^ *r) & (b ^ *r)) < 0;
}
// Subtract b from a, store the wrapped difference in *r, and return 1 when it overflowed.
static inline int tcc_sub_overflow (i64 a, i64 b, i64 *r) {
	*r = (i64)((u64)a - (u64)b);
	return ((a ^ b) & (a ^ *r)) < 0;
}
// Multiply a and b, store the wrapped product in *r, and return 1 when it overflowed.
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
// Return true when v is a generator object, marked by GEN_MARK in its function word.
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
// and a conservative generational mark-sweep collector that turns unreachable blocks back into room to
// bump through (runtime.c). A block taken below heap_dirty, where freed blocks were, is zeroed as it is
// made. Each block is preceded by a 16-byte header: [0] its usable size in bytes and [1] how many of
// those bytes a string buffer has handed out, so appends can extend it in place. Each block also sets
// its bit in the chunk's bitmap of block starts (heap_bits, from heap_base). The size word keeps
// GC flags in the low 4 bits and a kind tag in bits 56..62; blk_size masks both off. Objects, arrays,
// and strings keep their slots in the same block: six words hold the object and an inline memory header,
// and mem points at the slots, so blk_size(mem) is still the slot capacity.
#define ALLY_CHUNK_BYTES (64LL << 20)
// Kind tags live in the block header so collection can scan a block by layout. 0 is untagged.
#define GC_KIND_SHIFT 56
#define GC_KIND_MASK (127LL << GC_KIND_SHIFT)
#define GC_SIZE_MASK (~(15LL | GC_KIND_MASK))
enum {
	KIND_RAW = 0,
	KIND_STR,
	KIND_ARR,
	KIND_SUB,
	KIND_FUN,
	KIND_CHARS,
	KIND_VALS,
	KIND_RAWF,
	KIND_RAWI,
	KIND_RARR,
	KIND_IDX,
	KIND_SHAPE,
	KIND_FLTBOX
};
hot i64 blk_size (const void *p) { return ((p64)p)[-2] & GC_SIZE_MASK; }
hot i64 blk_kind (const void *p) { return (((p64)p)[-2] >> GC_KIND_SHIFT) & 127; }
hot void blk_kind_set (p64 p, i64 kind) { p[-2] = (p[-2] & ~GC_KIND_MASK) | (kind << GC_KIND_SHIFT); }
extern p08 heap_top, heap_end, heap_base, heap_dirty;
extern u64 *heap_bits;
// Collect if needed, then return a heap pointer for need bytes, taking a new chunk when the current span is full.
p08 heap_alloc_slow (i64 need);

// Allocate a heap block for count elements of size bytes, at least 32 and 16-byte aligned, and return the payload after the header.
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

// A raw integer or f64 slot block. Collection does not scan these words, and a fill writes every live slot,
// so leftover bytes from a reused span can stay until the stores cover them. The kind is set here so a
// collection between this allocation and arr_kind does not treat the leftover words as pointers.
static inline p64 new_raw_get (i64 count, i64 size) {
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
	p64 block = (p64)(at + 16);
	block[-2] = bytes;
	block[-1] = 0;
	blk_kind_set(block, KIND_RAWI);
	return block;
}

// one block holding a 4-word object and slot_bytes of slots behind an inline memory header.
// zero clears the whole block when it came from reused heap, and always clears the slots when asked.
static inline p64 boxed_new (i64 slot_bytes, p64 *mem, int zero) {
	if (slot_bytes < 32) slot_bytes = 32;
	slot_bytes = (slot_bytes + 15) & ~15LL;
	i64 bytes = 48 + slot_bytes;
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
	if (__builtin_expect(at < heap_dirty || zero, 0)) memset(at, 0, (size_t)need);
	p64 obj = (p64)(at + 16);
	p64 m = obj + 6;
	obj[-2] = bytes;
	obj[-1] = 0;
	m[-2] = slot_bytes;
	m[-1] = 0;
	mem_to_set(obj, m);
	*mem = m;
	return obj;
}

// an object of n entries with its memory in the same block; its entries are all written as it is
// built, so only the words they leave are zeroed
static inline p64 sub_lit_new (i64 n, p64 *mem) {
	i64 bytes = n < 2 ? 32 : n * 16;
	p64 obj = boxed_new(bytes, mem, 0);
	fun_to_set(obj, 0);
	len_to_set(obj, n);
	blk_kind_set(obj, KIND_SUB);
	if (n < 2) (*mem)[0] = (*mem)[1] = (*mem)[2] = (*mem)[3] = 0;
	return obj;
}

// an object of n entries with room for cap entries; every entry starts zeroed
static inline p64 sub_cap_new (i64 n, i64 cap, p64 *mem) {
	i64 bytes = cap < 2 ? 32 : cap * 16;
	p64 obj = boxed_new(bytes, mem, 0);
	len_to_set(obj, n);
	blk_kind_set(obj, KIND_SUB);
	return obj;
}

// an array of n slots in the same block as its object. Length stays n. The
// allocator rounds a short literal up to four slots; a later write grows the
// array. Unused slots start at zero because GC traces the whole inline block.
static inline p64 arr_lit_new (i64 n, p64 *mem) {
	i64 slots = n < 1 ? 1 : n;
	p64 obj = boxed_new(slots * (i64)sizeof(i64), mem, 0);
	i64 cap = (i64)(blk_size(*mem) / sizeof(i64));
	if (cap > n) memset(*mem + n, 0, (size_t)(cap - n) * sizeof(i64));
	len_to_set(obj, n);
	blk_kind_set(obj, KIND_ARR);
	return obj;
}

// An empty array with a separate slot block of cap slots. Length stays 0 until a write.
// Boxed slot blocks are traced for their whole capacity, so the unused slots start at zero.
static inline p64 arr_empty_new (i64 cap, p64 *mem) {
	p64 obj = new_to_get(0, 8);
	blk_kind_set(obj, KIND_ARR);
	len_to_set(obj, 0);
	p64 slots = new_to_get(cap, sizeof(i64));
	memset(slots, 0, (size_t)blk_size(slots));
	blk_kind_set(slots, KIND_VALS);
	mem_to_set(obj, slots);
	*mem = slots;
	return obj;
}

// An object's memory block of S bytes holds its values in [0, S/16) and its keys from S/16, so entry i
// is value mem[i] with key sub_keys(mem)[i], and a key is appended without moving the others
#define sub_cap(o) (mem_to_get(o, p64) ? blk_size(mem_to_get(o, p64)) / 16 : 0)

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
// Slot capacity of an array memory block. A missing block holds no slots.
hot u64 arr_slot_cap (p64 mem) { return mem ? (u64)blk_size(mem) / sizeof(i64) : 0; }
// Turn a raw f64 or integer array back into an array of boxed values, restoring its length.
void arr_plain (p64 obj);
// If v is a raw array, restore it to boxed values, then return the object behind v.
p64 any_to_plain (i64 v);

// fast paths the generated code contains inline; their slow paths live in runtime.c
// Add or subtract two dec64 values, aligning exponents exactly when the gap is at most 17, otherwise with 20 extra digits and a sticky digit.
i64 num_add_wide (i64 a, i64 b, i64 sign);
// Compare two dec64 values after aligning their exponents, returning -1, 0, or 1.
i64 num_cmp_wide (i64 a, i64 b);
// Pack a 64-bit coefficient and exponent through the runtime rounding path.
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
// Pack a 64-bit coefficient and exponent when they already fit, otherwise call num_pack64_slow.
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
// Round and pack a 128-bit coefficient and exponent into a dec64, dropping digits as needed and returning null when the value cannot be stored.
i64 dec_pack_slow (__int128 c, i64 e);

// Count the decimal digits of a 128-bit integer from its bit length, then correct with a power-of-ten compare.
static inline __attribute__((always_inline)) i64 dec_digits128 (__int128 m) {
	unsigned __int128 u = (unsigned __int128)m;
	u64 hi = (u64)(u >> 64), lo = (u64)u;
	i64 bits = hi ? 128 - __builtin_clzll(hi) : lo ? 64 - __builtin_clzll(lo) : 1;
	i64 d = (((bits - 1) * 1233) >> 12) + 1;
	return d < 39 && m >= dec_p10_table[d] ? d + 1 : d;
}

// Divide an unsigned 128-bit magnitude by 10^k with a precomputed reciprocal, write the remainder to *rem, and return the quotient.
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

// Round a nonnegative 128-bit magnitude to 17 digits, update *exponent, and return 0 when this path cannot pack the result.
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

// Pack a 128-bit coefficient and exponent, rounding to 17 digits when needed, or calling dec_pack_slow when the exponent is too small.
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
// Compare two strings lexicographically by code unit, returning -1, 0, or 1; other values compare as 0.
int str_order (i64 a, i64 b);
// Concatenate two strings, or convert both values to text and join them.
i64 any_to_seq (i64 a, i64 b);
// Append onto a string whose object is uniquely owned, growing that object in place when the buffer allows it.
i64 any_to_add_owned (i64 a, i64 b);
// Convert a dec64 number to the nearest double.
f64 dec_to_f64 (i64 v);
// Convert a finite double to a dec64 through 17 significant digits; NaN and infinities become null.
i64 f64_to_dec (f64 v);
// Compare two values as doubles, returning -1, 0, or 1.
int flt_order (i64 a, i64 b);

// bitcast between f64 and i64 for unboxed flt slots in frame arrays
hot i64 f64_to_bits (f64 v) { i64 u; memcpy(&u, &v, 8); return u; }
// Reinterpret a 64-bit word as an IEEE-754 double without converting its value.
hot f64 bits_to_f64 (i64 u) { f64 v; memcpy(&v, &u, 8); return v; }

// box/unbox 64-bit IEEE-754 floats
hot i64 flt_to_any (f64 v) {
	p64 p = new_to_get(1, sizeof(f64));
	blk_kind_set(p, KIND_FLTBOX);
	*(f64*)p = v;
	return any_to_nan(IS_FLT, p);
}

// An int is a 64-bit integer, held raw in typed slots. It boxes to an exact dec64 integer while it fits
// the 56-bit coefficient, otherwise to the nearest dec64. Anything else converts to it by truncation
// toward zero, saturating at the i64 range; values that are not numbers convert to 0
i64 int_to_any_wide (i64 v);
// Convert a value that the fast integer path missed: scale a number toward an integer, truncate a float, and map other values as the int contract describes.
i64 any_to_int_wide (i64 v);
// Throw integer division by zero and return 0 if the throw returns.
i64 int_div_zero (void);
// Box an integer as an exact dec64 when it fits 56 bits, otherwise round it through int_to_any_wide.
hot i64 int_to_any (i64 v) {
	if (__builtin_expect(v == (i64)((u64)v << 8) >> 8, 1)) return cof_to_dec(v);
	return int_to_any_wide(v);
}
// Convert a value to a 64-bit integer, using the coefficient when the exponent is near zero and otherwise any_to_int_wide.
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
// Truncate a double toward zero, saturating at the i64 range and mapping NaN to 0.
hot i64 f64_to_int (f64 x) {
	if (__builtin_expect(x >= -9223372036854775808.0 && x < 9223372036854775808.0, 1)) return (i64)x;
	return isnan(x) ? 0 : x > 0 ? INT64_MAX : INT64_MIN;
}
// C division and remainder, where INT64_MIN / -1 wraps and a zero divisor throws
hot i64 int_div (i64 a, i64 b) {
	if (__builtin_expect(b == 0 || b == -1, 0)) return b ? (i64)(0 - (u64)a) : int_div_zero();
	return a / b;
}
// Integer remainder; a zero divisor throws, and INT64_MIN % -1 returns 0.
hot i64 int_mod (i64 a, i64 b) {
	if (__builtin_expect(b == 0 || b == -1, 0)) return b ? 0 : int_div_zero();
	return a % b;
}

#if !defined(__TINYC__) && !defined(ALLY_RUNTIME)
#define ally_math_sqrt(v) ally_math_sqrt_inline(v)
#else
// Square-root v by calling the inline math.sqrt body kept in the runtime for tcc.
i64 ally_math_sqrt (i64 v);
#endif

#ifndef __TINYC__
// square root rounded once into DEC64: scale the coefficient to 36 or 37 digits with an even exponent,
// take the integer root, append a sticky digit when the root is inexact, then round that once.
// Generated cc builds contain this body. tcc has no __int128, so those builds call the runtime copy.
warm i64 ally_sqrt_pack (unsigned __int128 m, i64 e) {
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

// Exact integer square root of a 64-bit value, using 64-bit divides only.
static inline u64 ally_isqrt64 (u64 x) {
	u64 r, q, next;
	if (x < 2) return x;
	r = 1ULL << ((64 - __builtin_clzll(x) + 1) / 2);
	for (;;) {
		q = x / r;
		next = (r + q) >> 1;
		if (next >= r) break;
		r = next;
	}
	while ((unsigned __int128)r * r > x) r--;
	while ((unsigned __int128)(r + 1) * (r + 1) <= x) r++;
	return r;
}

// Square-root a nonnegative dec64 with an integer root and a sticky digit, then pack once; a negative coefficient returns null.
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
	u64 hi = (u64)(n >> 64);
	int nbits = hi ? 128 - __builtin_clzll(hi) : 64 - __builtin_clzll((u64)n);
	int shift = nbits > 64 ? nbits - 64 : 0;
	unsigned __int128 r;
	if (shift & 1) shift++;
	r = (unsigned __int128)ally_isqrt64((u64)(n >> shift)) << (shift / 2);
	if (!r) r = 1;
	r = (r + n / r) / 2;
	if (!r) r = 1;
	while (r * r > n) r--;
	while ((r + 1) * (r + 1) <= n) r++;
	unsigned __int128 sticky = r * 10 + (r * r != n);
	i64 root_e = e / 2 - 1;
	if (sticky >= 1000000000000000000ULL && sticky < (unsigned __int128)10000000000000000000ULL * 10)
		return ally_sqrt_pack(sticky, root_e);
	return num_pack128((__int128)sticky, root_e);
}

// Square-root a flt with libm, return null for other tagged values, and otherwise use the dec64 root.
hot i64 ally_math_sqrt_inline (i64 v) {
	if (any_is_flt(v)) return flt_to_any(sqrt(flt_to_val(v)));
	if (any_is_nan(v)) return IS_NIL;
	return ally_sqrt_dec(v);
}
#endif

// Convert a value to a double: a flt is unboxed, a number is converted, and anything else becomes NaN.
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

// Add or subtract two dec64 values when a 64-bit scale still fits, otherwise call num_add_wide.
i64 num_add_mixed (i64 a, i64 b, i64 sign);
// Compare two dec64 values when a 64-bit scale still fits, otherwise call num_cmp_wide.
i64 num_cmp_mixed (i64 a, i64 b);

#ifndef __TINYC__
// exponents more than 17 apart: align exactly through a gap of 20, otherwise keep 20 extra digits and a sticky digit
warm i64 num_add_far (i64 a, i64 b, i64 sign) {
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

// Order two values as numbers, then as floats, otherwise as strings, returning -1, 0, or 1.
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
// Add two values: strings concatenate, floats add in IEEE-754, two numbers use dec64 add, and other mixes return null.
hot i64 any_to_add (i64 a, i64 b) {
	if (__builtin_expect(any_is_nan(a) || any_is_nan(b), 0)) {
		if (any_is_str(a) || any_is_str(b)) return any_to_seq(a, b);
		if ((any_is_flt(a) || !any_is_nan(a)) && (any_is_flt(b) || !any_is_nan(b)))
			return flt_to_any(any_to_f64(a) + any_to_f64(b));
		return IS_NIL;
	}
	return num_add(a, b, 1);
}

// Subtract two values: floats subtract in IEEE-754, two numbers use dec64 subtract, and other mixes return null.
hot i64 any_to_sub (i64 a, i64 b) {
	if (__builtin_expect(any_is_nan(a) || any_is_nan(b), 0)) {
		if ((any_is_flt(a) || !any_is_nan(a)) && (any_is_flt(b) || !any_is_nan(b)))
			return flt_to_any(any_to_f64(a) - any_to_f64(b));
		return IS_NIL;
	}
	return num_add(a, b, -1);
}

// comparisons return booleans
// Return true when a orders before b.
hot i64 any_to_ltn (i64 a, i64 b) { return var_to_any(val_order(a, b) < 0); }
// Return true when a orders after b.
hot i64 any_to_gtn (i64 a, i64 b) { return var_to_any(val_order(a, b) > 0); }
// Return true when a does not order after b.
hot i64 any_to_lte (i64 a, i64 b) { return var_to_any(val_order(a, b) <= 0); }
// Return true when a does not order before b.
hot i64 any_to_gte (i64 a, i64 b) { return var_to_any(val_order(a, b) >= 0); }

// Return true when a and b are strings with the same UTF-8 bytes.
int str_eq (i64 a, i64 b);
// Box v in a one-slot object tagged as a number or a string according to kind.
p64 any_to_box (i64 v, i64 kind);
// Multiply when the fast product path missed: floats multiply in IEEE-754, and other tagged values return null.
i64 any_to_mul_wide (i64 a, i64 b);
// Divide when an operand is tagged: floats divide in IEEE-754, and other tagged values return null.
i64 any_to_div_wide (i64 a, i64 b);
// generated cc builds contain this inline. runtime.c and tcc builds call the copy exported from the runtime:
// tcc has no __int128, and runtime.c is compiled by cc, so the inline body is not the linked symbol.
#if !defined(__TINYC__) && !defined(ALLY_RUNTIME)
// Pack the unsigned quotient q at exponent e, apply the sign in neg, and round when it does not fit.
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
// Pack the unsigned quotient q at exponent e, apply the sign in neg, and round when it does not fit.
i64 num_div_finish (u64 q, i64 e, int neg);
#endif
// Divide two dec64 values through the full runtime divider.
i64 num_div_slow (i64 a, i64 b);
// Remainder when the fast path missed: floats use fmod, and other tagged values return null.
i64 any_to_mod_wide (i64 a, i64 b);
// Find or append a key in an object, boxing a raw float field on read and turning it back into a value on write.
i64 any_to_key_wide (i64 key, i64 container, p64 *slot, p64 obj, i64 *pos, i64 hint, i64 writable);
// Index a string, raw array, object, or array that the fast path missed, growing an array on a write past its end.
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

// Return true when a and b are equal by val_eq.
hot i64 any_to_cmp (i64 a, i64 b) { return var_to_any(val_eq(a, b)); }
// Return true when a and b are not equal by val_eq.
hot i64 any_to_ump (i64 a, i64 b) { return var_to_any(!val_eq(a, b)); }

// integers (exponent 0) multiply, divide exactly and take remainders on the coefficients directly. With
// b's exponent byte zero, a's coefficient times b is the product shifted into place, and it overflows
// i64 exactly when the product leaves 56 bits. Other products that still fit i64 pack in place.
warm i64 any_to_mul (i64 a, i64 b) {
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

// Count the decimal digits of an unsigned 64-bit integer, correcting the bit-length estimate with a power-of-ten compare.
static inline i64 dec_udigits64 (u64 m) {
	i64 bits = m ? 64 - __builtin_clzll(m) : 1;
	i64 d = (((bits - 1) * 1233) >> 12) + 1;
	return d < 19 && m >= (u64)dec_ten[d] ? d + 1 : d;
}

// scale into 64 bits and divide there; a 128-bit dividend covers the rest that still fits
warm i64 num_div_fast (i64 a, i64 b) {
	if (any_is_nan(a) || any_is_nan(b)) return any_to_div_wide(a, b);
	i64 xa = a >> 8, xb = b >> 8;
	if (xb == 0) return IS_NIL;
	if (xa == 0) return 0;
	int neg = (xa < 0) != (xb < 0);
	u64 ca = xa < 0 ? 0 - (u64)xa : (u64)xa;
	u64 cb = xb < 0 ? 0 - (u64)xb : (u64)xb;
	if (cb == 1) {
		i64 c = neg ? -(i64)ca : (i64)ca;
		return num_pack64(c, (i64)(i08)a - (i64)(i08)b);
	}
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

// Divide two values; whole numbers that divide evenly skip the rounding path.
hot i64 any_to_div (i64 a, i64 b) {
	if (((a | b) & 0xFF) == 0 && b != 0) {
		i64 x = a >> 8, y = b >> 8;
		if (y != -1 && x % y == 0) return cof_to_dec(x / y);
	}
	return num_div_fast(a, b);
}

// Remainder of two values; whole numbers use integer remainder, otherwise any_to_mod_wide.
hot i64 any_to_mod (i64 a, i64 b) {
	if (((a | b) & 0xFF) == 0 && b != 0) return cof_to_dec((a >> 8) % (b >> 8));
	return any_to_mod_wide(a, b);
}

// Fused multiply-divide and multiply-add. The product is not packed, so the result rounds once.
// The coefficient path follows github.com/douglascrockford/DEC64 dec64.s: scale so the quotient or
// sum still needs a round, divide, then shrink by tens and round the last remainder half away from zero.
// Separate multiply, divide, and add stay on the existing paths, which already match the reference values
// and are the faster form of those operations.
#ifndef __TINYC__
#if defined(ALLY_RUNTIME)
#define fused_fn i64
#define fused_wide i64
#else
#define fused_fn hot i64
#define fused_wide warm i64
#endif

// Return true when a coefficient fits the 56-bit signed dec64 range.
static inline int dec_fits56 (i64 c) {
	return c >= DEC_COF_MIN && c <= DEC_COF_MAX;
}

// Pack a coefficient and exponent by dropping digits one at a time and rounding half away from zero, matching the DEC64 reference.
fused_fn dec_new_github (i64 c, i64 e) {
	for (;;) {
		while (!dec_fits56(c) || e < -127) {
			i64 old = c;
			c /= 10;
			e += 1;
			if (dec_fits56(c) && e >= -127) {
				i64 rem = old - c * 10;
				if (rem < 0) rem = -rem;
				if (rem >= 5) {
					c += old < 0 ? -1 : 1;
					continue;
				}
				if (e > 127) return IS_NIL;
				break;
			}
		}
		if (e <= 127) return c ? cof_to_dec(c) | exp_to_dec(e) : 0;
		if (c > INT64_MAX / 10 || c < INT64_MIN / 10) return IS_NIL;
		c *= 10;
		e -= 1;
		if (!dec_fits56(c)) return IS_NIL;
	}
}

// Same shrink-and-round as dec_new_github, but excess digits drop in one division.
// Only the last dropped digit decides the round, which is what the reference loop does.
static inline __attribute__((always_inline)) i64 dec_new_fast (i64 c, i64 e) {
	for (;;) {
		while (c && (!dec_fits56(c) || e < -127)) {
			u64 mag = c < 0 ? 0 - (u64)c : (u64)c;
			i64 digits = dec_udigits64(mag);
			i64 drop = 0;
			if (!dec_fits56(c)) {
				drop = digits - 17;
				if (drop < 1) drop = 1;
			}
			if (e < -127) {
				i64 under = -127 - e;
				if (under > drop) drop = under;
			}
			if (drop > digits) drop = digits;
			if (drop > 1) {
				i64 bulk = drop - 1;
				if (bulk > 18) bulk = 18;
				u64 p = (u64)dec_p10_table[bulk];
				mag /= p;
				e += bulk;
				c = c < 0 ? -(i64)mag : (i64)mag;
				continue;
			}
			i64 old = c;
			c /= 10;
			e += 1;
			if (dec_fits56(c) && e >= -127) {
				i64 rem = old - c * 10;
				if (rem < 0) rem = -rem;
				if (rem >= 5) {
					c += old < 0 ? -1 : 1;
					continue;
				}
				if (e > 127) return IS_NIL;
				break;
			}
		}
		if (!c) return 0;
		if (e <= 127) return cof_to_dec(c) | exp_to_dec(e);
		if (c > INT64_MAX / 10 || c < INT64_MIN / 10) return IS_NIL;
		c *= 10;
		e -= 1;
		if (!dec_fits56(c)) return IS_NIL;
	}
}

// Count leading zero bits of a 128-bit value given as high and low 64-bit halves.
static inline int dec_clz128 (u64 hi, u64 lo) {
	int zhi = hi ? __builtin_clzll(hi) : 64;
	int zlo = lo ? __builtin_clzll(lo) : 64;
	if (hi) zlo = 0;
	return zhi + zlo;
}

// Divide a 128-bit magnitude by a 64-bit divisor and return the 64-bit quotient.
static inline u64 dec_div128 (u64 hi, u64 lo, u64 d) {
	u64 rem;
	if (!hi) return lo / d;
	return dec_divlu(hi, lo, d, &rem);
}

// Multiply a 128-bit magnitude in place by 10^digits.
static inline void dec_scale128 (u64 *hi, u64 *lo, i64 digits) {
	if (digits > 19) {
		*lo *= (u64)dec_p10_table[digits - 19];
		digits = 19;
	}
	unsigned __int128 n = (((unsigned __int128)*hi << 64) | *lo) * (unsigned __int128)dec_p10_table[digits];
	*lo = (u64)n;
	*hi = (u64)(n >> 64);
}

// Divide a 128-bit magnitude by 10^k and record whether the remainder is nonzero.
static inline __attribute__((always_inline)) unsigned __int128 dec_quo_p10 (unsigned __int128 v, i64 k, u64 *lost);

// Shrink a 128-bit product magnitude until it fits a coefficient, then pack it with the given exponent and sign.
static inline __attribute__((always_inline)) i64 dec_mul_size (int neg, u64 hi, u64 lo, i64 e) {
	if (hi || (lo >> 63)) {
		if (!hi) {
			lo /= 10;
			e += 1;
		} else {
			i64 digits = ((i64)(69 - __builtin_clzll(hi)) * 77) >> 8;
			e += digits;
			unsigned __int128 v = ((unsigned __int128)hi << 64) | lo;
			if (digits > 0 && digits < 20) {
				u64 rem;
				lo = dec_recip_div(v, digits, &rem);
			} else {
				u64 lost = 0;
				lo = (u64)dec_quo_p10(v, digits, &lost);
			}
		}
	}
	return dec_new_fast(neg ? -(i64)lo : (i64)lo, e);
}

// Divide a 128-bit magnitude by 10^k, k in 1..36. The sticky remainder only needs to be zero or not.
static inline __attribute__((always_inline)) unsigned __int128 dec_quo_p10 (unsigned __int128 v, i64 k, u64 *lost) {
	if (k > 19) {
		u64 lost_hi = 0, lost_lo = 0;
		unsigned __int128 q = dec_quo_p10(v, 19, &lost_hi);
		q = dec_quo_p10(q, k - 19, &lost_lo);
		*lost = lost_hi | lost_lo;
		return q;
	}
	u64 d = (u64)dec_p10_table[k];
	u64 hi = (u64)(v >> 64), lo = (u64)v;
	if (!hi) {
		u64 q = lo / d;
		*lost = lo != q * d;
		return q;
	}
	if (hi < d) {
		u64 rem;
		u64 q = dec_divlu(hi, lo, d, &rem);
		*lost = rem != 0;
		return q;
	}
	u64 qhi = hi / d, rhi = hi - qhi * d, rem;
	u64 qlo = dec_divlu(rhi, lo, d, &rem);
	*lost = rem != 0;
	return ((unsigned __int128)qhi << 64) | qlo;
}

// Pack an unrounded fused sum the way GitHub multiply_size then new does.
static inline i64 dec_pack_fused (__int128 sum, i64 e);

// Quotient and remainder of a 128-bit magnitude divided by 10^k, for k in 1..24.
static inline __attribute__((always_inline)) unsigned __int128 dec_divmod_p10 (unsigned __int128 m, i64 k, unsigned __int128 *rem) {
	if (k <= 19) {
		u64 r;
		u64 q = dec_recip_div(m, k, &r);
		*rem = r;
		return q;
	}
	u64 r1;
	unsigned __int128 q1 = dec_recip_div(m, 19, &r1);
	u64 r2;
	unsigned __int128 q2 = dec_recip_div(q1, k - 19, &r2);
	*rem = (unsigned __int128)r1 + (unsigned __int128)r2 * (unsigned __int128)dec_p10_table[19];
	return q2;
}

// Round an unrounded fused sum once, half away from zero, matching the GitHub multiply-add value.
// One division decides the kept digits. A second division runs only when that round no longer fits.
hot i64 dec_pack_fused_fast (__int128 c, i64 e) {
	if (!c) return 0;
	if (e >= -127 && e <= 127 && c >= DEC_COF_MIN && c <= DEC_COF_MAX)
		return cof_to_dec((i64)c) | exp_to_dec(e);
	if (e < -127) return dec_pack_fused(c, e);
	int neg = c < 0;
	__int128 m = neg ? -c : c;
	i64 k = ((unsigned __int128)m >> 64) ? dec_digits128(m) - 17 : dec_udigits64((u64)m) - 17;
	if (k <= 0) return num_pack128(c, e);
	if (k > 24) return dec_pack_fused(c, e);
	unsigned __int128 mag = (unsigned __int128)m;
	unsigned __int128 limit = (unsigned __int128)(DEC_COF_MAX + neg);
	/* Rounding past the top coefficient needs one extra dropped digit. The
	   threshold is tabulated through 19 digits and computed for 20 and 21. */
	if (k < 20) {
		if (mag >= (unsigned __int128)dec_round_at[neg][k]) k++;
	} else if (k <= 21) {
		unsigned __int128 pwr = (unsigned __int128)dec_p10_table[k];
		if (mag >= limit * pwr + pwr / 2) k++;
	}
	{
		unsigned __int128 rem, p = (unsigned __int128)dec_p10_table[k], q;
		if (!(mag >> 64) && k <= 18) {
			u64 d = (u64)p, v = (u64)mag, r;
			q = v / d;
			r = v - (u64)q * d;
			rem = r;
		} else q = dec_divmod_p10(mag, k, &rem);
		q += rem >= p - rem;
		if (q <= limit) {
			e += k;
			if (e > 127) return IS_NIL;
			i64 s = (i64)q;
			return s ? cof_to_dec(neg ? -s : s) | exp_to_dec(e) : 0;
		}
	}
	for (;;) {
		unsigned __int128 rem, p = (unsigned __int128)dec_p10_table[k], q;
		if (!(mag >> 64) && k <= 18) {
			u64 d = (u64)p, v = (u64)mag, r;
			q = v / d;
			r = v - (u64)q * d;
			rem = r;
		} else q = dec_divmod_p10(mag, k, &rem);
		q += rem >= p - rem;
		if (q <= limit) {
			e += k;
			if (e > 127) return IS_NIL;
			i64 s = (i64)q;
			return s ? cof_to_dec(neg ? -s : s) | exp_to_dec(e) : 0;
		}
		if (k >= 24) return dec_pack_fused(c, e);
		k++;
	}
}

// Pack an unrounded fused sum the way GitHub multiply_size then new does.
static inline i64 dec_pack_fused (__int128 sum, i64 e) {
	if (!sum) return 0;
	int neg = sum < 0;
	unsigned __int128 mag = neg ? (unsigned __int128)(-sum) : (unsigned __int128)sum;
	return dec_mul_size(neg, (u64)(mag >> 64), (u64)mag, e);
}

// Return true when v is a plain number or null.
static inline int any_dec_nil (i64 v) {
	return !any_is_nan(v) || v == IS_NIL;
}

// Negate a dec64 coefficient; null stays null, and the most negative coefficient is packed through num_pack64.
static inline i64 dec_neg_num (i64 v) {
	if (v == IS_NIL) return IS_NIL;
	i64 c = v >> 8;
	if (c != DEC_COF_MIN) return cof_to_dec(-c) | (v & 0xFF);
	return num_pack64(36028797018963968LL, (i08)v);
}

// Compute a*b/d on dec64 coefficients so the quotient rounds once.
fused_wide dec_mul_div (i64 a, i64 b, i64 d) {
	i64 ca = a >> 8, ea = (i08)a, cb = b >> 8, eb = (i08)b, cd = d >> 8, ed = (i08)d;
	if (ea == -128 || eb == -128) {
		i64 oc = ea == -128 ? cb : ca;
		i64 oe = ea == -128 ? eb : ea;
		if (ea == -128 && eb == -128) return IS_NIL;
		return oc || oe == -128 ? IS_NIL : 0;
	}
	if (!ca || !cb) return 0;
	if (ed == -128 || !cd) return IS_NIL;
	if (ea == 0 && eb == 0 && ed == 0) {
		i64 prod;
		if (!__builtin_mul_overflow(ca, cb, &prod) && prod >= DEC_COF_MIN && prod <= DEC_COF_MAX)
			return any_to_div(prod ? cof_to_dec(prod) : 0, d);
	}
	i64 e = ea + eb - ed;
	int neg = (ca < 0) ^ (cb < 0) ^ (cd < 0);
	u64 xa = ca < 0 ? 0 - (u64)ca : (u64)ca;
	u64 xb = cb < 0 ? 0 - (u64)cb : (u64)cb;
	u64 xd = cd < 0 ? 0 - (u64)cd : (u64)cd;
	unsigned __int128 prod = (unsigned __int128)xa * xb;
	u64 hi = (u64)(prod >> 64), lo = (u64)prod;
	i64 bits = dec_clz128(hi, lo) - __builtin_clzll(xd) - 3;
	i64 digits = (bits * 77) >> 8;
	e -= digits;
	if (digits < -19 || digits > 38) return any_to_div(any_to_mul(a, b), d);
	if (digits < 0) xd *= (u64)dec_p10_table[-digits];
	else dec_scale128(&hi, &lo, digits);
	u64 q = dec_div128(hi, lo, xd);
	return dec_new_fast(neg ? -(i64)q : (i64)q, e);
}

// Wide multiply-add: the exact sum does not fit in 128 bits. Scale, drop digits with a sticky
// remainder, then shrink through dec_new_github, matching github.com/douglascrockford/DEC64.
static inline i64 dec_mul_add_wide (i64 a, i64 b, i64 c) {
	i64 ca = a >> 8, ea = (i08)a, cb = b >> 8, eb = (i08)b, cc = c >> 8, ec = (i08)c;
	int neg_p = (ca < 0) != (cb < 0);
	u64 xa = ca < 0 ? 0 - (u64)ca : (u64)ca;
	u64 xb = cb < 0 ? 0 - (u64)cb : (u64)cb;
	unsigned __int128 prod = (unsigned __int128)xa * xb;
	u64 phi = (u64)(prod >> 64), plo = (u64)prod;
	i64 ep = ea + eb;
	if (!cc) return dec_mul_size(neg_p, phi, plo, ep);
	int neg_a = cc < 0;
	u64 ahi = 0, alo = cc < 0 ? 0 - (u64)cc : (u64)cc;
	u64 lost = 0;
	i64 gap = ep - ec;
	if (gap) {
		if (gap < 0) {
			gap = -gap;
			int tn = neg_p; neg_p = neg_a; neg_a = tn;
			u64 th = phi, tl = plo;
			phi = ahi; plo = alo;
			ahi = th; alo = tl;
			ep = ec;
		}
		i64 avail = ((i64)(dec_clz128(phi, plo) - 4) * 77) >> 8;
		i64 scale = avail < gap ? avail : gap;
		if (scale < 0) scale = 0;
		ep -= scale;
		gap -= scale;
		if (scale) dec_scale128(&phi, &plo, scale);
		if (gap) {
			if (gap > 36) gap = 36;
			if (!ahi && gap < 20) {
				u64 p = (u64)dec_p10_table[gap];
				u64 q = alo / p;
				lost = alo != q * p;
				alo = q;
			} else if (!ahi) {
				lost = alo != 0;
				alo = 0;
			} else if (gap < 20 && ahi < (u64)dec_p10_table[gap]) {
				u64 p = (u64)dec_p10_table[gap];
				u64 rem;
				alo = dec_divlu(ahi, alo, p, &rem);
				ahi = 0;
				lost = rem != 0;
			} else {
				unsigned __int128 v = ((unsigned __int128)ahi << 64) | alo;
				unsigned __int128 q = dec_quo_p10(v, gap, &lost);
				ahi = (u64)(q >> 64);
				alo = (u64)q;
			}
		}
	}
	u64 rhi, rlo;
	if (neg_p == neg_a) {
		unsigned __int128 sum = (((unsigned __int128)phi << 64) | plo) + (((unsigned __int128)ahi << 64) | alo);
		rlo = (u64)sum;
		rhi = (u64)(sum >> 64);
	} else {
		unsigned __int128 left = ((unsigned __int128)phi << 64) | plo;
		unsigned __int128 right = ((unsigned __int128)ahi << 64) | alo;
		if (lost) right += 1;
		if (left >= right) {
			unsigned __int128 diff = left - right;
			rlo = (u64)diff;
			rhi = (u64)(diff >> 64);
		} else {
			unsigned __int128 diff = right - left;
			rlo = (u64)diff;
			rhi = (u64)(diff >> 64);
			neg_p = neg_a;
		}
	}
	unsigned __int128 mag = ((unsigned __int128)rhi << 64) | rlo;
	if (rhi >> 63) return dec_mul_size(neg_p, rhi, rlo, ep);
	return dec_pack_fused_fast(neg_p ? -(__int128)mag : (__int128)mag, ep);
}

// Compute a*b+c on dec64 coefficients so the sum rounds once; a zero product returns c.
fused_wide dec_mul_add (i64 a, i64 b, i64 c) {
	if (((a | b | c) & 0xFF) == 0) {
		i64 ca = a >> 8, cb = b >> 8, cc = c >> 8;
		__int128 prod = (__int128)ca * cb;
		i64 sum;
		if (prod >= DEC_COF_MIN && prod <= DEC_COF_MAX
			&& !__builtin_add_overflow((i64)prod, cc, &sum)
			&& sum >= DEC_COF_MIN && sum <= DEC_COF_MAX)
			return sum ? cof_to_dec(sum) : 0;
	}
	i64 ca = a >> 8, ea = (i08)a, cb = b >> 8, eb = (i08)b, cc = c >> 8, ec = (i08)c;
	if (ec == -128) return IS_NIL;
	if (ea == -128 || eb == -128) {
		i64 oc = ea == -128 ? cb : ca;
		i64 oe = ea == -128 ? eb : ea;
		if (oe == -128 || oc) return IS_NIL;
		return cc ? c : 0;
	}
	if (!ca || !cb) return cc ? c : 0;
	__int128 prod = (__int128)ca * cb;
	i64 ep = ea + eb;
	if (!cc) return dec_pack_fused(prod, ep);
	i64 gap = ep - ec;
	__int128 sum;
	i64 e;
	if (gap == 0) {
		sum = prod + cc;
		e = ep;
	} else if (gap > 0 && gap <= 38) {
		__int128 scaled;
		if (__builtin_mul_overflow(prod, dec_p10_table[gap], &scaled)) return dec_mul_add_wide(a, b, c);
		sum = scaled + cc;
		e = ec;
	} else if (gap < 0 && gap >= -38) {
		__int128 scaled;
		if (__builtin_mul_overflow((__int128)cc, dec_p10_table[-gap], &scaled)) return dec_mul_add_wide(a, b, c);
		sum = prod + scaled;
		e = ep;
	} else return dec_mul_add_wide(a, b, c);
	return dec_pack_fused_fast(sum, e);
}

// Fused multiply-divide when all three arguments are numbers or null, otherwise divide the product.
fused_wide any_mul_div (i64 a, i64 b, i64 c) {
	if (any_dec_nil(a) && any_dec_nil(b) && any_dec_nil(c)) return dec_mul_div(a, b, c);
	return any_to_div(any_to_mul(a, b), c);
}
// Fused multiply-add when all three arguments are numbers or null, otherwise add the product.
fused_wide any_mul_add (i64 a, i64 b, i64 c) {
	if (any_dec_nil(a) && any_dec_nil(b) && any_dec_nil(c)) return dec_mul_add(a, b, c);
	return any_to_add(any_to_mul(a, b), c);
}
// Fused multiply-subtract when all three arguments are numbers or null, otherwise subtract c from the product.
fused_wide any_mul_sub (i64 a, i64 b, i64 c) {
	if (any_dec_nil(a) && any_dec_nil(b) && any_dec_nil(c)) return dec_mul_add(a, b, dec_neg_num(c));
	return any_to_sub(any_to_mul(a, b), c);
}
// Compute a - b*c, fused when all three arguments are numbers or null.
fused_wide any_sub_mul (i64 a, i64 b, i64 c) {
	if (any_dec_nil(a) && any_dec_nil(b) && any_dec_nil(c)) return dec_mul_add(b, dec_neg_num(c), a);
	return any_to_sub(a, any_to_mul(b, c));
}
#undef fused_fn
#undef fused_wide
#else
// Fused multiply-divide when all three arguments are numbers or null, otherwise divide the product.
i64 any_mul_div (i64 a, i64 b, i64 c);
// Fused multiply-add when all three arguments are numbers or null, otherwise add the product.
i64 any_mul_add (i64 a, i64 b, i64 c);
// Fused multiply-subtract when all three arguments are numbers or null, otherwise subtract c from the product.
i64 any_mul_sub (i64 a, i64 b, i64 c);
// Compute a - b*c, fused when all three arguments are numbers or null.
i64 any_sub_mul (i64 a, i64 b, i64 c);
#endif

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

// find or append a key in a small object; returns 0 when the general lookup must handle it.
// Raw float fields, single-character keys and other key types use the general lookup.
hot int obj_write_fast (i64 key, i64 container, p64 *slot, p64 obj, i64 *pos) {
	if (!any_is_sub(container)) return 0;
	if (!obj) obj = any_to_val(container, p64);
	i64 n = len_to_get(obj, i64);
	p64 mem = mem_to_get(obj, p64);
	if (!mem || n >= 8) return 0;
	i64 cap = blk_size(mem) / 16;
	p64 keys = mem + cap;
	for (i64 i = 0; i < n; i++) {
		i64 k = keys[i];
		if (k == key) {
			*slot = &mem[i];
			if (pos) *pos = i;
			return 1;
		}
		if (!any_is_str(key) || !any_is_str(k) || any_is_chr(key) || any_is_chr(k)) return 0;
		p64 x = any_to_val(key, p64), y = any_to_val(k, p64);
		i64 len = len_to_get(x, i64);
		if (len != len_to_get(y, i64)) continue;
		s32 a = mem_to_get(x, s32), b = mem_to_get(y, s32);
		i64 j = 0;
		while (j < len && a[j] == b[j]) j++;
		if (j == len) {
			*slot = &mem[i];
			if (pos) *pos = i;
			return 1;
		}
	}
	if (n >= cap) return 0;
	if (obj[0] & 1) obj[0] = 0;
	mem[n] = IS_NIL;
	keys[n] = key;
	len_to_set(obj, n + 1);
	*slot = &mem[n];
	if (pos) *pos = n;
	return 1;
}

// a property site passes the position its key was found at last time, read from *pos, so a hit (the same
// key object there) leaves *pos as it is
hot i64 any_to_key (i64 key, i64 container, p64 *slot, p64 obj, i64 *pos, i64 hint, i64 writable) {
	if (writable && obj_write_fast(key, container, slot, obj, pos)) return **slot;
	if (obj && hint >= 0 && hint < len_to_get(obj, i64)) {
		p64 mem = mem_to_get(obj, p64);
		if (mem[blk_size(mem) / 16 + hint] == key) {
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
// Load a stored result for whole-number arguments of a memoized function; return 1 on a hit and write the value to *out.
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
// Store a pure function's result for whole-number arguments, growing the table when needed.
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
// Search a shape for a key, store the packed position in the shared cache, and return pos<<1|raw or -1.
i64 pc_fill (i64 shape, i64 key);
// Return the cached packed position of key in shape, filling the slot on a miss.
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
// Read a shaped object's field by key, or null when the receiver is not a shaped object or the field is missing or raw.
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
// Read one chain link using the shape and position cached in site, filling that cache on a miss.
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
// Write a shaped object's field at the cached position, otherwise store through the general lookup.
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
// Read an object field as a double, filling site with the shape, position, and raw flag.
f64 key_get_f64_wide (i64 key, i64 container, fsite *site);
// If v is a shaped object whose key holds a float, mark that field raw and store its position in *pos; return 1 on success.
i64 fast_learn (i64 v, i64 key, i64 *pos);
// Return the interned shape of a constructed object, or 0 when the object has no shape.
i64 sub_shape_new (p64 obj);
// Write a double into an object field, storing it raw when the field can hold one, and fill site.
void key_set_f64_wide (i64 key, i64 container, fsite *site, f64 v);
// Read an object field as a double from the cached shape, otherwise take the wide path.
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
// Write a double into a raw field at the cached shape, otherwise take the wide path.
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

// Whether the values a loop starts with hold floats, which picks the loop that keeps float fields raw.
// The budget bounds the search and ends it on cycles; both loops give the same results.
static inline int lf_float_scan (i64 v, int depth, int *budget) {
	if (any_is_flt(v)) return 1;
	int sub = any_is_sub(v);
	if ((!sub && !any_is_mem(v)) || depth > 6 || *budget <= 0) return 0;
	p64 obj = any_to_val(v, p64);
	if (!sub && arr_is_raw(obj)) return arr_is_f64(obj) && arr_raw_len(obj) > 0;
	p64 mem = mem_to_get(obj, p64);
	i64 len = len_to_get(obj, i64);
	if (!mem || len <= 0) return 0;
	i64 cap = sub ? blk_size(mem) / 16 : 0;
	if (sub && len > cap) len = cap;
	for (i64 i = 0; i < len && *budget > 0; i++) {
		--*budget;
		i64 x = mem[i];
		if (sub && key_is_flt(mem[cap + i])) return 1;
		if (any_is_flt(x)) return 1;
		if (any_is_obj(x) && lf_float_scan(x, depth + 1, budget)) return 1;
	}
	return 0;
}

// Return true when v or a nested array or object holds a float, searching at most 256 elements.
static inline int lf_float_values (i64 v) {
	int budget = 256;
	return lf_float_scan(v, 0, &budget);
}

// an array element at an integer index within its length, or a write just past it while the array's
// block has room (an array's memory is always a heap block, or null when it never had any)
hot i64 any_to_idx (i64 index, i64 container, p64 *slot, p64 writable) {
	if (writable && any_is_sub(container) && obj_write_fast(index, container, slot, 0, 0)) return **slot;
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
		if (writable && i == n && mem && n < (u64)blk_size(mem) / sizeof(i64)) {
			mem[n] = IS_NIL;
			len_to_set(obj, n + 1);
			*slot = &mem[n];
			return IS_NIL;
		}
	}
	return any_to_idx_wide(index, container, slot, writable);
}

// the same fast paths as calls, for code that runs once, where inlining them only costs compile time.
// Generated code switches to them with #include "runtime-noinline.h" and back with #include "runtime-inline.h".
// Out-of-line add or subtract of two dec64 values, subtracting when sign is negative.
i64 num_add_cold (i64 a, i64 b, i64 sign);
// Out-of-line compare of two dec64 values, returning -1, 0, or 1.
i64 num_cmp_cold (i64 a, i64 b);
// Out-of-line order of two values, returning -1, 0, or 1.
int val_order_cold (i64 a, i64 b);
// Out-of-line truthiness of a value.
i64 any_truthy_cold (i64 v);
// Out-of-line add of two values, concatenating strings.
i64 any_to_add_cold (i64 a, i64 b);
// Out-of-line subtract of two values.
i64 any_to_sub_cold (i64 a, i64 b);
// Out-of-line less-than comparison, returning a boolean.
i64 any_to_ltn_cold (i64 a, i64 b);
// Out-of-line greater-than comparison, returning a boolean.
i64 any_to_gtn_cold (i64 a, i64 b);
// Out-of-line less-or-equal comparison, returning a boolean.
i64 any_to_lte_cold (i64 a, i64 b);
// Out-of-line greater-or-equal comparison, returning a boolean.
i64 any_to_gte_cold (i64 a, i64 b);
// Out-of-line equality of two values.
int val_eq_cold (i64 a, i64 b);
// Out-of-line equality comparison, returning a boolean.
i64 any_to_cmp_cold (i64 a, i64 b);
// Out-of-line inequality comparison, returning a boolean.
i64 any_to_ump_cold (i64 a, i64 b);
// Out-of-line multiply of two values.
i64 any_to_mul_cold (i64 a, i64 b);
// Out-of-line divide of two values.
i64 any_to_div_cold (i64 a, i64 b);
// Out-of-line remainder of two values.
i64 any_to_mod_cold (i64 a, i64 b);
// Out-of-line object behind a value.
p64 any_to_obj_cold (i64 v, i64 writable);
// Out-of-line key lookup on an object.
i64 any_to_key_cold (i64 key, i64 container, p64 *slot, p64 obj, i64 *pos, i64 hint, i64 writable);
// Out-of-line index lookup on an array, object, or string.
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
		if (writable && (u64)i == n && mem && n < (u64)blk_size(mem) / sizeof(i64)) {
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
// Store v at integer index i of container through the general element path.
void idx_put_i (i64 container, i64 i, i64 v);
// Return 1 when v is already a raw integer array, or when an empty array was just marked as one; otherwise 0.
int arr_int_ready (i64 v);
// Grow a raw integer array and store v at its new end. The caller has already checked that i is that end.
int idx_grow_raw_i (i64 container, i64 v);
// Finish a raw integer store that the spare-capacity append did not take: a negative index, or a grow.
int idx_put_raw_i_slow (i64 container, i64 i, i64 v);
// Store integer v raw at i of a raw integer array when that write fits, growing at the end; return 0 otherwise.
// A write at the current length with spare capacity stays here, so a dense fill does not call out.
hot int idx_put_raw_i (i64 container, i64 i, i64 v) {
	p64 obj = any_to_val(container, p64);
	if (!arr_is_int(obj)) return 0;
	i64 n = arr_raw_len(obj);
	p64 mem = mem_to_get(obj, p64);
	if (i == n && (u64)n < arr_slot_cap(mem)) {
		mem[n] = v;
		obj[0] = (n + 1) << 2 | 3;
		return 1;
	}
	return idx_put_raw_i_slow(container, i, v);
}
// element-wise decimal add or subtract of two arrays, or of one array and a scalar.
// Equal-exponent pairs use SIMD; a mixed pair is aligned first when the scale fits, then the same add runs.
// Returns the first index it did not write, so a fast loop can resume when an array is short.
i64 num_add_map (p64 x, u64 nx, p64 y, u64 ny, p64 z, u64 nz, i64 from, i64 to, i64 sign);
// Add or subtract a scalar and an array element-wise into z, returning the first index it did not write.
i64 num_add_map_scalar (p64 x, u64 nx, i64 y, p64 z, u64 nz, i64 from, i64 to, i64 sign, i64 scalar_left);

// a flt site reads and writes an array element as f64, raw when the array holds them so
f64 idx_get_f64_wide (i64 index, i64 container);
// Write a double at an index, turning an empty array raw and growing a raw f64 array by one at its end.
void idx_set_f64_wide (i64 index, i64 container, f64 v);
// Read an array element as a double, loading raw f64 bits when the array holds them.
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
// Write a double into a raw f64 array at the index or just past its end, otherwise take the wide path.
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
			if (i == n && mem && n < (u64)blk_size(mem) / sizeof(i64)) {
				mem[n] = f64_to_bits(v);
				obj[0] = h + 4;
				return;
			}
		}
	}
	idx_set_f64_wide(index, container, v);
}
// Read a raw f64 array element at a proven integer index.
hot f64 idx_get_f64_i (i64 at, i64 container) {
	if (any_is_mem(container) && at >= 0) {
		p64 obj = any_to_val(container, p64), mem = mem_to_get(obj, p64);
		u64 i = (u64)at;
		if (arr_is_f64(obj) && i < (u64)arr_raw_len(obj)) return bits_to_f64(mem[i]);
		if (i < (u64)len_to_get(obj, i64)) return any_to_f64(mem[i]);
	}
	return idx_get_f64_wide(int_to_any(at), container);
}
// Write a raw f64 array element at a proven integer index.
hot void idx_set_f64_i (i64 at, i64 container, f64 v) {
	if (any_is_mem(container) && at >= 0) {
		p64 obj = any_to_val(container, p64), mem = mem_to_get(obj, p64);
		i64 h = obj[0];
		u64 i = (u64)at, n = (u64)(h >> 2);
		if ((h & 3) == 1) {
			if (i < n) {
				mem[i] = f64_to_bits(v);
				return;
			}
			if (i == n && mem && n < (u64)blk_size(mem) / sizeof(i64)) {
				mem[n] = f64_to_bits(v);
				obj[0] = h + 4;
				return;
			}
		}
	}
	idx_set_f64_wide(int_to_any(at), container, v);
}

// the runtime functions generated code calls
// Copy a stack frame onto the heap if it is not already there, and mark its memory as position-addressed.
p64 frame_to_heap (p64 frame);
// Return pax unchanged; rax and rbx are unused.
p64 new_to_del (i64 rax, i64 rbx, p64 pax);
// Stub callable stored on a boxed number; it returns null.
i64 fun_of_num (i64 arc, p64 arv, p64 are);
// Stub callable stored on a string object; it returns null.
i64 fun_of_str (i64 arc, p64 arv, p64 are);
// Stub callable stored on an array; it returns null.
i64 fun_of_mem (i64 arc, p64 arv, p64 are);
// Stub callable stored on an object; it returns null.
i64 fun_of_sub (i64 arc, p64 arv, p64 are);
// Receiver of the current method call, so a shared method can see its object.
i64 call_recv_get (void);
void call_recv_set (i64 v);
// Shared regex.test function and its property key.
i64 rex_test_value (void);
i64 rex_test_key (void);
// Build a regex object with source, flags, and the shared test method.
// cap is at least 3; spare slots keep the first added properties in the inline block.
hot i64 rex_new (p64 rex, i64 source, i64 flags, i64 source_key, i64 flags_key, i64 cap) {
	p64 mem;
	if (cap < 3) cap = 3;
	p64 obj = cap == 3 ? sub_lit_new(3, &mem) : sub_cap_new(3, cap, &mem);
	env_to_set(obj, 0);
	// The object's own header word [-1] holds the compiled pattern.
	obj[-1] = (i64)rex;
	mem[0] = source;
	mem[1] = flags;
	mem[2] = rex_test_value();
	mem[cap] = source_key;
	mem[cap + 1] = flags_key;
	mem[cap + 2] = rex_test_key();
	if (cap > 3) {
		for (i64 i = 3; i < cap; i++) {
			mem[i] = 0;
			mem[cap + i] = 0;
		}
	}
	fun_to_set(obj, (i64)&fun_of_sub);
	return sub_to_any(obj);
}
hot i64 rex_lit (p64 rex, i64 source, i64 flags, i64 source_key, i64 flags_key) {
	return rex_new(rex, source, flags, source_key, flags_key, 3);
}
// Reuse one regex object when the program never observes identity or mutation.
hot i64 rex_lit_hold (p64 rex, i64 source, i64 flags, i64 source_key, i64 flags_key, p64 slot) {
	if (*slot) return *slot;
	*slot = rex_lit(rex, source, flags, source_key, flags_key);
	return *slot;
}
// Widen the static-site address span to include this store.
void ally_static_touch (p64 store, i64 words);
// Lay out a static object in store, whose first two words are the heap-style header.
// Returns the object payload, the same pointer generated code uses as rbp.
hot p64 sub_static_obj (p64 store, i64 n) {
	i64 cap = n < 2 ? 2 : n;
	i64 slot_bytes = cap * 16;
	ally_static_touch(store, 10 + cap * 2);
	p64 obj = store + 2;
	p64 mem = obj + 6;
	obj[-2] = 48 + slot_bytes;
	obj[-1] = 0;
	mem[-2] = slot_bytes;
	mem[-1] = 0;
	env_to_set(obj, 0);
	mem_to_set(obj, mem);
	len_to_set(obj, n);
	fun_to_set(obj, (i64)&fun_of_sub);
	blk_kind_set(obj, KIND_SUB);
	return obj;
}
// Fill a static regex object: compiled pattern in the header, then source, flags, and test.
hot void rex_static_fill (p64 store, p64 rex, i64 source, i64 flags, i64 source_key, i64 flags_key) {
	p64 obj = sub_static_obj(store, 3);
	p64 mem = obj + 6;
	obj[-1] = (i64)rex;
	mem[0] = source;
	mem[1] = flags;
	mem[2] = rex_test_value();
	mem[3] = source_key;
	mem[4] = flags_key;
	mem[5] = rex_test_key();
}
// Convert a value to a string; a string is returned as itself, and a character becomes a one-character string.
i64 any_to_str (i64 v);
// Concatenate two strings, or convert both values to text and join them.
i64 any_to_seq (i64 a, i64 b);
// Append onto a string whose object is uniquely owned, growing that object in place when the buffer allows it.
i64 any_to_add_owned (i64 a, i64 b);
// Convert v to the type named by kind: 9 int, 3 number, 4 float, 5 string, 8 boolean, 6 array.
i64 any_to_cast (i64 v, i64 kind);
// Box v in a one-slot object tagged as a number or a string according to kind.
p64 any_to_box (i64 v, i64 kind);
// Raise a to the power b: floats use libm, an integer exponent uses square-and-multiply, and other cases use wide decimal.
i64 any_to_pow (i64 a, i64 b);
// Bitwise OR of the integer parts of a and b; a tagged operand returns null.
i64 any_to_nor_wide (i64 a, i64 b);
// Bitwise XOR of the integer parts of a and b; a tagged operand returns null.
i64 any_to_xor_wide (i64 a, i64 b);
// Bitwise AND of the integer parts of a and b; a tagged operand returns null.
i64 any_to_and_wide (i64 a, i64 b);
// Left-shift the 32-bit integer part of a by b; a bad count or tagged a returns null.
i64 any_to_sal_wide (i64 a, i64 b);
// Arithmetic right-shift the 32-bit integer part of a by b; a bad count or tagged a returns null.
i64 any_to_sar_wide (i64 a, i64 b);
// Logical right-shift the 32-bit integer part of a by b; a bad count or tagged a returns null.
i64 any_to_slr_wide (i64 a, i64 b);
// Bitwise complement of the integer part of a; a tagged operand returns null.
i64 any_to_not_wide (i64 a, i64 b);
// bitwise operators use the integer part; whole numbers skip the conversion
hot i64 any_to_nor (i64 a, i64 b) {
	if (((a | b) & 0xFF) == 0) return cof_to_dec((a >> 8) | (b >> 8));
	return any_to_nor_wide(a, b);
}
// Bitwise XOR of a and b; whole numbers skip the conversion.
hot i64 any_to_xor (i64 a, i64 b) {
	if (((a | b) & 0xFF) == 0) return cof_to_dec((a >> 8) ^ (b >> 8));
	return any_to_xor_wide(a, b);
}
// Bitwise AND of a and b; whole numbers skip the conversion.
hot i64 any_to_and (i64 a, i64 b) {
	if (((a | b) & 0xFF) == 0) return cof_to_dec((a >> 8) & (b >> 8));
	return any_to_and_wide(a, b);
}
// Arithmetic right shift of a by b, using 32-bit integer parts; a count outside 0..63 returns null.
hot i64 any_to_sar (i64 a, i64 b) {
	if (((a | b) & 0xFF) == 0) {
		i64 s = b >> 8;
		if (s < 0 || s > 63) return IS_NIL;
		return cof_to_dec((i64)((int32_t)(a >> 8) >> (s & 31)));
	}
	return any_to_sar_wide(a, b);
}
// Left shift of a by b, using 32-bit integer parts; a count outside 0..63 returns null.
hot i64 any_to_sal (i64 a, i64 b) {
	if (((a | b) & 0xFF) == 0) {
		i64 s = b >> 8;
		if (s < 0 || s > 63) return IS_NIL;
		return cof_to_dec((i64)(int32_t)((uint32_t)(int32_t)(a >> 8) << (s & 31)));
	}
	return any_to_sal_wide(a, b);
}
// Left shift of a by b, the same operation as any_to_sal.
hot i64 any_to_sll (i64 a, i64 b) { return any_to_sal(a, b); }
// Logical right shift of a by b, using 32-bit integer parts; a count outside 0..63 returns null.
hot i64 any_to_slr (i64 a, i64 b) {
	if (((a | b) & 0xFF) == 0) {
		i64 s = b >> 8;
		if (s < 0 || s > 63) return IS_NIL;
		return cof_to_dec((i64)((uint32_t)(int32_t)(a >> 8) >> (s & 31)));
	}
	return any_to_slr_wide(a, b);
}
// Bitwise complement of a; a whole number skips the conversion. The second argument is unused.
hot i64 any_to_not (i64 a, i64 b) {
	(void)b;
	if ((a & 0xFF) == 0) return cof_to_dec(~(a >> 8));
	return any_to_not_wide(a, b);
}
// Return true when a and b are deeply equal, comparing array and object contents.
i64 any_to_cmq (i64 a, i64 b);
// Return true when a and b are not deeply equal.
i64 any_to_umq (i64 a, i64 b);
// Return the length of b when it is a function, array, object, or string; otherwise null. a is unused.
i64 any_to_len (i64 a, i64 b);
// Return the keys of an object, or the indexes of an array; otherwise null.
i64 any_to_map (i64 a, i64 b);
// Return the type name of a as a string: null, boolean, function, string, array, object, float, or number.
i64 any_to_tof (i64 a, i64 b);
// Return true when a is in b: a substring, an array element, or an object key.
i64 any_to_has (i64 a, i64 b);
// Return true when a is an instance of b, walking the parent-class chain.
i64 any_to_iof (i64 a, i64 b);
// Link sub as a subclass of sup_val and copy keys that sub does not already have.
void any_to_ext (p64 sub, i64 sup_val);
// Store pair[0] as the key and pair[1] as the value on obj, and return the stored value.
i64 any_to_dic (p64 obj, i64 pair);
// Return an array of the arguments from start to count, for a rest parameter.
i64 any_to_pat (i64 start, i64 count, p64 args);
// Return an array of the numbers from a through b inclusive, stepping by 1 or -1.
i64 any_to_gen (i64 a, i64 b);
// Spread src into an array or into call arguments at pos, turning a string into one-character strings; return how many elements were written.
i64 any_to_mat (i64 src, i64 unused, p64 arr_obj, p64 old_mem, i64 pos, i64 old_len);
// Copy each entry of src onto obj and return the object length.
i64 any_to_sat (i64 src, p64 obj);
// Return a new object with the entries of src whose keys are not in the n keys.
i64 any_to_rst (i64 src, p64 keys, i64 n);
// Yield a from a generator; b is unused.
i64 any_to_jmp (i64 a, i64 b);
// If value is a pending promise, suspend until it settles, then return the result or throw the rejection; otherwise return value.
i64 any_to_await (i64 value);
// Suspend the current generator, publishing value, and return null when it is resumed.
i64 any_to_yield (i64 value);
// Start an async function body on a fiber and return its result, or a promise if it awaits.
i64 ally_async (x64 body, i64 arc, p64 arv, p64 art);
// Create a generator object whose body runs when the generator is stepped.
i64 ally_gen (x64 body, i64 arc, p64 arv, p64 art);
// Resume a generator; return 1 and write the yielded value to *out, or return 0 when it finishes.
i64 gen_to_step (i64 gen, i64 *out);
// Run the program body as the main async function.
void ally_main (x64 body);
// Return a unchanged; separating a shared object is currently the identity.
i64 any_to_sep (i64 a, i64 b);
// Return the key at index i for a for-in loop: the object key, or i itself for an array.
i64 key_in_obj (p64 obj, i64 i, i64 v);
// Return the value at index i for a for-of loop.
i64 key_of_obj (p64 obj, i64 i, i64 v);
// Jump to the current try handler with val, or print an uncaught throw and exit.
void ally_throw (i64 val);
// Run pending jobs, tasks, and fibers until the loop is idle, then throw any unhandled rejection.
void ally_loop_drain (void);
// Return the console object with print, write, and clear, creating it on the first call.
i64 sys_console (void);
// Return the sys module, creating it on the first call.
i64 mod_sys (void);
// Return the math module, creating it on the first call.
i64 mod_math (void);
// Return the net module with stringify, parse, fetch, and serve, creating it on the first call.
i64 mod_net (void);
// Return the date module with now, creating it on the first call.
i64 mod_date (void);
// Return the performance module with now, creating it on the first call.
i64 mod_performance (void);
// Return the byte at index i of a string, or null when i is out of range.
i64 typ_str_charCodeAt (i64 arc, p64 arv);
// Build a string from the given character codes, or null when an argument is not a number.
i64 typ_str_fromCharCode (i64 arc, p64 arv);
// Return a slice of a string; negative positions count from the end, and the result is empty when the range is empty.
i64 typ_str_slice (i64 arc, p64 arv);
// Return the first index of needle in a string at or after from, or -1 when it is absent.
i64 typ_str_indexOf (i64 arc, p64 arv);
// Join array elements into one string, with an optional separator, converting each element to text.
i64 typ_str_join (i64 arc, p64 arv);
// Return a string with leading and trailing whitespace removed.
i64 typ_str_trim (i64 arc, p64 arv);
// Return a string with leading whitespace removed.
i64 typ_str_trimStart (i64 arc, p64 arv);
// Return a string with trailing whitespace removed.
i64 typ_str_trimEnd (i64 arc, p64 arv);
// Return the character at index i, counting from the end when i is negative, or null when out of range.
i64 typ_str_at (i64 arc, p64 arv);
// Return the one-character string at index i, or an empty string when i is out of range.
i64 typ_str_charAt (i64 arc, p64 arv);
// Return the code point starting at i, combining a surrogate pair, or null when i is out of range.
i64 typ_str_codePointAt (i64 arc, p64 arv);
// Build a string from the given code points, encoding values above U+FFFF as surrogate pairs, or null when a point is out of range.
i64 typ_str_fromCodePoint (i64 arc, p64 arv);
// Return true when needle occurs in the string at or after from.
i64 typ_str_includes (i64 arc, p64 arv);
// Return the last index of needle at or before from, or -1 when it is absent.
i64 typ_str_lastIndexOf (i64 arc, p64 arv);
// Return true when the string has prefix at position pos.
i64 typ_str_startsWith (i64 arc, p64 arv);
// Return true when the string has suffix ending at position end.
i64 typ_str_endsWith (i64 arc, p64 arv);
// Return the start index of the first regex match, or -1 when there is none.
i64 typ_str_search (i64 arc, p64 arv);
// Split a string on a string or regex separator, keeping at most limit pieces.
i64 typ_str_split (i64 arc, p64 arv);
// Replace the first occurrence of a string or regex needle, leaving the string unchanged when it is absent.
i64 typ_str_replace (i64 arc, p64 arv);
// Replace every occurrence of a string or regex needle; an empty string needle is inserted between characters.
i64 typ_str_replaceAll (i64 arc, p64 arv);
// Return the substring between two positions, clamping out-of-range positions and swapping them when start is after end.
i64 typ_str_substring (i64 arc, p64 arv);
// Return length characters from start; a negative start counts from the end.
i64 typ_str_substr (i64 arc, p64 arv);
// Return the string mapped to lower case.
i64 typ_str_toLowerCase (i64 arc, p64 arv);
// Return the string mapped to upper case, expanding U+00DF to SS.
i64 typ_str_toUpperCase (i64 arc, p64 arv);
// Return the string mapped to lower case; the mapping is the same for every locale.
i64 typ_str_toLocaleLowerCase (i64 arc, p64 arv);
// Return the string mapped to upper case; the mapping is the same for every locale.
i64 typ_str_toLocaleUpperCase (i64 arc, p64 arv);
// Pad the start of a string to the given length with fill, defaulting fill to a space.
i64 typ_str_padStart (i64 arc, p64 arv);
// Pad the end of a string to the given length with fill, defaulting fill to a space.
i64 typ_str_padEnd (i64 arc, p64 arv);
// Return the string repeated count times, or null when count is negative or the result would be too large.
i64 typ_str_repeat (i64 arc, p64 arv);
// Return the first string followed by every later string argument, or null when an argument is not a string.
i64 typ_str_concat (i64 arc, p64 arv);
// Compare two strings by UTF-8 bytes and return -1, 0, or 1.
i64 typ_str_localeCompare (i64 arc, p64 arv);
// Return the string unchanged when form is NFC, NFD, NFKC, NFKD, or omitted; otherwise null.
i64 typ_str_normalize (i64 arc, p64 arv);
// Return the string argument itself.
i64 typ_str_toString (i64 arc, p64 arv);
// Format any value as text, branching on the runtime tag. Numbers may take a radix.
i64 typ_var_toString (i64 arc, p64 arv);
// Format a decimal number as text, or null when the argument is not a decimal.
i64 typ_dec_toString (i64 arc, p64 arv);
// Format an observed int as text, or null when the argument is not a decimal number.
i64 typ_int_toString (i64 arc, p64 arv);
// Format a float as text, including IEEE inaccuracies, or null when the argument is not a float.
i64 typ_flt_toString (i64 arc, p64 arv);
// Format null, true, or false as text, or null for any other value.
i64 typ_nil_toString (i64 arc, p64 arv);
// Format an object, array, or regex as text, or null when the argument is not an object.
i64 typ_obj_toString (i64 arc, p64 arv);
// Return the string argument itself.
i64 typ_str_valueOf (i64 arc, p64 arv);
// Return true when the string has no unpaired surrogate.
i64 typ_str_isWellFormed (i64 arc, p64 arv);
// Return the string with every unpaired surrogate replaced by U+FFFD.
i64 typ_str_toWellFormed (i64 arc, p64 arv);
// Return 1e-16, the Number.EPSILON constant.
i64 typ_num_EPSILON (i64 arc, p64 arv);
// Return the largest exact dec64 integer, 2^55-1.
i64 typ_num_MAX_SAFE_INTEGER (i64 arc, p64 arv);
// Return the smallest exact dec64 integer, -2^55.
i64 typ_num_MIN_SAFE_INTEGER (i64 arc, p64 arv);
// Return the largest finite dec64 value.
i64 typ_num_MAX_VALUE (i64 arc, p64 arv);
// Return the smallest positive dec64 value, 1e-127.
i64 typ_num_MIN_VALUE (i64 arc, p64 arv);
// Return null, which is the Ally NaN value.
i64 typ_num_NaN (i64 arc, p64 arv);
// Return null; dec64 has no infinity.
i64 typ_num_POSITIVE_INFINITY (i64 arc, p64 arv);
// Return null; dec64 has no infinity.
i64 typ_num_NEGATIVE_INFINITY (i64 arc, p64 arv);
// Return true only when the argument is null, the Ally NaN.
i64 typ_num_isNaN (i64 arc, p64 arv);
// Return true when the argument is a dec64 number.
i64 typ_num_isFinite (i64 arc, p64 arv);
// Return true when the argument is a dec64 integer, including values that become integers after trailing zeros.
i64 typ_num_isInteger (i64 arc, p64 arv);
// Return true when the argument is an exact integer in the 56-bit coefficient range.
i64 typ_num_isSafeInteger (i64 arc, p64 arv);
// Parse the longest leading decimal number from a string into a dec64, or null when none is found.
i64 typ_num_parseFloat (i64 arc, p64 arv);
// Parse an integer from a string in the given radix, defaulting to 10 or 16 after 0x, and pack it as a dec64.
i64 typ_num_parseInt (i64 arc, p64 arv);
// Return the numeric argument itself, or null when it is tagged.
i64 typ_num_valueOf (i64 arc, p64 arv);
// Format a number in exponential form, with an optional count of digits after the point.
i64 typ_num_toExponential (i64 arc, p64 arv);
// Format a number with a fixed number of digits after the point; a float uses printf, and a large exponent uses exponential form.
i64 typ_num_toFixed (i64 arc, p64 arv);
// Format a number with the given significant digits, using exponential form when the exponent is outside the usual range.
i64 typ_num_toPrecision (i64 arc, p64 arv);
// Format a number as text in radix 10, or in another radix from 2 to 36.
i64 typ_num_toString (i64 arc, p64 arv);
// Format a number with one digit before the point and an exponent.
i64 typ_num_toScientific (i64 arc, p64 arv);
// Format a number with an exponent that is a multiple of three.
i64 typ_num_toEngineering (i64 arc, p64 arv);
// Format a number with optional places, group separator, group size, and decimal point.
i64 typ_num_format (i64 arc, p64 arv);
// Parse a whole string as one number, skipping an optional group separator and using the given decimal point.
i64 typ_num_fromString (i64 arc, p64 arv);
// Format a number with comma thousands separators and up to three fraction digits, dropping trailing zeros.
i64 typ_num_toLocaleString (i64 arc, p64 arv);

// Certified float: a decimal value and a bound on how far the float is from that decimal.
// Used only when a later observation is proven to match the decimal result.
typedef struct { f64 v, e; } cfv;

// Return the relative rounding unit 2^-51 used to bound a certified float.
hot f64 cf_unit (void) { return 0x1p-51; }
// Return a small absolute error bound for a decimal converted to a double.
hot f64 cf_derr (f64 x) { return fabs(x) * 2e-15 + 1e-28; }

// Pack a float value and its error bound into a certified float.
hot cfv cf_make (f64 v, f64 e) {
	cfv r;
	r.v = v;
	r.e = e;
	return r;
}

// Convert a decimal to a certified float whose bound covers the conversion; infinities get a huge bound.
hot cfv cf_dec (i64 d) {
	f64 v = any_to_f64(d);
	if (!isfinite(v)) return cf_make(v, 1e300);
	return cf_make(v, fabs(v) * cf_unit() + cf_derr(v));
}

// Convert a decimal to a certified float. A whole number that is exact in f64 keeps a zero bound.
hot cfv cf_num (i64 d) {
	if ((d & 0xFF) == 0) {
		i64 c = d >> 8;
		f64 v = (f64)c;
		if ((i64)v == c) return cf_make(v, 0);
	}
	return cf_dec(d);
}

// Convert a proven integer index or counter to a certified float, exact when f64 can hold it.
hot cfv cf_from_i (i64 k) {
	f64 v = (f64)k;
	if ((i64)v == k) return cf_make(v, 0);
	if (k >= DEC_COF_MIN && k <= DEC_COF_MAX) return cf_dec(cof_to_dec(k));
	return cf_make(v, fabs(v) * cf_unit() + cf_derr(v));
}

// Add two certified floats and grow the error bound by the operand bounds and the rounding of the sum.
hot cfv cf_add (cfv a, cfv b) {
	f64 v = a.v + b.v;
	return cf_make(v, a.e + b.e + fabs(v) * cf_unit() + cf_derr(v));
}

// Subtract two certified floats and grow the error bound by the operand bounds and the rounding of the difference.
hot cfv cf_sub (cfv a, cfv b) {
	f64 v = a.v - b.v;
	return cf_make(v, a.e + b.e + fabs(v) * cf_unit() + cf_derr(v));
}

// Multiply two certified floats and grow the error bound from the operand values, bounds, and rounding.
hot cfv cf_mul (cfv a, cfv b) {
	f64 v = a.v * b.v;
	f64 e = fabs(a.v) * b.e + fabs(b.v) * a.e + a.e * b.e + fabs(v) * cf_unit() + cf_derr(v);
	return cf_make(v, e);
}

// Divide two certified floats, returning a huge bound when the divisor interval includes zero or a value is not finite.
hot cfv cf_div (cfv a, cfv b) {
	f64 den = fabs(b.v) - b.e;
	if (!(den > 0) || !isfinite(a.v) || !isfinite(b.v)) return cf_make(0, 1e300);
	f64 v = a.v / b.v;
	f64 e = (a.e + fabs(v) * b.e) / den + fabs(v) * cf_unit() + cf_derr(v);
	return cf_make(v, e);
}

// Negate a certified float and keep its error bound.
hot cfv cf_neg (cfv a) { return cf_make(-a.v, a.e); }

// Square-root a certified float, returning a huge bound when the interval is not strictly positive.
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
// Return 1 when a is less than b, 0 when it is not, and -1 when the bounds cannot tell.
hot int cf_lt (cfv a, cfv b) {
	i64 ia, ib;
	if (cf_whole(a, &ia) && cf_whole(b, &ib)) return ia < ib;
	if (!isfinite(a.v) || !isfinite(b.v) || !isfinite(a.e) || !isfinite(b.e) || a.e > 1e-3 || b.e > 1e-3) return -1;
	if (a.v + a.e < b.v - b.e) return 1;
	if (a.v - a.e >= b.v + b.e) return 0;
	return -1;
}
// Return 1 when a is greater than or equal to b, 0 when it is not, and -1 when the bounds cannot tell.
hot int cf_ge (cfv a, cfv b) { return cf_le(b, a); }
// Return 1 when a is greater than b, 0 when it is not, and -1 when the bounds cannot tell.
hot int cf_gt (cfv a, cfv b) { return cf_lt(b, a); }

// Print the Ally toFixed text when every value in [lo, hi] formats to the same decimal text.
// Returns 0 when the interval is too wide, so the caller runs the decimal program.
int cf_fixed_print (f64 lo, f64 hi, int digits);
// Start capturing printed output and reset the captured clocks to null.
void cf_capture_begin (void);
// Stop capturing; on success, write the captured output to stdout.
void cf_capture_end (int success);
// Return date.now when wall is set, otherwise performance.now.
i64 cf_clock_now (int wall);
// Return the captured clock value at index.
i64 cf_clock_get (int index);
// Store a captured clock value at index.
void cf_clock_set (int index, i64 value);
// Append the printed form of the arguments, separated by spaces and ending with a newline, to the capture buffer.
void cf_capture_print (i64 argc, p64 argv);
// Return the worker count, the online CPU count clamped to 1..8.
int ally_threads (void);
// Run fn over [0, n), splitting the range across threads when n is at least 64 and more than one thread is available.
void ally_parallel_for (i64 n, void (*fn)(i64 i0, i64 i1, void *ctx), void *ctx);

// regex bytecode opcodes. The compile-time helper in src/compile-regex.c emits these words;
// the interpreter in runtime.c executes them on UTF-8 bytes.
#define REX_CHAR 1
#define REX_ANY 2
#define REX_CLASS 3
#define REX_BOL 4
#define REX_EOL 5
#define REX_WORDB 6
#define REX_NWORDB 7
#define REX_SAVE 8
#define REX_SPLIT 9
#define REX_JMP 10
#define REX_MATCH 11
#define REX_BACKREF 12
#define REX_LOOK 13
#define REX_LOOKRET 14
#define REX_BEHIND 15
#define REX_BEHINDRET 16
#define REX_PROGSAVE 17
#define REX_PROGLOOP 18
#define REX_REPEAT 19
#define REX_REPEAT_POSSESSIVE 20
#define REX_FLAG_G 1
#define REX_FLAG_I 2
#define REX_FLAG_M 4
#define REX_FLAG_S 8
#define REX_STEP_LIMIT 100000
#define REX_STACK_LIMIT 16384


// ARM64 can be compiled without NEON, so select it by the enabled instruction set.
#if !defined(__TINYC__) && defined(__ARM_NEON)
#define ALLY_NEON 1
#include <arm_neon.h>
#if !defined(__aarch64__) && !defined(_M_ARM64)
// 32-bit ARM NEON has no 64-bit lane comparison; compare the two halves instead.
hot uint64x2_t ally_neon_eq64 (uint64x2_t a, uint64x2_t b) {
	uint32x4_t e = vceqq_u32(vreinterpretq_u32_u64(a), vreinterpretq_u32_u64(b));
	return vreinterpretq_u64_u32(vandq_u32(e, vrev64q_u32(e)));
}
// Compare two signed 64-bit NEON lanes for equality, using the unsigned 64-bit compare.
hot int64x2_t ally_neon_eq64s (int64x2_t a, int64x2_t b) {
	return vreinterpretq_s64_u64(ally_neon_eq64(vreinterpretq_u64_s64(a), vreinterpretq_u64_s64(b)));
}
// Return nonzero when any 32-bit lane of a is nonzero.
hot uint32_t ally_neon_any32 (uint32x4_t a) {
	uint64x2_t v = vreinterpretq_u64_u32(a);
	return (vgetq_lane_u64(v, 0) | vgetq_lane_u64(v, 1)) != 0;
}
#else
#define ally_neon_eq64 vceqq_u64
#define ally_neon_eq64s vceqq_s64
#define ally_neon_any32 vmaxvq_u32
#endif
#endif

// Polymorphic shape lookup: compare four cached shapes together and select the packed field
// positions of the matching shape directly with the comparison masks.
#if !defined(__TINYC__) && defined(__AVX2__)
#include <immintrin.h>
#define POLY_AVX2 1
typedef struct { __m256i v; } poly_vec;
#elif defined(ALLY_NEON)
#define POLY_NEON 1
typedef struct { uint64x2_t a, b; } poly_vec;
#elif !defined(__TINYC__) && defined(__SSE2__)
#include <emmintrin.h>
#define POLY_SSE2 1
typedef struct { __m128i a, b; } poly_vec;
#else
typedef struct { u64 v[4]; } poly_vec;
#endif

// Load four 64-bit words into a poly_vec.
hot poly_vec poly_load (const u64 *p) {
	poly_vec r;
#if defined(POLY_AVX2)
	r.v = _mm256_loadu_si256((const __m256i *)p);
#elif defined(POLY_NEON)
	memcpy(&r, p, sizeof r);
#elif defined(POLY_SSE2)
	r.a = _mm_loadu_si128((const __m128i *)p);
	r.b = _mm_loadu_si128((const __m128i *)(p + 2));
#else
	memcpy(r.v, p, sizeof r.v);
#endif
	return r;
}

// Load four cached shapes into a poly_vec.
hot poly_vec poly_shapes (const i64 *h) {
	poly_vec r;
#if defined(POLY_AVX2)
	r.v = _mm256_loadu_si256((const __m256i *)h);
#elif defined(POLY_NEON)
	memcpy(&r, h, sizeof r);
#elif defined(POLY_SSE2)
	r.a = _mm_loadu_si128((const __m128i *)h);
	r.b = _mm_loadu_si128((const __m128i *)(h + 2));
#else
	memcpy(r.v, h, sizeof r.v);
#endif
	return r;
}

// Pack four pairs of field positions into 32-bit halves, clearing *ok when a position does not fit 32 bits.
hot poly_vec poly_pack (const i64 *a, const i64 *b, const i64 *h, i64 *ok) {
	u64 p[4];
	for (int e = 0; e < 4; e++) {
		u64 x = 0, y = 0;
		if (h[e] != -1) {
			x = (u64)a[e];
			y = b ? (u64)b[e] : 0;
			if ((x | y) > 0xffffffffULL) *ok = 0;
		}
		p[e] = (x & 0xffffffffULL) | ((y & 0xffffffffULL) << 32);
	}
	return poly_load(p);
}

// Compare shape s with four cached shapes and return a mask of the matching lanes.
hot poly_vec poly_match (i64 s, poly_vec h) {
	poly_vec r;
#if defined(POLY_AVX2)
	r.v = _mm256_cmpeq_epi64(_mm256_set1_epi64x(s), h.v);
#elif defined(POLY_NEON)
	uint64x2_t v = vdupq_n_u64((u64)s);
	r.a = ally_neon_eq64(v, h.a);
	r.b = ally_neon_eq64(v, h.b);
#elif defined(POLY_SSE2)
	__m128i v = _mm_set1_epi64x(s);
	__m128i a = _mm_cmpeq_epi32(v, h.a), b = _mm_cmpeq_epi32(v, h.b);
	r.a = _mm_and_si128(a, _mm_shuffle_epi32(a, _MM_SHUFFLE(2, 3, 0, 1)));
	r.b = _mm_and_si128(b, _mm_shuffle_epi32(b, _MM_SHUFFLE(2, 3, 0, 1)));
#else
	for (int e = 0; e < 4; e++) r.v[e] = h.v[e] == (u64)s ? ~0ULL : 0;
#endif
	return r;
}

// Return a poly_vec with every lane zero.
hot poly_vec poly_none (void) {
	poly_vec r;
	memset(&r, 0, sizeof r);
	return r;
}

// Return true when any lane of the match mask is set.
hot int poly_any (poly_vec m) {
#if defined(POLY_AVX2)
	return _mm256_movemask_pd(_mm256_castsi256_pd(m.v)) != 0;
#elif defined(POLY_NEON)
	uint64x2_t a = vorrq_u64(m.a, m.b);
	return (vgetq_lane_u64(a, 0) | vgetq_lane_u64(a, 1)) != 0;
#elif defined(POLY_SSE2)
	return _mm_movemask_epi8(_mm_or_si128(m.a, m.b)) != 0;
#else
	return (m.v[0] | m.v[1] | m.v[2] | m.v[3]) != 0;
#endif
}

// Select the packed field positions of the matching shape from the comparison mask.
hot u64 poly_pick (poly_vec m, poly_vec p) {
#if defined(POLY_AVX2)
	__m256i z = _mm256_and_si256(m.v, p.v);
	__m128i a = _mm_or_si128(_mm256_castsi256_si128(z), _mm256_extracti128_si256(z, 1));
	return (u64)_mm_cvtsi128_si64(a) | (u64)_mm_extract_epi64(a, 1);
#elif defined(POLY_NEON)
	uint64x2_t z = vorrq_u64(vandq_u64(m.a, p.a), vandq_u64(m.b, p.b));
	return vgetq_lane_u64(z, 0) | vgetq_lane_u64(z, 1);
#elif defined(POLY_SSE2)
	__m128i z = _mm_or_si128(_mm_and_si128(m.a, p.a), _mm_and_si128(m.b, p.b));
	__m128i sw = _mm_unpackhi_epi64(z, z);
	return (u64)_mm_cvtsi128_si64(_mm_or_si128(z, sw));
#else
	return (m.v[0] & p.v[0]) | (m.v[1] & p.v[1]) | (m.v[2] & p.v[2]) | (m.v[3] & p.v[3]);
#endif
}


// Independent updates of several decimal fields of one object. Each field adds a decimal of the same
// exponent; if any field does not fit, nothing is written and the caller runs the original statements.
#define DG_MAX 8
#define DG_WAYS 4
typedef struct { i64 shape, contiguous, pos[DG_MAX]; } dg_entry;

// Add two dec64 values of the same exponent when the coefficient sum still fits, writing the result to *out and returning 1 on success.
static inline int dg_one (i64 a, i64 b, i64 *out) {
	if ((a ^ b) & 0xFF) return 0;
	u64 x = (u64)a & ~0xFFULL, y = (u64)b & ~0xFFULL, z = x + y;
	if ((x ^ z) & (y ^ z) & 0x8000000000000000ULL) return 0;
	*out = z ? (i64)(z | ((u64)a & 0xFF)) : 0;
	return 1;
}

// Add two pairs of same-exponent dec64 values, writing the sums to out and returning 1 when both pairs succeed.
hot int dg_pair (i64 *out, const i64 *a, const i64 *b) {
#if defined(POLY_NEON)
	uint64x2_t va, vb;
	memcpy(&va, a, 16); memcpy(&vb, b, 16);
	uint64x2_t mask = vdupq_n_u64(0xFF);
	uint64x2_t x = vbicq_u64(va, mask), y = vbicq_u64(vb, mask);
	uint64x2_t z = vaddq_u64(x, y);
	uint64x2_t ov = vandq_u64(veorq_u64(x, z), veorq_u64(y, z));
	uint64x2_t bad = vorrq_u64(vandq_u64(veorq_u64(va, vb), mask), vshrq_n_u64(ov, 63));
	uint64x2_t zero = ally_neon_eq64(z, vdupq_n_u64(0));
	uint64x2_t r = vbicq_u64(vorrq_u64(z, vandq_u64(va, mask)), zero);
	memcpy(out, &r, 16);
	return (vgetq_lane_u64(bad, 0) | vgetq_lane_u64(bad, 1)) == 0;
#elif defined(POLY_AVX2) || defined(POLY_SSE2)
	__m128i va = _mm_loadu_si128((const __m128i *)a), vb = _mm_loadu_si128((const __m128i *)b);
	__m128i mask = _mm_set1_epi64x(0xFF);
	__m128i x = _mm_andnot_si128(mask, va), y = _mm_andnot_si128(mask, vb);
	__m128i z = _mm_add_epi64(x, y);
	__m128i ov = _mm_and_si128(_mm_xor_si128(x, z), _mm_xor_si128(y, z));
	__m128i diff = _mm_and_si128(_mm_xor_si128(va, vb), mask);
	__m128i zz = _mm_setzero_si128();
	__m128i z32 = _mm_cmpeq_epi32(z, zz);
	__m128i zero = _mm_and_si128(z32, _mm_shuffle_epi32(z32, _MM_SHUFFLE(2, 3, 0, 1)));
	__m128i r = _mm_andnot_si128(zero, _mm_or_si128(z, _mm_and_si128(va, mask)));
	_mm_storeu_si128((__m128i *)out, r);
	__m128i d32 = _mm_cmpeq_epi32(diff, zz);
	return _mm_movemask_epi8(d32) == 0xFFFF && _mm_movemask_pd(_mm_castsi128_pd(ov)) == 0;
#elif !defined(__TINYC__) && (defined(__clang__) || defined(__GNUC__))
	u64 va[2], vb[2], r[2], bad = 0;
	memcpy(va, a, sizeof va); memcpy(vb, b, sizeof vb);
	for (int k = 0; k < 2; k++) {
		u64 x = va[k] & ~0xFFULL, y = vb[k] & ~0xFFULL, z = x + y;
		u64 ov = (x ^ z) & (y ^ z);
		bad |= ((va[k] ^ vb[k]) & 0xFF) | (ov >> 63);
		r[k] = z ? z | (va[k] & 0xFF) : 0;
	}
	memcpy(out, r, sizeof r);
	return bad == 0;
#else
	return dg_one(a[0], b[0], &out[0]) & dg_one(a[1], b[1], &out[1]);
#endif
}

// Find the position of each key on obj and write those positions to pos; return 0 when a key is missing.
static inline int dg_learn (p64 obj, p64 mem, int n, const i64 *keys, const i64 *hint, i64 *pos) {
	i64 shape = obj[0];
	for (int k = 0; k < n; k++) {
		i64 at = -1;
		if (shape & 1) {
			i64 h = hint ? hint[k] : -1;
			i64 len = len_to_get(obj, i64);
			if (h >= 0 && h < len && mem[blk_size(mem) / 16 + h] == keys[k]) at = h;
			else {
				i64 p = pc_find(shape, keys[k]);
				if (p >= 0 && !(p & 1)) at = p >> 1;
			}
		} else {
			i64 len = len_to_get(obj, i64);
			for (i64 j = 0; j < len; j++) {
				if (mem[blk_size(mem) / 16 + j] == keys[k]) { at = j; break; }
			}
		}
		if (at < 0) return 0;
		pos[k] = at;
	}
	return 1;
}

// Add each delta to the matching field of object v when every field is a same-exponent number; return 0 and write nothing on failure.
hot int dg_update (i64 v, int n, const i64 *keys, const i64 *delta, const i64 *hint, dg_entry *cache) {
	if (!any_is_sub(v)) return 0;
	p64 obj = any_to_val(v, p64);
	p64 mem = mem_to_get(obj, p64);
	if (!mem) return 0;
	i64 shape = obj[0];
	i64 local[DG_MAX];
	const i64 *pos = local;
	int contiguous = 0, found = 0;
	if (shape & 1) {
		for (int w = 0; w < DG_WAYS; w++) {
			if (cache[w].shape == shape) {
				pos = cache[w].pos;
				contiguous = (int)cache[w].contiguous;
				found = 1;
				break;
			}
			if (!cache[w].shape) break;
		}
	}
	if (!found) {
		if (!dg_learn(obj, mem, n, keys, hint, local)) return 0;
		contiguous = 1;
		for (int k = 1; k < n; k++) if (local[k] != local[0] + k) contiguous = 0;
		if (shape & 1) {
			int w = 0;
			while (w < DG_WAYS - 1 && cache[w].shape) w++;
			cache[w].shape = shape;
			cache[w].contiguous = contiguous;
			for (int k = 0; k < n; k++) cache[w].pos[k] = local[k];
		}
	}
	i64 a[DG_MAX], r[DG_MAX];
	int ok = 1;
	if (contiguous) {
		p64 base = mem + pos[0];
		int k = 0;
#if defined(POLY_AVX2)
		for (; k + 4 <= n; k += 4) {
			__m256i va = _mm256_loadu_si256((const __m256i *)(base + k));
			__m256i vb = _mm256_loadu_si256((const __m256i *)(delta + k));
			__m256i mask = _mm256_set1_epi64x(0xFF);
			__m256i x = _mm256_andnot_si256(mask, va), y = _mm256_andnot_si256(mask, vb);
			__m256i z = _mm256_add_epi64(x, y);
			__m256i ov = _mm256_and_si256(_mm256_xor_si256(x, z), _mm256_xor_si256(y, z));
			__m256i diff = _mm256_and_si256(_mm256_xor_si256(va, vb), mask);
			__m256i zz = _mm256_setzero_si256();
			__m256i zero = _mm256_cmpeq_epi64(z, zz);
			__m256i r4 = _mm256_andnot_si256(zero, _mm256_or_si256(z, _mm256_and_si256(va, mask)));
			_mm256_storeu_si256((__m256i *)(r + k), r4);
			ok &= _mm256_testz_si256(diff, diff) && !_mm256_movemask_pd(_mm256_castsi256_pd(ov));
		}
#endif
		for (; k + 2 <= n; k += 2) ok &= dg_pair(r + k, base + k, delta + k);
		if (k < n) ok &= dg_one(base[k], delta[k], &r[k]);
		if (!ok) return 0;
		k = 0;
#if defined(POLY_AVX2)
		for (; k + 4 <= n; k += 4)
			_mm256_storeu_si256((__m256i *)(base + k), _mm256_loadu_si256((const __m256i *)(r + k)));
#endif
		for (; k + 2 <= n; k += 2) memcpy(base + k, r + k, 16);
		if (k < n) base[k] = r[k];
		return 1;
	}
	for (int k = 0; k < n; k++) a[k] = mem[pos[k]];
	int k = 0;
	for (; k + 2 <= n; k += 2) ok &= dg_pair(r + k, a + k, delta + k);
	if (k < n) ok &= dg_one(a[k], delta[k], &r[k]);
	if (!ok) return 0;
	for (int j = 0; j < n; j++) mem[pos[j]] = r[j];
	return 1;
}

// Whole-number deltas and contiguous fields at predicted positions: add the words directly.
hot int dg_int_pair (i64 *out, const i64 *a, const i64 *b) {
#if defined(POLY_NEON)
	uint64x2_t va, vb;
	memcpy(&va, a, 16); memcpy(&vb, b, 16);
	uint64x2_t z = vaddq_u64(va, vb);
	uint64x2_t ov = vandq_u64(veorq_u64(va, z), veorq_u64(vb, z));
	uint64x2_t bad = vorrq_u64(vandq_u64(vorrq_u64(va, vb), vdupq_n_u64(0xFF)), vshrq_n_u64(ov, 63));
	memcpy(out, &z, 16);
	return (vgetq_lane_u64(bad, 0) | vgetq_lane_u64(bad, 1)) == 0;
#elif defined(POLY_AVX2) || defined(POLY_SSE2)
	__m128i va = _mm_loadu_si128((const __m128i *)a), vb = _mm_loadu_si128((const __m128i *)b);
	__m128i z = _mm_add_epi64(va, vb);
	__m128i ov = _mm_and_si128(_mm_xor_si128(va, z), _mm_xor_si128(vb, z));
	__m128i ex = _mm_and_si128(_mm_or_si128(va, vb), _mm_set1_epi64x(0xFF));
	_mm_storeu_si128((__m128i *)out, z);
	return _mm_movemask_epi8(_mm_cmpeq_epi8(ex, _mm_setzero_si128())) == 0xFFFF
		&& _mm_movemask_pd(_mm_castsi128_pd(ov)) == 0;
#elif !defined(__TINYC__) && (defined(__clang__) || defined(__GNUC__))
	u64 va[2], vb[2], r[2], bad = 0;
	memcpy(va, a, sizeof va); memcpy(vb, b, sizeof vb);
	for (int k = 0; k < 2; k++) {
		u64 z = va[k] + vb[k];
		u64 ov = (va[k] ^ z) & (vb[k] ^ z);
		bad |= ((va[k] | vb[k]) & 0xFF) | (ov >> 63);
		r[k] = z;
	}
	memcpy(out, r, sizeof r);
	return bad == 0;
#else
	return dg_one(a[0], b[0], &out[0]) & dg_one(a[1], b[1], &out[1]);
#endif
}

// Add whole-number deltas to contiguous fields at the predicted positions, falling back to dg_update when that path misses.
hot int dg_update_int (i64 v, int n, const i64 *keys, const i64 *delta, const i64 *hint, dg_entry *cache) {
	if (any_is_sub(v)) {
		p64 obj = any_to_val(v, p64);
		i64 shape = obj[0];
		if ((shape & 1) && shape == cache[0].shape && cache[0].contiguous && cache[0].pos[0] == hint[0]) {
			p64 base = mem_to_get(obj, p64) + hint[0];
			i64 r[DG_MAX];
			int ok = 1, k = 0;
#if defined(POLY_AVX2)
			for (; k + 4 <= n; k += 4) {
				__m256i va = _mm256_loadu_si256((const __m256i *)(base + k));
				__m256i vb = _mm256_loadu_si256((const __m256i *)(delta + k));
				__m256i z = _mm256_add_epi64(va, vb);
				__m256i ov = _mm256_and_si256(_mm256_xor_si256(va, z), _mm256_xor_si256(vb, z));
				__m256i ex = _mm256_and_si256(_mm256_or_si256(va, vb), _mm256_set1_epi64x(0xFF));
				_mm256_storeu_si256((__m256i *)(r + k), z);
				ok &= _mm256_testz_si256(ex, ex) && !_mm256_movemask_pd(_mm256_castsi256_pd(ov));
			}
#endif
			for (; k + 2 <= n; k += 2) ok &= dg_int_pair(r + k, base + k, delta + k);
			if (k < n) ok &= dg_one(base[k], delta[k], &r[k]);
			if (!ok) return 0;
			for (k = 0; k + 2 <= n; k += 2) memcpy(base + k, r + k, 16);
			if (k < n) base[k] = r[k];
			return 1;
		}
	}
	return dg_update(v, n, keys, delta, hint, cache);
}

// Negate a dec64 delta into *out; return 0 when d is tagged or is the most negative coefficient.
hot int dg_negate (i64 d, i64 *out) {
	if (any_is_nan(d)) return 0;
	i64 c = d >> 8;
	if (c == -(1LL << 55)) return 0;
	*out = (i64)(((u64)(-c)) << 8) | (d & 0xFF);
	return 1;
}

#endif
