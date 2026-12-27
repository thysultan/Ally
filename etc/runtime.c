// Ally runtime, compiled once into runtime.o and linked into every generated program. Its interface,
// including the fast paths generated code contains inline, is runtime.h.
#define ALLY_RUNTIME
#define _POSIX_C_SOURCE 200809L
#define _XOPEN_SOURCE 700
#ifdef __APPLE__
#define _DARWIN_C_SOURCE
#endif
#include "runtime.h"
#include <ctype.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <signal.h>
#include <strings.h>
#include <spawn.h>
#include <sys/event.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <pthread.h>          // pthread_get_stackaddr_np, the stack a collection scans
#include <mach-o/dyld.h>      // _dyld_get_image_header
#include <mach-o/getsect.h>   // getsegmentdata, the static data a collection scans
// fibers switch with a register save. swapcontext also restores the signal mask, which dominates the cost on macOS.

// registers shared with generated code
i64 rax, rbx, rcx, rdx, rsi, rdi;
p64 pax, pbx, pcx, pdx;
p64 rsp, rdp;
i08 eax, ebx, ecx, edx;
i64 nop;
i64 rip;
j64 *ally_jmp = 0;
i64 ally_err = 0;

// frame and stack
i64 arc;
p64 arv, art, ars, are;

// heap, see runtime.h. Blocks tile each chunk from its start to its end: a free run is one block with
// GC_FREE in its size word. The bump pointer moves through a free span, heap_top..span_end, and the slow
// path hands it out to heap_end a piece at a time. Each block's payload start has a bit in its chunk's
// starts bitmap, set as the block is made, so a collection maps any pointer to its block
p08 heap_top = 0;
p08 heap_end = 0;
p08 heap_base = 0;
u64 *heap_bits = 0;
// below it the current span holds what freed blocks left, so a block taken there is zeroed as it is made
p08 heap_dirty = 0;
// the end of the _rs register stack, so a collection scans only the part of it in use
p64 ars_end = 0;
// fresh: past it, the chunk has never been handed out and is still zero from calloc. starts and marks:
// a bit per 16 bytes, at a block's payload; summary: a bit per word of starts that has any, built by
// each collection. A large chunk holds one block and marks it in its header
typedef struct { p08 start, end, fresh; u64 *starts, *marks, *summary; int large; } heap_chunk_t;
static heap_chunk_t *heap_chunks = 0;
static i64 heap_count = 0;
static p08 span_end = 0;
static i64 span_chunk = -1;
typedef struct { p08 start, end; i64 chunk; } heap_span;
static heap_span *spans = 0;
static i64 span_count = 0, span_next = 0, span_cap = 0;
#define GC_MARK 1
#define GC_FREE 2
#define GC_FLOOR (16LL << 20)
#define GC_GRANT (1LL << 20)
#define GC_STRESS_GRANT 65536
// bytes handed to the bump pointer since the last collection, which runs once they pass the threshold
static i64 gc_granted = 0, gc_threshold = GC_FLOOR;
static int gc_stress = -1;
static void gc_collect (void);
static void promise_scan (void);
static void fiber_scan (void);
static i64 dummy_slot;
// the slot a read of a raw f64 field points at: it holds the box the read returned
static i64 flt_scratch;

static void ally_fail (const char *msg) {
	fprintf(stderr, "ally: %s\n", msg);
	exit(1);
}

static i64 heap_chunk (i64 bytes, int large) {
	p08 start = calloc(1, bytes);
	if (!start) ally_fail("out of memory");
	if ((heap_count & (heap_count - 1)) == 0) {
		heap_chunks = realloc(heap_chunks, (heap_count ? heap_count * 2 : 1) * sizeof *heap_chunks);
		if (!heap_chunks) ally_fail("out of memory");
	}
	heap_chunk_t c = {start, start + bytes, large ? start + bytes : start, 0, 0, 0, large};
	if (!large) {
		size_t words = (size_t)(bytes >> 10), summary = (words + 63) / 64;
		c.starts = calloc(words * 2 + summary, sizeof(u64));
		if (!c.starts) ally_fail("out of memory");
		c.marks = c.starts + words;
		c.summary = c.marks + words;
	}
	heap_chunks[heap_count] = c;
	return heap_count++;
}

// the bit of the 16 bytes at p in a chunk's bitmap
#define heap_bit(c, p) ((u64)((p08)(p) - (c)->start) >> 4)

static void heap_bits_clear (u64 *bits, u64 from, u64 to) {
	for (; from < to && (from & 63); from++) bits[from >> 6] &= ~(1ULL << (from & 63));
	for (; from + 64 <= to; from += 64) bits[from >> 6] = 0;
	for (; from < to; from++) bits[from >> 6] &= ~(1ULL << (from & 63));
}

// makes at..end of chunk c, a run of whole blocks, one free block
static void heap_free_run (heap_chunk_t *c, p08 at, p08 end) {
	if (end - at < 16) return;
	p64 b = (p64)(at + 16);
	b[-2] = (end - at - 16) | GC_FREE;
	b[-1] = 0;
	u64 i = heap_bit(c, b);
	c->starts[i >> 6] |= 1ULL << (i & 63);
}

// stops bumping through the current span, leaving what is left of it a free block
static void heap_leave_span (void) {
	if (span_chunk < 0) return;
	heap_chunk_t *c = &heap_chunks[span_chunk];
	p08 used = heap_top + (span_end > heap_top ? 16 : 0);
	if (used > c->fresh) c->fresh = used;
	heap_free_run(c, heap_top, span_end);
	heap_top = heap_end = span_end = heap_base = heap_dirty = 0;
	heap_bits = 0;
	span_chunk = -1;
}

static void heap_enter_span (i64 chunk, p08 start, p08 end, p08 dirty) {
	heap_top = start;
	heap_dirty = dirty;
	span_end = end;
	span_chunk = chunk;
	heap_base = heap_chunks[chunk].start;
	heap_bits = heap_chunks[chunk].starts;
}

// starts bumping through the next free span with room for need bytes
static int heap_take_span (i64 need) {
	while (span_next < span_count) {
		heap_span s = spans[span_next++];
		if (s.end - s.start < need) continue;
		heap_chunk_t *c = &heap_chunks[s.chunk];
		heap_enter_span(s.chunk, s.start, s.end, c->fresh < s.end ? c->fresh : s.end);
		return 1;
	}
	return 0;
}

p08 heap_alloc_slow (i64 need) {
	if (gc_stress < 0) {
		gc_stress = getenv("ALLY_GC_STRESS") != NULL;
		if (gc_stress) gc_threshold = 0;
		if (getenv("ALLY_GC_OFF")) gc_threshold = INT64_MAX;
	}
	if (gc_granted >= gc_threshold) gc_collect();
	if (need > ALLY_CHUNK_BYTES / 4) {
		gc_granted += need;
		return heap_chunks[heap_chunk(need, 1)].start;
	}
	for (;;) {
		if (span_chunk >= 0 && span_end - heap_top >= need) {
			i64 grant = gc_stress ? GC_STRESS_GRANT : GC_GRANT;
			p08 lim = heap_top + (need > grant ? need : grant);
			if (lim > span_end) lim = span_end;
			gc_granted += lim - heap_top;
			heap_end = lim;
			p08 at = heap_top;
			heap_top += need;
			u64 i = (u64)(at + 16 - heap_base) >> 4;
			heap_bits[i >> 6] |= 1ULL << (i & 63);
			return at;
		}
		heap_leave_span();
		if (heap_take_span(need)) continue;
		i64 c = heap_chunk(ALLY_CHUNK_BYTES, 0);
		heap_enter_span(c, heap_chunks[c].start, heap_chunks[c].end, heap_chunks[c].start);
	}
}

// usable bytes of a heap block, 0 for anything else (null, static string literals, the stack)
static i64 heap_size (const void *p) {
	static i64 last = 0;
	if (!p) return 0;
	if (last < heap_count && (p08)p > heap_chunks[last].start && (p08)p < heap_chunks[last].end) return ((p64)p)[-2];
	for (i64 i = heap_count - 1; i >= 0; i--) {
		if ((p08)p > heap_chunks[i].start && (p08)p < heap_chunks[i].end) {
			last = i;
			return ((p64)p)[-2];
		}
	}
	return 0;
}

static p64 sub_keys (p64 mem) { return mem ? mem + mem[-2] / 16 : mem; }

// an array of raw f64s or integers goes back to holding values
void arr_plain (p64 obj) {
	if (!arr_is_raw(obj)) return;
	p64 mem = mem_to_get(obj, p64);
	i64 n = arr_raw_len(obj);
	if (arr_is_f64(obj)) for (i64 i = 0; i < n; i++) mem[i] = flt_to_any(bits_to_f64(mem[i]));
	else for (i64 i = 0; i < n; i++) mem[i] = cof_to_dec(mem[i]);
	len_to_set(obj, n);
	obj[0] = 0;
}

// the object of a value, for code that reads an array's length or elements
p64 any_to_plain (i64 v) {
	if (any_is_mem(v)) arr_plain(any_to_val(v, p64));
	return any_to_obj(v, 1);
}

// key and value of entry i, the value boxed when the field holds a raw f64
static i64 sub_key (p64 mem, i64 i) { return key_raw(sub_keys(mem)[i]); }
static i64 sub_val (p64 mem, i64 i) {
	return key_is_flt(sub_keys(mem)[i]) ? flt_to_any(bits_to_f64(mem[i])) : mem[i];
}

// a function frame on the C stack that is about to become a value (a constructor's result) moves to
// the heap; a frame already there is returned as it is
p64 frame_to_heap (p64 frame) {
	if (heap_size(frame)) {
		if (mem_to_get(frame, p64)) mem_to_get(frame, p64)[-1] |= 1;
		return frame;
	}
	p64 obj = new_to_get(4, sizeof(i64));
	i64 n = len_to_get(frame, i64);
	obj[0] = frame[0];
	len_to_set(obj, n);
	fun_to_set(obj, fun_to_get(frame, i64));
	p64 mem = mem_to_get(frame, p64);
	if (mem) {
		i64 cap = sub_cap(frame);
		p64 moved = new_to_get(cap * 2, sizeof(i64)), keys = sub_keys(mem), mkeys = sub_keys(moved);
		for (i64 i = 0; i < cap; i++) {
			moved[i] = mem[i];
			mkeys[i] = keys[i];
		}
		moved[-1] = 1;
		mem_to_set(obj, moved);
	}
	return obj;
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
	((p64)mem)[-1] = len * (i64)sizeof(c32);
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
#define DEC_HI ((__int128)36028797018963967LL)
#define DEC_LO ((__int128)-36028797018963968LL)

const __int128 dec_p10_table[39] = {
	(__int128)1ULL, (__int128)10ULL, (__int128)100ULL, (__int128)1000ULL,
	(__int128)10000ULL, (__int128)100000ULL, (__int128)1000000ULL, (__int128)10000000ULL,
	(__int128)100000000ULL, (__int128)1000000000ULL, (__int128)10000000000ULL, (__int128)100000000000ULL,
	(__int128)1000000000000ULL, (__int128)10000000000000ULL, (__int128)100000000000000ULL, (__int128)1000000000000000ULL,
	(__int128)10000000000000000ULL, (__int128)100000000000000000ULL, (__int128)1000000000000000000ULL, (__int128)10000000000000000000ULL,
	(__int128)10000000000000000000ULL * 10ULL, (__int128)10000000000000000000ULL * 100ULL, (__int128)10000000000000000000ULL * 1000ULL, (__int128)10000000000000000000ULL * 10000ULL,
	(__int128)10000000000000000000ULL * 100000ULL, (__int128)10000000000000000000ULL * 1000000ULL, (__int128)10000000000000000000ULL * 10000000ULL, (__int128)10000000000000000000ULL * 100000000ULL,
	(__int128)10000000000000000000ULL * 1000000000ULL, (__int128)10000000000000000000ULL * 10000000000ULL, (__int128)10000000000000000000ULL * 100000000000ULL, (__int128)10000000000000000000ULL * 1000000000000ULL,
	(__int128)10000000000000000000ULL * 10000000000000ULL, (__int128)10000000000000000000ULL * 100000000000000ULL, (__int128)10000000000000000000ULL * 1000000000000000ULL, (__int128)10000000000000000000ULL * 10000000000000000ULL,
	(__int128)10000000000000000000ULL * 100000000000000000ULL, (__int128)10000000000000000000ULL * 1000000000000000000ULL, (__int128)10000000000000000000ULL * 10000000000000000000ULL};

static __int128 dec_p10 (i64 d) {
	if (d >= 0 && d <= 38) return dec_p10_table[d];
	__int128 x = 1;
	for (i64 i = 0; i < d; i++) x *= 10;
	return x;
}

// how many decimal digits a positive coefficient has: a number of L bits has at least as many digits as
// 2^(L-1), which 1233/4096 (just under log10 2) never overestimates, and at most one more
static i64 dec_digits (__int128 m) {
	unsigned __int128 u = (unsigned __int128)m;
	u64 hi = (u64)(u >> 64), lo = (u64)u;
	i64 bits = hi ? 128 - __builtin_clzll(hi) : lo ? 64 - __builtin_clzll(lo) : 1;
	i64 d = (((bits - 1) * 1233) >> 12) + 1;
	return d < 39 && m >= dec_p10_table[d] ? d + 1 : d;
}

// dec_divlu lives in runtime.h

// (u1 * 2^64 + u0) / 10^k for u1 < 10^k. Each case divides by a constant, which the compiler turns
// into multiplications; a hardware divide by a variable 10^k costs several times as much.
static u64 dec_divlu_p10 (u64 u1, u64 u0, i64 k, u64 *rem) {
	switch (k) {
		#define DEC_DIVLU_CASE(n, p) case n: return dec_divlu(u1, u0, p, rem);
		DEC_DIVLU_CASE(1, 10ULL) DEC_DIVLU_CASE(2, 100ULL) DEC_DIVLU_CASE(3, 1000ULL)
		DEC_DIVLU_CASE(4, 10000ULL) DEC_DIVLU_CASE(5, 100000ULL) DEC_DIVLU_CASE(6, 1000000ULL)
		DEC_DIVLU_CASE(7, 10000000ULL) DEC_DIVLU_CASE(8, 100000000ULL) DEC_DIVLU_CASE(9, 1000000000ULL)
		DEC_DIVLU_CASE(10, 10000000000ULL) DEC_DIVLU_CASE(11, 100000000000ULL)
		DEC_DIVLU_CASE(12, 1000000000000ULL) DEC_DIVLU_CASE(13, 10000000000000ULL)
		DEC_DIVLU_CASE(14, 100000000000000ULL) DEC_DIVLU_CASE(15, 1000000000000000ULL)
		DEC_DIVLU_CASE(16, 10000000000000000ULL) DEC_DIVLU_CASE(17, 100000000000000000ULL)
		DEC_DIVLU_CASE(18, 1000000000000000000ULL) DEC_DIVLU_CASE(19, 10000000000000000000ULL)
		#undef DEC_DIVLU_CASE
		default: *rem = 0; return u0;
	}
}

// m / 10^k and its remainder for a positive m, through dec_divlu whenever the quotient fits 64 bits
static __int128 dec_div_p10 (__int128 m, i64 k, __int128 *rem) {
	__int128 p = dec_p10(k);
	unsigned __int128 u = (unsigned __int128)m;
	if (k >= 1 && k <= 19 && (u64)(u >> 64) < (u64)p) {
		u64 r, q = dec_divlu_p10((u64)(u >> 64), (u64)u, k, &r);
		*rem = r;
		return q;
	}
	__int128 q = m / p;
	*rem = m - q * p;
	return q;
}

// whether a positive 128-bit coefficient ends in a zero, in 64-bit arithmetic: 2^64 leaves 6 modulo 10
static int dec_ends_zero (__int128 m) {
	unsigned __int128 u = (unsigned __int128)m;
	return ((u64)(u >> 64) % 10 * 6 + (u64)u % 10) % 10 == 0;
}

// dec_round_at[neg][k]: the least m whose rounding to k fewer digits exceeds the top coefficient, which is
// DEC_HI, or one more for a negative coefficient
__int128 dec_round_at[2][20];

// m / 10^k for m below 2^124 is the top of m * dec_recip[k] shifted right by dec_recip_shift[k], with
// dec_recip[k] = ceil(2^shift / 10^k) and shift = 124 + ceil(log2 10^k) (Granlund and Montgomery)
unsigned __int128 dec_recip[20];
int dec_recip_shift[20];

__attribute__((constructor)) static void dec_round_init (void) {
	for (int neg = 0; neg < 2; neg++) {
		__int128 top = DEC_HI + neg;
		dec_round_at[neg][0] = top + 1;
		for (int k = 1; k < 20; k++) dec_round_at[neg][k] = top * dec_p10_table[k] + dec_p10_table[k] / 2;
	}
	for (int k = 1; k < 20; k++) {
		u64 d = (u64)dec_p10_table[k];
		int l = 124 + (64 - __builtin_clzll(d - 1));
		unsigned __int128 r = 0, rem = 0;
		for (int bit = l; bit >= 0; bit--) {
			rem = rem * 2 + (bit == l);
			r *= 2;
			if (rem >= d) { rem -= d; r |= 1; }
		}
		dec_recip[k] = r + (rem != 0);
		dec_recip_shift[k] = l;
	}
}

// the usual rounding of a positive m above 64 bits or above the top coefficient, in one division: drop
// the digits beyond 17, or one more when the 17 left would round past the top coefficient. The
// exponent advances by the digits dropped. Returns 0 when m or the exponent is out of this path's
// reach, for dec_pack's general rounding.
static inline __attribute__((always_inline)) i64 dec_round (__int128 m, i64 *exponent, int neg) {
	i64 k = dec_digits(m) - 17;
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


// pack a coefficient and exponent into a number. Trailing zeros stay unless the coefficient or
// exponent cannot be stored; excess digits are dropped in one step with a single round half away
// from zero, so a result is never rounded twice
static inline __attribute__((always_inline)) i64 dec_pack (__int128 c, i64 e) {
	if (c == 0) return 0;
	if (c <= INT64_MAX && c >= INT64_MIN) {
		i64 s = (i64)c;
		if (s >= (i64)DEC_LO && s <= (i64)DEC_HI && e >= -127 && e <= 127) return cof_to_dec(s) | exp_to_dec(e);
	}
	if (e >= -127) {
		int neg = c < 0;
		i64 v = dec_round(neg ? -c : c, &e, neg);
		if (v) return cof_to_dec(neg ? -v : v) | exp_to_dec(e);
	}
	return dec_pack_slow(c, e);
}

__attribute__((noinline)) i64 dec_pack_slow (__int128 c, i64 e) {
	// drop trailing zeros only while the coefficient or exponent cannot be stored; a value that then
	// fits DEC64 keeps any zeros that remain
	while (e < 127 && (c > DEC_HI || c < DEC_LO || e < -127) && c != 0 && dec_ends_zero(c < 0 ? -c : c)) {
		c /= 10;
		e++;
	}
	if (c <= INT64_MAX && c >= INT64_MIN) {
		i64 s = (i64)c;
		if (s >= (i64)DEC_LO && s <= (i64)DEC_HI && e >= -127 && e <= 127) return cof_to_dec(s) | exp_to_dec(e);
		c = s;
	}
	int neg = c < 0;
	__int128 m = neg ? -c : c, top = neg ? -DEC_LO : DEC_HI;
	i64 k = e < -127 ? -127 - e : 0;
	if (k > 38) return 0; // below the smallest exponent: rounds to zero
	// at least the digits beyond the 17 the top coefficient has must go; the fewest digits whose rounded
	// remainder fits is the answer, since a quotient that does not fit only grows when rounded
	i64 extra = dec_digits(m) - 17;
	if (extra > k) k = extra;
	if (k == 0 && m > top) k = 1;
	if (k > 0) {
		for (;;) {
			__int128 r, p = dec_p10(k), q = dec_div_p10(m, k, &r);
			if (r >= p - r) q++;
			if (q <= top || k >= 38) { m = q; break; }
			k++;
		}
		e += k;
		if (m == 0) return 0;
	}
	// a large exponent with a short coefficient still fits once the coefficient takes the zeros
	while (e > 127 && m * 10 <= top) { m *= 10; e--; }
	if (e > 127) return IS_NIL; // too large to represent: nan
	if (e < -127) return 0;
	c = neg ? -m : m;
	return (i64)(((u64)(i64)c << 8) | ((u64)e & 0xFF));
}

static __int128 dec_c (i64 v) { return (__int128)get_to_cof(v); }
static i64 dec_e (i64 v) { return (i64)(i08)(v & 0xFF); }


// dividing by an exact power of ten rounds once, where multiplying by an inexact 10^-k would round twice
static f64 dec_to_dbl (i64 v) {
	i64 e = dec_e(v);
	f64 c = (f64)dec_c(v);
	return e >= 0 ? c * pow(10.0, (f64)e) : c / pow(10.0, (f64)-e);
}

// a decimal numeral (sign, digits, point, exponent) straight to DEC64, rounding once
static i64 dec_text (const char *t) {
	__int128 c = 0;
	i64 e = 0;
	int neg = 0, frac = 0, digits = 0;
	if (*t == '-' || *t == '+') neg = *t++ == '-';
	for (; *t && *t != 'e' && *t != 'E'; t++) {
		if (*t == '.') { frac = 1; continue; }
		if (*t < '0' || *t > '9') continue;
		if (digits < 36) { c = c * 10 + (*t - '0'); if (c) digits++; if (frac) e--; }
		else if (!frac) e++;
	}
	if (*t == 'e' || *t == 'E') e += strtoll(t + 1, NULL, 10);
	return dec_pack(neg ? -c : c, e);
}

// a double as the shortest decimal that reads back as the same double
static i64 dbl_to_dec (f64 d) {
	if (isnan(d) || isinf(d)) return IS_NIL;
	if (d == 0) return 0;
	char buf[64];
	for (int digits = 1; digits <= 17; digits++) {
		snprintf(buf, sizeof buf, "%.*e", digits - 1, d);
		if (strtod(buf, NULL) == d) break;
	}
	return dec_text(buf);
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



i64 num_add_cold (i64 a, i64 b, i64 sign) { return num_add(a, b, sign); }
i64 num_cmp_cold (i64 a, i64 b) { return num_cmp(a, b); }
int val_order_cold (i64 a, i64 b) { return val_order(a, b); }
i64 any_truthy_cold (i64 v) { return any_truthy(v); }
i64 any_to_add_cold (i64 a, i64 b) { return any_to_add(a, b); }
i64 any_to_sub_cold (i64 a, i64 b) { return any_to_sub(a, b); }
i64 any_to_ltn_cold (i64 a, i64 b) { return any_to_ltn(a, b); }
i64 any_to_gtn_cold (i64 a, i64 b) { return any_to_gtn(a, b); }
i64 any_to_lte_cold (i64 a, i64 b) { return any_to_lte(a, b); }
i64 any_to_gte_cold (i64 a, i64 b) { return any_to_gte(a, b); }
int val_eq_cold (i64 a, i64 b) { return val_eq(a, b); }
i64 any_to_cmp_cold (i64 a, i64 b) { return any_to_cmp(a, b); }
i64 any_to_ump_cold (i64 a, i64 b) { return any_to_ump(a, b); }
i64 any_to_mul_cold (i64 a, i64 b) { return any_to_mul(a, b); }
i64 any_to_div_cold (i64 a, i64 b) { return any_to_div(a, b); }
i64 any_to_mod_cold (i64 a, i64 b) { return any_to_mod(a, b); }
p64 any_to_obj_cold (i64 v, i64 writable) { return any_to_obj(v, writable); }
i64 any_to_key_cold (i64 key, i64 container, p64 *slot, p64 obj, i64 *pos, i64 hint, i64 writable) {
	return any_to_key(key, container, slot, obj, pos, hint, writable);
}
i64 any_to_idx_cold (i64 index, i64 container, p64 *slot, p64 writable) { return any_to_idx(index, container, slot, writable); }

static const i64 dec_pow10[18] = {1, 10, 100, 1000, 10000, 100000, 1000000, 10000000, 100000000,
	1000000000, 10000000000, 100000000000, 1000000000000, 10000000000000, 100000000000000,
	1000000000000000, 10000000000000000, 100000000000000000};

i64 num_pack64_slow (i64 c, i64 e) {
	return dec_pack(c, e);
}

static i64 num_pack64_rt (i64 c, i64 e) {
	if (!c) return 0;
	if (c >= (i64)DEC_LO && c <= (i64)DEC_HI && e >= -127 && e <= 127)
		return cof_to_dec(c) | exp_to_dec(e);
	return dec_pack(c, e);
}

// mixed exponents that still align in 64 bits, without the wide path's 128-bit work
i64 num_add_mixed (i64 a, i64 b, i64 sign) {
	i64 ea = dec_e(a), eb = dec_e(b);
	if (ea != -128 && eb != -128) {
		i64 x = get_to_cof(a), y = get_to_cof(b), scaled, sum;
		if (sign < 0) y = -y;
		if (x == 0) return sign < 0 ? num_pack64_rt(-get_to_cof(b), eb) : b;
		if (y == 0) return a;
		if (ea > eb) {
			i64 gap = ea - eb;
			if (gap <= 17 && !__builtin_mul_overflow(x, dec_pow10[gap], &scaled)
				&& !__builtin_add_overflow(scaled, y, &sum))
				return num_pack64_rt(sum, eb);
		} else if (eb > ea) {
			i64 gap = eb - ea;
			if (gap <= 17 && !__builtin_mul_overflow(y, dec_pow10[gap], &scaled)
				&& !__builtin_add_overflow(scaled, x, &sum))
				return num_pack64_rt(sum, ea);
		}
	}
	return num_add_wide(a, b, sign);
}

i64 num_cmp_mixed (i64 a, i64 b) {
	i64 ea = dec_e(a), eb = dec_e(b);
	if (ea != -128 && eb != -128) {
		i64 x = get_to_cof(a), y = get_to_cof(b), scaled;
		if (x == 0) return y < 0 ? 1 : y > 0 ? -1 : 0;
		if (y == 0) return x < 0 ? -1 : 1;
		if (ea > eb) {
			i64 gap = ea - eb;
			if (gap >= 17) return x < 0 ? -1 : 1;
			if (!__builtin_mul_overflow(x, dec_pow10[gap], &scaled))
				return scaled < y ? -1 : scaled > y;
		} else if (eb > ea) {
			i64 gap = eb - ea;
			if (gap >= 17) return y < 0 ? 1 : -1;
			if (!__builtin_mul_overflow(y, dec_pow10[gap], &scaled))
				return x < scaled ? -1 : x > scaled;
		}
	}
	return num_cmp_wide(a, b);
}

i64 num_add_wide (i64 a, i64 b, i64 sign) {
	if (dec_c(a) == 0) return dec_pack(sign * dec_c(b), dec_e(b));
	if (dec_c(b) == 0) return dec_pack(dec_c(a), dec_e(a));
	// exponents up to 17 places apart align exactly in 128 bits, the term with the larger exponent scaled
	// to the smaller one
	{
		i64 ea = dec_e(a), eb = dec_e(b), x = get_to_cof(a), y = sign * get_to_cof(b);
		if (ea >= eb && ea - eb <= 17) return dec_pack((__int128)x * dec_pow10[ea - eb] + y, eb);
		if (eb > ea && eb - ea <= 17) return dec_pack((__int128)y * dec_pow10[eb - ea] + x, ea);
	}
	__int128 x, y;
	i64 e;
	if (num_align(a, b, &x, &y, &e)) return dec_pack(x + sign * y, e);
	// the gap is too wide to align exactly: the larger term takes 20 extra digits, the smaller is cut to
	// that scale and anything cut off becomes a sticky half digit so the final rounding stays correct
	__int128 big = dec_c(a), small = sign * dec_c(b);
	i64 eb = dec_e(a), es = dec_e(b);
	if (es > eb) { __int128 t = big; big = small; small = t; i64 u = eb; eb = es; es = u; }
	i64 s = eb - 20 - es;
	// small is a coefficient, so it fits 64 bits and has at most 17 digits
	i64 sm = (i64)small;
	__int128 hi = big * dec_p10(20), lo = s > 17 ? 0 : sm / dec_pow10[s];
	int cut = s > 17 ? sm != 0 : sm % dec_pow10[s] != 0;
	__int128 sum = (hi + lo) * 10 + (cut ? (small < 0 ? -5 : 5) : 0);
	return dec_pack(sum, eb - 21);
}

static i64 num_mul (i64 a, i64 b) {
	return dec_pack(dec_c(a) * dec_c(b), dec_e(a) + dec_e(b));
}

static i64 dec_udigits (u64 m) {
	i64 bits = m ? 64 - __builtin_clzll(m) : 1;
	i64 d = (((bits - 1) * 1233) >> 12) + 1;
	return d < 20 && m >= (u64)dec_p10_table[d] ? d + 1 : d;
}

static i64 num_div (i64 a, i64 b);

// exported for tcc builds and for runtime.c, which declares it because ALLY_RUNTIME skips the header inline
i64 num_div_finish (u64 q, i64 e, int neg) {
	__int128 c = neg ? -(__int128)q : (__int128)q;
	if (q <= (u64)DEC_HI && e >= -127 && e <= 127) return cof_to_dec((i64)c) | exp_to_dec(e);
	if (e >= -127) {
		i64 v = dec_round(q, &e, neg);
		if (v) return cof_to_dec(neg ? -v : v) | exp_to_dec(e);
	}
	return dec_pack_slow(c, e);
}

i64 num_div_slow (i64 a, i64 b) {
	return num_div(a, b);
}

static i64 num_div (i64 a, i64 b) {
	i64 xa = get_to_cof(a), xb = get_to_cof(b);
	if (xb == 0) return IS_NIL; // division by zero is nan
	if (xa == 0) return 0;
	// scale the numerator to 18 digits more than the divisor, so the quotient has 18 or 19 digits (beyond
	// the 17 a coefficient keeps) and still fits 64 bits; truncating it before dec_pack rounds cannot cross
	// a rounding boundary, since the cut part is below 1
	int neg = (xa < 0) != (xb < 0);
	u64 ca = xa < 0 ? 0 - (u64)xa : (u64)xa;
	u64 cb = xb < 0 ? 0 - (u64)xb : (u64)xb;
	i64 s = dec_udigits(cb) + 18 - dec_udigits(ca);
	u64 q;
	if (s < 0) {
		// dec_p10 leaves a negative scale as 1, so the dividend is divided as it stands
		q = ca / cb;
	} else if (s <= 19) {
		u64 p = (u64)dec_p10_table[s];
		if (ca <= UINT64_MAX / p) q = (ca * p) / cb;
		else {
			unsigned __int128 n = (unsigned __int128)ca * p;
			u64 r;
			q = (u64)(n >> 64) == 0 ? (u64)n / cb : dec_divlu((u64)(n >> 64), (u64)n, cb, &r);
		}
	} else {
		unsigned __int128 n = (unsigned __int128)ca * (unsigned __int128)dec_p10(s);
		u64 r;
		q = (u64)(n >> 64) == 0 ? (u64)n / cb : dec_divlu((u64)(n >> 64), (u64)n, cb, &r);
	}
	i64 e = dec_e(a) - dec_e(b) - s;
	__int128 c = neg ? -(__int128)q : (__int128)q;
	if (q <= (u64)DEC_HI && e >= -127 && e <= 127) return cof_to_dec((i64)c) | exp_to_dec(e);
	if (e >= -127) {
		i64 v = dec_round(q, &e, neg);
		if (v) return cof_to_dec(neg ? -v : v) | exp_to_dec(e);
	}
	return dec_pack_slow(c, e);
}

static i64 num_mod (i64 a, i64 b) {
	if (dec_c(b) == 0) return IS_NIL;
	__int128 x, y;
	i64 e;
	if (num_align(a, b, &x, &y, &e)) return dec_pack(x % y, e);
	if (dec_e(a) < dec_e(b)) return a; // |a| < |b|
	// a = ca * 10^g in units of b's exponent: reduce 10^g modulo cb by squaring
	__int128 cb = dec_c(b) < 0 ? -dec_c(b) : dec_c(b), ca = dec_c(a);
	__int128 r = (ca < 0 ? -ca : ca) % cb, p = 10 % cb;
	for (i64 g = dec_e(a) - dec_e(b); g; g >>= 1) {
		if (g & 1) r = r * p % cb;
		p = p * p % cb;
	}
	return dec_pack(ca < 0 ? -r : r, dec_e(b));
}



i64 num_cmp_wide (i64 a, i64 b) {
	__int128 x, y;
	i64 e;
	if (!num_align(a, b, &x, &y, &e)) {
		// a zero is smaller or larger by the other term's sign; otherwise the larger exponent outweighs
		if (dec_c(a) == 0) return dec_c(b) < 0 ? 1 : dec_c(b) > 0 ? -1 : 0;
		if (dec_c(b) == 0) return dec_c(a) < 0 ? -1 : 1;
		__int128 d = dec_e(a) > dec_e(b) ? dec_c(a) : -dec_c(b);
		return d < 0 ? -1 : d > 0;
	}
	return x < y ? -1 : x > y;
}

// integer value of a number, truncated toward zero
static i64 dec_int (i64 v) {
	if (any_is_flt(v)) return (i64)flt_to_val(v);
	__int128 c = dec_c(v);
	i64 e = dec_e(v);
	for (i64 k = 0; k < e && k < 20 && c != 0; k++) c *= 10;
	while (e < 0) { c /= 10; e++; }
	return (i64)c;
}

f64 dec_to_f64 (i64 v) {
	i64 c = get_to_cof(v), e = dec_e(v);
	if (c == 0) return 0.0;
	if (e == 0) return (f64)c;
	if (e > 0 && e <= 17) return (f64)c * (f64)dec_pow10[e];
	if (e < 0 && -e <= 17) return (f64)c / (f64)dec_pow10[-e];
	return (f64)c * pow(10.0, (f64)e);
}

i64 f64_to_dec (f64 v) {
	if (isnan(v) || isinf(v)) return IS_NIL;
	if (v == 0.0) return 0;
	char buf[32];
	snprintf(buf, sizeof(buf), "%.17g", v);
	i64 c = 0, e = 0;
	int neg = 0, i = 0;
	if (buf[i] == '-') { neg = 1; i++; }
	int seen_dot = 0;
	while (buf[i] && buf[i] != 'e' && buf[i] != 'E') {
		if (buf[i] == '.') { seen_dot = 1; i++; continue; }
		c = c * 10 + (buf[i] - '0');
		if (seen_dot) e--;
		i++;
	}
	if (buf[i] == 'e' || buf[i] == 'E') e += strtoll(buf + i + 1, NULL, 10);
	return dec_pack(neg ? -(__int128)c : (__int128)c, e);
}

int flt_order (i64 a, i64 b) {
	f64 x = any_to_f64(a), y = any_to_f64(b);
	if (x < y) return -1;
	if (x > y) return 1;
	return 0;
}

// wide decimal: c * 10^e with a 34-digit coefficient, twice DEC64's precision, so the elementary
// functions are computed in decimal and round once into DEC64 instead of inheriting binary float error
typedef unsigned __int128 u128;
typedef struct { __int128 c; i64 e; } wd;
typedef struct { u128 hi, lo; } u256;

#define WD_MAX_E ((i64)1 << 40) // an exponent this large marks overflow, which packs to nan

static u128 wd_p10 (int k) {
	if (k >= 0 && k <= 38) return (u128)dec_p10_table[k];
	u128 x = 1;
	for (int i = 0; i < k; i++) x *= 10;
	return x;
}

static u256 u256_mul (u128 a, u128 b) {
	u128 a0 = (u64)a, a1 = a >> 64, b0 = (u64)b, b1 = b >> 64;
	u128 p00 = a0 * b0, p01 = a0 * b1, p10 = a1 * b0, p11 = a1 * b1;
	u128 mid = (p00 >> 64) + (u64)p01 + (u64)p10;
	u256 r;
	r.lo = (mid << 64) | (u64)p00;
	r.hi = p11 + (p01 >> 64) + (p10 >> 64) + (mid >> 64);
	return r;
}

static int u256_ge (u256 a, u256 b) { return a.hi != b.hi ? a.hi > b.hi : a.lo >= b.lo; }

// n / d for d < 2^127 when the quotient fits in 128 bits
static u128 u256_div (u256 n, u128 d, u128 *rem) {
	u128 q = 0, r = 0;
	for (int i = 255; i >= 0; i--) {
		u128 bit = i >= 128 ? (n.hi >> (i - 128)) & 1 : (n.lo >> i) & 1;
		r = (r << 1) | bit;
		q <<= 1;
		if (r >= d) { r -= d; q |= 1; }
	}
	if (rem) *rem = r;
	return q;
}

// normalize a magnitude to a coefficient in [10^33, 10^34), rounding half away from zero
static wd wd_make (int neg, u256 m, i64 e) {
	if (m.hi == 0 && m.lo == 0) return (wd){0, 0};
	u128 top = wd_p10(34), c;
	int k = 0;
	while (k < 36 && u256_ge(m, u256_mul(top, wd_p10(k)))) k++;
	if (k > 0) {
		u128 p = wd_p10(k), r;
		c = u256_div(m, p, &r);
		if (r >= p - r) c++;
		if (c == top) { c = top / 10; k++; }
		e += k;
	} else {
		c = m.lo;
		while (c < top / 10) { c *= 10; e--; }
	}
	return (wd){neg ? -(__int128)c : (__int128)c, e};
}

static wd wd_small (__int128 n, i64 e) { return wd_make(n < 0, (u256){0, (u128)(n < 0 ? -n : n)}, e); }
static wd wd_int (i64 n) { return wd_small(n, 0); }
static i64 wd_to_dec (wd w) { return w.e > 400 ? IS_NIL : w.e < -400 ? 0 : dec_pack(w.c, w.e); }
static int wd_sign (wd a) { return a.c < 0 ? -1 : a.c > 0; }
static wd wd_neg (wd a) { return (wd){-a.c, a.e}; }
static wd wd_abs (wd a) { return a.c < 0 ? wd_neg(a) : a; }

// a decimal string of up to 38 significant digits, for the constants
static wd wd_text (const char *t) {
	int neg = *t == '-';
	if (neg) t++;
	u128 c = 0;
	i64 e = 0;
	int digits = 0, frac = 0;
	for (; *t; t++) {
		if (*t == '.') { frac = 1; continue; }
		if (digits < 38) { c = c * 10 + (u128)(*t - '0'); if (c) digits++; if (frac) e--; }
		else if (!frac) e++;
	}
	return wd_make(neg, (u256){0, c}, e);
}

static wd wd_mul (wd a, wd b) {
	if (a.c == 0 || b.c == 0) return (wd){0, 0};
	u128 x = (u128)(a.c < 0 ? -a.c : a.c), y = (u128)(b.c < 0 ? -b.c : b.c);
	return wd_make((a.c < 0) != (b.c < 0), u256_mul(x, y), a.e + b.e);
}

static wd wd_div (wd a, wd b) {
	if (a.c == 0 || b.c == 0) return (wd){0, 0};
	u128 x = (u128)(a.c < 0 ? -a.c : a.c), y = (u128)(b.c < 0 ? -b.c : b.c), r;
	u128 q = u256_div(u256_mul(x, wd_p10(35)), y, &r);
	// a sticky digit keeps a cut-off remainder from looking like an exact tie
	u256 m = u256_mul(q, 10);
	m.lo += r != 0;
	return wd_make((a.c < 0) != (b.c < 0), m, a.e - b.e - 36);
}

static wd wd_add (wd a, wd b) {
	if (a.c == 0) return b;
	if (b.c == 0) return a;
	if (a.e < b.e) { wd t = a; a = b; b = t; }
	i64 d = a.e - b.e;
	if (d > 38) return a; // b is below a's last digit
	int up = d < 3 ? (int)d : 3, down = (int)d - up;
	__int128 x = a.c * (__int128)wd_p10(up), y = b.c;
	if (down > 0) {
		__int128 p = (__int128)wd_p10(down), q = y / p, r = y % p;
		if (r >= p - r) q++;
		else if (-r >= p + r) q--;
		y = q;
	}
	__int128 sum = x + y;
	return wd_make(sum < 0, (u256){0, (u128)(sum < 0 ? -sum : sum)}, a.e - up);
}

static wd wd_sub (wd a, wd b) { return wd_add(a, wd_neg(b)); }
static int wd_cmp (wd a, wd b) { return wd_sign(wd_sub(a, b)); }
static wd wd_divi (wd a, i64 n) { return wd_div(a, wd_int(n)); }
static wd wd_muli (wd a, i64 n) { return wd_mul(a, wd_int(n)); }
// a term too small to change a 34-digit sum
static int wd_tiny (wd term, wd sum) { return term.c == 0 || (sum.c != 0 && term.e < sum.e - 35); }

// a double estimate, used only to pick reduction steps and starting guesses
static f64 wd_est (wd a) {
	f64 c = (f64)a.c;
	i64 e = a.e;
	if (e > 300 || e < -360) return e > 0 ? (a.c < 0 ? -1e308 : 1e308) : 0;
	return e >= 0 ? c * pow(10.0, (f64)e) : c / pow(10.0, (f64)-e);
}

static wd wd_guess (f64 d) {
	char buf[64];
	snprintf(buf, sizeof buf, "%.17e", d);
	char *x = strchr(buf, 'e');
	i64 e = x ? strtoll(x + 1, NULL, 10) : 0;
	if (x) *x = 0;
	wd w = wd_text(buf);
	w.e += e;
	return w;
}

static wd wd_from_dec (i64 v);
static wd W_PI, W_PI2, W_LN2, W_LN10, W_HALF, W_ONE, W_P1, W_P2, W_P3;

static void wd_init (void) {
	static int done = 0;
	if (done) return;
	done = 1;
	W_PI = wd_text("3.141592653589793238462643383279502884");
	W_PI2 = wd_text("1.570796326794896619231321691639751442");
	W_LN2 = wd_text("0.6931471805599453094172321214581765681");
	W_LN10 = wd_text("2.302585092994045684017991454684364208");
	W_HALF = wd_text("0.5");
	W_ONE = wd_int(1);
	// pi/2 in three parts: k * part is exact for |k| < 10^17, so x - k*pi/2 keeps all its digits
	W_P1 = wd_text("1.570796326794896");
	W_P2 = wd_text("0.0000000000000006192313216916397");
	W_P3 = wd_text("0.000000000000000000000000000000051442098584699687552910487472296154");
}

// every entry from DEC64 passes here, so the constants are ready for any function
static wd wd_from_dec (i64 v) {
	wd_init();
	return wd_small(dec_c(v), dec_e(v));
}

static wd wd_exp (wd x) {
	wd_init();
	if (x.c == 0) return W_ONE;
	f64 d = wd_est(x);
	if (d > 400) return (wd){1, WD_MAX_E};
	if (d < -400) return (wd){0, 0};
	// e^x = 10^k * e^r with r = x - k*ln(10), then e^r = (e^(r/1024))^1024
	i64 k = (i64)llround(d / 2.302585092994046);
	wd r = wd_divi(wd_sub(x, wd_muli(W_LN10, k)), 1024);
	wd sum = W_ONE, term = W_ONE;
	for (i64 n = 1; n < 80; n++) {
		term = wd_divi(wd_mul(term, r), n);
		sum = wd_add(sum, term);
		if (wd_tiny(term, sum)) break;
	}
	for (int i = 0; i < 10; i++) sum = wd_mul(sum, sum);
	sum.e += k;
	return sum;
}

static wd wd_expm1 (wd x) {
	if (fabs(wd_est(x)) >= 0.5) return wd_sub(wd_exp(x), W_ONE);
	wd sum = x, term = x;
	for (i64 n = 2; n < 80; n++) {
		term = wd_divi(wd_mul(term, x), n);
		sum = wd_add(sum, term);
		if (wd_tiny(term, sum)) break;
	}
	return sum;
}

// 2 * atanh(t) = ln((1 + t) / (1 - t)), for small |t|
static wd wd_atanh2 (wd t) {
	wd t2 = wd_mul(t, t), sum = t, power = t;
	for (i64 k = 1; k < 200; k++) {
		power = wd_mul(power, t2);
		wd term = wd_divi(power, 2 * k + 1);
		sum = wd_add(sum, term);
		if (wd_tiny(term, sum)) break;
	}
	return wd_muli(sum, 2);
}

// natural log of a positive number
static wd wd_ln (wd x) {
	wd_init();
	// x = m * 10^p with m in [1, 10)
	i64 p = x.e + 33;
	wd m = {x.c, -33};
	if ((p == 0 && m.c < (__int128)wd_p10(33) * 2) || (p == -1 && m.c >= (__int128)wd_p10(33) * 5)) {
		wd one = W_ONE;
		return wd_atanh2(wd_div(wd_sub(x, one), wd_add(x, one)));
	}
	i64 j = 0;
	while (wd_cmp(m, wd_text("1.5")) >= 0) { m = wd_divi(m, 2); j++; }
	wd series = wd_atanh2(wd_div(wd_sub(m, W_ONE), wd_add(m, W_ONE)));
	return wd_add(wd_add(wd_muli(W_LN10, p), wd_muli(W_LN2, j)), series);
}

static wd wd_log1p (wd x) {
	if (fabs(wd_est(x)) >= 0.5) return wd_ln(wd_add(W_ONE, x));
	return wd_atanh2(wd_div(x, wd_add(wd_int(2), x)));
}

static wd wd_sqrt (wd x) {
	if (x.c <= 0) return (wd){0, 0};
	// even exponent, so the root of 10^e is exact
	__int128 c = x.c;
	i64 e = x.e;
	if (e & 1) { c *= 10; e--; }
	wd y = wd_guess(sqrt((f64)c));
	y.e += e / 2;
	for (int i = 0; i < 4; i++) y = wd_mul(wd_add(y, wd_div(x, y)), W_HALF);
	return y;
}

// sine and cosine of r (|r| <= pi/4) moved into quadrant k
static void wd_sincos_reduced (wd r, i64 k, wd *sn, wd *cs) {
	wd r2 = wd_mul(r, r), s = r, c = W_ONE, ts = r, tc = W_ONE;
	for (i64 n = 1; n < 60; n++) {
		ts = wd_neg(wd_divi(wd_mul(ts, r2), (2 * n) * (2 * n + 1)));
		tc = wd_neg(wd_divi(wd_mul(tc, r2), (2 * n - 1) * (2 * n)));
		s = wd_add(s, ts);
		c = wd_add(c, tc);
		if (wd_tiny(ts, s) && wd_tiny(tc, c)) break;
	}
	switch (((k % 4) + 4) % 4) {
		case 0: *sn = s; *cs = c; break;
		case 1: *sn = c; *cs = wd_neg(s); break;
		case 2: *sn = wd_neg(s); *cs = wd_neg(c); break;
		default: *sn = wd_neg(c); *cs = s; break;
	}
}

// sine and cosine together; false when |x| is beyond 1e16, where dec_sincos_big takes over
static int wd_sincos (wd x, wd *sn, wd *cs) {
	wd_init();
	f64 d = wd_est(x);
	if (fabs(d) > 1e16) return 0;
	i64 k = (i64)llround(d / 1.5707963267948966);
	wd r = wd_sub(wd_sub(wd_sub(x, wd_muli(W_P1, k)), wd_muli(W_P2, k)), wd_muli(W_P3, k));
	wd_sincos_reduced(r, k, sn, cs);
	return 1;
}

// 2/pi to 250 digits after the point: enough for the largest DEC64 exponent (127) plus 80 fraction digits
static const char two_over_pi[] =
	"6366197723675813430755350534900574481378385829618257949906693762355871905369061403604552110650123438"
	"2429137090703183214757164738445831461151186964292679935691695986774963631029231098558770123075486957"
	"15848695906467734495609668945160473295204568907990";

// sine and cosine of a DEC64 integer beyond 1e16 (|c| * 10^e, e >= 0), reduced exactly in decimal:
// x * 2/pi = c * (10^e * 2/pi), whose integer part only matters mod 4 and whose fraction comes from
// 80 digits of 2/pi past the shift, so the remainder keeps its precision however large x is
static void dec_sincos_big (i64 v, wd *sn, wd *cs) {
	wd_init();
	__int128 c = dec_c(v);
	i64 e = dec_e(v);
	int neg = c < 0;
	u128 m = (u128)(neg ? -c : c);
	// the integer part of 10^e * 2/pi is its first e digits; mod 4 only its last two digits count
	int last = e >= 1 ? two_over_pi[e - 1] - '0' : 0;
	if (e >= 2) last += (two_over_pi[e - 2] - '0') * 10;
	int q = (int)(m % 4 * (u128)(last % 4) % 4);
	enum { FD = 80 };
	int frac[FD];
	u128 carry = 0;
	for (int i = FD - 1; i >= 0; i--) {
		u128 t = (u128)(two_over_pi[e + i] - '0') * m + carry;
		frac[i] = (int)(t % 10);
		carry = t / 10;
	}
	q = (int)((q + carry % 4) % 4);
	int first = 0;
	while (first < FD && frac[first] == 0) first++;
	u128 digits = 0;
	int used = 0;
	for (int i = first; i < FD && used < 37; i++, used++) digits = digits * 10 + (u128)frac[i];
	wd f = wd_make(0, (u256){0, digits}, -(i64)(first + used));
	if (wd_cmp(f, W_HALF) > 0) {
		f = wd_sub(f, W_ONE);
		q = (q + 1) % 4;
	}
	wd_sincos_reduced(wd_mul(f, W_PI2), q, sn, cs);
	if (neg) *sn = wd_neg(*sn);
}

static wd wd_atan (wd x) {
	wd_init();
	if (x.c == 0) return x;
	int neg = x.c < 0, inv = 0;
	x = wd_abs(x);
	if (wd_cmp(x, W_ONE) > 0) { x = wd_div(W_ONE, x); inv = 1; }
	// atan(x) = 2 atan(x / (1 + sqrt(1 + x^2))), applied twice
	for (int i = 0; i < 2; i++) x = wd_div(x, wd_add(W_ONE, wd_sqrt(wd_add(W_ONE, wd_mul(x, x)))));
	wd x2 = wd_mul(x, x), sum = x, power = x;
	for (i64 k = 1; k < 200; k++) {
		power = wd_neg(wd_mul(power, x2));
		wd term = wd_divi(power, 2 * k + 1);
		sum = wd_add(sum, term);
		if (wd_tiny(term, sum)) break;
	}
	wd a = wd_muli(sum, 4);
	if (inv) a = wd_sub(W_PI2, a);
	return neg ? wd_neg(a) : a;
}

// x^y: integer exponents multiply exactly, others go through e^(y ln x); nan sets *bad
static wd wd_pow (wd x, wd y, int *bad) {
	*bad = 0;
	if (y.c == 0) return W_ONE;
	if (x.c == 0) {
		if (y.c < 0) *bad = 1;
		return (wd){0, 0};
	}
	// y is an integer when its coefficient has no digits below the decimal point
	int integer = y.e >= 0 || (y.e > -34 && y.c % (__int128)wd_p10((int)-y.e) == 0);
	f64 dy = wd_est(y);
	if (integer && fabs(dy) <= 1e9) {
		i64 n = (i64)llround(dy);
		int neg = n < 0;
		if (neg) n = -n;
		wd result = W_ONE, base = x;
		while (n) {
			if (n & 1) result = wd_mul(result, base);
			n >>= 1;
			if (n) base = wd_mul(base, base);
			if (result.e > WD_MAX_E / 2 || base.e > WD_MAX_E / 2) return (wd){neg ? 0 : 1, neg ? 0 : WD_MAX_E};
		}
		return neg ? wd_div(W_ONE, result) : result;
	}
	if (x.c < 0) {
		if (!integer) { *bad = 1; return (wd){0, 0}; }
		// a huge integer exponent: the sign follows its parity
		wd r = wd_exp(wd_mul(y, wd_ln(wd_abs(x))));
		__int128 whole = y.e >= 0 ? (y.e == 0 ? y.c : 0) : y.c / (__int128)wd_p10((int)-y.e);
		int odd = (int)(whole & 1);
		return odd ? wd_neg(r) : r;
	}
	return wd_exp(wd_mul(y, wd_ln(x)));
}

// number text, following dec64.string (crockford.com/dec64.string.html): standard mode is positional
// until the number needs more than 20 integer digits or more than 18 leading fraction places, then
// it switches to scientific; exponents read e3 and e-3, with no plus sign
enum { NUM_STANDARD, NUM_SCIENTIFIC, NUM_ENGINEERING };

typedef struct {
	int mode;
	int places;     // the least number of fraction digits in standard mode
	c32 separator;  // between digit groups of the integer part, 0 for none
	int separation; // digits per group
	c32 point;      // the decimal point, 0 to leave it out
} numfmt;

static const numfmt num_plain = {NUM_STANDARD, 0, 0, 3, '.'};

typedef struct {
	sbuf *b;
	const numfmt *f;
	char digits[24];
	int nr_digits, nr_zeros;
} numout;

static void num_digit (numout *o, int at) { sb_push(o->b, at < 0 || at >= o->nr_digits ? '0' : (c32)o->digits[at]); }

static void num_digits (numout *o, int from, int to) {
	for (int at = from; at < to; at++) num_digit(o, at);
}

// digits from..to with the separator before every group, counted from the right
static void num_separated (numout *o, int from, int to) {
	int g = o->f->separation;
	if (!o->f->separator || g <= 0) { num_digits(o, from, to); return; }
	int sep = to % g;
	if (sep <= 0) sep = g;
	num_digits(o, from, sep);
	for (int at = sep; at < to; at += g) {
		sb_push(o->b, o->f->separator);
		num_digits(o, at, at + g);
	}
}

static void num_point (numout *o) { if (o->f->point) sb_push(o->b, o->f->point); }

static void num_exponent (numout *o, i64 exponent) {
	if (exponent == 0) return;
	char eb[24];
	snprintf(eb, sizeof eb, "e%lld", (long long)exponent);
	sb_ascii(o->b, eb);
}

static void num_scientific (numout *o, i64 e) {
	i64 exponent = e + o->nr_digits;
	int to = o->nr_digits - o->nr_zeros;
	num_digit(o, 0);
	if (to > 1) {
		num_point(o);
		num_digits(o, 1, to);
	}
	num_exponent(o, exponent - 1);
}

static void num_engineering (numout *o, i64 e) {
	i64 exponent = e + o->nr_digits;
	int to = o->nr_digits - o->nr_zeros;
	int trine = (int)(exponent % 3);
	if (trine <= 0) trine += 3;
	num_digits(o, 0, trine);
	if (trine < to) {
		num_point(o);
		num_digits(o, trine, to);
	}
	num_exponent(o, exponent - trine);
}

static void num_standard (numout *o, i64 e) {
	int places = o->f->places;
	if (e >= 0) {
		i64 to = o->nr_digits + e;
		if (to + places > 20) { num_scientific(o, e); return; }
		num_separated(o, 0, (int)to);
		if (places > 0) {
			num_point(o);
			for (int i = 0; i < places; i++) sb_push(o->b, '0');
		}
		return;
	}
	i64 from = e + o->nr_digits;
	i64 to = o->nr_digits - o->nr_zeros;
	if (from <= 0) {
		if (to - from > 18) { num_scientific(o, e); return; }
		sb_push(o->b, '0');
		num_point(o);
		if (to < places + from) to = places + from;
		num_digits(o, (int)from, (int)to);
		return;
	}
	num_separated(o, 0, (int)from);
	if (to < places + from) to = places + from;
	if (to > from) {
		num_point(o);
		num_digits(o, (int)from, (int)to);
	}
}

static void sb_dec (sbuf *b, i64 v, const numfmt *f) {
	i64 s = get_to_cof(v);
	if (s == 0) { sb_push(b, '0'); return; }
	numout o = {b, f, {0}, 0, 0};
	if (s < 0) sb_push(b, '-');
	u64 c = s < 0 ? -(u64)s : (u64)s;
	char rev[24];
	while (c > 0) { rev[o.nr_digits++] = (char)('0' + (int)(c % 10)); c /= 10; }
	for (int i = 0; i < o.nr_digits; i++) o.digits[i] = rev[o.nr_digits - 1 - i];
	while (o.nr_zeros < o.nr_digits - 1 && o.digits[o.nr_digits - 1 - o.nr_zeros] == '0') o.nr_zeros++;
	i64 e = dec_e(v);
	if (f->mode == NUM_SCIENTIFIC) num_scientific(&o, e);
	else if (f->mode == NUM_ENGINEERING) num_engineering(&o, e);
	else num_standard(&o, e);
}

// strings: characters are appended to a buffer, values are rendered by sb_value
static void sb_num (sbuf *b, i64 v) { sb_dec(b, v, &num_plain); }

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
		case IS_FLT: {
			f64 x = flt_to_val(v);
			if (isnan(x)) { sb_ascii(b, "NaN"); return; }
			if (isinf(x)) { sb_ascii(b, x < 0 ? "-Infinity" : "Infinity"); return; }
			if (x == 0.0) { sb_push(b, '0'); return; }
			char buf[32];
			snprintf(buf, sizeof(buf), "%.17g", x);
			sb_ascii(b, buf);
			return;
		}
		case IS_MEM: {
			p64 obj = any_to_val(v, p64);
			arr_plain(obj);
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
			if (any_is_gen(v)) { sb_ascii(b, "generator"); return; }
			p64 obj = any_to_val(v, p64);
			i64 len = len_to_get(obj, i64);
			p64 mem = mem_to_get(obj, p64), keys = sub_keys(mem);
			sb_push(b, '{');
			for (i64 i = 0; i < len; i++) {
				if (i) sb_push(b, ',');
				sb_value(b, key_raw(keys[i]));
				sb_push(b, ':');
				sb_value(b, sub_val(mem, i));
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
// characters of a string value; a character is copied into one
static s32 str_chars (i64 v, c32 *one, i64 *len) {
	if (any_is_chr(v)) {
		*one = (c32)(-any_to_val(v, i64));
		*len = 1;
		return one;
	}
	p64 obj = any_to_val(v, p64);
	*len = len_to_get(obj, i64);
	return mem_to_get(obj, s32);
}

// joins two strings. When a is the newest string in its heap buffer, b goes in place after it and the
// result shares the buffer; a only ever reads its own prefix. Repeated += then costs amortized linear time.
static i64 str_cat (i64 a, i64 b) {
	c32 ca, cb;
	i64 an, bn;
	s32 am = str_chars(a, &ca, &an), bm = str_chars(b, &cb, &bn);
	i64 total = an + bn, size = am == &ca ? 0 : heap_size(am);
	s32 mem = am;
	if (!size || ((p64)am)[-1] != an * (i64)sizeof(c32) || (total + 1) * (i64)sizeof(c32) > size) {
		i64 cap = total * 2 + 1;
		if (cap < 16) cap = 16;
		mem = (s32)new_to_get(cap, sizeof(c32));
		if (an) memcpy(mem, am, an * sizeof(c32));
	}
	if (bn == 1) mem[an] = *bm;
	else if (bn) memmove(mem + an, bm, bn * sizeof(c32));
	mem[total] = 0;
	((p64)mem)[-1] = total * (i64)sizeof(c32);
	p64 obj = new_to_get(4, sizeof(i64));
	len_to_set(obj, total);
	mem_to_set(obj, mem);
	fun_to_set(obj, &fun_of_str);
	return str_to_any(obj);
}

i64 any_to_seq (i64 a, i64 b) {
	if (any_is_str(a) && any_is_str(b)) return str_cat(a, b);
	static sbuf s;
	s.len = 0;
	sb_value(&s, a);
	sb_value(&s, b);
	return mkstr(s.data, s.len);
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

// type casts i.e dec(x), kind: 3 dec, 5 str, 6 obj, 7 var, 8 nil
static i64 any_truthy (i64 v);

i64 int_to_any_wide (i64 v) {
	i64 e = 0;
	while (v != (i64)((u64)v << 8) >> 8) {
		i64 r = v % 10;
		v = v / 10 + (r >= 5) - (r <= -5);
		e++;
	}
	return any_to_dec(v, e);
}

static i64 int_saturate (__int128 c) {
	if (c > INT64_MAX) return INT64_MAX;
	if (c < INT64_MIN) return INT64_MIN;
	return (i64)c;
}

i64 any_to_int_wide (i64 v) {
	if (!any_is_nan(v)) {
		__int128 c = dec_c(v);
		i64 e = dec_e(v);
		for (; e > 0 && c != 0 && c == (__int128)int_saturate(c); e--) c *= 10;
		for (; e < 0 && c != 0; e++) c /= 10;
		return int_saturate(c);
	}
	switch (any_to_tag(v, i64)) {
		case IS_FLT: {
			f64 x = flt_to_val(v);
			if (isnan(x)) return 0;
			if (x >= 9223372036854775807.0) return INT64_MAX;
			if (x <= -9223372036854775808.0) return INT64_MIN;
			return (i64)x;
		}
		case IS_VAR: return any_to_val(v, i64) ? 1 : 0;
		case IS_STR: {
			i64 n = str_to_num(v);
			return any_is_nan(n) ? 0 : any_to_int(n);
		}
		default: return 0;
	}
}

void idx_put_i (i64 container, i64 i, i64 v) {
	p64 slt;
	any_to_idx_i(i, container, &slt, &container);
	*slt = v;
}

i64 int_div_zero (void) {
	ally_throw(mkcstr("integer division by zero"));
	return 0;
}

i64 any_to_cast (i64 v, i64 kind) {
	switch (kind) {
		case 9: return int_to_any(any_to_int(v));
		case 3: {
			if (!any_is_nan(v)) return v;
			switch (any_to_tag(v, i64)) {
				case IS_FLT: return f64_to_dec(flt_to_val(v));
				case IS_VAR: return dec_pack(any_to_val(v, i64) ? 1 : 0, 0);
				case IS_STR: return str_to_num(v);
				default: return IS_NIL;
			}
		}
		case 4: {
			if (any_is_flt(v)) return v;
			if (!any_is_nan(v)) return flt_to_any(dec_to_f64(v));
			switch (any_to_tag(v, i64)) {
				case IS_VAR: return flt_to_any(any_to_val(v, i64) ? 1.0 : 0.0);
				case IS_STR: {
					i64 n = str_to_num(v);
					return any_is_nan(n) ? IS_NIL : flt_to_any(dec_to_f64(n));
				}
				default: return IS_NIL;
			}
		}
		case 5: return any_to_str(v);
		case 8: {
			// nil holds null, true and false: those stay, any other value becomes its truthiness
			if (any_is_nil(v) || any_is_var(v)) return v;
			return var_to_any(any_truthy(v) ? 1 : 0);
		}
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

int str_eq (i64 a, i64 b) {
	if (!any_is_chr(a) && !any_is_chr(b)) {
		p64 x = any_to_val(a, p64), y = any_to_val(b, p64);
		i64 n = len_to_get(x, i64);
		if (n != len_to_get(y, i64)) return 0;
		s32 p = mem_to_get(x, s32), q = mem_to_get(y, s32);
		if (p == q) return 1;
		for (i64 i = 0; i < n; i++) if (p[i] != q[i]) return 0;
		return 1;
	}
	p64 x = str_obj(a), y = str_obj(b);
	i64 n = len_to_get(x, i64);
	if (n != len_to_get(y, i64)) return 0;
	return n == 0 || memcmp(mem_to_get(x, s32), mem_to_get(y, s32), n * sizeof(c32)) == 0;
}

int str_order (i64 a, i64 b) {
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


// deep equality: arrays and objects compare their contents
static int val_deq (i64 a, i64 b) {
	if (val_eq(a, b)) return 1;
	if (!any_is_nan(a) || !any_is_nan(b)) return 0;
	if (any_is_mem(a) && any_is_mem(b)) {
		p64 x = any_to_val(a, p64), y = any_to_val(b, p64);
		arr_plain(x);
		arr_plain(y);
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
		p64 mx = mem_to_get(x, p64), my = mem_to_get(y, p64), kx = sub_keys(mx), ky = sub_keys(my);
		for (i64 i = 0; i < n; i++) {
			i64 j = 0;
			while (j < n && !val_eq(key_raw(kx[i]), key_raw(ky[j]))) j++;
			if (j == n || !val_deq(sub_val(mx, i), sub_val(my, j))) return 0;
		}
		return 1;
	}
	return 0;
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

// operators: numbers


i64 any_to_mul_wide (i64 a, i64 b) {
	if (any_is_flt(a) || any_is_flt(b)) {
		if ((any_is_flt(a) || !any_is_nan(a)) && (any_is_flt(b) || !any_is_nan(b)))
			return flt_to_any(any_to_f64(a) * any_to_f64(b));
		return IS_NIL;
	}
	if (any_is_nan(a) || any_is_nan(b)) return IS_NIL;
	return num_mul(a, b);
}

i64 any_to_div_wide (i64 a, i64 b) {
	if (any_is_flt(a) || any_is_flt(b)) {
		if ((any_is_flt(a) || !any_is_nan(a)) && (any_is_flt(b) || !any_is_nan(b)))
			return flt_to_any(any_to_f64(a) / any_to_f64(b));
		return IS_NIL;
	}
	if (any_is_nan(a) || any_is_nan(b)) return IS_NIL;
	return num_div(a, b);
}

i64 any_to_mod_wide (i64 a, i64 b) {
	if (any_is_flt(a) || any_is_flt(b)) {
		if ((any_is_flt(a) || !any_is_nan(a)) && (any_is_flt(b) || !any_is_nan(b)))
			return flt_to_any(fmod(any_to_f64(a), any_to_f64(b)));
		return IS_NIL;
	}
	if (any_is_nan(a) || any_is_nan(b)) return IS_NIL;
	return num_mod(a, b);
}

i64 any_to_pow (i64 a, i64 b) {
	if (any_is_flt(a) || any_is_flt(b)) {
		if ((any_is_flt(a) || !any_is_nan(a)) && (any_is_flt(b) || !any_is_nan(b)))
			return flt_to_any(pow(any_to_f64(a), any_to_f64(b)));
		return IS_NIL;
	}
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
	int bad;
	wd r = wd_pow(wd_from_dec(a), wd_from_dec(b), &bad);
	return bad ? IS_NIL : wd_to_dec(r);
}

// operators: bitwise on the integer part
static i64 shift_count (i64 b) {
	i64 s = dec_int(b);
	return (s < 0 || s > 63) ? -1 : s;
}

i64 any_to_nor_wide (i64 a, i64 b) {
	if (any_is_nan(a) || any_is_nan(b)) return IS_NIL;
	return dec_pack(dec_int(a) | dec_int(b), 0);
}

i64 any_to_xor_wide (i64 a, i64 b) {
	if (any_is_nan(a) || any_is_nan(b)) return IS_NIL;
	return dec_pack(dec_int(a) ^ dec_int(b), 0);
}

i64 any_to_and_wide (i64 a, i64 b) {
	if (any_is_nan(a) || any_is_nan(b)) return IS_NIL;
	return dec_pack(dec_int(a) & dec_int(b), 0);
}

i64 any_to_sal_wide (i64 a, i64 b) {
	i64 s = shift_count(b);
	if (any_is_nan(a) || s < 0) return IS_NIL;
	return dec_pack((i64)(int32_t)((uint32_t)(int32_t)dec_int(a) << (s & 31)), 0);
}

i64 any_to_sar_wide (i64 a, i64 b) {
	i64 s = shift_count(b);
	if (any_is_nan(a) || s < 0) return IS_NIL;
	return dec_pack((i64)((int32_t)dec_int(a) >> (s & 31)), 0);
}

i64 any_to_slr_wide (i64 a, i64 b) {
	i64 s = shift_count(b);
	if (any_is_nan(a) || s < 0) return IS_NIL;
	return dec_pack((i64)((uint32_t)(int32_t)dec_int(a) >> (s & 31)), 0);
}

i64 any_to_not_wide (i64 a, i64 b) {
	if (any_is_nan(a)) return IS_NIL;
	return dec_pack(~dec_int(a), 0);
}

// comparisons return booleans
i64 any_to_cmq (i64 a, i64 b) { return var_to_any(val_deq(a, b)); }
i64 any_to_umq (i64 a, i64 b) { return var_to_any(!val_deq(a, b)); }

// sizeof, keyof, typeof
// size of an array, object, string or the parameter count of a function, nan for anything else
i64 any_to_len (i64 a, i64 b) {
	i64 tag = any_is_nan(b) ? any_to_tag(b, i64) : 0;
	if (tag != IS_FUN && tag != IS_MEM && tag != IS_SUB && tag != IS_STR) return IS_NIL;
	if (tag == IS_MEM && arr_is_raw(any_to_val(b, p64))) return any_to_dec(arr_raw_len(any_to_val(b, p64)), 0);
	return any_to_dec(len_to_get(any_to_plain(b), i64), 0);
}

i64 any_to_map (i64 a, i64 b) {
	if (any_is_sub(a)) {
		p64 obj = any_to_val(a, p64);
		i64 n = len_to_get(obj, i64);
		p64 keys = sub_keys(mem_to_get(obj, p64));
		p64 out = mkarr_obj(n);
		for (i64 i = 0; i < n; i++) mem_to_get(out, p64)[i] = key_raw(keys[i]);
		return mem_to_any(out);
	}
	if (any_is_mem(a)) {
		i64 n = len_to_get(any_to_plain(a), i64);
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
			case IS_FLT: name = "float"; break;
		}
	}
	return mkcstr(name);
}

// membership and classes
static i64 obj_find (p64 obj, i64 key);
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
		arr_plain(obj);
		i64 n = len_to_get(obj, i64);
		p64 mem = mem_to_get(obj, p64);
		for (i64 i = 0; i < n; i++) if (val_eq(a, mem[i])) return var_to_any(1);
		return var_to_any(0);
	}
	if (any_is_sub(b)) return var_to_any(obj_find(any_to_val(b, p64), a) >= 0);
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
	p64 smem = mem_to_get(sub, p64), skeys = sub_keys(smem);
	p64 pmem = mem_to_get(sup, p64), pkeys = sub_keys(pmem);
	i64 add = 0;
	for (i64 j = 0; j < m; j++) {
		int found = 0;
		for (i64 i = 0; i < n; i++) {
			if (val_eq(key_raw(pkeys[j]), key_raw(skeys[i]))) { found = 1; break; }
		}
		if (!found) add++;
	}
	if (!add) return;
	i64 total = n + add;
	p64 nmem = new_to_get(total * 2, sizeof(i64)), nkeys = sub_keys(nmem);
	nmem[-1] = 1;
	for (i64 i = 0; i < n; i++) {
		nmem[i] = sub_val(smem, i);
		nkeys[i] = key_raw(skeys[i]);
	}
	i64 k = n;
	for (i64 j = 0; j < m; j++) {
		int found = 0;
		for (i64 i = 0; i < n; i++) {
			if (val_eq(key_raw(pkeys[j]), key_raw(skeys[i]))) { found = 1; break; }
		}
		if (!found) {
			nmem[k] = sub_val(pmem, j);
			nkeys[k] = key_raw(pkeys[j]);
			k++;
		}
	}
	mem_to_set(sub, nmem);
	len_to_set(sub, total);
}

// hash consistent with val_eq: numbers by value (trailing zeros stripped), strings by content,
// anything else by identity
static u64 key_hash (i64 key) {
	u64 h;
	if (!any_is_nan(key)) {
		__int128 c = dec_c(key);
		i64 e = dec_e(key);
		if (c == 0) return 0x9e3779b97f4a7c15ULL;
		while (c % 10 == 0 && e < 127) { c /= 10; e++; }
		h = (u64)(i64)c * 0x9e3779b97f4a7c15ULL ^ (u64)(e + 128) * 0xc2b2ae3d27d4eb4fULL;
	} else if (any_is_str(key)) {
		c32 one;
		i64 n;
		s32 s = str_chars(key, &one, &n);
		h = 1469598103934665603ULL;
		for (i64 i = 0; i < n; i++) { h ^= s[i]; h *= 1099511628211ULL; }
	} else {
		h = (u64)key * 0x9e3779b97f4a7c15ULL;
	}
	return h ^ (h >> 31);
}

// Objects of OBJ_INDEXED entries or more keep a hash index of key positions, pointed to by their memory
// block's header word and extended as entries are appended (positions never move). Layout:
// [0] entries covered, [1] slot mask, [2] count of positions whose key was still raw 0 when indexed
// (-1 when more than OBJ_ZEROS), then those positions, then the slots (position + 1, 0 when empty).
// A literal can index before all its keys are written, so those positions are re-checked on a miss.
#define OBJ_INDEXED 8
#define OBJ_ZEROS 8
// a slot holds position + 1 in its low 40 bits and the top 24 bits of the key's hash above them, so most
// probes that cannot match are skipped without comparing keys
#define OBJ_POS ((1LL << 40) - 1)
#define obj_tag(h) ((i64)((h) >> 40) << 40)

static p64 obj_index (p64 mem, i64 n) {
	p64 idx = (p64)(mem[-1] & ~1LL), keys = sub_keys(mem);
	if (!idx || idx[0] > n || idx[1] + 1 < n * 2) {
		i64 slots = 16;
		while (slots < n * 4) slots *= 2;
		idx = new_to_get(3 + OBJ_ZEROS + slots, sizeof(i64));
		idx[1] = slots - 1;
		mem[-1] = (i64)idx | sub_closed(mem);
	}
	for (; idx[0] < n; idx[0]++) {
		i64 pos = idx[0], key = key_raw(keys[pos]);
		if (key == 0 && idx[2] >= 0) {
			if (idx[2] == OBJ_ZEROS) idx[2] = -1;
			else idx[3 + idx[2]++] = pos;
		}
		u64 full = key_hash(key), h = full & (u64)idx[1];
		while (idx[3 + OBJ_ZEROS + h]) h = (h + 1) & (u64)idx[1];
		idx[3 + OBJ_ZEROS + h] = (pos + 1) | obj_tag(full);
	}
	return idx;
}

// position of key among an object's entries, -1 when absent
static i64 obj_find (p64 obj, i64 key) {
	i64 n = len_to_get(obj, i64);
	p64 mem = mem_to_get(obj, p64), keys = sub_keys(mem);
	p64 idx = n >= OBJ_INDEXED && heap_size(mem) ? obj_index(mem, n) : 0;
	if (!idx || idx[2] < 0) {
		for (i64 i = 0; i < n; i++) if (val_eq(key, key_raw(keys[i]))) return i;
		return -1;
	}
	i64 found = -1;
	u64 full = key_hash(key);
	i64 tag = obj_tag(full);
	for (u64 h = full & (u64)idx[1]; idx[3 + OBJ_ZEROS + h]; h = (h + 1) & (u64)idx[1]) {
		i64 slot = idx[3 + OBJ_ZEROS + h], pos = (slot & OBJ_POS) - 1;
		if ((slot & ~OBJ_POS) == tag && val_eq(key, key_raw(keys[pos]))) { found = pos; break; }
	}
	for (i64 z = 0; z < idx[2]; z++) {
		i64 pos = idx[3 + z];
		if ((found < 0 || pos < found) && val_eq(key, key_raw(keys[pos]))) found = pos;
	}
	return found;
}

// set key to val on an object, appending the key when it is new; returns the object length.
// A full memory block is replaced by one twice the size
static i64 obj_put (p64 obj, i64 key, i64 val) {
	i64 n = len_to_get(obj, i64);
	i64 at = obj_find(obj, key);
	p64 mem = mem_to_get(obj, p64);
	if (at >= 0) {
		mem[at] = val;
		if (key_is_flt(sub_keys(mem)[at])) {
			sub_keys(mem)[at] = key_raw(sub_keys(mem)[at]);
			sub_reshape(obj);
		}
		return n;
	}
	sub_reshape(obj);
	if (n + 1 > sub_cap(obj)) {
		i64 cap = (n + 1) * 2;
		if (cap < 4) cap = 4;
		p64 grown = new_to_get(cap * 2, sizeof(i64)), keys = sub_keys(mem), gkeys = sub_keys(grown);
		for (i64 i = 0; i < n; i++) {
			grown[i] = mem[i];
			gkeys[i] = keys[i];
		}
		if (mem) grown[-1] = sub_closed(mem);
		mem_to_set(obj, grown);
		mem = grown;
	}
	mem[n] = val;
	sub_keys(mem)[n] = key;
	len_to_set(obj, n + 1);
	return n + 1;
}

// dictionary entry [key, value] of an object literal
i64 any_to_dic (p64 obj, i64 pair) {
	p64 src = any_to_plain(pair);
	i64 m = len_to_get(src, i64);
	p64 smem = mem_to_get(src, p64);
	return obj_put(obj, m > 0 ? smem[0] : IS_NIL, m > 1 ? smem[1] : IS_NIL);
}

// property of an object, by key; pos receives the property index or -1, and hint is the index this
// access site found last time, checked first
// when writable is non-zero and the key is absent, appends the key with null and points *slot at it
i64 any_to_key_wide (i64 key, i64 container, p64 *slot, p64 obj, i64 *pos, i64 hint, i64 writable) {
	if (!obj) obj = any_to_obj(container, 1);
	p64 mem = mem_to_get(obj, p64);
	i64 at = hint >= 0 && hint < len_to_get(obj, i64) && val_eq(key, sub_key(mem, hint)) ? hint : obj_find(obj, key);
	if (at >= 0) {
		*pos = at;
		if (key_is_flt(sub_keys(mem)[at])) {
			// a raw f64 field: a write turns it back into a value, a read gets a box
			i64 boxed = flt_to_any(bits_to_f64(mem[at]));
			if (!writable) {
				flt_scratch = boxed;
				*slot = &flt_scratch;
				return boxed;
			}
			mem[at] = boxed;
			sub_keys(mem)[at] = key_raw(sub_keys(mem)[at]);
			sub_reshape(obj);
		}
		*slot = &mem[at];
		return mem[at];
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

// interned shapes: a heap block of [count, keys...], found by the hash of its keys
static p64 *shapes;
static i64 shape_mask = -1, shape_count;

static u64 shape_hash (p64 keys, i64 n) {
	u64 h = (u64)n * 0x9E3779B97F4A7C15ULL;
	for (i64 i = 0; i < n; i++) h = (h ^ (u64)keys[i]) * 0x100000001B3ULL;
	return h ^ (h >> 29);
}

static void shape_insert (p64 shape) {
	u64 h = shape_hash(shape + 1, shape[0]) & (u64)shape_mask;
	while (shapes[h]) h = (h + 1) & (u64)shape_mask;
	shapes[h] = shape;
}

// the shape of a constructed object without inner functions, 0 for any other object
static i64 sub_shape (p64 obj) {
	if (obj[0]) return obj[0] & 1 ? obj[0] : 0;
	i64 n = len_to_get(obj, i64);
	p64 mem = mem_to_get(obj, p64), keys = sub_keys(mem);
	if (mem && sub_closed(mem)) return 0;
	if (shape_count * 2 >= shape_mask + 1) {
		p64 *old = shapes;
		i64 slots = old ? (shape_mask + 1) * 2 : 64;
		shapes = calloc((size_t)slots, sizeof(p64));
		if (!shapes) ally_fail("out of memory");
		for (i64 i = 0; old && i <= shape_mask; i++) if (old[i]) {
			u64 h = shape_hash(old[i] + 1, old[i][0]) & (u64)(slots - 1);
			while (shapes[h]) h = (h + 1) & (u64)(slots - 1);
			shapes[h] = old[i];
		}
		free(old);
		shape_mask = slots - 1;
	}
	u64 h = shape_hash(keys, n) & (u64)shape_mask;
	for (; shapes[h]; h = (h + 1) & (u64)shape_mask) {
		p64 s = shapes[h];
		if (s[0] == n && (n == 0 || memcmp(s + 1, keys, (size_t)n * sizeof(i64)) == 0)) return obj[0] = (i64)s | 1;
	}
	p64 shape = new_to_get(n + 1, sizeof(i64));
	shape[0] = n;
	for (i64 i = 0; i < n; i++) shape[i + 1] = keys[i];
	shape_insert(shape);
	shape_count++;
	return obj[0] = (i64)shape | 1;
}

pcache_e pcache[1 << PCACHE_BITS];

i64 pc_fill (i64 shape, i64 key) {
	p64 s = (p64)(shape & ~1LL);
	i64 at = -1;
	for (i64 i = 0; i < s[0]; i++) {
		if (val_eq(key, key_raw(s[i + 1]))) {
			at = i << 1 | key_is_flt(s[i + 1]);
			break;
		}
	}
	pcache_e *e = &pcache[pc_slot(shape, key)];
	e->shape = shape;
	e->key = key;
	e->at = at;
	return at;
}

i64 fast_link_wide (i64 v, i64 key) {
	if (!any_is_sub(v) || !sub_shape(any_to_val(v, p64))) return IS_NIL;
	return fast_link(v, key);
}

i64 fast_link_fill (i64 v, i64 key, p64 site) {
	i64 r = fast_link(v, key);
	if (any_is_sub(v)) {
		i64 shape = any_to_val(v, p64)[0];
		i64 at = shape & 1 ? pc_find(shape, key) : -1;
		if (at >= 0 && !(at & 1)) {
			site[0] = shape;
			site[1] = at >> 1;
		}
	}
	return r;
}

// Collection: conservative, non-moving mark-sweep. Any word in the roots or in a live block that
// points into a block (as a raw pointer, inside it or one past its end, nan-boxed with the pointer
// shifted left 12, or tagged in bit 0 like a shape) keeps that block. Free runs become the spans the
// bump pointer moves through next
static heap_chunk_t **gc_sorted;
static p08 gc_lo, gc_hi;
static p64 *gc_stack;
static i64 gc_sp, gc_cap, gc_live;

// the block p points into, or 0, with its chunk in *in
static p64 gc_block (u64 p, heap_chunk_t **in) {
	if (p < (u64)gc_lo || p >= (u64)gc_hi) return 0;
	heap_chunk_t *c = 0;
	for (i64 lo = 0, hi = heap_count - 1; lo <= hi;) {
		i64 mid = (lo + hi) / 2;
		heap_chunk_t *m = gc_sorted[mid];
		if (p < (u64)m->start) hi = mid - 1;
		else if (p >= (u64)m->end) lo = mid + 1;
		else {
			c = m;
			break;
		}
	}
	if (!c) return 0;
	p64 b;
	if (c->large) {
		b = (p64)(c->start + 16);
	} else {
		if (p >= (u64)c->fresh) return 0;
		u64 i = (p - (u64)c->start) >> 4;
		i64 w = (i64)(i >> 6);
		u64 bits = c->starts[w] & (~0ULL >> (63 - (i & 63)));
		if (!bits) {
			/* the nearest earlier word with a block start, found through the summary */
			i64 k = w - 1;
			for (;;) {
				if (k < 0) return 0;
				u64 sb = c->summary[k >> 6] & (~0ULL >> (63 - (k & 63)));
				if (sb) {
					k = (k & ~63LL) + 63 - __builtin_clzll(sb);
					break;
				}
				k = (k & ~63LL) - 1;
			}
			w = k;
			bits = c->starts[w];
		}
		b = (p64)(c->start + ((u64)w * 64 + 63 - (u64)__builtin_clzll(bits)) * 16);
	}
	i64 h = b[-2];
	if ((h & GC_FREE) || p < (u64)b || p > (u64)b + (u64)(h & ~15LL)) return 0;
	*in = c;
	return b;
}

// marks the block p points into, if any, and queues it to be traced
static void gc_push (u64 p) {
	heap_chunk_t *c;
	p64 b = gc_block(p, &c);
	if (!b) return;
	if (c->large) {
		if (b[-2] & GC_MARK) return;
		b[-2] |= GC_MARK;
	} else {
		u64 i = heap_bit(c, b), m = 1ULL << (i & 63);
		if (c->marks[i >> 6] & m) return;
		c->marks[i >> 6] |= m;
	}
	if (gc_sp == gc_cap) {
		gc_cap = gc_cap ? gc_cap * 2 : 4096;
		gc_stack = realloc(gc_stack, (size_t)gc_cap * sizeof *gc_stack);
		if (!gc_stack) ally_fail("out of memory");
	}
	gc_stack[gc_sp++] = b;
}

#define gc_in(p) ((u64)(p) - (u64)gc_lo < (u64)(gc_hi - gc_lo))

// a word as a raw pointer (4-byte aligned, as heap pointers are), a nan-boxed value (exponent byte
// 0x80) or a pointer tagged in bit 0
static inline void gc_mark (i64 w) {
	if (!(w & 3) && gc_in(w)) gc_push((u64)w);
	if ((w & 0xFF) == 0x80 && gc_in(w >> 12)) gc_push((u64)(w >> 12));
	if ((w & 3) == 1 && gc_in(w & ~1LL)) gc_push((u64)w & ~1ULL);
}

static void gc_scan (const void *lo, const void *hi) {
	for (const i64 *p = (const i64 *)(((u64)lo + 7) & ~7ULL); (const void *)(p + 1) <= hi; p++) {
		if (!((u64)p & 63) && (const void *)(p + 8) <= hi && !(p[0] | p[1] | p[2] | p[3] | p[4] | p[5] | p[6] | p[7])) {
			p += 7;
			continue;
		}
		gc_mark(*p);
	}
}

// the _rs register stack, which starts zeroed and keeps what frames leave in it: its use ends before the
// first long run of zero words. C callbacks from promises and serve use the reserved tail at ars_end.
#define GC_RS_GAP 65536
#define ALLY_CALL_STACK 65536
static void gc_scan_rs (void) {
	i64 zeros = 0;
	p64 limit = ars_end;
	if (ars_end - ars > ALLY_CALL_STACK) limit = ars_end - ALLY_CALL_STACK;
	for (p64 p = ars; p < limit && zeros < GC_RS_GAP; p++) {
		if (!((u64)p & 63) && p + 8 <= limit && !(p[0] | p[1] | p[2] | p[3] | p[4] | p[5] | p[6] | p[7])) {
			zeros += 8;
			p += 7;
			continue;
		}
		if (*p) {
			zeros = 0;
			gc_mark(*p);
		} else {
			zeros++;
		}
	}
	if (limit < ars_end) gc_scan(limit, ars_end);
}

static void fiber_scan_stacks (void);

static __attribute__((noinline)) void gc_scan_stack (void) {
	fiber_scan_stacks();
}

// the program's static data: the runtime's globals and the generated code's statics, past the unused
// part of the _rs register stack
static void gc_scan_data (void) {
	unsigned long size = 0;
	const u08 *data = getsegmentdata((const struct mach_header_64 *)_dyld_get_image_header(0), "__DATA", &size);
	const u08 *rs = (const u08 *)ars, *re = (const u08 *)ars_end;
	if (ars_end && rs >= data && re <= data + size) {
		gc_scan(data, rs);
		gc_scan(re, data + size);
	} else {
		gc_scan(data, data + size);
	}
}

// traces the blocks marked so far: their payloads and header word [-1], which can hold an object's index
static void gc_drain (void) {
	while (gc_sp) {
		p64 b = gc_stack[--gc_sp];
		i64 n = (b[-2] & ~15LL) / 8;
		gc_mark(b[-1] & ~1LL);
		for (i64 i = 0; i < n; i++) gc_mark(b[i]);
	}
}

static int gc_by_start (const void *a, const void *b) {
	p08 x = (*(heap_chunk_t *const *)a)->start, y = (*(heap_chunk_t *const *)b)->start;
	return x < y ? -1 : x > y;
}

static void gc_add_span (p08 start, p08 end, i64 chunk) {
	if (end - start < 64) return;
	if (span_count == span_cap) {
		span_cap = span_cap ? span_cap * 2 : 256;
		spans = realloc(spans, (size_t)span_cap * sizeof *spans);
		if (!spans) ally_fail("out of memory");
	}
	spans[span_count++] = (heap_span){start, end, chunk};
}

// makes at..end of chunk c a free block and a span: the starts of the blocks it held go
static void gc_free (heap_chunk_t *c, p08 at, p08 end, i64 chunk) {
	heap_bits_clear(c->starts, heap_bit(c, at + 16), heap_bit(c, end));
	heap_free_run(c, at, end);
	gc_add_span(at, end, chunk);
}

static void gc_sweep (void) {
	gc_live = 0;
	span_count = span_next = 0;
	i64 kept = 0;
	for (i64 i = 0; i < heap_count; i++) {
		heap_chunk_t c = heap_chunks[i];
		if (c.large) {
			p64 b = (p64)(c.start + 16);
			if (!(b[-2] & GC_MARK)) {
				free(c.start);
				continue;
			}
			b[-2] &= ~GC_MARK;
			gc_live += c.end - c.start;
			heap_chunks[kept++] = c;
			continue;
		}
		/* the marked blocks in address order; the runs between them are free, without visiting the
		   blocks in them */
		p08 prev = c.start;
		u64 words = (u64)(c.fresh - c.start + 1023) >> 10;
		for (u64 w = 0; w < words; w++) {
			for (u64 bits = c.marks[w]; bits; bits &= bits - 1) {
				p64 b = (p64)(c.start + (w * 64 + (u64)__builtin_ctzll(bits)) * 16);
				if ((p08)b - 16 > prev) gc_free(&c, prev, (p08)b - 16, kept);
				prev = (p08)b + b[-2];
				gc_live += prev - ((p08)b - 16);
			}
			c.marks[w] = 0;
		}
		if (prev < c.end) gc_free(&c, prev, c.end, kept);
		heap_chunks[kept++] = c;
	}
	heap_count = kept;
}

static double gc_now (void) {
	struct timespec t;
	clock_gettime(CLOCK_MONOTONIC, &t);
	return (double)t.tv_sec * 1e3 + (double)t.tv_nsec / 1e6;
}

static void gc_collect (void) {
	jmp_buf regs;
	__builtin_unwind_init();
	if (setjmp(regs)) return;
	static int debug = -1;
	if (debug < 0) debug = getenv("ALLY_GC_DEBUG") != NULL;
	double t0 = debug ? gc_now() : 0, t1 = 0, t2 = 0, t3 = 0;
	heap_leave_span();
	gc_sorted = realloc(gc_sorted, (size_t)(heap_count ? heap_count : 1) * sizeof *gc_sorted);
	if (!gc_sorted) ally_fail("out of memory");
	gc_lo = gc_hi = 0;
	for (i64 i = 0; i < heap_count; i++) {
		heap_chunk_t *c = &heap_chunks[i];
		gc_sorted[i] = c;
		if (!gc_lo || c->start < gc_lo) gc_lo = c->start;
		if (c->end > gc_hi) gc_hi = c->end;
		if (c->large) continue;
		u64 words = (u64)(c->fresh - c->start + 1023) >> 10;
		memset(c->summary, 0, (size_t)((words + 63) / 64) * sizeof(u64));
		for (u64 w = 0; w < words; w++) if (c->starts[w]) c->summary[w >> 6] |= 1ULL << (w & 63);
	}
	qsort(gc_sorted, (size_t)heap_count, sizeof *gc_sorted, gc_by_start);
	memset(pcache, 0, sizeof pcache);
	if (debug) t1 = gc_now();
	gc_scan_stack();
	gc_scan_data();
	if (ars_end) gc_scan_rs();
	if (shapes) gc_scan(shapes, shapes + shape_mask + 1);
	if (class_edges) gc_scan(class_edges, class_edges + class_edges_len);
	promise_scan();
	fiber_scan();
	if (debug) t2 = gc_now();
	gc_drain();
	if (debug) t3 = gc_now();
	gc_sweep();
	if (debug) fprintf(stderr, "gc: prepare %.2f roots %.2f mark %.2f sweep %.2f ms, live %lld KB, chunks %lld\n",
		t1 - t0, t2 - t1, t3 - t2, gc_now() - t3, gc_live >> 10, heap_count);
	// stress collects every few grants, but no sooner than a quarter of live data, so the marking work stays linear in allocation
	if (gc_stress) gc_threshold = gc_live / 4;
	else gc_threshold = gc_live * 2 > GC_FLOOR ? gc_live * 2 : GC_FLOOR;
	gc_granted = 0;
}

// the shape of an object literal just built, interned once per literal by the code that builds it
i64 sub_shape_new (p64 obj) {
	return sub_shape(obj);
}

// fills a flt site from the object it just accessed
static void fsite_fill (fsite *site, i64 container, i64 pos) {
	if (!any_is_sub(container) || pos < 0) return;
	p64 obj = any_to_val(container, p64);
	i64 shape = sub_shape(obj);
	if (!shape) return;
	site->shape = shape;
	site->pos = pos;
	site->raw = key_is_flt(sub_keys(mem_to_get(obj, p64))[pos]);
}

// for a fast block: the position of key on object v, while v has a shape and the key holds a raw f64;
// a field holding a boxed flt becomes raw, the same value. 0 when v has no shape, lacks the key, or the
// key holds anything else
i64 fast_learn (i64 v, i64 key, i64 *pos) {
	if (!any_is_sub(v)) return 0;
	p64 obj = any_to_val(v, p64);
	if (!sub_shape(obj)) return 0;
	i64 at = obj_find(obj, key);
	if (at < 0) return 0;
	p64 mem = mem_to_get(obj, p64);
	if (!key_is_flt(sub_keys(mem)[at])) {
		if (!any_is_flt(mem[at])) return 0;
		mem[at] = f64_to_bits(any_to_f64(mem[at]));
		sub_keys(mem)[at] = key_to_flt(sub_keys(mem)[at]);
		sub_reshape(obj);
		if (!sub_shape(obj)) return 0;
	}
	*pos = at;
	return 1;
}

f64 key_get_f64_wide (i64 key, i64 container, fsite *site) {
	if (any_is_sub(container) && any_is_str(key)) {
		p64 obj = any_to_val(container, p64);
		i64 at = obj_find(obj, key);
		if (at >= 0) {
			p64 mem = mem_to_get(obj, p64);
			fsite_fill(site, container, at);
			return key_is_flt(sub_keys(mem)[at]) ? bits_to_f64(mem[at]) : any_to_f64(mem[at]);
		}
	}
	p64 slot;
	i64 pos = -1;
	f64 v = any_to_f64(any_to_key_wide(key, container, &slot, 0, &pos, site->pos, 0));
	fsite_fill(site, container, pos);
	return v;
}

// stores v raw when the object allows it, else as a boxed value
void key_set_f64_wide (i64 key, i64 container, fsite *site, f64 v) {
	p64 slot;
	i64 pos = -1;
	any_to_key_wide(key, container, &slot, 0, &pos, site->pos, 1);
	if (any_is_sub(container) && any_is_str(key) && pos >= 0) {
		p64 obj = any_to_val(container, p64), mem = mem_to_get(obj, p64);
		if (mem && !sub_closed(mem) && slot == &mem[pos]) {
			mem[pos] = f64_to_bits(v);
			if (!key_is_flt(sub_keys(mem)[pos])) {
				sub_keys(mem)[pos] = key_to_flt(sub_keys(mem)[pos]);
				sub_reshape(obj);
			}
			fsite_fill(site, container, pos);
			return;
		}
	}
	*slot = flt_to_any(v);
}

// for a fast loop: whether v is an array of raw integers, making an empty array one
int arr_int_ready (i64 v) {
	p64 obj = any_to_val(v, p64);
	if (arr_is_int(obj)) return 1;
	if (arr_is_raw(obj) ? arr_raw_len(obj) : len_to_get(obj, i64)) return 0;
	obj[0] = 3;
	return 1;
}

// for a fast loop: stores the integer v raw at i past the cached length of an array of raw integers when
// the general path would store it there, growing it at its end or counting from the end; 0 otherwise
int idx_put_raw_i (i64 container, i64 i, i64 v) {
	p64 obj = any_to_val(container, p64);
	if (!arr_is_int(obj)) return 0;
	i64 n = arr_raw_len(obj);
	p64 mem = mem_to_get(obj, p64);
	if (i < 0 && i + n >= 0) {
		mem[i + n] = v;
		return 1;
	}
	if (i != n) return 0;
	if (!mem || n >= heap_size(mem) / (i64)sizeof(i64)) {
		i64 cap = mem ? heap_size(mem) / (i64)sizeof(i64) * 2 : 8;
		if (cap < 8) cap = 8;
		p64 grown = new_to_get(cap, sizeof(i64));
		for (i64 k = 0; k < n; k++) grown[k] = mem[k];
		mem_to_set(obj, grown);
		mem = grown;
	}
	mem[n] = v;
	obj[0] = (n + 1) << 2 | 3;
	return 1;
}

f64 idx_get_f64_wide (i64 index, i64 container) {
	if (any_is_sub(container) && any_is_str(index)) {
		p64 obj = any_to_val(container, p64);
		i64 at = obj[0] & 1 ? pc_find(obj[0], index) : -1;
		if (at >= 0) {
			i64 v = mem_to_get(obj, p64)[at >> 1];
			return at & 1 ? bits_to_f64(v) : any_to_f64(v);
		}
	}
	p64 slot;
	return any_to_f64(any_to_idx(index, container, &slot, 0));
}

// a flt written to an empty array makes it raw; a raw array grows by one at its end, and any other write
// (a hole, a negative index) boxes its elements first
void idx_set_f64_wide (i64 index, i64 container, f64 v) {
	if (any_is_sub(container) && any_is_str(index)) {
		p64 obj = any_to_val(container, p64);
		i64 at = obj[0] & 1 ? pc_find(obj[0], index) : -1;
		if (at >= 0 && (at & 1)) {
			mem_to_get(obj, p64)[at >> 1] = f64_to_bits(v);
			return;
		}
	}
	i64 at = (index & 0xFF) == 0 ? index >> 8 : any_is_nan(index) ? -1 : any_to_int(index);
	if (any_is_mem(container) && at >= 0) {
		p64 obj = any_to_val(container, p64);
		if (arr_is_raw(obj) ? arr_raw_len(obj) == 0 : len_to_get(obj, i64) == 0) obj[0] = 1;
		i64 n = arr_raw_len(obj), i = at;
		if (arr_is_f64(obj) && i == n) {
			p64 mem = mem_to_get(obj, p64);
			if (!mem || n >= heap_size(mem) / (i64)sizeof(i64)) {
				i64 cap = mem ? heap_size(mem) / (i64)sizeof(i64) * 2 : 8;
				if (cap < 8) cap = 8;
				p64 grown = new_to_get(cap, sizeof(i64));
				for (i64 k = 0; k < n; k++) grown[k] = mem[k];
				mem_to_set(obj, grown);
				mem = grown;
			}
			mem[n] = f64_to_bits(v);
			obj[0] = (n + 1) << 2 | 1;
			return;
		}
		if (arr_is_f64(obj) && i >= 0 && i < n) {
			mem_to_get(obj, p64)[i] = f64_to_bits(v);
			return;
		}
	}
	p64 slot;
	any_to_idx(index, container, &slot, (p64)&slot);
	*slot = flt_to_any(v);
}

// index into an array, string, or object
i64 any_to_idx_wide (i64 index, i64 container, p64 *slot, p64 writable) {
	if (any_is_str(container)) {
		p64 obj = str_obj(container);
		i64 n = len_to_get(obj, i64);
		i64 i = dec_int(index);
		if (i < 0) i += n;
		*slot = &dummy_slot;
		if (i < 0 || i >= n) return IS_NIL;
		return chr_to_any((i64)mem_to_get(obj, s32)[i]);
	}
	if (any_is_mem(container) && arr_is_raw(any_to_val(container, p64))) {
		p64 raw = any_to_val(container, p64);
		i64 n = arr_raw_len(raw), i = dec_int(index);
		if (i < 0) i += n;
		if (!writable && i >= 0 && i < n) {
			i64 e = mem_to_get(raw, p64)[i];
			flt_scratch = arr_is_f64(raw) ? flt_to_any(bits_to_f64(e)) : cof_to_dec(e);
			*slot = &flt_scratch;
			return flt_scratch;
		}
		arr_plain(raw);
	}
	p64 obj = any_to_obj(container, 1);
	// objects are indexed by key i.e dict[key]; writes add a missing key
	if (any_is_sub(container)) {
		/* a field holding a value, found through the shared cache; a raw f64 one needs a box */
		i64 at = any_is_str(index) && obj[0] & 1 ? pc_find(obj[0], index) : -1;
		if (at >= 0 && !(at & 1)) {
			*slot = &mem_to_get(obj, p64)[at >> 1];
			return **slot;
		}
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
		p64 mem = mem_to_get(obj, p64);
		if (i >= heap_size(mem) / (i64)sizeof(i64)) {
			i64 cap = heap_size(mem) / (i64)sizeof(i64) * 2;
			if (cap < i + 1) cap = i + 1;
			if (cap < 8) cap = 8;
			p64 grown = new_to_get(cap, sizeof(i64));
			for (i64 k = 0; k < n; k++) grown[k] = mem[k];
			mem_to_set(obj, grown);
			mem = grown;
		}
		for (i64 k = n; k <= i; k++) mem[k] = IS_NIL;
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

// units of the code point at i: 2 for a surrogate pair, else 1
static i64 spread_width (s32 h, i64 i, i64 units) {
	int pair = h[i] >= 0xD800 && h[i] <= 0xDBFF && i + 1 < units && h[i + 1] >= 0xDC00 && h[i + 1] <= 0xDFFF;
	return pair ? 2 : 1;
}

// array spread: splice elements of src into arr_obj at pos, growing its backing store
i64 any_to_mat (i64 src, i64 unused, p64 arr_obj, p64 old_mem, i64 pos, i64 old_len) {
	p64 s;
	if (any_is_str(src)) {
		// a string spreads into its code points, one single-character string each
		p64 str = str_obj(src);
		i64 units = len_to_get(str, i64);
		s32 h = mem_to_get(str, s32);
		i64 count = 0;
		for (i64 i = 0; i < units; i++, count++) i += spread_width(h, i, units) - 1;
		s = mkarr_obj(count);
		p64 items = mem_to_get(s, p64);
		i64 k = 0;
		for (i64 i = 0; i < units; i++, k++) {
			i64 width = spread_width(h, i, units);
			items[k] = mkstr((const c32 *)(h + i), width);
			i += width - 1;
		}
		src = mem_to_any(s);
	}
	s = any_is_mem(src) ? any_to_plain(src) : any_to_obj(src, 0);
	i64 m = len_to_get(s, i64);
	p64 smem = mem_to_get(s, p64);
	if (any_is_sub(src) && m) {
		p64 vals = new_to_get(m, sizeof(i64));
		for (i64 i = 0; i < m; i++) vals[i] = sub_val(smem, i);
		smem = vals;
	}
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
	p64 smem = mem_to_get(s, p64), skeys = sub_keys(smem);
	for (i64 i = 0; i < m; i++) obj_put(obj, key_raw(skeys[i]), sub_val(smem, i));
	return len_to_get(obj, i64);
}

// object rest: a copy of src without the n given keys
i64 any_to_rst (i64 src, p64 keys, i64 n) {
	p64 out = new_to_get(4, sizeof(i64));
	len_to_set(out, 0);
	if (any_is_sub(src)) {
		p64 s = any_to_val(src, p64);
		i64 m = len_to_get(s, i64);
		p64 smem = mem_to_get(s, p64), skeys = sub_keys(smem);
		for (i64 i = 0; i < m; i++) {
			i64 skip = 0;
			for (i64 k = 0; k < n; k++) if (val_eq(key_raw(skeys[i]), keys[k])) skip = 1;
			if (!skip) obj_put(out, key_raw(skeys[i]), sub_val(smem, i));
		}
	}
	return sub_to_any(out);
}

i64 any_to_yield (i64 value);

i64 any_to_jmp (i64 a, i64 b) {
	(void)b;
	return any_to_yield(a);
}

#define GEN_MARK 0x00676e656c6c7941LL

int any_is_gen (i64 v) {
	return any_is_sub(v) && fun_to_get(any_to_val(v, p64), i64) == GEN_MARK;
}

// no reclamation, so separating a shared object is the identity for now
i64 any_to_sep (i64 a, i64 b) {
	return a;
}

// for-in yields the keys of an object or the indexes of an array, for-of yields the values
i64 key_in_obj (p64 obj, i64 i, i64 v) {
	return any_is_sub(v) ? sub_key(mem_to_get(obj, p64), i) : any_to_dec(i, 0);
}

i64 key_of_obj (p64 obj, i64 i, i64 v) {
	if (any_is_sub(v)) return sub_val(mem_to_get(obj, p64), i);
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
		ally_longjmp(*ally_jmp, 1);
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
	p64 mem = new_to_get(6, sizeof(i64)), keys = sub_keys(mem);
	mem[0] = fun_native(con_print);
	mem[1] = fun_native(con_write);
	mem[2] = fun_native(con_clear);
	keys[0] = mkcstr("print");
	keys[1] = mkcstr("write");
	keys[2] = mkcstr("clear");
	len_to_set(obj, 3);
	mem_to_set(obj, mem);
	fun_to_set(obj, &fun_of_sub);
	console = sub_to_any(obj);
	return console;
}

int _argc = 0;
char **_argv = NULL;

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
	p64 mem = new_to_get(16, sizeof(i64)), keys = sub_keys(mem);
	mem[0] = sys_console();
	mem[1] = sys_args();
	mem[2] = fun_native(&sys_read);
	mem[3] = fun_native(&sys_write);
	mem[4] = fun_native(&sys_exit);
	mem[5] = fun_native(&sys_exists);
	mem[6] = fun_native(&sys_mkdir);
	mem[7] = fun_native(&sys_run);
	keys[0] = mkcstr("console");
	keys[1] = mkcstr("args");
	keys[2] = mkcstr("read");
	keys[3] = mkcstr("write");
	keys[4] = mkcstr("exit");
	keys[5] = mkcstr("exists");
	keys[6] = mkcstr("mkdir");
	keys[7] = mkcstr("run");
	len_to_set(obj, 8);
	mem_to_set(obj, mem);
	fun_to_set(obj, &fun_of_sub);
	module = sub_to_any(obj);
	return module;
}

// an object of n native functions keyed by name
static i64 mod_object (i64 n, const char **names, x64 *natives) {
	p64 obj = new_to_get(4, sizeof(i64));
	p64 mem = new_to_get(n * 2, sizeof(i64)), keys = sub_keys(mem);
	for (i64 i = 0; i < n; i++) {
		mem[i] = fun_native(natives[i]);
		keys[i] = mkcstr(names[i]);
	}
	len_to_set(obj, n);
	mem_to_set(obj, mem);
	fun_to_set(obj, &fun_of_sub);
	i64 module = sub_to_any(obj);
	return module;
}

// builtin math module: every function works in DEC64 or wide decimal and rounds once, so no
// binary floating point error is borrowed; a non-number argument or a domain error gives nan
#define MATH_ARG(n) if (arc < (n)) return IS_NIL; for (i64 i_ = 0; i_ < (n); i_++) if (any_is_nan(arv[i_])) return IS_NIL

// integer rounding of a number: mode 0 trunc, 1 floor, 2 ceil, 3 round (halves toward +infinity)
static i64 dec_round_mode (i64 v, int mode) {
	__int128 c = dec_c(v);
	i64 e = dec_e(v);
	if (e >= 0 || c == 0) return v;
	if (-e > 17) return (mode == 1 || mode == 3) && c < 0 ? dec_pack(-1, 0) : mode == 2 && c > 0 ? dec_pack(1, 0) : 0;
	__int128 p = dec_p10(-e), q = c / p, r = c % p;
	if (mode == 0) return dec_pack(q, 0);
	if (mode == 2) return dec_pack(r > 0 ? q + 1 : q, 0);
	if (r < 0) { q--; r += p; } // floor, with r now in [0, p)
	if (mode == 3 && r * 2 >= p) q++;
	return dec_pack(q, 0);
}

static i64 math_abs (i64 arc, p64 arv, p64 art) { MATH_ARG(1); return dec_c(arv[0]) < 0 ? dec_pack(-dec_c(arv[0]), dec_e(arv[0])) : arv[0]; }
static i64 math_trunc (i64 arc, p64 arv, p64 art) { MATH_ARG(1); return dec_round_mode(arv[0], 0); }
static i64 math_floor (i64 arc, p64 arv, p64 art) { MATH_ARG(1); return dec_round_mode(arv[0], 1); }
static i64 math_ceil (i64 arc, p64 arv, p64 art) { MATH_ARG(1); return dec_round_mode(arv[0], 2); }
static i64 math_round (i64 arc, p64 arv, p64 art) { MATH_ARG(1); return dec_round_mode(arv[0], 3); }
static i64 math_sign (i64 arc, p64 arv, p64 art) { MATH_ARG(1); return dec_pack(dec_c(arv[0]) > 0 ? 1 : dec_c(arv[0]) < 0 ? -1 : 0, 0); }

static i64 math_sqrt (i64 arc, p64 arv, p64 art) {
	if (arc >= 1 && any_is_flt(arv[0])) return flt_to_any(sqrt(flt_to_val(arv[0])));
	MATH_ARG(1);
	return ally_sqrt_dec(arv[0]);
}

i64 ally_math_sqrt (i64 v) {
	return ally_math_sqrt_inline(v);
}

static i64 math_cbrt (i64 arc, p64 arv, p64 art) {
	MATH_ARG(1);
	wd x = wd_from_dec(arv[0]), a = wd_abs(x);
	if (x.c == 0) return 0;
	// starting from e^(ln|x| / 3), Newton's step y = (2y + |x| / y^2) / 3
	wd y = wd_exp(wd_divi(wd_ln(a), 3));
	for (int i = 0; i < 3; i++) y = wd_divi(wd_add(wd_muli(y, 2), wd_div(a, wd_mul(y, y))), 3);
	return wd_to_dec(x.c < 0 ? wd_neg(y) : y);
}

static i64 math_exp (i64 arc, p64 arv, p64 art) { MATH_ARG(1); return wd_to_dec(wd_exp(wd_from_dec(arv[0]))); }
static i64 math_expm1 (i64 arc, p64 arv, p64 art) { MATH_ARG(1); return wd_to_dec(wd_expm1(wd_from_dec(arv[0]))); }

static i64 math_log (i64 arc, p64 arv, p64 art) {
	MATH_ARG(1);
	if (dec_c(arv[0]) <= 0) return IS_NIL;
	return wd_to_dec(wd_ln(wd_from_dec(arv[0])));
}

static i64 math_log1p (i64 arc, p64 arv, p64 art) {
	MATH_ARG(1);
	wd x = wd_from_dec(arv[0]);
	if (wd_cmp(x, wd_int(-1)) <= 0) return IS_NIL;
	return wd_to_dec(wd_log1p(x));
}

static i64 math_log2 (i64 arc, p64 arv, p64 art) {
	MATH_ARG(1);
	if (dec_c(arv[0]) <= 0) return IS_NIL;
	wd_init();
	return wd_to_dec(wd_div(wd_ln(wd_from_dec(arv[0])), W_LN2));
}

static i64 math_log10 (i64 arc, p64 arv, p64 art) {
	MATH_ARG(1);
	__int128 c = dec_c(arv[0]);
	if (c <= 0) return IS_NIL;
	// a power of ten has an exact logarithm
	i64 e = dec_e(arv[0]);
	while (c % 10 == 0) { c /= 10; e++; }
	if (c == 1) return any_to_dec(e, 0);
	wd_init();
	return wd_to_dec(wd_div(wd_ln(wd_from_dec(arv[0])), W_LN10));
}

// sine (0), cosine (1) or tangent (2)
static i64 math_trig (i64 arc, p64 arv, int which) {
	MATH_ARG(1);
	wd s, c;
	if (!wd_sincos(wd_from_dec(arv[0]), &s, &c)) dec_sincos_big(arv[0], &s, &c);
	if (which == 2) return c.c == 0 ? IS_NIL : wd_to_dec(wd_div(s, c));
	return wd_to_dec(which == 0 ? s : c);
}

static i64 math_sin (i64 arc, p64 arv, p64 art) { return math_trig(arc, arv, 0); }
static i64 math_cos (i64 arc, p64 arv, p64 art) { return math_trig(arc, arv, 1); }
static i64 math_tan (i64 arc, p64 arv, p64 art) { return math_trig(arc, arv, 2); }

static i64 math_atan (i64 arc, p64 arv, p64 art) { MATH_ARG(1); return wd_to_dec(wd_atan(wd_from_dec(arv[0]))); }

// asin x = atan(x / sqrt(1 - x^2)), with the endpoints exact
static wd wd_asin (wd x) {
	wd_init();
	wd one = W_ONE, d = wd_sub(one, wd_mul(x, x));
	if (d.c == 0) return x.c < 0 ? wd_neg(W_PI2) : W_PI2;
	return wd_atan(wd_div(x, wd_sqrt(d)));
}

static i64 math_asin (i64 arc, p64 arv, p64 art) {
	MATH_ARG(1);
	wd x = wd_from_dec(arv[0]);
	if (wd_cmp(wd_abs(x), W_ONE) > 0) return IS_NIL;
	return wd_to_dec(wd_asin(x));
}

static i64 math_acos (i64 arc, p64 arv, p64 art) {
	MATH_ARG(1);
	wd_init();
	wd x = wd_from_dec(arv[0]);
	if (wd_cmp(wd_abs(x), W_ONE) > 0) return IS_NIL;
	if (wd_cmp(x, W_ONE) == 0) return 0;
	return wd_to_dec(wd_sub(W_PI2, wd_asin(x)));
}

static i64 math_atan2 (i64 arc, p64 arv, p64 art) {
	MATH_ARG(2);
	wd_init();
	wd y = wd_from_dec(arv[0]), x = wd_from_dec(arv[1]);
	if (x.c == 0) return y.c == 0 ? 0 : wd_to_dec(y.c < 0 ? wd_neg(W_PI2) : W_PI2);
	wd a = wd_atan(wd_div(y, x));
	if (x.c < 0) a = y.c < 0 ? wd_sub(a, W_PI) : wd_add(a, W_PI);
	return wd_to_dec(a);
}

static i64 math_sinh (i64 arc, p64 arv, p64 art) {
	MATH_ARG(1);
	// (e^x - e^-x) / 2 = (u + u / (u + 1)) / 2 with u = e^x - 1, which keeps small x exact
	wd x = wd_from_dec(arv[0]), u = wd_expm1(wd_abs(x));
	if (u.e > 400) return IS_NIL;
	wd r = wd_mul(wd_add(u, wd_div(u, wd_add(u, W_ONE))), W_HALF);
	return wd_to_dec(x.c < 0 ? wd_neg(r) : r);
}

static i64 math_cosh (i64 arc, p64 arv, p64 art) {
	MATH_ARG(1);
	wd_init();
	wd t = wd_exp(wd_abs(wd_from_dec(arv[0])));
	if (t.e > 400) return IS_NIL;
	return wd_to_dec(wd_mul(wd_add(t, wd_div(W_ONE, t)), W_HALF));
}

static i64 math_tanh (i64 arc, p64 arv, p64 art) {
	MATH_ARG(1);
	wd_init();
	// tanh x = u / (u + 2) with u = e^(2x) - 1; past 40 it is 1 to every DEC64 digit
	wd x = wd_from_dec(arv[0]);
	if (fabs(wd_est(x)) > 40) return dec_pack(x.c < 0 ? -1 : 1, 0);
	wd u = wd_expm1(wd_muli(wd_abs(x), 2));
	wd r = wd_div(u, wd_add(u, wd_int(2)));
	return wd_to_dec(x.c < 0 ? wd_neg(r) : r);
}

static i64 math_asinh (i64 arc, p64 arv, p64 art) {
	MATH_ARG(1);
	wd_init();
	// asinh x = log1p(x + x^2 / (1 + sqrt(1 + x^2))), on |x|
	wd x = wd_from_dec(arv[0]), a = wd_abs(x), r;
	if (wd_est(a) > 1e30) r = wd_add(wd_ln(a), W_LN2);
	else {
		wd x2 = wd_mul(a, a);
		r = wd_log1p(wd_add(a, wd_div(x2, wd_add(W_ONE, wd_sqrt(wd_add(W_ONE, x2))))));
	}
	return wd_to_dec(x.c < 0 ? wd_neg(r) : r);
}

static i64 math_acosh (i64 arc, p64 arv, p64 art) {
	MATH_ARG(1);
	wd_init();
	wd x = wd_from_dec(arv[0]);
	if (wd_cmp(x, W_ONE) < 0) return IS_NIL;
	if (wd_est(x) > 1e30) return wd_to_dec(wd_add(wd_ln(x), W_LN2));
	// acosh x = log1p(t + sqrt(t^2 + 2t)) with t = x - 1
	wd t = wd_sub(x, W_ONE);
	return wd_to_dec(wd_log1p(wd_add(t, wd_sqrt(wd_add(wd_mul(t, t), wd_muli(t, 2))))));
}

static i64 math_atanh (i64 arc, p64 arv, p64 art) {
	MATH_ARG(1);
	wd_init();
	wd x = wd_from_dec(arv[0]);
	if (wd_cmp(wd_abs(x), W_ONE) >= 0) return IS_NIL;
	// atanh x = log1p(2x / (1 - x)) / 2
	return wd_to_dec(wd_mul(wd_log1p(wd_div(wd_muli(x, 2), wd_sub(W_ONE, x))), W_HALF));
}

static i64 math_pow (i64 arc, p64 arv, p64 art) {
	MATH_ARG(2);
	int bad;
	wd r = wd_pow(wd_from_dec(arv[0]), wd_from_dec(arv[1]), &bad);
	return bad ? IS_NIL : wd_to_dec(r);
}

static i64 math_hypot (i64 arc, p64 arv, p64 art) {
	wd sum = {0, 0};
	for (i64 i = 0; i < arc; i++) {
		if (any_is_nan(arv[i])) return IS_NIL;
		wd x = wd_from_dec(arv[i]);
		sum = wd_add(sum, wd_mul(x, x));
	}
	return wd_to_dec(wd_sqrt(sum));
}

// a uniformly random DEC64 fraction in [0, 1) with 16 decimal digits
static i64 math_random (i64 arc, p64 arv, p64 art) {
	static int seeded = 0;
	if (!seeded) { srand48((long)time(NULL) ^ (long)(intptr_t)&seeded); seeded = 1; }
	i64 hi = (i64)(drand48() * 1e8), lo = (i64)(drand48() * 1e8);
	return dec_pack((__int128)hi * 100000000 + lo, -16);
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

// ToUint32: the integer part modulo 2^32, computed from the coefficient so no digit is lost
static uint32_t dec_uint32 (i64 v) {
	__int128 c = dec_c(v);
	i64 e = dec_e(v);
	if (e < 0) c = -e > 17 ? 0 : c / dec_p10(-e);
	u64 m = (u64)(uint32_t)(i64)(c % ((__int128)1 << 32) + ((__int128)1 << 32));
	for (i64 k = 0; k < e && m; k++) m = (m * 10) & 0xFFFFFFFFu;
	return (uint32_t)m;
}

// float32 rounding is binary by definition: the nearest float32, whose exact value is rounded once to DEC64
static i64 math_fround (i64 arc, p64 arv, p64 art) {
	MATH_ARG(1);
	float f = (float)dec_to_dbl(arv[0]);
	if (isinf(f)) return IS_NIL;
	char buf[64];
	snprintf(buf, sizeof buf, "%.40e", (f64)f);
	return dec_text(buf);
}

// the number of leading zero bits of ToUint32(x), 32 for zero
static i64 math_clz32 (i64 arc, p64 arv, p64 art) {
	MATH_ARG(1);
	uint32_t x = dec_uint32(arv[0]);
	return any_to_dec(x == 0 ? 32 : __builtin_clz(x), 0);
}

// 32-bit integer multiplication: the low 32 bits of the product, signed
static i64 math_imul (i64 arc, p64 arv, p64 art) {
	MATH_ARG(2);
	uint32_t r = dec_uint32(arv[0]) * dec_uint32(arv[1]);
	return dec_pack((int32_t)r, 0);
}

// the constants of the math module, rounded once from 34 digits to DEC64
static const char *math_constants[] = {
	"2.718281828459045235360287471352662498",  // E
	"2.302585092994045684017991454684364208",  // LN10
	"0.6931471805599453094172321214581765681", // LN2
	"0.4342944819032518276511289189166050823", // LOG10E
	"1.442695040888963407359924681001892137",  // LOG2E
	"3.141592653589793238462643383279502884",  // PI
	"0.7071067811865475244008443621048490393", // SQRT1_2
	"1.414213562373095048801688724209698079",  // SQRT2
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
	for (i64 i = 0; i < consts; i++) mem[fns + i] = wd_to_dec(wd_text(math_constants[i]));
	for (i64 i = 0; i < n; i++) sub_keys(mem)[i] = mkcstr(names[i]);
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
			arr_plain(obj);
			i64 len = len_to_get(obj, i64);
			p64 mem = mem_to_get(obj, p64);
			sb_push(b, '[');
			for (i64 i = 0; i < len; i++) {
				if (i) sb_push(b, ',');
				i64 val = mem[i];
				if (any_is_nan(val) && any_to_tag(val, i64) == IS_FUN) sb_ascii(b, "null");
				else sb_json(b, val, depth + 1);
			}
			sb_push(b, ']');
			return;
		}
		case IS_SUB: {
			if (any_is_gen(v)) { sb_ascii(b, "null"); return; }
			p64 obj = any_to_val(v, p64);
			i64 len = len_to_get(obj, i64);
			p64 mem = mem_to_get(obj, p64);
			int first = 1;
			sb_push(b, '{');
			for (i64 i = 0; i < len; i++) {
				i64 val = sub_val(mem, i);
				if (any_is_nan(val) && any_to_tag(val, i64) == IS_FUN) continue;
				if (!first) sb_push(b, ',');
				first = 0;
				sb_json_str(b, sub_key(mem, i));
				sb_push(b, ':');
				sb_json(b, val, depth + 1);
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

// JSON.parse-strict reader for net.parse. Strings stay UTF-16 units, matching mkutf8.
typedef struct { s32 s; i64 n, i; } jparse;

static void json_fail (void) {
	ally_throw(mkcstr("invalid JSON"));
}

static int json_ws (c32 c) {
	return c == 0x20 || c == 0x09 || c == 0x0A || c == 0x0D;
}

static void json_skip (jparse *p) {
	while (p->i < p->n && json_ws(p->s[p->i])) p->i++;
}

static c32 json_peek (jparse *p) {
	return p->i < p->n ? p->s[p->i] : 0;
}

static int json_hex (c32 c) {
	if (c >= '0' && c <= '9') return (int)(c - '0');
	if (c >= 'a' && c <= 'f') return (int)(c - 'a' + 10);
	if (c >= 'A' && c <= 'F') return (int)(c - 'A' + 10);
	return -1;
}

static p64 json_object (void) {
	p64 obj = new_to_get(4, sizeof(i64));
	p64 mem = new_to_get(8, sizeof(i64));
	len_to_set(obj, 0);
	mem_to_set(obj, mem);
	fun_to_set(obj, &fun_of_sub);
	return obj;
}

static void json_push (p64 obj, i64 val) {
	i64 n = len_to_get(obj, i64);
	p64 mem = mem_to_get(obj, p64);
	i64 cap = heap_size(mem) / (i64)sizeof(i64);
	if (n >= cap) {
		i64 grow = cap < 4 ? 4 : cap * 2;
		p64 next = new_to_get(grow, sizeof(i64));
		for (i64 i = 0; i < n; i++) next[i] = mem[i];
		mem_to_set(obj, next);
		mem = next;
	}
	mem[n] = val;
	len_to_set(obj, n + 1);
}

static i64 json_value (jparse *p, int depth);

static i64 json_string (jparse *p) {
	if (json_peek(p) != '"') json_fail();
	p->i++;
	sbuf b = {0};
	while (p->i < p->n) {
		c32 c = p->s[p->i++];
		if (c == '"') {
			i64 s = mkstr(b.data, b.len);
			free(b.data);
			return s;
		}
		if (c < 0x20) json_fail();
		if (c != '\\') {
			sb_push(&b, c);
			continue;
		}
		if (p->i >= p->n) json_fail();
		c32 e = p->s[p->i++];
		if (e == '"' || e == '\\' || e == '/') sb_push(&b, e);
		else if (e == 'b') sb_push(&b, 0x08);
		else if (e == 'f') sb_push(&b, 0x0C);
		else if (e == 'n') sb_push(&b, 0x0A);
		else if (e == 'r') sb_push(&b, 0x0D);
		else if (e == 't') sb_push(&b, 0x09);
		else if (e == 'u') {
			int v = 0;
			for (int k = 0; k < 4; k++) {
				if (p->i >= p->n) json_fail();
				int h = json_hex(p->s[p->i++]);
				if (h < 0) json_fail();
				v = (v << 4) | h;
			}
			sb_push(&b, (c32)v);
		} else json_fail();
	}
	json_fail();
	return IS_NIL;
}

static i64 json_number (jparse *p) {
	int neg = 0;
	if (json_peek(p) == '-') { neg = 1; p->i++; }
	if (p->i >= p->n || p->s[p->i] < '0' || p->s[p->i] > '9') json_fail();
	__int128 c = 0;
	i64 e = 0;
	int any = 0;
	if (p->s[p->i] == '0') {
		any = 1;
		p->i++;
		if (p->i < p->n && p->s[p->i] >= '0' && p->s[p->i] <= '9') json_fail();
	} else {
		while (p->i < p->n && p->s[p->i] >= '0' && p->s[p->i] <= '9') {
			any = 1;
			if (c < ((__int128)1 << 100)) c = c * 10 + (p->s[p->i] - '0');
			else e++;
			p->i++;
		}
	}
	if (json_peek(p) == '.') {
		p->i++;
		if (p->i >= p->n || p->s[p->i] < '0' || p->s[p->i] > '9') json_fail();
		while (p->i < p->n && p->s[p->i] >= '0' && p->s[p->i] <= '9') {
			any = 1;
			if (c < ((__int128)1 << 100)) {
				c = c * 10 + (p->s[p->i] - '0');
				e--;
			}
			p->i++;
		}
	}
	if (json_peek(p) == 'e' || json_peek(p) == 'E') {
		p->i++;
		int xn = 0;
		if (json_peek(p) == '-' || json_peek(p) == '+') xn = p->s[p->i++] == '-';
		if (p->i >= p->n || p->s[p->i] < '0' || p->s[p->i] > '9') json_fail();
		i64 x = 0;
		while (p->i < p->n && p->s[p->i] >= '0' && p->s[p->i] <= '9') {
			if (x < 1000000) x = x * 10 + (p->s[p->i] - '0');
			else x = 1000000;
			p->i++;
		}
		e += xn ? -x : x;
	}
	if (!any) json_fail();
	return dec_pack(neg ? -c : c, e);
}

static int json_word (jparse *p, const char *word) {
	for (const char *w = word; *w; w++) {
		if (p->i >= p->n || p->s[p->i] != (c32)(unsigned char)*w) return 0;
		p->i++;
	}
	return 1;
}

static i64 json_array (jparse *p, int depth) {
	p->i++;
	p64 arr = mkarr_obj(0);
	json_skip(p);
	if (json_peek(p) == ']') { p->i++; return mem_to_any(arr); }
	for (;;) {
		json_push(arr, json_value(p, depth));
		json_skip(p);
		c32 c = json_peek(p);
		if (c == ']') { p->i++; return mem_to_any(arr); }
		if (c != ',') json_fail();
		p->i++;
		json_skip(p);
		if (json_peek(p) == ']') json_fail();
	}
}

static i64 json_object_value (jparse *p, int depth) {
	p->i++;
	p64 obj = json_object();
	json_skip(p);
	if (json_peek(p) == '}') { p->i++; return sub_to_any(obj); }
	for (;;) {
		json_skip(p);
		i64 key = json_string(p);
		json_skip(p);
		if (json_peek(p) != ':') json_fail();
		p->i++;
		obj_put(obj, key, json_value(p, depth));
		json_skip(p);
		c32 c = json_peek(p);
		if (c == '}') { p->i++; return sub_to_any(obj); }
		if (c != ',') json_fail();
		p->i++;
		json_skip(p);
		if (json_peek(p) == '}') json_fail();
	}
}

static i64 json_value (jparse *p, int depth) {
	if (depth > 512) json_fail();
	json_skip(p);
	c32 c = json_peek(p);
	if (c == '"') return json_string(p);
	if (c == '{') return json_object_value(p, depth + 1);
	if (c == '[') return json_array(p, depth + 1);
	if (c == 't') {
		if (!json_word(p, "true")) json_fail();
		return var_to_any(1);
	}
	if (c == 'f') {
		if (!json_word(p, "false")) json_fail();
		return var_to_any(0);
	}
	if (c == 'n') {
		if (!json_word(p, "null")) json_fail();
		return IS_NIL;
	}
	if (c == '-' || (c >= '0' && c <= '9')) return json_number(p);
	json_fail();
	return IS_NIL;
}

static i64 net_parse (i64 arc, p64 arv, p64 art) {
	(void)art;
	if (arc < 1 || !any_is_str(arv[0])) json_fail();
	c32 one;
	jparse p;
	p.s = str_chars(arv[0], &one, &p.n);
	p.i = 0;
	i64 value = json_value(&p, 0);
	json_skip(&p);
	if (p.i != p.n) json_fail();
	return value;
}

extern char **environ;

static void promise_scan (void);

enum { PROMISE_PENDING, PROMISE_FULFILLED, PROMISE_REJECTED };

typedef struct promise_reaction {
	i64 on_ok, on_err, next;
	struct promise_reaction *link;
} promise_reaction;

typedef struct fiber fiber;

typedef struct promise_state {
	i64 promise, value;
	int status, handled;
	promise_reaction *reactions;
	fiber *awaiters;
	struct promise_state *link;
} promise_state;

typedef struct promise_task {
	promise_reaction *reaction;
	i64 promise;
	struct promise_task *link;
} promise_task;

typedef struct fetch_job {
	pid_t pid;
	int pipe_fd, exited, status;
	char record[8192];
	size_t used;
	char body_tmp[40], out_tmp[40], hdr_tmp[40];
	char **header_args;
	int header_count;
	i64 promise;
	struct fetch_job *link;
} fetch_job;

static promise_state *promises = NULL;
static promise_task *tasks = NULL, *tasks_tail = NULL;
static fetch_job *jobs = NULL;
static int loop_kq = -1;
static int loop_listen_fd = -1;
static int unhandled_rejection = 0;
static i64 unhandled_reason = 0;

static void promise_scan (void) {
	for (promise_state *p = promises; p; p = p->link) {
		gc_mark(p->promise);
		gc_mark(p->value);
		for (promise_reaction *r = p->reactions; r; r = r->link) {
			gc_mark(r->on_ok);
			gc_mark(r->on_err);
			gc_mark(r->next);
		}
	}
	for (promise_task *t = tasks; t; t = t->link) {
		gc_mark(t->promise);
		if (t->reaction) {
			gc_mark(t->reaction->on_ok);
			gc_mark(t->reaction->on_err);
			gc_mark(t->reaction->next);
		}
	}
	for (fetch_job *j = jobs; j; j = j->link) gc_mark(j->promise);
	if (unhandled_rejection) gc_mark(unhandled_reason);
}

static promise_state *promise_find (i64 promise) {
	if (!any_is_promise(promise)) return NULL;
	p64 obj = any_to_obj(promise, 0);
	for (promise_state *p = promises; p; p = p->link) {
		if (any_to_obj(p->promise, 0) == obj) return p;
	}
	return NULL;
}

static void loop_step (int timeout_ms);
static int loop_ensure (void) {
	if (loop_kq < 0) loop_kq = kqueue();
	return loop_kq >= 0;
}

static p64 ally_call_slot (i64 argc, p64 argv) {
	if (!ars_end || argc < 0 || ars_end - ars <= ALLY_CALL_STACK) return argv;
	p64 slot = ars_end - ALLY_CALL_STACK;
	for (i64 i = 0; i < argc; i++) slot[i] = argv[i];
	return slot;
}

static void promise_link (promise_state *state, promise_reaction *reaction) {
	reaction->link = NULL;
	if (!state->reactions) {
		state->reactions = reaction;
		return;
	}
	promise_reaction *tail = state->reactions;
	while (tail->link) tail = tail->link;
	tail->link = reaction;
}

static i64 promise_invoke (i64 fun, i64 arg, int *threw) {
	*threw = 0;
	if (!any_is_fun(fun)) return arg;
	p64 obj = any_to_obj(fun, 0);
	x64 native = fun_to_get(obj, x64);
	i64 raw[1] = {arg};
	p64 argv = ally_call_slot(1, raw);
	j64 jmp, *prev = ally_jmp;
	ally_jmp = &jmp;
	i64 result = IS_NIL;
	if (ally_setjmp(jmp) == 0) result = native(1, argv, obj);
	else {
		*threw = 1;
		result = ally_err;
	}
	ally_jmp = prev;
	return result;
}

static void promise_enqueue (i64 promise, promise_reaction *reaction) {
	promise_task *task = calloc(1, sizeof *task);
	if (!task) ally_fail("out of memory");
	task->promise = promise;
	task->reaction = reaction;
	if (tasks_tail) tasks_tail->link = task;
	else tasks = task;
	tasks_tail = task;
}

static i64 promise_make (void);
static void promise_settle (i64 promise, int status, i64 value);

static void promise_resolve (i64 promise, i64 value) {
	if (value == promise) {
		promise_settle(promise, PROMISE_REJECTED, mkcstr("promise cycle"));
		return;
	}
	promise_state *inner = promise_find(value);
	if (inner) {
		inner->handled = 1;
		promise_reaction *reaction = calloc(1, sizeof *reaction);
		if (!reaction) ally_fail("out of memory");
		reaction->next = promise;
		if (inner->status == PROMISE_PENDING) promise_link(inner, reaction);
		else promise_enqueue(value, reaction);
		return;
	}
	promise_settle(promise, PROMISE_FULFILLED, value);
}

static void fiber_wake (fiber *fiber);
static fiber *fiber_await_next (fiber *fiber);

static void promise_settle (i64 promise, int status, i64 value) {
	promise_state *state = promise_find(promise);
	if (!state || state->status != PROMISE_PENDING) return;
	state->status = status;
	state->value = value;
	for (promise_reaction *r = state->reactions; r; r = r->link) promise_enqueue(promise, r);
	state->reactions = NULL;
	fiber *awaiter = state->awaiters;
	state->awaiters = NULL;
	while (awaiter) {
		fiber *next = fiber_await_next(awaiter);
		fiber_wake(awaiter);
		awaiter = next;
	}
}

static i64 promise_bound (i64 promise, x64 native) {
	p64 f = new_to_get(4, sizeof(i64));
	env_to_set(f, promise);
	fun_to_set(f, native);
	return fun_to_any(f);
}

static i64 promise_then (i64 arc, p64 arv, p64 art);
static i64 promise_catch (i64 arc, p64 arv, p64 art);

static i64 promise_make (void) {
	p64 obj = json_object();
	fun_to_set(obj, PROMISE_MARK);
	i64 promise = sub_to_any(obj);
	promise_state *state = calloc(1, sizeof *state);
	if (!state) ally_fail("out of memory");
	state->promise = promise;
	state->value = IS_NIL;
	state->awaiters = NULL;
	state->link = promises;
	promises = state;
	obj_put(obj, mkcstr("then"), promise_bound(promise, promise_then));
	obj_put(obj, mkcstr("catch"), promise_bound(promise, promise_catch));
	return promise;
}

static i64 promise_reject_now (i64 reason) {
	i64 promise = promise_make();
	promise_settle(promise, PROMISE_REJECTED, reason);
	return promise;
}

static void promise_attach (i64 promise, i64 on_ok, i64 on_err, i64 next) {
	promise_state *state = promise_find(promise);
	if (!state) return;
	state->handled = 1;
	promise_reaction *reaction = calloc(1, sizeof *reaction);
	if (!reaction) ally_fail("out of memory");
	reaction->on_ok = on_ok;
	reaction->on_err = on_err;
	reaction->next = next;
	if (state->status == PROMISE_PENDING) promise_link(state, reaction);
	else promise_enqueue(promise, reaction);
}

static i64 promise_then (i64 arc, p64 arv, p64 art) {
	i64 promise = env_to_get(art, i64);
	i64 next = promise_make();
	i64 on_ok = arc > 0 ? arv[0] : IS_NIL;
	i64 on_err = arc > 1 ? arv[1] : IS_NIL;
	promise_attach(promise, on_ok, on_err, next);
	return next;
}

static i64 promise_catch (i64 arc, p64 arv, p64 art) {
	i64 argv[2] = {IS_NIL, arc > 0 ? arv[0] : IS_NIL};
	return promise_then(2, argv, art);
}

static void promise_run_task (promise_task *task) {
	promise_state *state = promise_find(task->promise);
	if (!state || state->status == PROMISE_PENDING) return;
	promise_reaction *reaction = task->reaction;
	if (!reaction) return;
	i64 next = reaction->next;
	i64 callback = state->status == PROMISE_FULFILLED ? reaction->on_ok : reaction->on_err;
	if (!any_is_fun(callback)) {
		promise_settle(next, state->status, state->value);
	} else {
		int threw = 0;
		i64 result = promise_invoke(callback, state->value, &threw);
		if (threw) promise_settle(next, PROMISE_REJECTED, result);
		else promise_resolve(next, result);
	}
	free(reaction);
}

static int fiber_flush (void);

static void promise_flush (void) {
	for (;;) {
		while (tasks) {
			promise_task *task = tasks;
			tasks = task->link;
			if (!tasks) tasks_tail = NULL;
			promise_run_task(task);
			free(task);
		}
		if (!fiber_flush()) break;
	}
}

#define FIBER_STACK (1 << 20)
#define FIBER_RS (1 << 12)

typedef struct {
	i64 rax, rbx, rcx, rdx, rsi, rdi, nop, rip, arc, ally_err;
	p64 pax, pbx, pcx, pdx, rsp, rdp, arv, art, ars, are, ars_end;
	i08 eax, ebx, ecx, edx;
	j64 *ally_jmp;
} fiber_regs;

#if defined(__aarch64__)
typedef struct {
	u64 x19, x20, x21, x22, x23, x24, x25, x26, x27, x28;
	u64 fp, lr, sp;
	u64 d8, d9, d10, d11, d12, d13, d14, d15;
} fiber_ctx;
__asm__(
	".text\n"
	".p2align 2\n"
	".globl _ally_ctx_switch\n"
	"_ally_ctx_switch:\n"
	"	stp x19, x20, [x0, #0]\n"
	"	stp x21, x22, [x0, #16]\n"
	"	stp x23, x24, [x0, #32]\n"
	"	stp x25, x26, [x0, #48]\n"
	"	stp x27, x28, [x0, #64]\n"
	"	stp x29, x30, [x0, #80]\n"
	"	mov x9, sp\n"
	"	str x9, [x0, #96]\n"
	"	stp d8, d9, [x0, #104]\n"
	"	stp d10, d11, [x0, #120]\n"
	"	stp d12, d13, [x0, #136]\n"
	"	stp d14, d15, [x0, #152]\n"
	"	ldp x19, x20, [x1, #0]\n"
	"	ldp x21, x22, [x1, #16]\n"
	"	ldp x23, x24, [x1, #32]\n"
	"	ldp x25, x26, [x1, #48]\n"
	"	ldp x27, x28, [x1, #64]\n"
	"	ldp x29, x30, [x1, #80]\n"
	"	ldr x9, [x1, #96]\n"
	"	mov sp, x9\n"
	"	ldp d8, d9, [x1, #104]\n"
	"	ldp d10, d11, [x1, #120]\n"
	"	ldp d12, d13, [x1, #136]\n"
	"	ldp d14, d15, [x1, #152]\n"
	"	ret\n"
);
#elif defined(__x86_64__)
typedef struct {
	u64 rbx, rbp, r12, r13, r14, r15, rip, rsp;
} fiber_ctx;
__asm__(
	".text\n"
	".globl _ally_ctx_switch\n"
	"_ally_ctx_switch:\n"
	"	movq %rbx, 0(%rdi)\n"
	"	movq %rbp, 8(%rdi)\n"
	"	movq %r12, 16(%rdi)\n"
	"	movq %r13, 24(%rdi)\n"
	"	movq %r14, 32(%rdi)\n"
	"	movq %r15, 40(%rdi)\n"
	"	movq (%rsp), %rax\n"
	"	movq %rax, 48(%rdi)\n"
	"	leaq 8(%rsp), %rax\n"
	"	movq %rax, 56(%rdi)\n"
	"	movq 0(%rsi), %rbx\n"
	"	movq 8(%rsi), %rbp\n"
	"	movq 16(%rsi), %r12\n"
	"	movq 24(%rsi), %r13\n"
	"	movq 32(%rsi), %r14\n"
	"	movq 40(%rsi), %r15\n"
	"	movq 56(%rsi), %rsp\n"
	"	jmp *48(%rsi)\n"
);
#else
#error fibers need arm64 or x86_64
#endif

void ally_ctx_switch (fiber_ctx *from, fiber_ctx *to);

struct fiber {
	fiber_ctx ctx, ret;
	char *stack;
	p64 rs, frame;
	x64 body;
	i64 arc, promise, result;
	int threw, done, gen, started, yielded;
	fiber_regs regs;
	fiber *await_link, *resume_link, *link;
};

static fiber *fibers = NULL, *fiber_now = NULL, *resume_head = NULL, *resume_tail = NULL, *fiber_idle = NULL;
static fiber_regs main_regs;
static void *main_sp = NULL;
static int main_saved = 0;
static i64 main_promise = 0;
static p64 root_ars = NULL, root_are = NULL, root_ars_end = NULL;

/* Fibers share the program register stack, so globals stay in one place. */
static void fiber_roots (void) {
	if (!root_ars && ars) {
		root_ars = ars;
		root_are = are;
		root_ars_end = ars_end;
	}
}

static void fiber_bind (fiber *item) {
	fiber_roots();
	ars = root_ars;
	are = root_are;
	ars_end = root_ars_end;
	arv = item->rs;
	art = item->frame;
	arc = item->arc;
}

static fiber *fiber_alloc (void) {
	fiber *item = fiber_idle;
	if (item) {
		fiber_idle = item->link;
		char *stack = item->stack;
		p64 rs = item->rs;
		memset(item, 0, sizeof *item);
		item->stack = stack;
		item->rs = rs;
		memset(rs, 0, FIBER_RS * sizeof(i64));
		return item;
	}
	item = calloc(1, sizeof *item);
	if (!item) ally_fail("out of memory");
	item->stack = malloc(FIBER_STACK);
	item->rs = calloc(FIBER_RS, sizeof(i64));
	if (!item->stack || !item->rs) ally_fail("out of memory");
	return item;
}

static void fiber_release (fiber *item) {
	if (!item || item->gen) return;
	fiber **link = &fibers;
	while (*link && *link != item) link = &(*link)->link;
	if (*link) *link = item->link;
	item->link = fiber_idle;
	fiber_idle = item;
}

static fiber *fiber_await_next (fiber *item) {
	return item ? item->await_link : NULL;
}

static void fiber_save (fiber_regs *regs) {
	regs->rax = rax; regs->rbx = rbx; regs->rcx = rcx; regs->rdx = rdx;
	regs->rsi = rsi; regs->rdi = rdi; regs->nop = nop; regs->rip = rip;
	regs->arc = arc; regs->ally_err = ally_err;
	regs->pax = pax; regs->pbx = pbx; regs->pcx = pcx; regs->pdx = pdx;
	regs->rsp = rsp; regs->rdp = rdp; regs->arv = arv; regs->art = art;
	regs->ars = ars; regs->are = are; regs->ars_end = ars_end;
	regs->eax = eax; regs->ebx = ebx; regs->ecx = ecx; regs->edx = edx;
	regs->ally_jmp = ally_jmp;
}

static void fiber_load (fiber_regs *regs) {
	rax = regs->rax; rbx = regs->rbx; rcx = regs->rcx; rdx = regs->rdx;
	rsi = regs->rsi; rdi = regs->rdi; nop = regs->nop; rip = regs->rip;
	arc = regs->arc; ally_err = regs->ally_err;
	pax = regs->pax; pbx = regs->pbx; pcx = regs->pcx; pdx = regs->pdx;
	rsp = regs->rsp; rdp = regs->rdp; arv = regs->arv; art = regs->art;
	ars = regs->ars; are = regs->are; ars_end = regs->ars_end;
	eax = regs->eax; ebx = regs->ebx; ecx = regs->ecx; edx = regs->edx;
	ally_jmp = regs->ally_jmp;
}

static void fiber_scan_stacks (void) {
	volatile i64 here = 0;
	if (fiber_now) {
		gc_scan(fiber_now->stack, fiber_now->stack + FIBER_STACK);
		if (main_saved) gc_scan(main_sp, pthread_get_stackaddr_np(pthread_self()));
	} else {
		gc_scan((const void *)&here, pthread_get_stackaddr_np(pthread_self()));
	}
	for (fiber *item = fibers; item; item = item->link) {
		if (item == fiber_now || item->done) continue;
		gc_scan(item->stack, item->stack + FIBER_STACK);
	}
}

static void fiber_scan (void) {
	for (fiber *item = fibers; item; item = item->link) {
		gc_mark(item->promise);
		gc_mark(item->result);
		if (item->frame && item->frame != are) gc_mark(sub_to_any(item->frame));
		if (item->rs) gc_scan(item->rs, item->rs + FIBER_RS);
	}
	if (main_promise) gc_mark(main_promise);
}

static void fiber_wake (fiber *item) {
	item->await_link = NULL;
	item->resume_link = NULL;
	if (resume_tail) resume_tail->resume_link = item;
	else resume_head = item;
	resume_tail = item;
}

static void fiber_enter (fiber *item, int fresh) {
	fiber_save(&main_regs);
	main_sp = __builtin_frame_address(0);
	main_saved = 1;
	fiber_now = item;
	if (fresh) {
		fiber_bind(item);
		ally_jmp = 0;
	} else {
		fiber_load(&item->regs);
	}
}

static void fiber_leave (void) {
	fiber_now = NULL;
	fiber_load(&main_regs);
}

static void fiber_finish (fiber *item) {
	item->done = 1;
	if (item->gen || !item->promise) return;
	if (item->threw) promise_settle(item->promise, PROMISE_REJECTED, item->result);
	else promise_resolve(item->promise, item->result);
}

static void fiber_run (void);

static void fiber_abort (void) __attribute__((unused));
static void fiber_abort (void) {
	ally_fail("fiber returned");
}

static void fiber_boot (fiber *item) {
	memset(&item->ctx, 0, sizeof item->ctx);
#if defined(__aarch64__)
	item->ctx.sp = ((u64)(item->stack + FIBER_STACK)) & ~15ULL;
	item->ctx.lr = (u64)fiber_run;
#else
	u64 top = ((u64)(item->stack + FIBER_STACK)) & ~15ULL;
	top -= 8;
	*(void **)top = (void *)fiber_abort;
	item->ctx.rsp = top;
	item->ctx.rip = (u64)fiber_run;
#endif
}

static void fiber_run (void) {
	fiber *item = fiber_now;
	j64 jmp, *prev = ally_jmp;
	ally_jmp = &jmp;
	if (ally_setjmp(jmp) == 0) item->result = item->body(item->arc, item->rs, item->frame);
	else {
		item->threw = 1;
		item->result = ally_err;
	}
	ally_jmp = prev;
	item->done = 1;
	ally_ctx_switch(&item->ctx, &item->ret);
	ally_fail("fiber returned");
}

static void fiber_resume (fiber *item) {
	if (!item || item->done) return;
	fiber_enter(item, 0);
	ally_ctx_switch(&item->ret, &item->ctx);
	int done = item->done;
	fiber_leave();
	if (done) {
		fiber_finish(item);
		fiber_release(item);
	}
}

static int fiber_flush (void) {
	int ran = 0;
	while (resume_head) {
		fiber *item = resume_head;
		resume_head = item->resume_link;
		if (!resume_head) resume_tail = NULL;
		item->resume_link = NULL;
		fiber_resume(item);
		ran = 1;
	}
	return ran;
}

static int fibers_pending (void) {
	for (fiber *item = fibers; item; item = item->link) if (!item->done) return 1;
	return 0;
}

i64 ally_async (x64 body, i64 arc_in, p64 arv_in, p64 art_in) {
	fiber *item = fiber_alloc();
	item->body = body;
	item->arc = arc_in;
	item->frame = art_in;
	if (arv_in && arc_in > 0) {
		if (arc_in > 4096) ally_fail("too many arguments");
		if (arc_in > FIBER_RS) ally_fail("too many arguments");
		for (i64 i = 0; i < arc_in; i++) item->rs[i] = arv_in[i];
	}
	item->link = fibers;
	fibers = item;

	fiber_boot(item);

	fiber *prev = fiber_now;
	fiber_regs saved;
	void *saved_sp = main_sp;
	int saved_main = main_saved;
	if (prev) fiber_save(&saved);
	else {
		fiber_save(&main_regs);
		main_sp = __builtin_frame_address(0);
		main_saved = 1;
	}
	fiber_now = item;
	fiber_bind(item);
	ally_jmp = 0;
	ally_ctx_switch(&item->ret, &item->ctx);
	int done = item->done;
	if (!done) fiber_save(&item->regs);
	fiber_now = prev;
	if (prev) fiber_load(&saved);
	else {
		fiber_load(&main_regs);
		main_sp = saved_sp;
		main_saved = saved_main;
	}
	if (done) {
		fiber_finish(item);
		/* The body finished without suspending, so the call returns that result.
		   A promise is returned only when a pending await suspends the fiber. */
		i64 result = item->result;
		int threw = item->threw;
		fiber_release(item);
		if (threw) ally_throw(result);
		return result;
	}
	if (!item->promise) ally_fail("await did not start a promise");
	return item->promise;
}

static void fiber_suspend (void) {
	fiber *item = fiber_now;
	if (!item) ally_fail("await outside async function");
	if (!item->gen && !item->promise) item->promise = promise_make();
	fiber_save(&item->regs);
	ally_ctx_switch(&item->ctx, &item->ret);
	fiber_now = item;
	fiber_load(&item->regs);
}

static void await_top (i64 value) {
	for (;;) {
		promise_flush();
		promise_state *state = promise_find(value);
		if (!state || state->status != PROMISE_PENDING) return;
		if (!jobs && !tasks && !resume_head) ally_fail("await of unsettled promise");
		loop_step(jobs ? -1 : 0);
	}
}

i64 any_to_await (i64 value) {
	if (!any_is_promise(value)) return value;
	promise_state *state = promise_find(value);
	if (!state) return value;
	if (state->status == PROMISE_PENDING) {
		state->handled = 1;
		if (fiber_now) {
			fiber_now->await_link = state->awaiters;
			state->awaiters = fiber_now;
			fiber_suspend();
			state = promise_find(value);
		} else {
			await_top(value);
			state = promise_find(value);
		}
	}
	if (!state) return value;
	state->handled = 1;
	if (state->status == PROMISE_REJECTED) ally_throw(state->value);
	return state->value;
}

static fiber *fiber_make (x64 body, i64 arc_in, p64 arv_in, p64 art_in) {
	fiber *item = fiber_alloc();
	item->body = body;
	item->arc = arc_in;
	item->frame = art_in;
	if (arv_in && arc_in > 0) {
		if (arc_in > 4096) ally_fail("too many arguments");
		if (arc_in > FIBER_RS) ally_fail("too many arguments");
		for (i64 i = 0; i < arc_in; i++) item->rs[i] = arv_in[i];
	}
	item->link = fibers;
	fibers = item;
	fiber_boot(item);
	return item;
}

static void fiber_jump (fiber *item, int fresh) {
	fiber *prev = fiber_now;
	fiber_regs saved;
	void *saved_sp = main_sp;
	int saved_main = main_saved;
	if (prev) fiber_save(&saved);
	else {
		fiber_save(&main_regs);
		main_sp = __builtin_frame_address(0);
		main_saved = 1;
	}
	fiber_now = item;
	if (fresh) {
		fiber_bind(item);
		ally_jmp = 0;
	} else {
		fiber_load(&item->regs);
	}
	ally_ctx_switch(&item->ret, &item->ctx);
	int done = item->done;
	if (!done) fiber_save(&item->regs);
	fiber_now = prev;
	if (prev) fiber_load(&saved);
	else {
		fiber_load(&main_regs);
		main_sp = saved_sp;
		main_saved = saved_main;
	}
	if (done) fiber_finish(item);
}

i64 ally_gen (x64 body, i64 arc_in, p64 arv_in, p64 art_in) {
	fiber *item = fiber_make(body, arc_in, arv_in, art_in);
	item->gen = 1;
	p64 obj = new_to_get(4, sizeof(i64));
	env_to_set(obj, (i64)item);
	fun_to_set(obj, GEN_MARK);
	return sub_to_any(obj);
}

i64 any_to_yield (i64 value) {
	if (!fiber_now || !fiber_now->gen) ally_fail("yield outside generator");
	fiber_now->yielded = 1;
	fiber_now->result = value;
	fiber_suspend();
	fiber_now->yielded = 0;
	return null;
}

i64 gen_to_step (i64 gen, i64 *out) {
	if (!any_is_gen(gen)) ally_fail("not a generator");
	fiber *item = (fiber *)env_to_get(any_to_val(gen, p64), i64);
	if (!item || item->done) return 0;
	item->yielded = 0;
	fiber_jump(item, !item->started);
	item->started = 1;
	while (!item->done && !item->yielded) {
		promise_flush();
		if (item->done || item->yielded) break;
		loop_step(jobs ? -1 : 0);
		promise_flush();
		if (!jobs && !tasks && !resume_head && !item->done && !item->yielded) break;
	}
	if (item->threw) ally_throw(item->result);
	if (item->yielded) {
		if (out) *out = item->result;
		return 1;
	}
	return 0;
}

void ally_main (x64 body) {
	main_promise = ally_async(body, 0, NULL, art);
}

static i64 obj_field (i64 container, const char *name) {
	if (!any_is_sub(container)) return IS_NIL;
	p64 slot = NULL;
	i64 pos = -1;
	p64 obj = any_to_obj(container, 0);
	return any_to_key_wide(mkcstr(name), container, &slot, obj, &pos, 0, 0);
}

static int fetch_http_url (const char *url) {
	return strncmp(url, "http://", 7) == 0 || strncmp(url, "https://", 8) == 0;
}

static unsigned char *fetch_read (const char *path, size_t *length) {
	FILE *f = fopen(path, "rb");
	if (!f) return NULL;
	if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return NULL; }
	long size = ftell(f);
	if (size < 0) { fclose(f); return NULL; }
	rewind(f);
	unsigned char *buf = malloc((size_t)size + 1);
	if (!buf) { fclose(f); return NULL; }
	size_t got = size > 0 ? fread(buf, 1, (size_t)size, f) : 0;
	fclose(f);
	buf[got] = 0;
	*length = got;
	return buf;
}

static void fetch_header_name (char *name) {
	for (char *p = name; *p; p++) *p = (char)tolower((unsigned char)*p);
}

static const char *fetch_line_end (const char *line, const char *end, const char **next) {
	const char *nl = memchr(line, '\n', (size_t)(end - line));
	const char *stop = nl ? nl : end;
	if (stop > line && stop[-1] == '\r') stop--;
	*next = nl ? nl + 1 : end;
	return stop;
}

static i64 fetch_headers (const unsigned char *raw, size_t length) {
	p64 obj = json_object();
	const char *text = (const char *)raw;
	const char *end = text + length;
	const char *block = text, *block_end = text, *cur = text;
	while (cur < end) {
		const char *start = cur, *next = cur;
		const char *stop = fetch_line_end(cur, end, &next);
		if (stop == cur) {
			cur = next;
			continue;
		}
		while (cur < end) {
			stop = fetch_line_end(cur, end, &next);
			if (stop == cur) break;
			cur = next;
		}
		block = start;
		block_end = cur;
		if (cur < end) {
			fetch_line_end(cur, end, &next);
			cur = next;
		}
	}
	const char *line = block;
	while (line < block_end) {
		const char *next = line;
		const char *stop = fetch_line_end(line, block_end, &next);
		if (stop == line) break;
		if (!(line[0] == 'H' && line[1] == 'T' && line[2] == 'T' && line[3] == 'P' && line[4] == '/')) {
			const char *colon = memchr(line, ':', (size_t)(stop - line));
			if (colon && colon > line) {
				size_t nlen = (size_t)(colon - line);
				char *name = malloc(nlen + 1);
				memcpy(name, line, nlen);
				name[nlen] = 0;
				fetch_header_name(name);
				const char *val = colon + 1;
				while (val < stop && (*val == ' ' || *val == '\t')) val++;
				i64 key = mkcstr(name);
				i64 prev = obj_field(sub_to_any(obj), name);
				i64 value = mkutf8((const unsigned char *)val, (size_t)(stop - val));
				if (any_is_str(prev)) {
					char *left = str_to_utf8(prev, NULL);
					char *right = str_to_utf8(value, NULL);
					size_t joined_len = strlen(left) + 2 + strlen(right);
					char *joined = malloc(joined_len + 1);
					snprintf(joined, joined_len + 1, "%s, %s", left, right);
					value = mkutf8((const unsigned char *)joined, joined_len);
					free(left);
					free(right);
					free(joined);
				}
				obj_put(obj, key, value);
				free(name);
			}
		}
		line = next;
	}
	return sub_to_any(obj);
}

static fetch_job *fetch_job_by_pipe (int fd) {
	for (fetch_job *job = jobs; job; job = job->link) if (job->pipe_fd == fd) return job;
	return NULL;
}

static fetch_job *fetch_job_by_pid (pid_t pid) {
	for (fetch_job *job = jobs; job; job = job->link) if (job->pid == pid) return job;
	return NULL;
}

static void fetch_job_drop (fetch_job *job) {
	fetch_job **link = &jobs;
	while (*link && *link != job) link = &(*link)->link;
	if (*link) *link = job->link;
	if (job->pipe_fd >= 0) close(job->pipe_fd);
	for (int i = 0; i < job->header_count; i++) free(job->header_args[i]);
	free(job->header_args);
	unlink(job->body_tmp); unlink(job->out_tmp); unlink(job->hdr_tmp);
	free(job);
}

static void fetch_job_read (fetch_job *job) {
	for (;;) {
		if (job->used + 1 >= sizeof job->record) break;
		ssize_t got = read(job->pipe_fd, job->record + job->used, sizeof job->record - 1 - job->used);
		if (got > 0) { job->used += (size_t)got; continue; }
		break;
	}
	job->record[job->used] = 0;
}

static void fetch_job_finish (fetch_job *job) {
	fetch_job_read(job);
	if (!job->exited) {
		int wait_status = 0;
		pid_t got = waitpid(job->pid, &wait_status, WNOHANG);
		if (got == 0) return;
		job->exited = 1;
		job->status = WIFEXITED(wait_status) ? WEXITSTATUS(wait_status) : 1;
	}
	size_t hdr_len = 0, out_len = 0;
	unsigned char *hdr = NULL, *out = NULL;
	char *final_url = NULL;
	int code = 0;
	if (job->status == 0) {
		char *space = strrchr(job->record, ' ');
		if (space && space[1]) {
			*space = 0;
			code = atoi(space + 1);
			final_url = job->record;
			hdr = fetch_read(job->hdr_tmp, &hdr_len);
			out = fetch_read(job->out_tmp, &out_len);
		}
	}
	if (!final_url || !fetch_http_url(final_url) || !hdr || !out || code < 100) {
		free(hdr); free(out);
		promise_settle(job->promise, PROMISE_REJECTED, mkcstr("fetch failed"));
		fetch_job_drop(job);
		return;
	}
	p64 res = json_object();
	obj_put(res, mkcstr("ok"), var_to_any(code >= 200 && code <= 299));
	obj_put(res, mkcstr("status"), any_to_dec(code, 0));
	obj_put(res, mkcstr("url"), mkutf8((const unsigned char *)final_url, strlen(final_url)));
	obj_put(res, mkcstr("body"), mkutf8(out, out_len));
	obj_put(res, mkcstr("headers"), fetch_headers(hdr, hdr_len));
	free(hdr); free(out);
	promise_settle(job->promise, PROMISE_FULFILLED, sub_to_any(res));
	fetch_job_drop(job);
}

static i64 net_fetch (i64 arc, p64 arv, p64 art) {
	(void)art;
	i64 reason = mkcstr("fetch failed");
	if (arc < 1 || !any_is_str(arv[0])) return promise_reject_now(reason);
	char *url = str_to_utf8(arv[0], NULL);
	if (!url || !fetch_http_url(url)) { free(url); return promise_reject_now(reason); }

	char *method = NULL;
	char *body = NULL;
	size_t body_len = 0;
	i64 headers = IS_NIL;
	if (arc > 1 && arv[1] != IS_NIL) {
		if (!any_is_sub(arv[1])) { free(url); return promise_reject_now(reason); }
		i64 method_v = obj_field(arv[1], "method");
		if (method_v != IS_NIL) {
			method = str_to_utf8(method_v, NULL);
			if (!method || !method[0]) { free(url); free(method); return promise_reject_now(reason); }
		}
		i64 body_v = obj_field(arv[1], "body");
		if (body_v != IS_NIL) {
			body = str_to_utf8(body_v, &body_len);
			if (!body) { free(url); free(method); return promise_reject_now(reason); }
		}
		headers = obj_field(arv[1], "headers");
		if (headers != IS_NIL && !any_is_sub(headers)) {
			free(url); free(method); free(body); return promise_reject_now(reason);
		}
	}

	fetch_job *job = calloc(1, sizeof *job);
	if (!job) { free(url); free(method); free(body); return promise_reject_now(reason); }
	job->pipe_fd = -1;
	snprintf(job->body_tmp, sizeof job->body_tmp, "/tmp/ally-fetch-body-XXXXXX");
	snprintf(job->out_tmp, sizeof job->out_tmp, "/tmp/ally-fetch-out-XXXXXX");
	snprintf(job->hdr_tmp, sizeof job->hdr_tmp, "/tmp/ally-fetch-hdr-XXXXXX");
	int body_fd = mkstemp(job->body_tmp);
	int out_fd = mkstemp(job->out_tmp);
	int hdr_fd = mkstemp(job->hdr_tmp);
	if (body_fd < 0 || out_fd < 0 || hdr_fd < 0) {
		if (body_fd >= 0) { close(body_fd); unlink(job->body_tmp); }
		if (out_fd >= 0) { close(out_fd); unlink(job->out_tmp); }
		if (hdr_fd >= 0) { close(hdr_fd); unlink(job->hdr_tmp); }
		free(job); free(url); free(method); free(body);
		return promise_reject_now(reason);
	}
	if (body && body_len && write(body_fd, body, body_len) != (ssize_t)body_len) {
		close(body_fd); close(out_fd); close(hdr_fd);
		unlink(job->body_tmp); unlink(job->out_tmp); unlink(job->hdr_tmp);
		free(job); free(url); free(method); free(body);
		return promise_reject_now(reason);
	}
	close(body_fd); close(out_fd); close(hdr_fd);

	job->header_args = calloc(64, sizeof(char *));
	if (headers != IS_NIL) {
		p64 hobj = any_to_obj(headers, 0);
		i64 n = len_to_get(hobj, i64);
		p64 mem = mem_to_get(hobj, p64), keys = sub_keys(mem);
		for (i64 i = 0; i < n && job->header_count < 32; i++) {
			if (!any_is_str(key_raw(keys[i])) || !any_is_str(mem[i])) continue;
			char *k = str_to_utf8(key_raw(keys[i]), NULL);
			char *v = str_to_utf8(mem[i], NULL);
			if (!k || !v) { free(k); free(v); continue; }
			size_t len = strlen(k) + 2 + strlen(v) + 1;
			char *line = malloc(len);
			snprintf(line, len, "%s: %s", k, v);
			job->header_args[job->header_count++] = line;
			free(k); free(v);
		}
	}

	char data_arg[64];
	snprintf(data_arg, sizeof data_arg, "@%s", job->body_tmp);
	char *argv[96];
	int argc_curl = 0;
	argv[argc_curl++] = "/usr/bin/curl";
	argv[argc_curl++] = "-q";
	argv[argc_curl++] = "--globoff";
	argv[argc_curl++] = "--silent";
	argv[argc_curl++] = "--show-error";
	argv[argc_curl++] = "--location";
	argv[argc_curl++] = "--proto";
	argv[argc_curl++] = "=http,https";
	argv[argc_curl++] = "--proto-redir";
	argv[argc_curl++] = "=http,https";
	argv[argc_curl++] = "--max-redirs";
	argv[argc_curl++] = "10";
	argv[argc_curl++] = "--connect-timeout";
	argv[argc_curl++] = "10";
	argv[argc_curl++] = "--max-time";
	argv[argc_curl++] = "30";
	argv[argc_curl++] = "--max-filesize";
	argv[argc_curl++] = "16777216";
	argv[argc_curl++] = "--disallow-username-in-url";
	argv[argc_curl++] = "--tlsv1.2";
	argv[argc_curl++] = "-D";
	argv[argc_curl++] = job->hdr_tmp;
	argv[argc_curl++] = "--output";
	argv[argc_curl++] = job->out_tmp;
	argv[argc_curl++] = "--write-out";
	argv[argc_curl++] = "%{url_effective} %{http_code}";
	if (method) {
		argv[argc_curl++] = "-X";
		argv[argc_curl++] = method;
	}
	if (body) {
		argv[argc_curl++] = "--data-binary";
		argv[argc_curl++] = data_arg;
	}
	for (int i = 0; i < job->header_count; i++) {
		argv[argc_curl++] = "-H";
		argv[argc_curl++] = job->header_args[i];
	}
	argv[argc_curl++] = "--url";
	argv[argc_curl++] = url;
	argv[argc_curl] = NULL;

	int outpipe[2];
	int ok = pipe(outpipe) == 0;
	posix_spawn_file_actions_t actions;
	posix_spawn_file_actions_init(&actions);
	posix_spawn_file_actions_addopen(&actions, 0, "/dev/null", O_RDONLY, 0);
	if (ok) posix_spawn_file_actions_adddup2(&actions, outpipe[1], 1);
	posix_spawn_file_actions_addopen(&actions, 2, "/dev/null", O_WRONLY, 0);
	if (ok) posix_spawn_file_actions_addclose(&actions, outpipe[0]);
	pid_t pid = 0;
	int spawned = ok && posix_spawn(&pid, argv[0], &actions, NULL, argv, environ) == 0;
	posix_spawn_file_actions_destroy(&actions);
	if (ok) close(outpipe[1]);
	free(url); free(method); free(body);
	if (!spawned) {
		if (ok) close(outpipe[0]);
		for (int i = 0; i < job->header_count; i++) free(job->header_args[i]);
		free(job->header_args);
		unlink(job->body_tmp); unlink(job->out_tmp); unlink(job->hdr_tmp);
		free(job);
		return promise_reject_now(reason);
	}

	job->pid = pid;
	job->status = 1;
	job->pipe_fd = outpipe[0];
	fcntl(job->pipe_fd, F_SETFL, O_NONBLOCK);
	job->promise = promise_make();
	job->link = jobs;
	jobs = job;
	i64 promise = job->promise;
	if (!loop_ensure()) {
		promise_settle(promise, PROMISE_REJECTED, reason);
		fetch_job_drop(job);
		return promise;
	}
	struct kevent ev[2];
	EV_SET(&ev[0], (uintptr_t)job->pipe_fd, EVFILT_READ, EV_ADD, 0, 0, NULL);
	EV_SET(&ev[1], (uintptr_t)job->pid, EVFILT_PROC, EV_ADD, NOTE_EXIT, 0, NULL);
	if (kevent(loop_kq, ev, 2, NULL, 0, NULL) < 0) {
		kill(job->pid, SIGKILL);
		waitpid(job->pid, NULL, 0);
		promise_settle(promise, PROMISE_REJECTED, reason);
		fetch_job_drop(job);
		return promise;
	}
	return promise;
}

#define SERVE_HEADER_MAX 65536
#define SERVE_BODY_MAX 16777216

typedef struct serve_conn serve_conn;
struct serve_conn {
	int fd;
	unsigned char *in, *out;
	size_t in_len, in_cap, out_len, out_cap, out_off;
	int keep, waiting;
	i64 pending;
	serve_conn *wait_link;
};

static serve_conn *serve_waits = NULL;

static i64 serve_handler = 0, serve_on_error = 0, serve_on_listen = 0;
static char serve_host[256];
static int serve_port = 8000;
static int serve_threw = 0;

static void serve_fail (void) {
	ally_throw(mkcstr("serve failed"));
}

static int serve_nonblock (int fd) {
	int flags = fcntl(fd, F_GETFL, 0);
	return flags >= 0 && fcntl(fd, F_SETFL, flags | O_NONBLOCK) == 0;
}

static int serve_grow (unsigned char **buf, size_t *cap, size_t need) {
	if (need <= *cap) return 1;
	size_t next = *cap ? *cap : 4096;
	while (next < need) next *= 2;
	unsigned char *grown = realloc(*buf, next);
	if (!grown) return 0;
	*buf = grown;
	*cap = next;
	return 1;
}

static void serve_close (int kq, serve_conn *conn) {
	if (!conn) return;
	if (conn->fd >= 0) {
		struct kevent ev;
		EV_SET(&ev, (uintptr_t)conn->fd, EVFILT_READ, EV_DELETE, 0, 0, NULL);
		kevent(kq, &ev, 1, NULL, 0, NULL);
		EV_SET(&ev, (uintptr_t)conn->fd, EVFILT_WRITE, EV_DELETE, 0, 0, NULL);
		kevent(kq, &ev, 1, NULL, 0, NULL);
		close(conn->fd);
	}
	free(conn->in);
	free(conn->out);
	free(conn);
}

static const char *serve_status_text (int status) {
	switch (status) {
		case 201: return "Created";
		case 204: return "No Content";
		case 400: return "Bad Request";
		case 404: return "Not Found";
		case 405: return "Method Not Allowed";
		case 413: return "Payload Too Large";
		case 500: return "Internal Server Error";
		default: return status >= 200 && status < 300 ? "OK" : "Error";
	}
}

static int serve_header_eq (const char *name, size_t nlen, const char *want) {
	size_t i = 0;
	for (; i < nlen && want[i]; i++) {
		if (tolower((unsigned char)name[i]) != (unsigned char)want[i]) return 0;
	}
	return i == nlen && want[i] == 0;
}

static i64 serve_invoke (i64 fun, i64 argc, p64 argv) {
	serve_threw = 0;
	p64 obj = any_to_obj(fun, 0);
	x64 native = fun_to_get(obj, x64);
	argv = ally_call_slot(argc, argv);
	j64 jmp, *prev = ally_jmp;
	ally_jmp = &jmp;
	i64 result = IS_NIL;
	if (ally_setjmp(jmp) == 0) result = native(argc, argv, obj);
	else {
		serve_threw = 1;
		result = ally_err;
	}
	ally_jmp = prev;
	return result;
}

static int serve_out (serve_conn *conn, const void *data, size_t n) {
	if (!serve_grow(&conn->out, &conn->out_cap, conn->out_len + n)) return 0;
	memcpy(conn->out + conn->out_len, data, n);
	conn->out_len += n;
	return 1;
}

static int serve_outs (serve_conn *conn, const char *text) {
	return serve_out(conn, text, strlen(text));
}

static unsigned char *serve_headers_end (unsigned char *buf, size_t len) {
	for (size_t i = 0; i + 3 < len; i++) {
		if (buf[i] == '\r' && buf[i + 1] == '\n' && buf[i + 2] == '\r' && buf[i + 3] == '\n') return buf + i + 4;
	}
	for (size_t i = 0; i + 1 < len; i++) {
		if (buf[i] == '\n' && buf[i + 1] == '\n') return buf + i + 2;
	}
	return NULL;
}

static int serve_parse_request (serve_conn *conn, i64 *req_out, size_t *used_out, int *status_out) {
	unsigned char *end = serve_headers_end(conn->in, conn->in_len);
	if (!end) {
		if (conn->in_len > SERVE_HEADER_MAX) { *status_out = 413; return -1; }
		return 0;
	}
	size_t header_len = (size_t)(end - conn->in);
	if (header_len > SERVE_HEADER_MAX) { *status_out = 413; return -1; }

	char *line = (char *)conn->in;
	char *line_end = memchr(line, '\n', header_len);
	if (!line_end) { *status_out = 400; return -1; }
	size_t line_len = (size_t)(line_end - line);
	if (line_len && line[line_len - 1] == '\r') line_len--;
	char *sp1 = memchr(line, ' ', line_len);
	if (!sp1) { *status_out = 400; return -1; }
	char *sp2 = memchr(sp1 + 1, ' ', line_len - (size_t)(sp1 + 1 - line));
	if (!sp2) { *status_out = 400; return -1; }
	size_t method_len = (size_t)(sp1 - line);
	size_t path_len = (size_t)(sp2 - sp1 - 1);
	if (!method_len || !path_len) { *status_out = 400; return -1; }

	int http11 = line_len >= 8 && memcmp(sp2 + 1, "HTTP/1.1", 8) == 0;
	int keep = http11;
	size_t content_length = 0;
	int saw_length = 0;
	char host[256];
	host[0] = 0;
	p64 headers = json_object();
	char *cur = line_end + 1;
	char *hdr_stop = (char *)end;
	while (cur < hdr_stop) {
		char *nl = memchr(cur, '\n', (size_t)(hdr_stop - cur));
		if (!nl) break;
		size_t n = (size_t)(nl - cur);
		if (n && cur[n - 1] == '\r') n--;
		if (n == 0) break;
		char *colon = memchr(cur, ':', n);
		if (colon && colon > cur) {
			size_t nlen = (size_t)(colon - cur);
			char *val = colon + 1;
			size_t vlen = n - nlen - 1;
			while (vlen && (*val == ' ' || *val == '\t')) { val++; vlen--; }
			if (serve_header_eq(cur, nlen, "content-length")) {
				content_length = 0;
				for (size_t i = 0; i < vlen; i++) {
					if (val[i] < '0' || val[i] > '9') { *status_out = 400; return -1; }
					content_length = content_length * 10 + (size_t)(val[i] - '0');
					if (content_length > SERVE_BODY_MAX) { *status_out = 413; return -1; }
				}
				saw_length = 1;
			} else if (serve_header_eq(cur, nlen, "transfer-encoding")) {
				*status_out = 400; return -1;
			} else if (serve_header_eq(cur, nlen, "connection")) {
				if (vlen == 5 && strncasecmp(val, "close", 5) == 0) keep = 0;
				if (vlen == 10 && strncasecmp(val, "keep-alive", 10) == 0) keep = 1;
			} else if (serve_header_eq(cur, nlen, "host") && vlen && vlen < sizeof host) {
				memcpy(host, val, vlen);
				host[vlen] = 0;
			}
			char *name = malloc(nlen + 1);
			if (!name) { *status_out = 500; return -1; }
			memcpy(name, cur, nlen);
			name[nlen] = 0;
			for (char *p = name; *p; p++) *p = (char)tolower((unsigned char)*p);
			obj_put(headers, mkcstr(name), mkutf8((const unsigned char *)val, vlen));
			free(name);
		}
		cur = nl + 1;
	}
	if (!saw_length) content_length = 0;
	if (conn->in_len < header_len + content_length) return 0;

	p64 req = json_object();
	obj_put(req, mkcstr("method"), mkutf8((const unsigned char *)line, method_len));
	obj_put(req, mkcstr("path"), mkutf8((const unsigned char *)sp1 + 1, path_len));
	char url[1024];
	const char *authority = host[0] ? host : serve_host;
	snprintf(url, sizeof url, "http://%s%.*s", authority, (int)path_len, sp1 + 1);
	if (!host[0] && !strchr(serve_host, ':')) {
		snprintf(url, sizeof url, "http://%s:%d%.*s", serve_host, serve_port, (int)path_len, sp1 + 1);
	}
	obj_put(req, mkcstr("url"), mkcstr(url));
	obj_put(req, mkcstr("headers"), sub_to_any(headers));
	obj_put(req, mkcstr("body"), mkutf8(conn->in + header_len, content_length));
	conn->keep = keep;
	*req_out = sub_to_any(req);
	*used_out = header_len + content_length;
	return 1;
}

static int serve_write_response (serve_conn *conn, int status, i64 headers, const unsigned char *body, size_t body_len) {
	char head[128];
	int n = snprintf(head, sizeof head, "HTTP/1.1 %d %s\r\n", status, serve_status_text(status));
	conn->out_len = 0;
	conn->out_off = 0;
	if (n < 0 || !serve_out(conn, head, (size_t)n)) return 0;
	int saw_type = 0, saw_length = 0, saw_connection = 0;
	if (any_is_sub(headers)) {
		p64 hobj = any_to_obj(headers, 0);
		i64 count = len_to_get(hobj, i64);
		p64 mem = mem_to_get(hobj, p64), keys = sub_keys(mem);
		for (i64 i = 0; i < count; i++) {
			if (!any_is_str(key_raw(keys[i])) || !any_is_str(mem[i])) continue;
			char *k = str_to_utf8(key_raw(keys[i]), NULL);
			char *v = str_to_utf8(mem[i], NULL);
			if (!k || !v) { free(k); free(v); continue; }
			if (serve_header_eq(k, strlen(k), "content-type")) saw_type = 1;
			if (serve_header_eq(k, strlen(k), "content-length")) saw_length = 1;
			if (serve_header_eq(k, strlen(k), "connection")) saw_connection = 1;
			int ok = serve_outs(conn, k) && serve_outs(conn, ": ") && serve_outs(conn, v) && serve_outs(conn, "\r\n");
			free(k); free(v);
			if (!ok) return 0;
		}
	}
	if (!saw_type && !serve_outs(conn, "Content-Type: text/plain; charset=utf-8\r\n")) return 0;
	if (!saw_length) {
		char len[64];
		snprintf(len, sizeof len, "Content-Length: %zu\r\n", body_len);
		if (!serve_outs(conn, len)) return 0;
	}
	if (!saw_connection && !serve_outs(conn, conn->keep ? "Connection: keep-alive\r\n" : "Connection: close\r\n")) return 0;
	if (!serve_outs(conn, "\r\n")) return 0;
	return body_len == 0 || serve_out(conn, body, body_len);
}

static int serve_reply (serve_conn *conn, i64 result, int threw) {
	int status = 200;
	i64 headers = IS_NIL;
	unsigned char *body = NULL;
	size_t body_len = 0;
	int owned = 0;
	if (threw) {
		if (serve_on_error) {
			i64 args[1] = {result};
			result = serve_invoke(serve_on_error, 1, args);
			threw = serve_threw;
		}
		if (threw) {
			status = 500;
			body = (unsigned char *)"Internal Server Error";
			body_len = 21;
		}
	}
	if (!threw) {
		if (any_is_str(result)) {
			char *text = str_to_utf8(result, &body_len);
			body = (unsigned char *)text;
			owned = 1;
		} else if (any_is_sub(result)) {
			i64 status_v = obj_field(result, "status");
			if (status_v != IS_NIL && !any_is_nan(status_v)) status = (int)any_to_f64(status_v);
			if (status < 100 || status > 999) status = 200;
			headers = obj_field(result, "headers");
			i64 body_v = obj_field(result, "body");
			if (any_is_str(body_v)) {
				body = (unsigned char *)str_to_utf8(body_v, &body_len);
				owned = 1;
			} else if (body_v != IS_NIL) {
				status = 500;
				body = (unsigned char *)"Internal Server Error";
				body_len = 21;
			}
		} else if (result == IS_NIL) {
			body = (unsigned char *)"";
		} else {
			status = 500;
			body = (unsigned char *)"Internal Server Error";
			body_len = 21;
		}
	}
	int ok = serve_write_response(conn, status, headers, body ? body : (unsigned char *)"", body_len);
	if (owned) free(body);
	return ok;
}

static int serve_flush (int kq, serve_conn *conn) {
	while (conn->out_off < conn->out_len) {
		ssize_t n = send(conn->fd, conn->out + conn->out_off, conn->out_len - conn->out_off, 0);
		if (n > 0) { conn->out_off += (size_t)n; continue; }
		if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
			struct kevent ev;
			EV_SET(&ev, (uintptr_t)conn->fd, EVFILT_WRITE, EV_ADD, 0, 0, conn);
			kevent(kq, &ev, 1, NULL, 0, NULL);
			return 1;
		}
		return 0;
	}
	struct kevent ev;
	EV_SET(&ev, (uintptr_t)conn->fd, EVFILT_WRITE, EV_DELETE, 0, 0, NULL);
	kevent(kq, &ev, 1, NULL, 0, NULL);
	if (!conn->keep) return 0;
	conn->out_len = conn->out_off = 0;
	return 1;
}

static int serve_consume (int kq, serve_conn *conn) {
	for (;;) {
		i64 req = IS_NIL;
		size_t used = 0;
		int status = 400;
		int parsed = serve_parse_request(conn, &req, &used, &status);
		if (parsed == 0) return 1;
		if (parsed < 0) {
			conn->keep = 0;
			if (!serve_write_response(conn, status, IS_NIL, (const unsigned char *)serve_status_text(status), strlen(serve_status_text(status)))) return 0;
			return serve_flush(kq, conn);
		}
		i64 args[1] = {req};
		i64 result = serve_invoke(serve_handler, 1, args);
		promise_state *held = promise_find(result);
		if (!serve_threw && held && held->status == PROMISE_PENDING) {
			held->handled = 1;
			conn->pending = result;
			conn->waiting = 1;
			conn->wait_link = serve_waits;
			serve_waits = conn;
			if (used < conn->in_len) memmove(conn->in, conn->in + used, conn->in_len - used);
			conn->in_len -= used;
			return 1;
		}
		if (!serve_threw && held) {
			held->handled = 1;
			if (held->status == PROMISE_REJECTED) {
				result = held->value;
				serve_threw = 1;
			} else result = held->value;
		}
		if (!serve_reply(conn, result, serve_threw)) return 0;
		if (used < conn->in_len) memmove(conn->in, conn->in + used, conn->in_len - used);
		conn->in_len -= used;
		if (!serve_flush(kq, conn)) return 0;
		if (conn->out_off < conn->out_len) return 1;
		if (!conn->keep) return 0;
		if (conn->in_len == 0) return 1;
	}
}

static int serve_listen (const char *host, int port) {
	char port_text[16];
	snprintf(port_text, sizeof port_text, "%d", port);
	struct addrinfo hints, *info = NULL;
	memset(&hints, 0, sizeof hints);
	hints.ai_family = AF_UNSPEC;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_PASSIVE;
	if (getaddrinfo(host, port_text, &hints, &info) != 0) return -1;
	int fd = -1;
	for (struct addrinfo *it = info; it; it = it->ai_next) {
		fd = socket(it->ai_family, it->ai_socktype, it->ai_protocol);
		if (fd < 0) continue;
		int yes = 1;
		setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
		if (bind(fd, it->ai_addr, it->ai_addrlen) == 0 && listen(fd, 128) == 0) break;
		close(fd);
		fd = -1;
	}
	freeaddrinfo(info);
	if (fd < 0 || !serve_nonblock(fd)) {
		if (fd >= 0) close(fd);
		return -1;
	}
	return fd;
}

static void loop_step (int timeout_ms) {
	if (!loop_ensure()) return;
	struct kevent events[32];
	struct timespec ts, *tsp = NULL;
	if (timeout_ms >= 0) {
		ts.tv_sec = timeout_ms / 1000;
		ts.tv_nsec = (timeout_ms % 1000) * 1000000L;
		tsp = &ts;
	}
	int n = kevent(loop_kq, NULL, 0, events, 32, tsp);
	if (n < 0) return;
	struct kevent ev;
	for (int i = 0; i < n; i++) {
		fetch_job *job = NULL;
		if (events[i].filter == EVFILT_PROC) job = fetch_job_by_pid((pid_t)events[i].ident);
		else if (events[i].filter == EVFILT_READ) job = fetch_job_by_pipe((int)events[i].ident);
		if (job) {
			if (events[i].filter == EVFILT_READ) fetch_job_read(job);
			fetch_job_finish(job);
			continue;
		}
		if (loop_listen_fd >= 0 && (int)events[i].ident == loop_listen_fd) {
			for (;;) {
				int cfd = accept(loop_listen_fd, NULL, NULL);
				if (cfd < 0) break;
				int nosig = 1;
				setsockopt(cfd, SOL_SOCKET, SO_NOSIGPIPE, &nosig, sizeof nosig);
				if (!serve_nonblock(cfd)) { close(cfd); continue; }
				serve_conn *conn = calloc(1, sizeof *conn);
				if (!conn) { close(cfd); continue; }
				conn->fd = cfd;
				conn->keep = 1;
				EV_SET(&ev, (uintptr_t)cfd, EVFILT_READ, EV_ADD, 0, 0, conn);
				if (kevent(loop_kq, &ev, 1, NULL, 0, NULL) < 0) serve_close(loop_kq, conn);
			}
			continue;
		}
		serve_conn *conn = events[i].udata;
		if (!conn) continue;
		if (conn->waiting) continue;
		if (events[i].filter == EVFILT_WRITE) {
			if (!serve_flush(loop_kq, conn) || (!conn->keep && conn->out_off >= conn->out_len)) serve_close(loop_kq, conn);
			else if (conn->keep && conn->in_len && conn->out_off >= conn->out_len && !serve_consume(loop_kq, conn)) serve_close(loop_kq, conn);
			continue;
		}
		unsigned char tmp[8192];
		int dead = 0;
		for (;;) {
			ssize_t got = recv(conn->fd, tmp, sizeof tmp, 0);
			if (got > 0) {
				if (!serve_grow(&conn->in, &conn->in_cap, conn->in_len + (size_t)got + 1)) { dead = 1; break; }
				memcpy(conn->in + conn->in_len, tmp, (size_t)got);
				conn->in_len += (size_t)got;
				continue;
			}
			if (got == 0) dead = 1;
			else if (errno != EAGAIN && errno != EWOULDBLOCK) dead = 1;
			break;
		}
		if (!dead && conn->out_off >= conn->out_len && !serve_consume(loop_kq, conn)) dead = 1;
		if (dead || (events[i].flags & EV_EOF)) serve_close(loop_kq, conn);
	}
}

void ally_loop_drain (void) {
	promise_flush();
	while (jobs || tasks || resume_head || fibers_pending()) {
		loop_step(jobs ? -1 : 0);
		promise_flush();
		if (!jobs && !tasks && !resume_head && !fibers_pending()) break;
		if (!jobs && fibers_pending() && !tasks && !resume_head) break;
	}
	for (promise_state *p = promises; p; p = p->link) {
		if (p->status == PROMISE_REJECTED && !p->handled) ally_throw(p->value);
	}
}

static i64 net_serve (i64 arc, p64 arv, p64 art) {
	(void)art;
	i64 options = IS_NIL;
	serve_handler = 0;
	serve_on_error = 0;
	serve_on_listen = 0;
	if (arc >= 1 && any_is_fun(arv[0])) {
		serve_handler = arv[0];
		if (arc >= 2) options = arv[1];
	} else if (arc >= 1 && any_is_sub(arv[0])) {
		options = arv[0];
		serve_handler = obj_field(options, "handler");
		if (arc >= 2 && any_is_fun(arv[1])) serve_handler = arv[1];
	} else if (arc >= 2 && any_is_fun(arv[1])) {
		options = arv[0];
		serve_handler = arv[1];
	}
	if (!any_is_fun(serve_handler)) serve_fail();
	if (options != IS_NIL && !any_is_sub(options) && !any_is_fun(arv[0])) serve_fail();

	snprintf(serve_host, sizeof serve_host, "0.0.0.0");
	serve_port = 8000;
	if (any_is_sub(options)) {
		i64 host_v = obj_field(options, "hostname");
		if (host_v != IS_NIL) {
			char *host = str_to_utf8(host_v, NULL);
			if (!host || !host[0] || strlen(host) >= sizeof serve_host) { free(host); serve_fail(); }
			snprintf(serve_host, sizeof serve_host, "%s", host);
			free(host);
		}
		i64 port_v = obj_field(options, "port");
		if (port_v != IS_NIL) {
			if (any_is_nan(port_v)) serve_fail();
			serve_port = (int)any_to_f64(port_v);
			if (serve_port < 0 || serve_port > 65535) serve_fail();
		}
		serve_on_listen = obj_field(options, "onListen");
		serve_on_error = obj_field(options, "onError");
		if (serve_on_listen != IS_NIL && !any_is_fun(serve_on_listen)) serve_fail();
		if (serve_on_error != IS_NIL && !any_is_fun(serve_on_error)) serve_fail();
		if (serve_on_listen == IS_NIL) serve_on_listen = 0;
		if (serve_on_error == IS_NIL) serve_on_error = 0;
	}

	signal(SIGPIPE, SIG_IGN);
	int listen_fd = serve_listen(serve_host, serve_port);
	if (listen_fd < 0) serve_fail();
	struct sockaddr_storage bound;
	socklen_t bound_len = sizeof bound;
	if (getsockname(listen_fd, (struct sockaddr *)&bound, &bound_len) == 0) {
		if (bound.ss_family == AF_INET) serve_port = ntohs(((struct sockaddr_in *)&bound)->sin_port);
		if (bound.ss_family == AF_INET6) serve_port = ntohs(((struct sockaddr_in6 *)&bound)->sin6_port);
	}

	if (serve_on_listen) {
		p64 info = json_object();
		obj_put(info, mkcstr("hostname"), mkcstr(serve_host));
		obj_put(info, mkcstr("port"), any_to_dec(serve_port, 0));
		i64 args[1] = {sub_to_any(info)};
		serve_invoke(serve_on_listen, 1, args);
	} else {
		fprintf(stderr, "Listening on http://%s:%d/\n", serve_host, serve_port);
	}

	if (!loop_ensure()) { close(listen_fd); serve_fail(); }
	loop_listen_fd = listen_fd;
	struct kevent ev;
	EV_SET(&ev, (uintptr_t)listen_fd, EVFILT_READ, EV_ADD, 0, 0, NULL);
	if (kevent(loop_kq, &ev, 1, NULL, 0, NULL) < 0) { close(listen_fd); serve_fail(); }

	for (;;) {
		loop_step(-1);
		promise_flush();
		serve_conn **link = &serve_waits;
		while (*link) {
			serve_conn *conn = *link;
			promise_state *held = promise_find(conn->pending);
			if (held && held->status == PROMISE_PENDING) {
				link = &conn->wait_link;
				continue;
			}
			*link = conn->wait_link;
			conn->waiting = 0;
			i64 result = conn->pending;
			int threw = 0;
			if (held) {
				held->handled = 1;
				result = held->value;
				threw = held->status == PROMISE_REJECTED;
			}
			if (!serve_reply(conn, result, threw) || !serve_flush(loop_kq, conn)) serve_close(loop_kq, conn);
			else if (conn->keep && conn->in_len && conn->out_off >= conn->out_len && !serve_consume(loop_kq, conn)) serve_close(loop_kq, conn);
			else if (!conn->keep && conn->out_off >= conn->out_len) serve_close(loop_kq, conn);
		}
	}
	return IS_NIL;
}

i64 mod_net (void) {
	static i64 module = 0;
	if (module) return module;
	static const char *names[] = {"stringify", "parse", "fetch", "serve"};
	static x64 natives[] = {net_stringify, net_parse, net_fetch, net_serve};
	module = mod_object(4, names, natives);
	return module;
}

// builtin date module: wall-clock time in milliseconds since the Unix epoch
static i64 date_now (i64 arc, p64 arv, p64 art) {
	struct timespec ts;
	clock_gettime(CLOCK_REALTIME, &ts);
	i64 ms = (i64)ts.tv_sec * 1000 + (i64)(ts.tv_nsec / 1000000);
	return any_to_dec(ms, 0);
}

i64 mod_date (void) {
	static i64 module = 0;
	if (module) return module;
	static const char *names[] = {"now"};
	static x64 natives[] = {date_now};
	module = mod_object(1, names, natives);
	return module;
}

// builtin performance module: monotonic milliseconds since the module was first loaded
static struct timespec performance_origin;
static int performance_ready = 0;

static void performance_start (void) {
	if (performance_ready) return;
	clock_gettime(CLOCK_MONOTONIC, &performance_origin);
	performance_ready = 1;
}

static i64 performance_now (i64 arc, p64 arv, p64 art) {
	struct timespec ts;
	performance_start();
	clock_gettime(CLOCK_MONOTONIC, &ts);
	i64 sec = (i64)ts.tv_sec - (i64)performance_origin.tv_sec;
	i64 nsec = (i64)ts.tv_nsec - (i64)performance_origin.tv_nsec;
	if (nsec < 0) {
		sec--;
		nsec += 1000000000;
	}
	return dec_pack((i64)sec * 1000000000 + nsec, -6);
}

i64 mod_performance (void) {
	static i64 module = 0;
	if (module) return module;
	performance_start();
	static const char *names[] = {"now"};
	static x64 natives[] = {performance_now};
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
	p64 arr = any_to_plain(arv[0]);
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

// ---- number helpers: dec is the one number type. All operations follow DEC64 directly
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
				if (sig < 36) {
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
	// exact in 128 bits, then in 34-digit wide decimal past that, so the result rounds once
	__int128 v = 0;
	i64 count = 0;
	int overflow = 0;
	wd w = {0, 0};
	for (; i < n; i++) {
		int d = typ_digit(h[i]);
		if (d >= radix) break;
		if (!overflow && v > (((__int128)1 << 120) / radix)) {
			overflow = 1;
			w = wd_small(v, 0);
		}
		if (overflow) w = wd_add(wd_muli(w, radix), wd_int(d));
		else v = v * radix + d;
		count++;
	}
	if (count == 0) return IS_NIL;
	if (overflow) return wd_to_dec(neg ? wd_neg(w) : w);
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
	// a carry out of the leading digit raised ex, so the integer digit count comes from ex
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
	if (arc < 1) return IS_NIL;
	if (any_is_flt(arv[0])) {
		i64 digits = 0;
		if (!typ_index(arc, arv, 1, 0, &digits) || digits < 0 || digits > 100) return IS_NIL;
		char buf[160];
		snprintf(buf, sizeof(buf), "%.*f", (int)digits, flt_to_val(arv[0]));
		return mkcstr(buf);
	}
	if (any_is_nan(arv[0])) return IS_NIL;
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

static int cf_fixed_text (i64 v, int digits, char *out, size_t cap) {
	if (any_is_nan(v) || digits < 0 || digits > 12) return 0;
	sbuf b = {0};
	typ_dec_fixed(v, digits, &b);
	if ((size_t)b.len + 1 > cap) { free(b.data); return 0; }
	for (i64 i = 0; i < b.len; i++) out[i] = (char)b.data[i];
	out[b.len] = 0;
	free(b.data);
	return 1;
}

// Outward decimal bounds of a float interval, then Ally's decimal toFixed on both ends.
int cf_fixed_print (f64 lo, f64 hi, int digits) {
	if (!isfinite(lo) || !isfinite(hi) || digits < 0 || digits > 12) return 0;
	if (lo > hi) { f64 t = lo; lo = hi; hi = t; }
	f64 pad = (fabs(lo) + fabs(hi)) * 1e-15 + 1e-18;
	lo -= pad;
	hi += pad;
	char a[64], b[64];
	if (!cf_fixed_text(f64_to_dec(lo), digits, a, sizeof a)) return 0;
	if (!cf_fixed_text(f64_to_dec(hi), digits, b, sizeof b)) return 0;
	if (strcmp(a, b)) return 0;
	// the decimal result lies in the interval, and both ends print the same Ally text
	fputs(a, stdout);
	fputc('\n', stdout);
	return 1;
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

// digits of a value in radix 2 to 36, computed on its exact decimal digits: the integer part by long
// division, the fraction by repeated multiplication, until the digits carry DEC64's 17 significant
// decimal digits (or the fraction ends)
static i64 typ_radix_text (i64 v, int radix) {
	static const char names[] = "0123456789abcdefghijklmnopqrstuvwxyz";
	__int128 c = dec_c(v);
	i64 e = dec_e(v);
	sbuf b = {0};
	if (c < 0) { sb_push(&b, '-'); c = -c; }
	char coef[24], ip[160], fp[160];
	int nc = 0, ni = 0, nf = 0;
	char rev[24];
	while (c > 0) { rev[nc++] = (char)(c % 10); c /= 10; }
	for (int i = 0; i < nc; i++) coef[i] = rev[nc - 1 - i];
	// integer digits ip[0..ni) and fraction digits fp[0..nf), most significant first, as values 0..9
	for (int i = 0; i < nc; i++) {
		i64 place = nc - 1 - i + e; // power of ten of coef[i]
		if (place >= 0) ip[ni++] = coef[i];
		else {
			while (nf < -place - 1) fp[nf++] = 0;
			fp[nf++] = coef[i];
		}
	}
	for (i64 k = 0; k < e; k++) ip[ni++] = 0;
	// integer part: divide the decimal digits by the radix until nothing is left
	char out[600];
	int no = 0, start = 0;
	while (start < ni && ip[start] == 0) start++;
	if (start == ni) out[no++] = '0';
	while (start < ni) {
		int r = 0;
		for (int i = start; i < ni; i++) {
			int cur = r * 10 + ip[i];
			ip[i] = (char)(cur / radix);
			r = cur % radix;
		}
		out[no++] = names[r];
		while (start < ni && ip[start] == 0) start++;
	}
	int significant = 0;
	for (int i = no - 1; i >= 0; i--) {
		sb_push(&b, (c32)out[i]);
		if (out[i] != '0' || significant) significant++;
	}
	// fraction: each multiplication by the radix carries out the next digit
	int need = (int)ceil(17 / log10((f64)radix));
	char frac[1200];
	int nfrac = 0;
	while (nf > 0 && fp[nf - 1] == 0) nf--;
	while (nf > 0 && nfrac < 1100 && significant < need) {
		int carry = 0;
		for (int i = nf - 1; i >= 0; i--) {
			int cur = fp[i] * radix + carry;
			fp[i] = (char)(cur % 10);
			carry = cur / 10;
		}
		frac[nfrac++] = names[carry];
		if (carry || significant) significant++;
		while (nf > 0 && fp[nf - 1] == 0) nf--;
	}
	while (nfrac > 0 && frac[nfrac - 1] == '0') nfrac--;
	if (nfrac > 0) sb_push(&b, '.');
	for (int i = 0; i < nfrac; i++) sb_push(&b, (c32)frac[i]);
	return typ_done(&b);
}

// the number as text in radix 10 (dec64.string standard mode), or in another radix from 2 to 36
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
	return typ_radix_text(arv[0], (int)radix);
}

static i64 typ_num_mode (i64 arc, p64 arv, int mode) {
	if (arc < 1 || any_is_nan(arv[0])) return IS_NIL;
	numfmt f = num_plain;
	f.mode = mode;
	sbuf b = {0};
	sb_dec(&b, arv[0], &f);
	return typ_done(&b);
}

// dec.toScientific(x): one digit before the point, then an exponent, i.e. 1.024e3
i64 typ_num_toScientific (i64 arc, p64 arv) { return typ_num_mode(arc, arv, NUM_SCIENTIFIC); }

// dec.toEngineering(x): an exponent that is a multiple of three, i.e. 500e-3
i64 typ_num_toEngineering (i64 arc, p64 arv) { return typ_num_mode(arc, arv, NUM_ENGINEERING); }

// the first unit of a string option: "" means none, null means the default
static int typ_unit_option (i64 arc, p64 arv, i64 at, c32 fallback, c32 *out) {
	*out = fallback;
	if (arc <= at || any_is_nil(arv[at])) return 1;
	if (!any_is_str(arv[at])) return 0;
	i64 n;
	s32 h = typ_units(arv[at], &n);
	*out = n ? h[0] : 0;
	return 1;
}

// dec.format(x, places = 0, separator = "", separation = 3, point = "."): standard mode with options,
// i.e. dec.format(1234567.5, 2, ",") is "1,234,567.50"
i64 typ_num_format (i64 arc, p64 arv) {
	if (arc < 1 || any_is_nan(arv[0])) return IS_NIL;
	numfmt f = num_plain;
	i64 places = 0, separation = 3;
	if (!typ_index(arc, arv, 1, 0, &places) || places < 0 || places > 100) return IS_NIL;
	if (!typ_unit_option(arc, arv, 2, 0, &f.separator)) return IS_NIL;
	if (!typ_index(arc, arv, 3, 3, &separation) || separation < 0 || separation > 100) return IS_NIL;
	if (!typ_unit_option(arc, arv, 4, '.', &f.point)) return IS_NIL;
	f.places = (int)places;
	f.separation = (int)separation;
	sbuf b = {0};
	sb_dec(&b, arv[0], &f);
	return typ_done(&b);
}

// dec.fromString(s, separator = "", point = "."): the whole string as one number, as dec64.string reads
// it (an optional -, digits with separators, one point, an e exponent), or null
i64 typ_num_fromString (i64 arc, p64 arv) {
	if (arc < 1 || !any_is_str(arv[0])) return IS_NIL;
	c32 separator, point;
	if (!typ_unit_option(arc, arv, 1, 0, &separator) || !typ_unit_option(arc, arv, 2, '.', &point)) return IS_NIL;
	i64 n;
	s32 h = typ_units(arv[0], &n);
	i64 i = 0;
	int neg = 0, seen_point = 0, digits = 0, sig = 0;
	__int128 c = 0;
	i64 e = 0;
	if (i < n && h[i] == '-') { neg = 1; i++; }
	for (; i < n; i++) {
		c32 ch = h[i];
		if (ch >= '0' && ch <= '9') {
			digits++;
			if (sig < 36) {
				c = c * 10 + (ch - '0');
				if (c) sig++;
				if (seen_point) e--;
			} else if (!seen_point) e++;
		} else if (point && ch == point && !seen_point) seen_point = 1;
		else if (separator && ch == separator) continue;
		else break;
	}
	if (!digits) return IS_NIL;
	if (i < n) {
		if (h[i] != 'e' && h[i] != 'E') return IS_NIL;
		i++;
		int eneg = 0;
		if (i < n && (h[i] == '-' || h[i] == '+')) eneg = h[i++] == '-';
		if (i >= n) return IS_NIL;
		i64 x = 0;
		for (; i < n; i++) {
			if (h[i] < '0' || h[i] > '9') return IS_NIL;
			if (x < 100000) x = x * 10 + (h[i] - '0');
		}
		e += eneg ? -x : x;
	}
	return dec_pack(neg ? -c : c, e);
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

// pure-call memo: one growable dense table per function id, keyed by whole-number arguments
MemoTab memo_tabs[MEMO_FIDS];

static int memo_index (i64 v, i64 *out) {
	if ((v & 0xFF) != 0) return 0;
	i64 c = v >> 8;
	if (c < 0 || c >= MEMO_CAP) return 0;
	*out = c;
	return 1;
}

static int memo_grow (MemoTab *t, i64 need, i64 arity) {
	if (need <= t->dim && t->val) return 1;
	i64 dim = t->dim ? t->dim : 8;
	while (dim < need) {
		if (dim > MEMO_CAP / 2) { dim = MEMO_CAP; break; }
		dim *= 2;
	}
	if (dim < need || dim > MEMO_CAP) return 0;
	i64 slots = arity == 2 ? dim * dim : dim;
	i64 words = (slots + 63) / 64;
	i64 *val = calloc((size_t)slots, sizeof(i64));
	u64 *fill = calloc((size_t)words, sizeof(u64));
	if (!val || !fill) { free(val); free(fill); return 0; }
	if (t->val && t->dim) {
		if (arity == 2) {
			for (i64 i = 0; i < t->dim; i++) {
				for (i64 j = 0; j < t->dim; j++) {
					i64 old = i * t->dim + j, neu = i * dim + j;
					if (t->fill[old >> 6] & (1ULL << (old & 63))) {
						val[neu] = t->val[old];
						fill[neu >> 6] |= 1ULL << (neu & 63);
					}
				}
			}
		} else {
			for (i64 i = 0; i < t->dim; i++) {
				if (t->fill[i >> 6] & (1ULL << (i & 63))) {
					val[i] = t->val[i];
					fill[i >> 6] |= 1ULL << (i & 63);
				}
			}
		}
	}
	free(t->val);
	free(t->fill);
	t->val = val;
	t->fill = fill;
	t->dim = dim;
	t->arity = arity;
	return 1;
}

int ally_threads (void) {
	static int n;
	if (!n) {
		long c = sysconf(_SC_NPROCESSORS_ONLN);
		n = c < 1 ? 1 : c > 8 ? 8 : (int)c;
	}
	return n;
}

typedef struct {
	i64 i0, i1;
	void (*fn)(i64, i64, void *);
	void *ctx;
} AllyPar;

static void *ally_par_worker (void *arg) {
	AllyPar *job = arg;
	job->fn(job->i0, job->i1, job->ctx);
	return NULL;
}

void ally_parallel_for (i64 n, void (*fn)(i64, i64, void *), void *ctx) {
	int threads = ally_threads();
	if (n < 64 || threads < 2) {
		fn(0, n, ctx);
		return;
	}
	if (threads > n) threads = (int)n;
	pthread_t th[8];
	AllyPar jobs[8];
	for (int t = 0; t < threads; t++) {
		jobs[t].i0 = t * n / threads;
		jobs[t].i1 = (t + 1) * n / threads;
		jobs[t].fn = fn;
		jobs[t].ctx = ctx;
		if (t + 1 < threads) pthread_create(&th[t], NULL, ally_par_worker, &jobs[t]);
		else fn(jobs[t].i0, jobs[t].i1, ctx);
	}
	for (int t = 0; t + 1 < threads; t++) pthread_join(th[t], NULL);
}

void memo_save (i64 fid, i64 a, i64 b, i64 arity, i64 value) {
	i64 ia, ib = 0;
	if (fid < 0 || fid >= MEMO_FIDS || (arity != 1 && arity != 2) || !memo_index(a, &ia)) return;
	if (arity == 2 && !memo_index(b, &ib)) return;
	MemoTab *t = &memo_tabs[fid];
	i64 need = (arity == 2 ? (ia > ib ? ia : ib) : ia) + 1;
	if (!memo_grow(t, need, arity)) return;
	i64 slot = arity == 2 ? ia * t->dim + ib : ia;
	t->val[slot] = value;
	t->fill[slot >> 6] |= 1ULL << (slot & 63);
}

