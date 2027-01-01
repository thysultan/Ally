// Ally runtime, compiled once into runtime.o and linked into every generated program. Its interface,
// including the fast paths generated code contains inline, is runtime.h.
#define ALLY_RUNTIME
#define _POSIX_C_SOURCE 200809L
#define _XOPEN_SOURCE 700
#ifdef __APPLE__
#define _DARWIN_C_SOURCE
#endif
#include "runtime.h"
#include "runtime-regex.h"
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
#include <sys/mman.h>         // mmap chunks, mprotect of old-only pages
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
typedef struct { p08 start, end; } heap_hole;
// fresh: past it, the chunk has never been handed out and is still zero from mmap. starts, marks,
// olds, and ages: a bit per 16 bytes, at a block's payload; summary: a bit per word of starts that has
// any, built by each collection. dirty: a bit per page written since the page was protected. seen: a
// bit per old block that a minor collection has to scan, set when a protected page faults or when a
// page is left writable. A large chunk holds one block and marks it in its header. young means the
// chunk received allocation since the last collection, so a minor collection has to sweep it. live is
// the bytes kept by the last sweep.
typedef struct {
	p08 start, end, fresh;
	u64 *starts, *marks, *olds, *ages, *summary, *dirty, *sticky, *seen;
	u08 *tally, *held;
	heap_hole *holes;
	i64 pages, live, holes_n, holes_cap;
	int large, old, young, aged, ro, remembered;
} heap_chunk_t;
static heap_chunk_t *heap_chunks = 0;
static i64 heap_count = 0;
static p08 span_end = 0;
static i64 span_chunk = -1;
typedef struct { p08 start, end; i64 chunk; } heap_span;
static heap_span *spans = 0;
static i64 span_count = 0, span_next = 0, span_cap = 0;
#define GC_MARK 1
#define GC_FREE 2
#define GC_OLD 4
#define GC_FLOOR (16LL << 20)
#define GC_NURSERY (1LL << 30)
#define GC_MAJOR (2LL << 30)
#define GC_TENURE 5
#define GC_GRANT (1LL << 20)
#define GC_STRESS_GRANT 65536
// bytes handed to the bump pointer since the last collection, which runs once they pass the threshold
static i64 gc_granted = 0, gc_threshold = GC_FLOOR, gc_since_major = 0, gc_major_threshold = GC_MAJOR;
static int gc_stress = -1, gc_minor = 0, gc_barrier = 0, gc_force_major = 0;
// After a collection that kept at least half the mapped heap, a full heap means live data.
// Growing is then cheaper than collecting again before the nursery threshold.
static int gc_prefer_grow = 0;
static i64 gc_promoted = 0;
static i64 gc_pagesz = 0;
static int gc_pshift = 0;
// Mark live heap blocks and sweep the rest; runs when granted bytes pass the threshold.
static void gc_collect (void);
// Marks promises, queued reactions, fetch jobs, and an unhandled rejection so collection keeps them.
static void promise_scan (void);
// Marks fiber promises, results, frames, and register stacks so collection keeps them.
static void fiber_scan (void);
static i64 dummy_slot;
// the slot a read of a raw f64 field points at: it holds the box the read returned
static i64 flt_scratch;

// Prints msg on stderr and exits the process.
static void ally_fail (const char *msg) {
	fprintf(stderr, "ally: %s\n", msg);
	exit(1);
}

// Forward declarations used by the allocator and the write-barrier fault handler.
static void gc_barrier_init (void);
static void gc_unprotect_all (void);
static void gc_protect_old (void);
static void gc_restrict_spans (void);
static void gc_pages_mark (u08 *mix, i64 pages, p08 start, p08 lo, p08 hi);
static void gc_remember_page (heap_chunk_t *c, i64 page);
static int gc_is_old (heap_chunk_t *c, p64 b);
static void gc_stick (heap_chunk_t *c, p08 lo, p08 hi);

// Allocates a zeroed heap chunk of bytes; large chunks hold one block and skip the starts bitmap.
static i64 heap_chunk (i64 bytes, int large) {
	if (!gc_pagesz) {
		gc_pagesz = sysconf(_SC_PAGESIZE);
		while ((1LL << gc_pshift) < gc_pagesz) gc_pshift++;
	}
	i64 map = (bytes + gc_pagesz - 1) & ~(gc_pagesz - 1);
	p08 start = mmap(0, (size_t)map, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
	if (start == MAP_FAILED) ally_fail("out of memory");
	if ((heap_count & (heap_count - 1)) == 0) {
		heap_chunks = realloc(heap_chunks, (heap_count ? heap_count * 2 : 1) * sizeof *heap_chunks);
		if (!heap_chunks) ally_fail("out of memory");
	}
	heap_chunk_t c = {start, start + map, large ? start + map : start, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, map / gc_pagesz, 0, -1, 0, large, 0, 1, 0, 0, 0};
	if (!large) {
		size_t words = (size_t)(map >> 10), summary = (words + 63) / 64;
		c.starts = calloc(words * 4 + summary, sizeof(u64));
		if (!c.starts) ally_fail("out of memory");
		c.marks = c.starts + words;
		c.olds = c.marks + words;
		c.ages = c.olds + words;
		c.summary = c.ages + words;
		c.tally = calloc((size_t)(map >> 4), 1);
		if (!c.tally) ally_fail("out of memory");
	}
	heap_chunks[heap_count] = c;
	gc_barrier_init();
	return heap_count++;
}

// Releases a chunk mapping and its bitmaps.
static void heap_drop (heap_chunk_t *c) {
	if (c->ro) mprotect(c->start, (size_t)(c->end - c->start), PROT_READ | PROT_WRITE);
	munmap(c->start, (size_t)(c->end - c->start));
	free(c->starts);
	free(c->dirty);
	free(c->sticky);
	free(c->seen);
	free(c->tally);
	free(c->held);
	free(c->holes);
}

// Records that pages overlapping lo..hi hold a live young block (1) or a live old block (2).
static void gc_held_mark (heap_chunk_t *c, p08 lo, p08 hi, u08 flag) {
	if (!c->held || hi <= lo) return;
	i64 a = (i64)(lo - c->start) >> gc_pshift, b = (i64)(hi - 1 - c->start) >> gc_pshift;
	if (a < 0) a = 0;
	if (b >= c->pages) b = c->pages - 1;
	for (; a <= b; a++) c->held[a] |= flag;
}

// Clears the live-page map sweep rebuilds for this chunk.
static void gc_held_reset (heap_chunk_t *c) {
	if (!c->held) {
		c->held = calloc((size_t)c->pages, 1);
		if (!c->held) ally_fail("out of memory");
	} else memset(c->held, 0, (size_t)c->pages);
}

// the bit of the 16 bytes at p in a chunk's bitmap
#define heap_bit(c, p) ((u64)((p08)(p) - (c)->start) >> 4)

// Clears bits from..to in a chunk bitmap.
static void heap_bits_clear (u64 *bits, u64 from, u64 to) {
	for (; from < to && (from & 63); from++) bits[from >> 6] &= ~(1ULL << (from & 63));
	for (; from + 64 <= to; from += 64) bits[from >> 6] = 0;
	for (; from < to; from++) bits[from >> 6] &= ~(1ULL << (from & 63));
}

// True when any bit in from..to is set.
static int heap_bits_any (u64 *bits, u64 from, u64 to) {
	for (; from < to && (from & 63); from++) if (bits[from >> 6] & (1ULL << (from & 63))) return 1;
	for (; from + 64 <= to; from += 64) if (bits[from >> 6]) return 1;
	for (; from < to; from++) if (bits[from >> 6] & (1ULL << (from & 63))) return 1;
	return 0;
}

// makes at..end of chunk c, a run of whole blocks, one free block
static void heap_free_run (heap_chunk_t *c, p08 at, p08 end) {
	// a free block needs two 8-byte header words; a 16-byte remainder is merged by a later sweep
	if (end - at < 32) return;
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

// Starts bumping through start..end of chunk, recording dirty as the first byte that may hold leftover data.
static void heap_enter_span (i64 chunk, p08 start, p08 end, p08 dirty) {
	heap_top = start;
	heap_dirty = dirty;
	span_end = end;
	span_chunk = chunk;
	heap_base = heap_chunks[chunk].start;
	heap_bits = heap_chunks[chunk].starts;
	heap_chunks[chunk].young = 1;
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

// True when the current span or a later free span can hold need bytes, without consuming either.
static int heap_has_room (i64 need) {
	if (span_chunk >= 0 && span_end - heap_top >= need) return 1;
	for (i64 i = span_next; i < span_count; i++)
		if (spans[i].end - spans[i].start >= need) return 1;
	return 0;
}

// Slow allocation: maybe collect, then bump through a free span or a new chunk; large requests get their own chunk.
p08 heap_alloc_slow (i64 need) {
	if (gc_stress < 0) {
		gc_stress = getenv("ALLY_GC_STRESS") != NULL;
		if (gc_stress) gc_threshold = 0;
		if (getenv("ALLY_GC_OFF")) gc_threshold = INT64_MAX;
	}
	if (gc_granted >= gc_threshold) gc_collect();
	// A chunk can fill under the nursery threshold. If the last collection left the heap
	// mostly garbage, collect and reuse it. If it left the heap mostly live, grow.
	else if (!heap_has_room(need) && gc_granted > 0 && !gc_prefer_grow && gc_threshold != INT64_MAX) gc_collect();
	if (need > ALLY_CHUNK_BYTES / 4) {
		gc_granted += need;
		i64 c = heap_chunk(need, 1);
		heap_chunks[c].young = 1;
		return heap_chunks[c].start;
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
	if (last < heap_count && (p08)p > heap_chunks[last].start && (p08)p < heap_chunks[last].end) return blk_size(p);
	for (i64 i = heap_count - 1; i >= 0; i--) {
		if ((p08)p > heap_chunks[i].start && (p08)p < heap_chunks[i].end) {
			last = i;
			return blk_size(p);
		}
	}
	return 0;
}

// Key slots of an object memory block sit just past the value slots; null mem stays null.
static p64 sub_keys (p64 mem) { return mem ? mem + blk_size(mem) / 16 : mem; }

// Kind of an array and, when its slots live in their own block, of that block.
static void arr_kind (p64 obj) {
	if (!heap_size(obj)) return;
	p64 mem = mem_to_get(obj, p64);
	int own = mem && mem != obj + 6 && heap_size(mem);
	if (arr_is_raw(obj)) {
		blk_kind_set(obj, own ? KIND_ARR : KIND_RARR);
		if (own) blk_kind_set(mem, arr_is_f64(obj) ? KIND_RAWF : KIND_RAWI);
	} else {
		blk_kind_set(obj, KIND_ARR);
		if (own) blk_kind_set(mem, KIND_VALS);
	}
}

// an array of raw f64s or integers goes back to holding values
void arr_plain (p64 obj) {
	if (!arr_is_raw(obj)) return;
	p64 mem = mem_to_get(obj, p64);
	i64 n = arr_raw_len(obj);
	if (arr_is_f64(obj)) for (i64 i = 0; i < n; i++) mem[i] = flt_to_any(bits_to_f64(mem[i]));
	else for (i64 i = 0; i < n; i++) mem[i] = cof_to_dec(mem[i]);
	// Boxed slot blocks are traced for their whole capacity, so unused raw leftovers must not look like pointers.
	i64 cap = (i64)arr_slot_cap(mem);
	if (mem && n < cap) memset(mem + n, 0, (size_t)(cap - n) * sizeof(i64));
	len_to_set(obj, n);
	obj[0] = 0;
	arr_kind(obj);
}

// the object of a value, for code that reads an array's length or elements
p64 any_to_plain (i64 v) {
	if (any_is_mem(v)) arr_plain(any_to_val(v, p64));
	return any_to_obj(v, 1);
}

// key and value of entry i, the value boxed when the field holds a raw f64
static i64 sub_key (p64 mem, i64 i) { return key_raw(sub_keys(mem)[i]); }
// Value of entry i, boxed when that field holds a raw f64.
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
	i64 n = len_to_get(frame, i64);
	p64 mem = mem_to_get(frame, p64);
	p64 moved = 0;
	p64 obj = mem ? sub_cap_new(n, sub_cap(frame), &moved) : new_to_get(4, sizeof(i64));
	if (!mem) blk_kind_set(obj, KIND_FUN);
	obj[0] = frame[0];
	len_to_set(obj, n);
	fun_to_set(obj, fun_to_get(frame, i64));
	if (mem) {
		i64 cap = sub_cap(frame);
		p64 keys = sub_keys(mem), mkeys = sub_keys(moved);
		for (i64 i = 0; i < cap; i++) {
			moved[i] = mem[i];
			mkeys[i] = keys[i];
		}
		moved[-1] = 1;
	}
	return obj;
}

// Returns pax unchanged. Collection reclaims the heap, so this does not free the block.
p64 new_to_del (i64 rax, i64 rbx, p64 pax) {
	return pax;
}

// growable character buffer used to build strings
typedef struct { u08 *data; i64 len; i64 cap; } sbuf;

// Grows b so it can hold n more characters, aborting if realloc fails.
static __attribute__((noinline)) void sb_grow (sbuf *b, i64 n) {
	i64 cap = b->cap ? b->cap : 32, need = b->len + n;
	while (cap < need) cap *= 2;
	u08 *data = realloc(b->data, (size_t)cap);
	if (!data) ally_fail("out of memory");
	b->data = data;
	b->cap = cap;
}

// Grows b when fewer than n characters of capacity remain.
static inline __attribute__((always_inline)) void sb_reserve (sbuf *b, i64 n) {
	if (__builtin_expect(b->cap - b->len < n, 0)) sb_grow(b, n);
}

// Appends n characters from src, growing b first.
static inline __attribute__((always_inline)) void sb_copy (sbuf *b, const u08 *src, i64 n) {
	sb_reserve(b, n);
	u08 *d = b->data + b->len;
	if (n <= 8) {
		for (i64 i = 0; i < n; i++) d[i] = src[i];
	} else memcpy(d, src, (size_t)n);
	b->len += n;
}

#define SB_LIT(b, text) do { \
	sbuf *lb_ = (b); \
	i64 ln_ = (i64)sizeof(text) - 1; \
	sb_reserve(lb_, ln_); \
	u08 *ld_ = lb_->data + lb_->len; \
	for (i64 li_ = 0; li_ < ln_; li_++) ld_[li_] = (u08)(unsigned char)(text)[li_]; \
	lb_->len += ln_; \
} while (0)

// Encode one Unicode scalar as UTF-8. Invalid scalars become U+FFFD. Returns the byte count.
static inline __attribute__((always_inline)) i64 utf8_put (u08 *out, c32 cp) {
	if (cp < 0x80) { out[0] = (u08)cp; return 1; }
	if (cp < 0x800) {
		out[0] = (u08)(0xC0 | (cp >> 6));
		out[1] = (u08)(0x80 | (cp & 0x3F));
		return 2;
	}
	if (cp >= 0xD800 && cp <= 0xDFFF) cp = 0xFFFD;
	if (cp < 0x10000) {
		out[0] = (u08)(0xE0 | (cp >> 12));
		out[1] = (u08)(0x80 | ((cp >> 6) & 0x3F));
		out[2] = (u08)(0x80 | (cp & 0x3F));
		return 3;
	}
	if (cp > 0x10FFFF) cp = 0xFFFD;
	out[0] = (u08)(0xF0 | (cp >> 18));
	out[1] = (u08)(0x80 | ((cp >> 12) & 0x3F));
	out[2] = (u08)(0x80 | ((cp >> 6) & 0x3F));
	out[3] = (u08)(0x80 | (cp & 0x3F));
	return 4;
}

// Decode the scalar starting at i. Invalid bytes become U+FFFD and consume one byte.
static inline __attribute__((always_inline)) i64 utf8_get (const u08 *s, i64 n, i64 i, c32 *cp) {
	u08 c = s[i];
	if (c < 0x80) { *cp = c; return 1; }
	if ((c & 0xE0) == 0xC0 && i + 1 < n && (s[i + 1] & 0xC0) == 0x80) {
		*cp = ((c32)(c & 0x1F) << 6) | (s[i + 1] & 0x3F);
		return 2;
	}
	if ((c & 0xF0) == 0xE0 && i + 2 < n && (s[i + 1] & 0xC0) == 0x80 && (s[i + 2] & 0xC0) == 0x80) {
		*cp = ((c32)(c & 0x0F) << 12) | ((c32)(s[i + 1] & 0x3F) << 6) | (s[i + 2] & 0x3F);
		return 3;
	}
	if ((c & 0xF8) == 0xF0 && i + 3 < n && (s[i + 1] & 0xC0) == 0x80 && (s[i + 2] & 0xC0) == 0x80 && (s[i + 3] & 0xC0) == 0x80) {
		*cp = ((c32)(c & 0x07) << 18) | ((c32)(s[i + 1] & 0x3F) << 12) | ((c32)(s[i + 2] & 0x3F) << 6) | (s[i + 3] & 0x3F);
		return 4;
	}
	*cp = 0xFFFD;
	return 1;
}

// Appends one Unicode scalar as UTF-8, growing b when needed.
static void sb_push (sbuf *b, c32 ch) {
	if (__builtin_expect(ch < 0x80, 1)) {
		if (b->len == b->cap) {
			b->cap = b->cap ? b->cap * 2 : 32;
			b->data = realloc(b->data, b->cap);
			if (!b->data) ally_fail("out of memory");
		}
		b->data[b->len++] = (u08)ch;
		return;
	}
	sb_reserve(b, 4);
	b->len += utf8_put(b->data + b->len, ch);
}

// Appends the ASCII bytes of s as characters.
static void sb_ascii (sbuf *b, const char *s) {
	while (*s) sb_push(b, (c32)(unsigned char)*s++);
}

// Call target stored on numbers; a call returns null.
i64 fun_of_num (i64 arc, p64 arv, p64 are) { return IS_NIL; }
// Call target stored on strings; a call returns null.
i64 fun_of_str (i64 arc, p64 arv, p64 are) { return IS_NIL; }
// Call target stored on arrays; a call returns null.
i64 fun_of_mem (i64 arc, p64 arv, p64 are) { return IS_NIL; }
// Call target stored on objects; a call returns null.
i64 fun_of_sub (i64 arc, p64 arv, p64 are) { return IS_NIL; }

// string from characters: new object, copies the characters without first clearing the bytes it overwrites
static i64 mkstr (const u08 *chars, i64 len) {
	i64 bytes = (len + 1) * (i64)1;
	p64 mem;
	p64 obj = boxed_str_new(bytes, &mem);
	blk_kind_set(obj, KIND_STR);
	s32 chars_at = (s32)mem;
	if (len) memcpy(chars_at, chars, (size_t)len);
	chars_at[len] = 0;
	mem[-1] = len * (i64)1;
	len_to_set(obj, len);
	fun_to_set(obj, &fun_of_str);
	return str_to_any(obj);
}

// Empty string payload of len bytes. *chars is writable until the next allocation.
static i64 mkstr_bytes (i64 len, s32 *chars) {
	p64 mem;
	p64 obj = boxed_str_new(len + 1, &mem);
	blk_kind_set(obj, KIND_STR);
	s32 chars_at = (s32)mem;
	chars_at[len] = 0;
	mem[-1] = len;
	len_to_set(obj, len);
	fun_to_set(obj, &fun_of_str);
	*chars = chars_at;
	return str_to_any(obj);
}

// String value copied from a C string of bytes.
static i64 mkcstr (const char *s) {
	i64 len = (i64)strlen(s);
	p64 raw;
	p64 obj = boxed_str_new((len + 1) * (i64)1, &raw);
	blk_kind_set(obj, KIND_STR);
	s32 mem = (s32)raw;
	if (len) memcpy(mem, s, (size_t)len);
	mem[len] = 0;
	raw[-1] = len * (i64)1;
	len_to_set(obj, len);
	fun_to_set(obj, &fun_of_str);
	return str_to_any(obj);
}

// Shared strings for fixed runtime property names and values.
static i64 *const_strings;
static i64 const_strings_cap, const_strings_count;

// FNV-1a hash of a C string.
static u64 const_string_hash (const char *s) {
	u64 h = 1469598103934665603ULL;
	for (; *s; s++) { h ^= (unsigned char)*s; h *= 1099511628211ULL; }
	return h;
}

// FNV-1a hash of a string value's characters.
static u64 const_value_hash (i64 v) {
	p64 obj = any_to_val(v, p64);
	s32 chars = mem_to_get(obj, s32);
	i64 n = len_to_get(obj, i64);
	u64 h = 1469598103934665603ULL;
	for (i64 i = 0; i < n; i++) { h ^= (unsigned char)chars[i]; h *= 1099511628211ULL; }
	return h;
}

// Interns s: returns the existing string value with those bytes, or makes and stores a new one.
static i64 const_str (const char *s) {
	if (const_strings_count * 2 >= const_strings_cap) {
		i64 cap = const_strings_cap ? const_strings_cap * 2 : 128;
		i64 *grown = calloc((size_t)cap, sizeof(i64));
		if (!grown) ally_fail("out of memory");
		for (i64 i = 0; i < const_strings_cap; i++) {
			i64 v = const_strings[i];
			if (!v) continue;
			u64 at = const_value_hash(v) & (u64)(cap - 1);
			while (grown[at]) at = (at + 1) & (u64)(cap - 1);
			grown[at] = v;
		}
		free(const_strings);
		const_strings = grown;
		const_strings_cap = cap;
	}
	u64 at = const_string_hash(s) & (u64)(const_strings_cap - 1);
	size_t n = strlen(s);
	while (const_strings[at]) {
		i64 v = const_strings[at];
		p64 obj = any_to_val(v, p64);
		if (len_to_get(obj, i64) == (i64)n) {
			s32 chars = mem_to_get(obj, s32);
			size_t i = 0;
			while (i < n && chars[i] == (c32)(unsigned char)s[i]) i++;
			if (i == n) return v;
		}
		at = (at + 1) & (u64)(const_strings_cap - 1);
	}
	i64 v = mkcstr(s);
	const_strings[at] = v;
	const_strings_count++;
	return v;
}

// array: new object holding n slots, filled with null
static p64 mkarr_obj (i64 n) {
	p64 mem;
	p64 obj = arr_lit_new(n, &mem);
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

// 10^d as a 128-bit integer, from the table when d is 0..38.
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

// Fault in the program text before main, so the first launch of a new executable does not
// take those misses inside the timed work.
__attribute__((constructor)) static void text_prefault (void) {
	unsigned long size = 0;
	const u08 *text = getsegmentdata((const struct mach_header_64 *)_dyld_get_image_header(0), "__TEXT", &size);
	if (!text || !size) return;
	volatile u08 sink = 0;
	for (unsigned long i = 0; i < size; i += 4096) sink ^= text[i];
	sink ^= text[size - 1];
	(void)sink;
}

// Fills dec_round_at and the reciprocal tables used to round a coefficient in one division.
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

// General packing: drop trailing zeros only while the value cannot be stored, then round half away from zero.
// Overflow of the exponent yields nan; underflow yields zero.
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

// Signed coefficient of a DEC64 number, widened to 128 bits.
static __int128 dec_c (i64 v) { return (__int128)get_to_cof(v); }
// Signed exponent of a DEC64 number.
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



// Out-of-line wrapper so generated code can call num_add (add or subtract) instead of inlining it.
i64 num_add_cold (i64 a, i64 b, i64 sign) { return num_add(a, b, sign); }
// Out-of-line wrapper so generated code can call num_cmp (compare two numbers) instead of inlining it.
i64 num_cmp_cold (i64 a, i64 b) { return num_cmp(a, b); }
// Out-of-line wrapper so generated code can call val_order (order two values) instead of inlining it.
int val_order_cold (i64 a, i64 b) { return val_order(a, b); }
// Out-of-line wrapper so generated code can call any_truthy instead of inlining it.
i64 any_truthy_cold (i64 v) { return any_truthy(v); }
// Out-of-line wrapper so generated code can call any_to_add (plus, including string concat) instead of inlining it.
i64 any_to_add_cold (i64 a, i64 b) { return any_to_add(a, b); }
// Out-of-line wrapper so generated code can call any_to_sub instead of inlining it.
i64 any_to_sub_cold (i64 a, i64 b) { return any_to_sub(a, b); }
// Out-of-line wrapper so generated code can call any_to_ltn (less-than) instead of inlining it.
i64 any_to_ltn_cold (i64 a, i64 b) { return any_to_ltn(a, b); }
// Out-of-line wrapper so generated code can call any_to_gtn (greater-than) instead of inlining it.
i64 any_to_gtn_cold (i64 a, i64 b) { return any_to_gtn(a, b); }
// Out-of-line wrapper so generated code can call any_to_lte (less-or-equal) instead of inlining it.
i64 any_to_lte_cold (i64 a, i64 b) { return any_to_lte(a, b); }
// Out-of-line wrapper so generated code can call any_to_gte (greater-or-equal) instead of inlining it.
i64 any_to_gte_cold (i64 a, i64 b) { return any_to_gte(a, b); }
// Out-of-line wrapper so generated code can call val_eq instead of inlining it.
int val_eq_cold (i64 a, i64 b) { return val_eq(a, b); }
// Out-of-line wrapper so generated code can call any_to_cmp (equality as a boolean) instead of inlining it.
i64 any_to_cmp_cold (i64 a, i64 b) { return any_to_cmp(a, b); }
// Out-of-line wrapper so generated code can call any_to_ump (inequality as a boolean) instead of inlining it.
i64 any_to_ump_cold (i64 a, i64 b) { return any_to_ump(a, b); }
// Out-of-line wrapper so generated code can call any_to_mul instead of inlining it.
i64 any_to_mul_cold (i64 a, i64 b) { return any_to_mul(a, b); }
// Out-of-line wrapper so generated code can call any_to_div instead of inlining it.
i64 any_to_div_cold (i64 a, i64 b) { return any_to_div(a, b); }
// Out-of-line wrapper so generated code can call any_to_mod instead of inlining it.
i64 any_to_mod_cold (i64 a, i64 b) { return any_to_mod(a, b); }
// Out-of-line wrapper so generated code can call any_to_obj instead of inlining it.
p64 any_to_obj_cold (i64 v, i64 writable) { return any_to_obj(v, writable); }
// Out-of-line wrapper so generated code can call any_to_key (object property) instead of inlining it.
i64 any_to_key_cold (i64 key, i64 container, p64 *slot, p64 obj, i64 *pos, i64 hint, i64 writable) {
	return any_to_key(key, container, slot, obj, pos, hint, writable);
}
// Out-of-line wrapper so generated code can call any_to_idx (element access) instead of inlining it.
i64 any_to_idx_cold (i64 index, i64 container, p64 *slot, p64 writable) { return any_to_idx(index, container, slot, writable); }

static const i64 dec_pow10[18] = {1, 10, 100, 1000, 10000, 100000, 1000000, 10000000, 100000000,
	1000000000, 10000000000, 100000000000, 1000000000000, 10000000000000, 100000000000000,
	1000000000000000, 10000000000000000, 100000000000000000};

// Packs a 64-bit coefficient and exponent through dec_pack.
i64 num_pack64_slow (i64 c, i64 e) {
	return dec_pack(c, e);
}

// Packs c * 10^e when it already fits DEC64; otherwise hands it to dec_pack.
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

// Compares two numbers whose exponents may differ, using 64-bit scaling when it does not overflow.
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

// Adds or subtracts two numbers in 128 bits, and when the exponents are too far apart keeps a sticky remainder.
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

// Product of two numbers: coefficients multiply and exponents add, then pack.
static i64 num_mul (i64 a, i64 b) {
	return dec_pack(dec_c(a) * dec_c(b), dec_e(a) + dec_e(b));
}

// Decimal digit count of a positive 64-bit coefficient.
static i64 dec_udigits (u64 m) {
	i64 bits = m ? 64 - __builtin_clzll(m) : 1;
	i64 d = (((bits - 1) * 1233) >> 12) + 1;
	return d < 20 && m >= (u64)dec_p10_table[d] ? d + 1 : d;
}

// Divides two numbers to enough digits that packing rounds once; division by zero is nan.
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

// Slow divide used when the fast 64-bit path cannot finish; calls num_div.
i64 num_div_slow (i64 a, i64 b) {
	return num_div(a, b);
}

// Divides two numbers to enough digits that packing rounds once; division by zero is nan.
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

// Remainder of two numbers; nan when the divisor is zero.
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



// Compares two numbers in 128 bits, returning -1, 0, or 1.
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

// DEC64 number as a double.
f64 dec_to_f64 (i64 v) {
	i64 c = get_to_cof(v), e = dec_e(v);
	if (c == 0) return 0.0;
	if (e == 0) return (f64)c;
	if (e > 0 && e <= 17) return (f64)c * (f64)dec_pow10[e];
	if (e < 0 && -e <= 17) return (f64)c / (f64)dec_pow10[-e];
	return (f64)c * pow(10.0, (f64)e);
}

// Convert a finite double to a dec64 through 17 significant digits; NaN and infinities become null.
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

// Orders two values as doubles: -1, 0, or 1.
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

// 10^k as a 128-bit integer.
static u128 wd_p10 (int k) {
	if (k >= 0 && k <= 38) return (u128)dec_p10_table[k];
	u128 x = 1;
	for (int i = 0; i < k; i++) x *= 10;
	return x;
}

// Product of two 128-bit integers as a 256-bit value.
static u256 u256_mul (u128 a, u128 b) {
	u128 a0 = (u64)a, a1 = a >> 64, b0 = (u64)b, b1 = b >> 64;
	u128 p00 = a0 * b0, p01 = a0 * b1, p10 = a1 * b0, p11 = a1 * b1;
	u128 mid = (p00 >> 64) + (u64)p01 + (u64)p10;
	u256 r;
	r.lo = (mid << 64) | (u64)p00;
	r.hi = p11 + (p01 >> 64) + (p10 >> 64) + (mid >> 64);
	return r;
}

// True when 256-bit a is at least b.
static int u256_ge (u256 a, u256 b) { return a.hi != b.hi ? a.hi > b.hi : a.lo >= b.lo; }

// Unsigned divide of m+n 64-bit limbs by n limbs. q has m limbs, r has n limbs.
static void u64_divmnu (u64 q[], u64 r[], const u64 u[], const u64 v[], int m, int n) {
	if (n == 1) {
		u128 k = 0;
		for (int j = m - 1; j >= 0; j--) {
			u128 cur = (k << 64) | u[j];
			q[j] = (u64)(cur / v[0]);
			k = cur - (u128)q[j] * v[0];
		}
		r[0] = (u64)k;
		return;
	}
	u64 vn[2], un[5];
	int s = __builtin_clzll(v[n - 1]);
	if (s) {
		vn[1] = (v[1] << s) | (v[0] >> (64 - s));
		vn[0] = v[0] << s;
		un[m + n] = u[m + n - 1] >> (64 - s);
		for (int i = m + n - 1; i > 0; i--) un[i] = (u[i] << s) | (u[i - 1] >> (64 - s));
		un[0] = u[0] << s;
	} else {
		vn[0] = v[0];
		vn[1] = v[1];
		for (int i = 0; i < m + n; i++) un[i] = u[i];
		un[m + n] = 0;
	}
	for (int j = m; j >= 0; j--) {
		u128 num = ((u128)un[j + n] << 64) | un[j + n - 1];
		u128 qhat = num / vn[n - 1];
		u128 rhat = num - qhat * vn[n - 1];
		for (;;) {
			if (qhat < ((u128)1 << 64) && (rhat >> 64) == 0) {
				u128 left = qhat * vn[n - 2];
				u128 right = (rhat << 64) | un[j + n - 2];
				if (left <= right) break;
			} else if (qhat < ((u128)1 << 64) && (rhat >> 64)) {
				break;
			}
			qhat--;
			rhat += vn[n - 1];
			if (rhat >> 64) break;
		}
		u64 borrow = 0;
		for (int i = 0; i < n; i++) {
			u128 p = qhat * vn[i];
			u64 p0 = (u64)p, p1 = (u64)(p >> 64);
			u64 t = un[i + j] - p0;
			u64 b0 = t > un[i + j];
			u64 t2 = t - borrow;
			u64 b1 = t2 > t;
			un[i + j] = t2;
			borrow = p1 + b0 + b1;
		}
		u64 t = un[j + n] - borrow;
		int neg = t > un[j + n];
		un[j + n] = t;
		q[j] = (u64)qhat;
		if (neg) {
			q[j]--;
			u64 carry = 0;
			for (int i = 0; i < n; i++) {
				u128 sum = (u128)un[i + j] + vn[i] + carry;
				un[i + j] = (u64)sum;
				carry = (u64)(sum >> 64);
			}
			un[j + n] += carry;
		}
	}
	if (s) {
		r[0] = (un[0] >> s) | (un[1] << (64 - s));
		r[1] = un[1] >> s;
	} else {
		r[0] = un[0];
		r[1] = un[1];
	}
}

// n / d when the quotient fits in 128 bits
static u128 u256_div (u256 n, u128 d, u128 *rem) {
	if (!n.hi) {
		u128 q = n.lo / d, r = n.lo - q * d;
		if (rem) *rem = r;
		return q;
	}
	u64 u[4] = { (u64)n.lo, (u64)(n.lo >> 64), (u64)n.hi, (u64)(n.hi >> 64) };
	u64 v[2] = { (u64)d, (u64)(d >> 64) };
	u64 q[4] = {0, 0, 0, 0}, r[2] = {0, 0};
	if (!v[1]) {
		u64_divmnu(q, r, u, v, 3, 1);
		if (rem) *rem = r[0];
		return ((u128)q[1] << 64) | q[0];
	}
	u64_divmnu(q, r, u, v, 2, 2);
	if (rem) *rem = ((u128)r[1] << 64) | r[0];
	return ((u128)q[1] << 64) | q[0];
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

// Wide decimal from a 128-bit integer n times 10^e.
static wd wd_small (__int128 n, i64 e) { return wd_make(n < 0, (u256){0, (u128)(n < 0 ? -n : n)}, e); }
// Wide decimal of integer n.
static wd wd_int (i64 n) { return wd_small(n, 0); }
// Packs a wide decimal into DEC64; exponents past +/-400 become nan or zero.
static i64 wd_to_dec (wd w) { return w.e > 400 ? IS_NIL : w.e < -400 ? 0 : dec_pack(w.c, w.e); }
// Sign of a wide decimal: -1, 0, or 1.
static int wd_sign (wd a) { return a.c < 0 ? -1 : a.c > 0; }
// Negated wide decimal.
static wd wd_neg (wd a) { return (wd){-a.c, a.e}; }
// Absolute value of a wide decimal.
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

// Product of two wide decimals.
static wd wd_mul (wd a, wd b) {
	if (a.c == 0 || b.c == 0) return (wd){0, 0};
	u128 x = (u128)(a.c < 0 ? -a.c : a.c), y = (u128)(b.c < 0 ? -b.c : b.c);
	return wd_make((a.c < 0) != (b.c < 0), u256_mul(x, y), a.e + b.e);
}

// Quotient of two wide decimals; a zero operand yields zero.
static wd wd_div (wd a, wd b) {
	if (a.c == 0 || b.c == 0) return (wd){0, 0};
	u128 x = (u128)(a.c < 0 ? -a.c : a.c), y = (u128)(b.c < 0 ? -b.c : b.c), r;
	u128 q = u256_div(u256_mul(x, wd_p10(35)), y, &r);
	// a sticky digit keeps a cut-off remainder from looking like an exact tie
	u256 m = u256_mul(q, 10);
	m.lo += r != 0;
	return wd_make((a.c < 0) != (b.c < 0), m, a.e - b.e - 36);
}

// Sum of two wide decimals.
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

// Difference of two wide decimals.
static wd wd_sub (wd a, wd b) { return wd_add(a, wd_neg(b)); }
// Compares two wide decimals: -1, 0, or 1.
static int wd_cmp (wd a, wd b) { return wd_sign(wd_sub(a, b)); }
// Wide decimal divided by integer n.
static wd wd_divi (wd a, i64 n) { return wd_div(a, wd_int(n)); }
// Wide decimal multiplied by integer n.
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

// Integer square root of a 128-bit magnitude, for a wide-decimal starting guess.
static u128 u128_sqrt (u128 n) {
	if (n <= 1) return n;
	u64 hi = (u64)(n >> 64);
	int bits = hi ? 128 - __builtin_clzll(hi) : 64 - __builtin_clzll((u64)n);
	u128 r = (u128)1 << ((bits + 1) / 2);
	if (!r) r = 1;
	for (int i = 0; i < 8; i++) {
		u128 q = n / r;
		u128 next = (r + q) / 2;
		if (next >= r) break;
		r = next;
	}
	while (r * r > n) r--;
	while ((r + 1) * (r + 1) <= n) r++;
	return r;
}

// Wide decimal from a DEC64 value, initializing the wide constants first.
static wd wd_from_dec (i64 v);
static wd W_PI, W_PI2, W_LN2, W_LN10, W_HALF, W_ONE, W_P1, W_P2, W_P3;

// Fills the wide-decimal constants (pi, ln 2, ln 10, and the split pi/2) once.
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

// Wide decimal from a DEC64 value, initializing the wide constants first.
static wd wd_from_dec (i64 v) {
	wd_init();
	return wd_small(dec_c(v), dec_e(v));
}

// e^x in wide decimal.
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

// e^x - 1 in wide decimal, using the series when |x| is small.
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

// ln(1 + x) in wide decimal, using the series when |x| is small.
static wd wd_log1p (wd x) {
	if (fabs(wd_est(x)) >= 0.5) return wd_ln(wd_add(W_ONE, x));
	return wd_atanh2(wd_div(x, wd_add(wd_int(2), x)));
}

// Square root in wide decimal; a non-positive x yields zero.
static wd wd_sqrt (wd x) {
	if (x.c <= 0) return (wd){0, 0};
	// even exponent, so the root of 10^e is exact
	__int128 c = x.c;
	i64 e = x.e;
	if (e & 1) { c *= 10; e--; }
	wd y = wd_small((__int128)u128_sqrt((u128)c), e / 2);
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

// Arctangent in wide decimal.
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

// Appends digit at of the coefficient, or '0' when at is out of range.
static void num_digit (numout *o, int at) { sb_push(o->b, at < 0 || at >= o->nr_digits ? '0' : (c32)o->digits[at]); }

// Appends digits from..to of the coefficient.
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

// Appends the format's decimal point when it has one.
static void num_point (numout *o) { if (o->f->point) sb_push(o->b, o->f->point); }

// Appends e and the exponent when it is not zero.
static void num_exponent (numout *o, i64 exponent) {
	if (exponent == 0) return;
	char eb[24];
	snprintf(eb, sizeof eb, "e%lld", (long long)exponent);
	sb_ascii(o->b, eb);
}

// Writes scientific notation: one digit, a fraction, then the exponent.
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

// Writes engineering notation: 1 to 3 digits before the point, exponent a multiple of three.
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

// Writes standard notation, switching to scientific when the text would be too long.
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

// two decimal digits per entry, "00" through "99"
static const char num_pairs[201] =
	"0001020304050607080910111213141516171819"
	"2021222324252627282930313233343536373839"
	"4041424344454647484950515253545556575859"
	"6061626364656667686970717273747576777879"
	"8081828384858687888990919293949596979899";

// writes the digits of a nonzero coefficient and returns how many there are
static inline __attribute__((always_inline)) int num_write_digits (char *out, u64 c) {
	int bits = 64 - __builtin_clzll(c);
	int n = (((bits - 1) * 1233) >> 12) + 1;
	if (n <= 18 && c >= (u64)dec_ten[n]) n++;
	int p = n;
	while (c >= 10000) {
		u64 q = c / 10000;
		u32 r = (u32)(c - q * 10000);
		u32 hi = r / 100, lo = r - hi * 100;
		p -= 4;
		memcpy(out + p, num_pairs + hi * 2, 2);
		memcpy(out + p + 2, num_pairs + lo * 2, 2);
		c = q;
	}
	while (c >= 100) {
		u32 q = (u32)c / 100, r = (u32)c - q * 100;
		p -= 2;
		memcpy(out + p, num_pairs + r * 2, 2);
		c = q;
	}
	if (c >= 10) {
		p -= 2;
		memcpy(out + p, num_pairs + c * 2, 2);
	} else out[--p] = (char)('0' + c);
	return n;
}

// standard decimal text, written into space reserved once for the whole number
static void sb_dec_plain (sbuf *b, i64 v) {
	i64 s = get_to_cof(v);
	sb_reserve(b, 48);
	u08 *d = b->data + b->len;
	if (s == 0) {
		*d++ = '0';
		b->len++;
		return;
	}
	if (s < 0) *d++ = '-';
	u64 c = s < 0 ? -(u64)s : (u64)s;
	char digits[24];
	int n = num_write_digits(digits, c);
	i64 e = dec_e(v);
	int end = n;
	int scientific = 0;
	if (e >= 0) {
		if (n + e > 20) scientific = 1;
		else {
			for (int i = 0; i < n; i++) *d++ = (c32)digits[i];
			for (i64 i = 0; i < e; i++) *d++ = '0';
		}
	} else {
		while (end > 1 && digits[end - 1] == '0') end--;
		int from = (int)e + n;
		if (from <= 0) {
			if (end - from > 18) scientific = 1;
			else {
				*d++ = '0';
				*d++ = '.';
				for (int i = from; i < 0; i++) *d++ = '0';
				for (int i = 0; i < end; i++) *d++ = (c32)digits[i];
			}
		} else {
			for (int i = 0; i < from; i++) *d++ = (c32)digits[i];
			if (end > from) {
				*d++ = '.';
				for (int i = from; i < end; i++) *d++ = (c32)digits[i];
			}
		}
	}
	if (scientific) {
		while (end > 1 && digits[end - 1] == '0') end--;
		*d++ = (c32)digits[0];
		if (end > 1) {
			*d++ = '.';
			for (int i = 1; i < end; i++) *d++ = (c32)digits[i];
		}
		int ex = (int)e + n - 1;
		if (ex) {
			*d++ = 'e';
			if (ex < 0) { *d++ = '-'; ex = -ex; }
			if (ex >= 100) {
				*d++ = (c32)('0' + ex / 100);
				ex %= 100;
				*d++ = (c32)num_pairs[ex * 2];
				*d++ = (c32)num_pairs[ex * 2 + 1];
			} else if (ex >= 10) {
				*d++ = (c32)num_pairs[ex * 2];
				*d++ = (c32)num_pairs[ex * 2 + 1];
			} else *d++ = (c32)('0' + ex);
		}
	}
	b->len = d - b->data;
}

// Appends number v in format f; the plain format uses the unpadded path.
static void sb_dec (sbuf *b, i64 v, const numfmt *f) {
	if (f == &num_plain) { sb_dec_plain(b, v); return; }
	i64 s = get_to_cof(v);
	if (s == 0) { sb_push(b, '0'); return; }
	numout o;
	o.b = b;
	o.f = f;
	o.nr_zeros = 0;
	if (s < 0) sb_push(b, '-');
	u64 c = s < 0 ? -(u64)s : (u64)s;
	o.nr_digits = num_write_digits(o.digits, c);
	while (o.nr_zeros < o.nr_digits - 1 && o.digits[o.nr_digits - 1 - o.nr_zeros] == '0') o.nr_zeros++;
	i64 e = dec_e(v);
	if (f->mode == NUM_SCIENTIFIC) num_scientific(&o, e);
	else if (f->mode == NUM_ENGINEERING) num_engineering(&o, e);
	else num_standard(&o, e);
}

// strings: characters are appended to a buffer, values are rendered by sb_value
// Appends number v in plain decimal.
static void sb_num (sbuf *b, i64 v) { sb_dec(b, v, &num_plain); }

// A character value holds one stored UTF-8 byte.
static inline u08 chr_byte (i64 v) {
	return (u08)(-any_to_val(v, i64));
}

// Appends the printed form of any value.
static void sb_value (sbuf *b, i64 v) {
	if (!any_is_nan(v)) { sb_num(b, v); return; }
	switch (any_to_tag(v, i64)) {
		case IS_STR: {
			if (any_is_chr(v)) {
				sb_reserve(b, 1);
				b->data[b->len++] = chr_byte(v);
				return;
			}
			p64 obj = any_to_val(v, p64);
			sb_copy(b, mem_to_get(obj, s32), len_to_get(obj, i64));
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

// Interned results of toString for tags whose text never changes.
static i64 ts_text[8];
static i64 ts_ascii[128];
enum { TS_NULL, TS_TRUE, TS_FALSE, TS_FUN, TS_GEN, TS_NAN, TS_INF, TS_NINF };

static i64 ts_intern (int slot, const char *s) {
	if (!ts_text[slot]) ts_text[slot] = const_str(s);
	return ts_text[slot];
}

// One-character string, interned for ASCII.
static i64 chr_to_str (c32 ch) {
	if (ch < 128) {
		u08 one = (u08)ch;
		if (!ts_ascii[ch]) ts_ascii[ch] = mkstr(&one, 1);
		return ts_ascii[ch];
	}
	u08 tmp[4];
	return mkstr(tmp, utf8_put(tmp, ch));
}

// Decimal text in a stack buffer, then one string allocation.
static i64 dec_plain_str (i64 v) {
	u08 tmp[48];
	sbuf b = { tmp, 0, 48 };
	sb_dec_plain(&b, v);
	if (b.len == 1 && tmp[0] < 128) return chr_to_str(tmp[0]);
	return mkstr(tmp, b.len);
}

// Float text matching console.print, interned for NaN and infinities.
static i64 flt_plain_str (i64 v) {
	f64 x = flt_to_val(v);
	if (isnan(x)) return ts_intern(TS_NAN, "NaN");
	if (isinf(x)) return x < 0 ? ts_intern(TS_NINF, "-Infinity") : ts_intern(TS_INF, "Infinity");
	if (x == 0.0) return chr_to_str('0');
	char buf[32];
	int n = snprintf(buf, sizeof(buf), "%.17g", x);
	u08 tmp[32];
	if (n < 0) n = 0;
	if (n > 32) n = 32;
	for (int i = 0; i < n; i++) tmp[i] = (u08)buf[i];
	if (n == 1 && tmp[0] < 128) return chr_to_str(tmp[0]);
	return mkstr(tmp, n);
}

// Convert any value to a string, printing it when it is not already a string.
i64 any_to_str (i64 v) {
	if (!any_is_nan(v)) return dec_plain_str(v);
	i64 tag = any_to_tag(v, i64);
	if (tag == IS_STR) {
		if (any_is_chr(v)) {
			u08 one = chr_byte(v);
			if (one < 128) return chr_to_str(one);
			return mkstr(&one, 1);
		}
		return v;
	}
	if (tag == IS_NIL) return ts_intern(TS_NULL, "null");
	if (tag == IS_VAR) return any_to_val(v, i64) ? ts_intern(TS_TRUE, "true") : ts_intern(TS_FALSE, "false");
	if (tag == IS_FLT) return flt_plain_str(v);
	if (any_is_gen(v)) return ts_intern(TS_GEN, "generator");
	if (tag != IS_MEM && tag != IS_SUB) return ts_intern(TS_FUN, "function");
	sbuf b = {0};
	sb_value(&b, v);
	i64 r = mkstr(b.data, b.len);
	free(b.data);
	return r;
}

// characters of a string value; a character is copied into one
static s32 str_chars (i64 v, u08 *one, i64 *len) {
	if (any_is_chr(v)) {
		one[0] = chr_byte(v);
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
	u08 ca[4], cb[4];
	i64 an, bn;
	s32 am = str_chars(a, ca, &an), bm = str_chars(b, cb, &bn);
	i64 total = an + bn, size = am == ca ? 0 : heap_size(am);
	s32 mem = am;
	if (!size || ((p64)am)[-1] != an || total + 1 > size) {
		i64 cap = total * 2 + 1;
		if (cap < 16) cap = 16;
		p64 raw;
		p64 grown = boxed_str_new(cap, &raw);
		blk_kind_set(grown, KIND_STR);
		mem = (s32)raw;
		if (an) memcpy(mem, am, (size_t)an * 1);
		if (bn == 1) mem[an] = bm[0];
		else if (bn) memmove(mem + an, bm, (size_t)bn);
		mem[total] = 0;
		raw[-1] = total;
		len_to_set(grown, total);
		fun_to_set(grown, &fun_of_str);
		return str_to_any(grown);
	}
	if (bn == 1) mem[an] = bm[0];
	else if (bn) memmove(mem + an, bm, (size_t)bn);
	mem[total] = 0;
	((p64)mem)[-1] = total;
	p64 obj = new_to_get(4, sizeof(i64));
	blk_kind_set(obj, KIND_STR);
	len_to_set(obj, total);
	mem_to_set(obj, mem);
	fun_to_set(obj, &fun_of_str);
	return str_to_any(obj);
}

// Append b onto uniquely owned string a. When a is the newest string in its buffer, the bytes and the
// object length grow in place and the same object is returned. A buffer that cannot grow takes str_cat.
static i64 str_cat_owned (i64 a, i64 b) {
	u08 ca[4], cb[4];
	i64 an, bn;
	s32 am = str_chars(a, ca, &an), bm = str_chars(b, cb, &bn);
	i64 total = an + bn, size = am == ca ? 0 : heap_size(am);
	if (any_is_chr(a) || !size || ((p64)am)[-1] != an || total + 1 > size) return str_cat(a, b);
	s32 mem = am;
	if (bn == 1) mem[an] = bm[0];
	else if (bn) memmove(mem + an, bm, (size_t)bn);
	mem[total] = 0;
	((p64)mem)[-1] = total;
	p64 obj = any_to_val(a, p64);
	len_to_set(obj, total);
	return a;
}

// Append onto a uniquely owned string, otherwise add the two values.
i64 any_to_add_owned (i64 a, i64 b) {
	if (any_is_str(a) && any_is_str(b)) return str_cat_owned(a, b);
	return any_to_add(a, b);
}

// Concatenates two values as strings; two strings use the in-place join.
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
		u08 one = chr_byte(v);
		return any_to_val(mkstr(&one, 1), p64);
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
// Prototype of the header's truthiness test: null, false, and zero are falsy.
static i64 any_truthy (i64 v);

// Packs an i64 into DEC64, dropping low digits until the coefficient fits 56 bits.
i64 int_to_any_wide (i64 v) {
	i64 e = 0;
	while (v != (i64)((u64)v << 8) >> 8) {
		i64 r = v % 10;
		v = v / 10 + (r >= 5) - (r <= -5);
		e++;
	}
	return any_to_dec(v, e);
}

// Clamps a 128-bit integer into the i64 range.
static i64 int_saturate (__int128 c) {
	if (c > INT64_MAX) return INT64_MAX;
	if (c < INT64_MIN) return INT64_MIN;
	return (i64)c;
}

// Converts any value to i64: numbers truncate, floats truncate, strings parse, otherwise 0.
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

// Stores v at integer index i of container.
void idx_put_i (i64 container, i64 i, i64 v) {
	p64 slt;
	any_to_idx_i(i, container, &slt, &container);
	*slt = v;
}

// Throws "integer division by zero" and returns 0 if the throw is caught.
i64 int_div_zero (void) {
	ally_throw(mkcstr("integer division by zero"));
	return 0;
}

// Casts v to kind: 9 int, 3 number, 4 float, 5 string, 8 boolean, 6 array of that length.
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

// True when two string or character values have the same characters.
int str_eq (i64 a, i64 b) {
	if (!any_is_chr(a) && !any_is_chr(b)) {
		p64 x = any_to_val(a, p64), y = any_to_val(b, p64);
		i64 n = len_to_get(x, i64);
		if (n != len_to_get(y, i64)) return 0;
		s32 p = mem_to_get(x, s32), q = mem_to_get(y, s32);
		if (p == q) return 1;
		return n == 0 || memcmp(p, q, (size_t)n) == 0;
	}
	p64 x = str_obj(a), y = str_obj(b);
	i64 n = len_to_get(x, i64);
	if (n != len_to_get(y, i64)) return 0;
	return n == 0 || memcmp(mem_to_get(x, s32), mem_to_get(y, s32), n * 1) == 0;
}

// Orders two strings by code units: -1, 0, or 1; 0 when either is not a string.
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


// a regex static holds source spelling, flags, and compiled bytecode:
// [0] source chars, [1] source length, [2] flags chars, [3] flags length,
// [4] bytecode, [5] bytecode length, [6] capture count, [7] flag bits, [8] quantifier slots,
// [9] compile-time analysis metadata
// Static regex and object stores occupy one address span. Each store widens the span at
// startup so rex_data can accept those objects without scanning the heap. The linker may
// place the stores in any order, so the span is the min and max of the actual addresses.
static const u08 *ally_st_lo, *ally_st_hi;
void ally_static_touch (p64 store, i64 words) {
	const u08 *lo = (const u08 *)store, *hi = lo + words * (i64)sizeof(i64);
	if (!ally_st_lo || lo < ally_st_lo) ally_st_lo = lo;
	if (!ally_st_hi || hi > ally_st_hi) ally_st_hi = hi;
}
static int in_static_span (const void *p) {
	const u08 *q = p;
	return ally_st_lo && q >= ally_st_lo && q < ally_st_hi;
}

// Static regex objects keep the compiled pattern in obj[-1], the same header word heap
// regex objects use. Stack frames have no header, so a non-heap object is a regex only
// when it sits in the static-site span.
static p64 rex_data (i64 v) {
	if (!any_is_sub(v)) return NULL;
	p64 obj = any_to_val(v, p64);
	if (!in_static_span(obj) && !heap_size(obj)) return NULL;
	return (p64)obj[-1];
}

// object for a value; primitives are boxed in a one-slot object
p64 any_to_box (i64 v, i64 kind) {
	p64 mem;
	p64 obj = boxed_new((i64)sizeof(i64), &mem, 1);
	blk_kind_set(obj, KIND_ARR);
	mem[0] = v;
	len_to_set(obj, 1);
	fun_to_set(obj, kind == IS_STR ? (i64)&fun_of_str : (i64)&fun_of_num);
	return obj;
}

// operators: numbers


// Multiplies two values; floats use IEEE multiply, otherwise DEC64. Non-numbers yield nan.
i64 any_to_mul_wide (i64 a, i64 b) {
	if (any_is_flt(a) || any_is_flt(b)) {
		if ((any_is_flt(a) || !any_is_nan(a)) && (any_is_flt(b) || !any_is_nan(b)))
			return flt_to_any(any_to_f64(a) * any_to_f64(b));
		return IS_NIL;
	}
	if (any_is_nan(a) || any_is_nan(b)) return IS_NIL;
	return num_mul(a, b);
}

// Divides two values; floats use IEEE divide. Division by zero and non-numbers yield nan.
i64 any_to_div_wide (i64 a, i64 b) {
	if (any_is_flt(a) || any_is_flt(b)) {
		if ((any_is_flt(a) || !any_is_nan(a)) && (any_is_flt(b) || !any_is_nan(b)))
			return flt_to_any(any_to_f64(a) / any_to_f64(b));
		return IS_NIL;
	}
	if (any_is_nan(a) || any_is_nan(b)) return IS_NIL;
	return num_div(a, b);
}

// Remainder of two values; floats use fmod. A zero divisor and non-numbers yield nan.
i64 any_to_mod_wide (i64 a, i64 b) {
	if (any_is_flt(a) || any_is_flt(b)) {
		if ((any_is_flt(a) || !any_is_nan(a)) && (any_is_flt(b) || !any_is_nan(b)))
			return flt_to_any(fmod(any_to_f64(a), any_to_f64(b)));
		return IS_NIL;
	}
	if (any_is_nan(a) || any_is_nan(b)) return IS_NIL;
	return num_mod(a, b);
}

// a raised to b. Integer exponents multiply exactly; others go through wide decimal.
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
// Shift count from b, or -1 when it is outside 0..63.
static i64 shift_count (i64 b) {
	i64 s = dec_int(b);
	return (s < 0 || s > 63) ? -1 : s;
}

// Bitwise OR of the integer parts; nan when either operand is not a number.
i64 any_to_nor_wide (i64 a, i64 b) {
	if (any_is_nan(a) || any_is_nan(b)) return IS_NIL;
	return dec_pack(dec_int(a) | dec_int(b), 0);
}

// Bitwise XOR of the integer parts; nan when either operand is not a number.
i64 any_to_xor_wide (i64 a, i64 b) {
	if (any_is_nan(a) || any_is_nan(b)) return IS_NIL;
	return dec_pack(dec_int(a) ^ dec_int(b), 0);
}

// Bitwise AND of the integer parts; nan when either operand is not a number.
i64 any_to_and_wide (i64 a, i64 b) {
	if (any_is_nan(a) || any_is_nan(b)) return IS_NIL;
	return dec_pack(dec_int(a) & dec_int(b), 0);
}

// 32-bit left shift of a by b; nan when a is not a number or the count is invalid.
i64 any_to_sal_wide (i64 a, i64 b) {
	i64 s = shift_count(b);
	if (any_is_nan(a) || s < 0) return IS_NIL;
	return dec_pack((i64)(int32_t)((uint32_t)(int32_t)dec_int(a) << (s & 31)), 0);
}

// 32-bit arithmetic right shift of a by b; nan when a is not a number or the count is invalid.
i64 any_to_sar_wide (i64 a, i64 b) {
	i64 s = shift_count(b);
	if (any_is_nan(a) || s < 0) return IS_NIL;
	return dec_pack((i64)((int32_t)dec_int(a) >> (s & 31)), 0);
}

// 32-bit logical right shift of a by b; nan when a is not a number or the count is invalid.
i64 any_to_slr_wide (i64 a, i64 b) {
	i64 s = shift_count(b);
	if (any_is_nan(a) || s < 0) return IS_NIL;
	return dec_pack((i64)((uint32_t)(int32_t)dec_int(a) >> (s & 31)), 0);
}

// Bitwise NOT of the integer part of a; nan when a is not a number. b is unused.
i64 any_to_not_wide (i64 a, i64 b) {
	if (any_is_nan(a)) return IS_NIL;
	return dec_pack(~dec_int(a), 0);
}

// comparisons return booleans
// True when a and b are deeply equal, as a boolean value.
i64 any_to_cmq (i64 a, i64 b) { return var_to_any(val_deq(a, b)); }
// True when a and b are not deeply equal, as a boolean value.
i64 any_to_umq (i64 a, i64 b) { return var_to_any(!val_deq(a, b)); }

// sizeof, keyof, typeof
// size of an array, object, string or the parameter count of a function, nan for anything else
i64 any_to_len (i64 a, i64 b) {
	i64 tag = any_is_nan(b) ? any_to_tag(b, i64) : 0;
	if (tag != IS_FUN && tag != IS_MEM && tag != IS_SUB && tag != IS_STR) return IS_NIL;
	if (tag == IS_MEM && arr_is_raw(any_to_val(b, p64))) return any_to_dec(arr_raw_len(any_to_val(b, p64)), 0);
	return any_to_dec(len_to_get(any_to_plain(b), i64), 0);
}

// keyof: keys of an object, or indexes of an array; nan otherwise.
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

// typeof: a constant string naming the kind of a.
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
	return const_str(name);
}

// membership and classes
// Position of key among an object's entries, or -1 when absent.
static i64 obj_find (p64 obj, i64 key);
// True when a is in b: a substring, an array element, or an object key.
i64 any_to_has (i64 a, i64 b) {
	if (any_is_str(b)) {
		if (!any_is_str(a)) return var_to_any(0);
		p64 hay = str_obj(b), needle = str_obj(a);
		i64 nh = len_to_get(hay, i64), nn = len_to_get(needle, i64);
		s32 h = mem_to_get(hay, s32), n = mem_to_get(needle, s32);
		if (nn == 0) return var_to_any(1);
		if (nn > nh) return var_to_any(0);
		for (i64 i = 0; i + nn <= nh; ) {
			const u08 *hit = memchr(h + i, n[0], (size_t)(nh - nn - i + 1));
			if (!hit) break;
			i = hit - h;
			if (nn == 1 || memcmp(hit, n, (size_t)nn) == 0) return var_to_any(1);
			i++;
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

// The function word of v's object, used as a class identity.
static i64 class_of (i64 v) {
	return fun_to_get(any_to_obj(v, 0), i64);
}

// parent-class table for instanceof inheritance checks (one entry per subclass)
typedef struct { i64 sub, sup; } class_edge;
static class_edge *class_edges = 0;
static i64 class_edges_len = 0, class_edges_cap = 0;

// Records that class sub inherits from sup, replacing an earlier parent of sub.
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

// Parent of class cls, or 0 when none was recorded.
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
	blk_kind_set(nmem, KIND_VALS);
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
		u08 one[4];
		i64 n;
		s32 s = str_chars(key, one, &n);
		h = 1469598103934665603ULL;
		i64 i = 0;
		for (; i + 8 <= n; i += 8) {
			u64 word;
			memcpy(&word, s + i, 8);
			h ^= word;
			h *= 1099511628211ULL;
		}
		for (; i < n; i++) { h ^= s[i]; h *= 1099511628211ULL; }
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

// Builds or extends the hash index of object memory mem covering n entries.
static p64 obj_index (p64 mem, i64 n) {
	p64 idx = (p64)(mem[-1] & ~1LL), keys = sub_keys(mem);
	if (!idx || idx[0] > n || idx[1] + 1 < n * 2) {
		i64 slots = 16;
		while (slots < n * 4) slots *= 2;
		idx = new_to_get(3 + OBJ_ZEROS + slots, sizeof(i64));
		blk_kind_set(idx, KIND_IDX);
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

// key equality, with strings handled directly so the compiler does not prepare numeric conversions
// before scanning string keys
static __attribute__((noinline)) int key_eq_slow (i64 a, i64 b) { return val_eq(a, b); }
// True when two keys are equal; strings compare by content.
static inline int key_eq (i64 a, i64 b) {
	if (a == b) return 1;
	if (any_is_str(a) && any_is_str(b)) {
		if (!any_is_chr(a) && !any_is_chr(b)) {
			p64 x = any_to_val(a, p64), y = any_to_val(b, p64);
			i64 n = len_to_get(x, i64);
			if (n != len_to_get(y, i64)) return 0;
			s32 p = mem_to_get(x, s32), q = mem_to_get(y, s32);
			for (i64 i = 0; i < n; i++) if (p[i] != q[i]) return 0;
			return 1;
		}
		return str_eq(a, b);
	}
	if (any_is_str(a) || any_is_str(b)) return 0;
	return key_eq_slow(a, b);
}

// position of key among an object's entries, -1 when absent
static i64 obj_find (p64 obj, i64 key) {
	i64 n = len_to_get(obj, i64);
	p64 mem = mem_to_get(obj, p64), keys = sub_keys(mem);
	p64 idx = n >= OBJ_INDEXED && heap_size(mem) ? obj_index(mem, n) : 0;
	if (!idx || idx[2] < 0) {
		for (i64 i = 0; i < n; i++) if (key_eq(key, key_raw(keys[i]))) return i;
		return -1;
	}
	i64 found = -1;
	u64 full = key_hash(key);
	i64 tag = obj_tag(full);
	for (u64 h = full & (u64)idx[1]; idx[3 + OBJ_ZEROS + h]; h = (h + 1) & (u64)idx[1]) {
		i64 slot = idx[3 + OBJ_ZEROS + h], pos = (slot & OBJ_POS) - 1;
		if ((slot & ~OBJ_POS) == tag && key_eq(key, key_raw(keys[pos]))) { found = pos; break; }
	}
	for (i64 z = 0; z < idx[2]; z++) {
		i64 pos = idx[3 + z];
		if ((found < 0 || pos < found) && key_eq(key, key_raw(keys[pos]))) found = pos;
	}
	return found;
}

// reserve room for at least cap entries, keeping the positions of existing entries
static void obj_reserve (p64 obj, i64 cap) {
	if (cap <= sub_cap(obj)) return;
	i64 n = len_to_get(obj, i64);
	p64 mem = mem_to_get(obj, p64);
	p64 grown = new_to_get(cap * 2, sizeof(i64)), keys = sub_keys(mem), gkeys = sub_keys(grown);
	blk_kind_set(grown, KIND_VALS);
	for (i64 i = 0; i < n; i++) {
		grown[i] = mem[i];
		gkeys[i] = keys[i];
	}
	if (mem) grown[-1] = sub_closed(mem);
	mem_to_set(obj, grown);
}

// append a key already known to be absent
static inline i64 obj_append (p64 obj, i64 key, i64 val) {
	i64 n = len_to_get(obj, i64);
	sub_reshape(obj);
	if (n + 1 > sub_cap(obj)) {
		i64 cap = (n + 1) * 2;
		if (cap < 4) cap = 4;
		obj_reserve(obj, cap);
	}
	p64 mem = mem_to_get(obj, p64);
	mem[n] = val;
	sub_keys(mem)[n] = key;
	len_to_set(obj, n + 1);
	return n + 1;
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
	return obj_append(obj, key, val);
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
	i64 at = hint >= 0 && hint < len_to_get(obj, i64) && key_eq(key, sub_key(mem, hint)) ? hint : obj_find(obj, key);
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
		i64 len = obj_append(obj, key, IS_NIL);
		p64 grown = mem_to_get(obj, p64);
		*pos = len - 1;
		*slot = &grown[len - 1];
		return IS_NIL;
	}
	*pos = -1;
	*slot = &dummy_slot;
	return IS_NIL;
}

// Interned "then" key used by thenable lookup and by the shape flag.
static i64 then_key (void);

// interned shapes: a heap block of [count, keys...], found by the hash of its keys
static p64 *shapes;
static i64 shape_mask = -1, shape_count;

// Hash of n keys, used to intern object shapes.
static u64 shape_hash (p64 keys, i64 n) {
	u64 h = (u64)n * 0x9E3779B97F4A7C15ULL;
	for (i64 i = 0; i < n; i++) h = (h ^ (u64)keys[i]) * 0x100000001B3ULL;
	return h ^ (h >> 29);
}

// Inserts shape into the intern table.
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
	blk_kind_set(shape, KIND_SHAPE);
	shape[0] = n;
	/* shape[-1] is 1 when this shape has a then key, so await can skip the lookup. */
	shape[-1] = 0;
	i64 then = then_key();
	for (i64 i = 0; i < n; i++) {
		shape[i + 1] = keys[i];
		if (val_eq(then, key_raw(keys[i]))) shape[-1] = 1;
	}
	shape_insert(shape);
	shape_count++;
	return obj[0] = (i64)shape | 1;
}

pcache_e pcache[1 << PCACHE_BITS];

// Looks up key on shape, stores the result in the property cache, and returns the packed position.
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

// fast_link when v is an object with a shape; otherwise nan.
i64 fast_link_wide (i64 v, i64 key) {
	if (!any_is_sub(v) || !sub_shape(any_to_val(v, p64))) return IS_NIL;
	return fast_link(v, key);
}

// fast_link, and when the field is not a raw f64 records shape and position in site.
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
static heap_chunk_t *gc_hint, *gc_seen_chunk;
static p08 gc_lo, gc_hi;
static p64 gc_seen;
static u64 gc_seen_end;
static p64 *gc_stack;
static i64 gc_sp, gc_cap, gc_live;
// Set while a minor collection scans an old block. If that block still points at a young
// block, its pages stay remembered so a later minor collection does not free the child.
static int gc_scan_old, gc_old_young;

// the block p points into, or 0, with its chunk in *in
static p64 gc_block (u64 p, heap_chunk_t **in) {
	if (gc_seen && p >= (u64)gc_seen && p <= gc_seen_end) {
		*in = gc_seen_chunk;
		return gc_seen;
	}
	if (p < (u64)gc_lo || p >= (u64)gc_hi) return 0;
	heap_chunk_t *c = 0;
	if (gc_hint && p >= (u64)gc_hint->start && p < (u64)gc_hint->end) c = gc_hint;
	else for (i64 lo = 0, hi = heap_count - 1; lo <= hi;) {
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
	gc_hint = c;
	p64 b;
	if (c->large) {
		if (p == (u64)c->start) p += 16;
		b = (p64)(c->start + 16);
	} else {
		if (p >= (u64)c->fresh) return 0;
		/* The allocator hands out the header, and an optimizing build may keep that
		   address rather than the payload. The starts bit is on the payload, 16 bytes later. */
		if (!(p & 15) && p + 16 < (u64)c->fresh) {
			u64 payload = p + 16;
			u64 pi = (payload - (u64)c->start) >> 4;
			u64 self = (p - (u64)c->start) >> 4;
			if (!(c->starts[self >> 6] & (1ULL << (self & 63))) && (c->starts[pi >> 6] & (1ULL << (pi & 63)))) p = payload;
		}
		u64 i = (p - (u64)c->start) >> 4;
		/* Most heap references name the block payload, so a set starts bit ends the lookup. */
		if (!(p & 15) && (c->starts[i >> 6] & (1ULL << (i & 63)))) {
			b = (p64)p;
		} else {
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
	}
	i64 h = b[-2];
	if ((h & GC_FREE) || p < (u64)b || p > (u64)b + (u64)(h & GC_SIZE_MASK)) return 0;
	gc_seen = b;
	gc_seen_end = (u64)b + (u64)(h & GC_SIZE_MASK);
	gc_seen_chunk = c;
	*in = c;
	return b;
}

// marks the block p points into, if any, and queues it to be traced. A minor collection leaves old
// blocks unmarked: they stay live until the next major collection, and their pages are scanned only
// when a write may have stored a young pointer in them
static void gc_push (u64 p) {
	heap_chunk_t *c;
	p64 b;
	if (gc_seen && p >= (u64)gc_seen && p <= gc_seen_end) {
		b = gc_seen;
		c = gc_seen_chunk;
	} else {
		b = gc_block(p, &c);
		if (!b) return;
	}
	if (gc_scan_old && gc_minor) {
		int old = c->large ? (b[-2] & GC_OLD) != 0 : gc_is_old(c, b);
		if (!old) gc_old_young = 1;
	}
	if (c->large) {
		if (b[-2] & GC_MARK) return;
		if (gc_minor && (b[-2] & GC_OLD)) return;
		b[-2] |= GC_MARK;
	} else {
		u64 i = heap_bit(c, b), m = 1ULL << (i & 63);
		if (gc_minor && (c->olds[i >> 6] & m)) return;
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
	if ((w & 0xFF) == 0x80) {
		/* A raw pointer can end in 0x80, so the word is still tried as an address.
		   Nil and booleans carry no heap payload. Other nan tags do. */
		if (gc_in(w)) gc_push((u64)w);
		i64 tag = w & 0xFFF;
		if (tag != IS_NIL && tag != IS_VAR) {
			i64 p = w >> 12;
			if (gc_in(p)) gc_push((u64)p);
		}
		return;
	}
	if (!(w & 3)) {
		if (gc_in(w)) gc_push((u64)w);
	} else if ((w & 3) == 1) {
		i64 p = w & ~1LL;
		if (gc_in(p)) gc_push((u64)p);
	}
}

// Marks every aligned word in lo..hi that looks like a heap pointer.
static __attribute__((noinline)) void gc_scan (const void *lo, const void *hi) {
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
// Marks the used part of the register stack, stopping after a long run of zeros.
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

// Scans the C stacks of the running fiber, the main stack, and every live fiber.
static void fiber_scan_stacks (void);

// Scans C stacks through fiber_scan_stacks; kept out of line from the collector.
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

// traces one heap block by its kind tag. Roots stay conservative; an untagged block is still scanned word by word.
static void gc_trace (p64 b) {
	i64 n = blk_size(b) / 8, kind = blk_kind(b), i;
	switch (kind) {
	case KIND_CHARS:
	case KIND_RAWF:
	case KIND_RAWI:
	case KIND_IDX:
	case KIND_FLTBOX:
		return;
	case KIND_SHAPE:
		for (i = 1; i < n; i++) gc_mark(b[i]);
		return;
	case KIND_STR:
	case KIND_RARR:
		gc_mark(b[-1] & ~1LL);
		for (i = 0; i < n && i < 4; i++) gc_mark(b[i]);
		return;
	case KIND_ARR:
	case KIND_SUB:
	case KIND_FUN:
		gc_mark(b[-1] & ~1LL);
		/* Inline slots live in this block, which is already marked. */
		if (kind != KIND_FUN && n >= 6 && (p64)b[1] == b + 6) {
			gc_mark(b[0]);
			gc_mark(b[2]);
			gc_mark(b[3]);
			gc_mark(b[5] & ~1LL);
			for (i = 6; i < n; i++) gc_mark(b[i]);
		} else {
			for (i = 0; i < n && i < 4; i++) gc_mark(b[i]);
			if (kind == KIND_FUN && n > 4) {
				for (i = 4; i < n; i++) gc_mark(b[i]);
			}
		}
		return;
	case KIND_VALS:
		gc_mark(b[-1] & ~1LL);
		for (i = 0; i < n; i++) gc_mark(b[i]);
		return;
	default:
		gc_mark(b[-1] & ~1LL);
		for (i = 0; i < n; i++) gc_mark(b[i]);
		return;
	}
}

// traces the blocks marked so far
static __attribute__((noinline)) void gc_drain (void) {
	while (gc_sp) gc_trace(gc_stack[--gc_sp]);
}

// qsort compare: chunks by start address.
static int gc_by_start (const void *a, const void *b) {
	p08 x = (*(heap_chunk_t *const *)a)->start, y = (*(heap_chunk_t *const *)b)->start;
	return x < y ? -1 : x > y;
}

// Records a free span of at least 64 bytes for the next allocation.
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
	u64 from = heap_bit(c, at + 16), to = heap_bit(c, end);
	// tally is zero unless a young block survived a collection, which also sets its ages bit
	int aged = c->ages && heap_bits_any(c->ages, from, to);
	heap_bits_clear(c->starts, from, to);
	if (c->olds) heap_bits_clear(c->olds, from, to);
	if (c->ages) heap_bits_clear(c->ages, from, to);
	if (aged && c->tally && end > at + 16) memset(c->tally + from, 0, (size_t)(to - from));
	heap_free_run(c, at, end);
	gc_add_span(at, end, chunk);
}

// True when the block at payload b is old.
static int gc_is_old (heap_chunk_t *c, p64 b) {
	if (c->large) return (b[-2] & GC_OLD) != 0;
	u64 i = heap_bit(c, b);
	return (c->olds[i >> 6] & (1ULL << (i & 63))) != 0;
}

// How many collections this young block has survived.
static int gc_aged (heap_chunk_t *c, p64 b) {
	if (c->large) return c->aged;
	return c->tally[heap_bit(c, b)];
}

// Records one more survival of a young block.
static void gc_age (heap_chunk_t *c, p64 b) {
	if (c->large) {
		if (c->aged < 255) c->aged++;
	} else {
		u64 i = heap_bit(c, b);
		if (c->tally[i] < 255) c->tally[i]++;
		c->ages[i >> 6] |= 1ULL << (i & 63);
	}
}

// Promotes a surviving young block to old.
static void gc_promote (heap_chunk_t *c, p64 b) {
	if (c->large) {
		b[-2] |= GC_OLD;
		c->aged = 0;
	}
	else {
		u64 i = heap_bit(c, b);
		c->olds[i >> 6] |= 1ULL << (i & 63);
		c->ages[i >> 6] &= ~(1ULL << (i & 63));
		c->tally[i] = 0;
	}
}

// Pages of a block promoted while it may still point at young blocks. The next minor collection
// scans them even if nothing wrote the page after the promotion.
static void gc_stick (heap_chunk_t *c, p08 lo, p08 hi) {
	i64 words = (c->pages + 63) / 64;
	if (!c->sticky) {
		c->sticky = calloc((size_t)words, sizeof(u64));
		if (!c->sticky) ally_fail("out of memory");
	}
	if (hi <= lo) return;
	i64 a = (i64)(lo - c->start) >> gc_pshift, b = (i64)(hi - 1 - c->start) >> gc_pshift;
	if (a < 0) a = 0;
	if (b >= c->pages) b = c->pages - 1;
	for (; a <= b; a++) c->sticky[a >> 6] |= 1ULL << (a & 63);
}

// Ages a young survivor, or promotes it once it has survived GC_TENURE collections. Promotion
// records the block's pages so a later minor collection still sees pointers stored before the
// block became old.
static int gc_tenure (heap_chunk_t *c, p64 b) {
	if (gc_is_old(c, b)) return 0;
	if (!gc_stress && gc_aged(c, b) + 1 < GC_TENURE) {
		gc_age(c, b);
		return 1;
	}
	gc_promote(c, b);
	p08 lo = (p08)b - 16, hi = (p08)b + blk_size(b);
	gc_stick(c, lo, hi);
	return 0;
}

// Remembers the free spans sweep just recorded for this chunk, so the next minor collection can
// reuse them without walking the chunk.
static void gc_save_holes (heap_chunk_t *c, i64 from) {
	i64 n = span_count - from;
	if (n > c->holes_cap) {
		c->holes_cap = n;
		c->holes = realloc(c->holes, (size_t)n * sizeof *c->holes);
		if (!c->holes) ally_fail("out of memory");
	}
	for (i64 i = 0; i < n; i++) c->holes[i] = (heap_hole){spans[from + i].start, spans[from + i].end};
	c->holes_n = n;
}

// Frees unmarked blocks, drops empty large chunks, and rebuilds the free-span list. A minor collection
// keeps every old block and only reclaims young ones; survivors of either collection become old.
static __attribute__((noinline)) void gc_sweep (void) {
	gc_live = 0;
	span_count = span_next = 0;
	i64 kept = 0;
	for (i64 i = 0; i < heap_count; i++) {
		heap_chunk_t c = heap_chunks[i];
		i64 span_mark = span_count;
		if (c.ro) {
			mprotect(c.start, (size_t)(c.end - c.start), PROT_READ | PROT_WRITE);
			c.ro = 0;
		}
		if (c.large) {
			p64 b = (p64)(c.start + 16);
			int marked = (b[-2] & GC_MARK) != 0;
			int live = marked || (gc_minor && (b[-2] & GC_OLD));
			if (!live) {
				heap_drop(&c);
				continue;
			}
			b[-2] &= ~GC_MARK;
			c.young = gc_tenure(&c, b);
			c.old = (b[-2] & GC_OLD) != 0;
			gc_held_reset(&c);
			gc_held_mark(&c, c.start, c.end, c.old ? 2 : 1);
			c.live = c.end - c.start;
			gc_live += c.live;
			heap_chunks[kept++] = c;
			continue;
		}
		/* An old chunk that received no allocation and holds no young survivors has no young
		   garbage. Keep its blocks and reuse the free spans recorded by the last sweep. */
		if (gc_minor && c.old && !c.young) {
			if (c.holes_n >= 0) {
				for (i64 h = 0; h < c.holes_n; h++) gc_add_span(c.holes[h].start, c.holes[h].end, kept);
			} else {
				u64 words = (u64)(c.fresh - c.start + 1023) >> 10;
				for (u64 w = 0; w < words; w++) {
					for (u64 bits = c.starts[w]; bits; bits &= bits - 1) {
						p64 b = (p64)(c.start + (w * 64 + (u64)__builtin_ctzll(bits)) * 16);
						if (!(b[-2] & GC_FREE)) continue;
						gc_add_span((p08)b - 16, (p08)b + blk_size(b), kept);
					}
				}
			}
			gc_live += c.live;
			heap_chunks[kept++] = c;
			continue;
		}
		/* live blocks in address order: marked blocks, and on a minor collection old blocks even
		   when they were not marked. A young survivor stays young for one collection, then becomes
		   old. Old blocks that a major collection did not mark are freed. */
		p08 prev = c.start;
		int any_old = 0, any_young = 0;
		i64 live = 0;
		u64 words = (u64)(c.fresh - c.start + 1023) >> 10;
		i64 span_from = span_count;
		gc_held_reset(&c);
		for (u64 w = 0; w < words; w++) {
			u64 bits = gc_minor ? (c.marks[w] | c.olds[w]) : c.marks[w];
			for (; bits; bits &= bits - 1) {
				u64 bi = w * 64 + (u64)__builtin_ctzll(bits);
				p64 b = (p64)(c.start + bi * 16);
				if (b[-2] & GC_FREE) continue;
				int marked = (c.marks[w] & (1ULL << (bi & 63))) != 0;
				int old = (c.olds[w] & (1ULL << (bi & 63))) != 0;
				if (!marked && !(gc_minor && old)) continue;
				if ((p08)b - 16 > prev) gc_free(&c, prev, (p08)b - 16, kept);
				prev = (p08)b + blk_size(b);
				live += prev - ((p08)b - 16);
				/* The old bit was read above, so tenure does not look it up again.
				   Stress still promotes on the first survival. */
				if (old) {
					any_old = 1;
				} else if (!gc_stress && c.tally[bi] + 1 < GC_TENURE) {
					if (c.tally[bi] < 255) c.tally[bi]++;
					c.ages[bi >> 6] |= 1ULL << (bi & 63);
					any_young = 1;
				} else {
					c.olds[bi >> 6] |= 1ULL << (bi & 63);
					c.ages[bi >> 6] &= ~(1ULL << (bi & 63));
					c.tally[bi] = 0;
					gc_stick(&c, (p08)b - 16, prev);
					any_old = 1;
					old = 1;
				}
				{
					p08 lo = (p08)b - 16;
					i64 pa = (i64)(lo - c.start) >> gc_pshift, pb = (i64)(prev - 1 - c.start) >> gc_pshift;
					u08 flag = old ? 2 : 1;
					if (pa < 0) pa = 0;
					if (pb >= c.pages) pb = c.pages - 1;
					if (pa == pb) c.held[pa] |= flag;
					else for (; pa <= pb; pa++) c.held[pa] |= flag;
				}
			}
		}
		if (prev < c.end) gc_free(&c, prev, c.end, kept);
		c.old = any_old;
		c.young = any_young;
		c.aged = 0;
		c.live = live;
		gc_save_holes(&c, span_from);
		gc_live += live;
		heap_chunks[kept++] = c;
	}
	heap_count = kept;
	gc_restrict_spans();
}

// Drops free spans that share a page with an old block. Young allocation then stays off old pages,
// so those pages can be protected and a minor collection does not rescan the old objects on them.
static void gc_restrict_spans (void) {
	i64 orig = span_count, kept = 0;
	heap_span *src = malloc((size_t)(orig ? orig : 1) * sizeof *src);
	if (!src) ally_fail("out of memory");
	memcpy(src, spans, (size_t)orig * sizeof *src);
	span_count = 0;
	u08 **masks = calloc((size_t)(heap_count ? heap_count : 1), sizeof *masks);
	if (!masks) ally_fail("out of memory");
	for (i64 s = 0; s < orig; s++) {
		heap_span sp = src[s];
		heap_chunk_t *c = &heap_chunks[sp.chunk];
		if (!c->old || c->large) {
			span_count = kept;
			gc_add_span(sp.start, sp.end, sp.chunk);
			kept = span_count;
			continue;
		}
		u08 *oldp = masks[sp.chunk];
		if (!oldp) {
			if (c->held) oldp = c->held;
			else {
				oldp = calloc((size_t)c->pages, 1);
				if (!oldp) ally_fail("out of memory");
				u64 words = (u64)(c->fresh - c->start + 1023) >> 10;
				for (u64 w = 0; w < words; w++) {
					for (u64 bits = c->olds[w]; bits; bits &= bits - 1) {
						p64 b = (p64)(c->start + (w * 64 + (u64)__builtin_ctzll(bits)) * 16);
						if (b[-2] & GC_FREE) continue;
						gc_pages_mark(oldp, c->pages, c->start, (p08)b - 16, (p08)b + blk_size(b));
					}
				}
				masks[sp.chunk] = oldp;
			}
		}
		p08 at = sp.start;
		while (at < sp.end) {
			i64 page = (i64)(at - c->start) >> gc_pshift;
			p08 page_end = c->start + (page + 1) * gc_pagesz;
			if (page_end > sp.end) page_end = sp.end;
			if (!(page >= 0 && page < c->pages && !(c->held ? (oldp[page] & 2) : oldp[page]))) {
				at = page_end;
				continue;
			}
			p08 run = at;
			at = page_end;
			while (at < sp.end) {
				i64 next = (i64)(at - c->start) >> gc_pshift;
				if (next < 0 || next >= c->pages || (c->held ? (oldp[next] & 2) : oldp[next])) break;
				at += gc_pagesz;
				if (at > sp.end) at = sp.end;
			}
			span_count = kept;
			gc_add_span(run, at, sp.chunk);
			kept = span_count;
		}
	}
	span_count = kept;
	for (i64 i = 0; i < heap_count; i++) if (masks[i] && masks[i] != heap_chunks[i].held) free(masks[i]);
	free(masks);
	free(src);
}

// Monotonic time in milliseconds, for GC debug timings.
static double gc_now (void) {
	struct timespec t;
	clock_gettime(CLOCK_MONOTONIC, &t);
	return (double)t.tv_sec * 1e3 + (double)t.tv_nsec / 1e6;
}

// Makes every heap page writable so collection and sweeping can touch headers.
static __attribute__((noinline)) void gc_unprotect_all (void) {
	for (i64 i = 0; i < heap_count; i++) {
		heap_chunk_t *c = &heap_chunks[i];
		if (!c->ro) continue;
		mprotect(c->start, (size_t)(c->end - c->start), PROT_READ | PROT_WRITE);
		c->ro = 0;
	}
}

// Marks pages overlapping lo..hi.
static void gc_pages_mark (u08 *mix, i64 pages, p08 start, p08 lo, p08 hi) {
	if (hi <= lo) return;
	i64 a = (i64)(lo - start) >> gc_pshift, b = (i64)(hi - 1 - start) >> gc_pshift;
	if (a < 0) a = 0;
	if (b >= pages) b = pages - 1;
	for (; a <= b; a++) mix[a] = 1;
}

// Protects pages that hold only old live blocks. Pages with young blocks stay writable so the bump
// allocator can reuse them; the next minor collection scans those pages for young pointers.
static __attribute__((noinline)) void gc_protect_old (void) {
	if (gc_stress) return;
	for (i64 i = 0; i < heap_count; i++) {
		heap_chunk_t *c = &heap_chunks[i];
		c->ro = 0;
		if (!c->old) continue;
		i64 words = (c->pages + 63) / 64;
		if (!c->dirty) {
			c->dirty = calloc((size_t)words, sizeof(u64));
			if (!c->dirty) ally_fail("out of memory");
		} else memset(c->dirty, 0, (size_t)words * sizeof(u64));
		c->remembered = 0;
		if (!c->large) {
			size_t seen_words = (size_t)((c->end - c->start) >> 10);
			if (!c->seen) {
				c->seen = calloc(seen_words, sizeof(u64));
				if (!c->seen) ally_fail("out of memory");
			} else memset(c->seen, 0, seen_words * sizeof(u64));
		}
		if (c->large) {
			int sticky = 0;
			if (c->sticky) for (i64 p = 0; p < words; p++) if (c->sticky[p]) sticky = 1;
			if (sticky) {
				memset(c->dirty, 0xff, (size_t)words * sizeof(u64));
				memset(c->sticky, 0, (size_t)words * sizeof(u64));
				c->remembered = 1;
			} else if (mprotect(c->start, (size_t)(c->end - c->start), PROT_READ) == 0) c->ro = 1;
			continue;
		}
		u08 *mix = calloc((size_t)c->pages, 1);
		if (!mix) ally_fail("out of memory");
		if (c->young) {
			if (c->held) {
				for (i64 p = 0; p < c->pages; p++) if (c->held[p] & 1) mix[p] = 1;
			} else {
				u64 nwords = (u64)(c->fresh - c->start + 1023) >> 10;
				for (u64 w = 0; w < nwords; w++) {
					for (u64 bits = c->starts[w]; bits; bits &= bits - 1) {
						p64 b = (p64)(c->start + (w * 64 + (u64)__builtin_ctzll(bits)) * 16);
						p08 lo = (p08)b - 16, hi = (p08)b + blk_size(b);
						if (!(b[-2] & GC_FREE) && !gc_is_old(c, b)) gc_pages_mark(mix, c->pages, c->start, lo, hi);
					}
				}
			}
		}
		if (c->fresh < c->end) gc_pages_mark(mix, c->pages, c->start, c->fresh, c->end);
		for (i64 s = 0; s < span_count; s++) if (spans[s].chunk == i)
			gc_pages_mark(mix, c->pages, c->start, spans[s].start, spans[s].end);
		i64 run = -1;
		for (i64 p = 0; p <= c->pages; p++) {
			int hold = p < c->pages && (mix[p] || (c->sticky && (c->sticky[p >> 6] & (1ULL << (p & 63)))));
			if (hold) {
				c->dirty[p >> 6] |= 1ULL << (p & 63);
				if (run >= 0) {
					if (mprotect(c->start + run * gc_pagesz, (size_t)((p - run) * gc_pagesz), PROT_READ) == 0) c->ro = 1;
					run = -1;
				}
			} else if (p < c->pages && run < 0) run = p;
			else if (p == c->pages && run >= 0) {
				if (mprotect(c->start + run * gc_pagesz, (size_t)((p - run) * gc_pagesz), PROT_READ) == 0) c->ro = 1;
			}
		}
		if (c->sticky) memset(c->sticky, 0, (size_t)words * sizeof(u64));
		free(mix);
		/* Writable pages with no old block need no remembered scan. Span pages are often dirty
		   and hold only free space, so the old-page map keeps this walk off those pages. */
		for (i64 p = 0; p < c->pages; p++)
			if ((c->dirty[p >> 6] & (1ULL << (p & 63))) && (!c->held || (c->held[p] & 2)))
				gc_remember_page(c, p);
	}
}

// Nearest block payload at or before slot, or 0. Uses the starts bitmap only: the summary is rebuilt
// at collection, and a fault can arrive while the mutator is running.
static p64 gc_payload_before (heap_chunk_t *c, u64 slot) {
	i64 w = (i64)(slot >> 6);
	u64 n = slot & 63, bits;
	if (!c->starts || w >= (i64)((c->end - c->start) >> 10)) return 0;
	bits = c->starts[w] & (n == 63 ? ~0ULL : (1ULL << (n + 1)) - 1);
	while (!bits) {
		if (w == 0) return 0;
		bits = c->starts[--w];
	}
	return (p64)(c->start + ((u64)w * 64 + 63 - (u64)__builtin_clzll(bits)) * 16);
}

// Records old block b when a minor collection will have to scan it.
static void gc_remember_old (heap_chunk_t *c, p64 b) {
	u64 i;
	if (!b || !c->seen || !c->olds || (b[-2] & GC_FREE)) return;
	i = heap_bit(c, b);
	if (c->olds[i >> 6] & (1ULL << (i & 63))) c->seen[i >> 6] |= 1ULL << (i & 63);
}

// Records every old block that overlaps this page. Later stores to the page do not fault, so the
// first fault, and every page left writable, has to note all of those blocks.
static void gc_remember_page (heap_chunk_t *c, i64 page) {
	p08 page_lo, page_hi, limit;
	u64 first, slot;
	p64 prev;
	if (page < 0 || page >= c->pages) return;
	if (c->large) {
		c->remembered = 1;
		return;
	}
	if (!c->seen || !c->starts || !c->olds) return;
	page_lo = c->start + ((i64)page << gc_pshift);
	page_hi = page_lo + gc_pagesz;
	if (page_lo >= c->fresh) return;
	if (page_hi > c->end) page_hi = c->end;
	first = (u64)(page_lo - c->start) >> 4;
	prev = gc_payload_before(c, first);
	if (prev && heap_bit(c, prev) < first && page_lo < (p08)prev + blk_size(prev)) gc_remember_old(c, prev);
	/* A block whose payload starts at page_hi still has its header on this page. */
	limit = page_hi + 16;
	if (limit > c->fresh) limit = c->fresh;
	for (slot = first; c->start + (slot << 4) < limit; slot++) {
		if (c->starts[slot >> 6] & (1ULL << (slot & 63))) {
			p64 b = (p64)(c->start + (slot << 4));
			if ((p08)b - 16 < page_hi && (p08)b + blk_size(b) > page_lo) gc_remember_old(c, b);
		}
	}
}

// Write-barrier fault: a store into an old chunk dirties that page, records the old blocks on it,
// and makes the page writable again.
static void gc_fault (int sig, siginfo_t *info, void *ctx) {
	(void)ctx;
	u64 addr = (u64)info->si_addr;
	for (i64 i = 0; i < heap_count; i++) {
		heap_chunk_t *c = &heap_chunks[i];
		if (addr < (u64)c->start || addr >= (u64)c->end) continue;
		i64 page = (i64)((addr - (u64)c->start) >> gc_pshift);
		if (c->dirty) c->dirty[page >> 6] |= 1ULL << (page & 63);
		gc_remember_page(c, page);
		mprotect(c->start + page * gc_pagesz, (size_t)gc_pagesz, PROT_READ | PROT_WRITE);
		return;
	}
	signal(sig, SIG_DFL);
	raise(sig);
}

// Installs the write-barrier handler once.
static void gc_barrier_init (void) {
	if (gc_barrier) return;
	gc_barrier = 1;
	if (!gc_pagesz) {
		gc_pagesz = sysconf(_SC_PAGESIZE);
		while ((1LL << gc_pshift) < gc_pagesz) gc_pshift++;
	}
	struct sigaction sa;
	memset(&sa, 0, sizeof sa);
	sa.sa_sigaction = gc_fault;
	sa.sa_flags = SA_SIGINFO;
	sigemptyset(&sa.sa_mask);
	sigaction(SIGBUS, &sa, 0);
	sigaction(SIGSEGV, &sa, 0);
}

// Traces one old block. Minor collection cannot queue old blocks, so their fields are scanned here.
static void gc_scan_block (heap_chunk_t *c, p64 b) {
	gc_scan_old = 1;
	gc_old_young = 0;
	gc_trace(b);
	gc_scan_old = 0;
	if (gc_old_young) gc_stick(c, (p08)b - 16, (p08)b + blk_size(b));
}

// Scans old blocks recorded since the last protection: blocks on pages that faulted, and blocks on
// pages left writable because they are mixed or were just promoted. Young blocks stay out of this
// scan. Leftover words in them look like pointers, and a live young block is reached from the roots
// or from an old block.
static __attribute__((noinline)) void gc_scan_dirty (void) {
	for (i64 i = 0; i < heap_count; i++) {
		heap_chunk_t *c = &heap_chunks[i];
		if (!c->old) continue;
		if (c->large) {
			p64 b = (p64)(c->start + 16);
			if (c->remembered && (b[-2] & GC_OLD)) gc_scan_block(c, b);
			continue;
		}
		if (!c->seen) continue;
		u64 words = (u64)(c->fresh - c->start + 1023) >> 10;
		for (u64 w = 0; w < words; w++) {
			for (u64 bits = c->seen[w]; bits; bits &= bits - 1) {
				u64 bi = w * 64 + (u64)__builtin_ctzll(bits);
				p64 b = (p64)(c->start + bi * 16);
				if (b[-2] & GC_FREE) continue;
				gc_scan_block(c, b);
			}
		}
	}
}

// Collects: mark from stacks, static data, and runtime roots, then sweep and set the next threshold.
// Most collections are minor: they trace young blocks and pages of old chunks that were written, and
// leave the rest of the old heap alone. A major collection traces the whole heap.
// Helpers stay out of line so they are not compiled inside this setjmp frame.
static void gc_collect (void) {
	jmp_buf regs;
	__builtin_unwind_init();
	if (setjmp(regs)) return;
	static int debug = -1;
	if (debug < 0) debug = getenv("ALLY_GC_DEBUG") != NULL;
	double t0 = debug ? gc_now() : 0, t1 = 0, t2 = 0, t3 = 0;
	gc_since_major += gc_granted;
	gc_minor = !gc_stress && !gc_force_major && gc_since_major < gc_major_threshold;
	heap_leave_span();
	gc_unprotect_all();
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
		u64 sums = (words + 63) / 64;
		for (u64 s = 0; s < sums; s++) {
			u64 acc = 0, base = s << 6, lim = base + 64;
			if (lim > words) lim = words;
			for (u64 w = base; w < lim; w++) acc |= (u64)(c->starts[w] != 0) << (w - base);
			c->summary[s] = acc;
		}
		memset(c->marks, 0, (size_t)words * sizeof(u64));
	}
	qsort(gc_sorted, (size_t)heap_count, sizeof *gc_sorted, gc_by_start);
	gc_hint = 0;
	gc_seen = 0;
	memset(pcache, 0, sizeof pcache);
	if (debug) t1 = gc_now();
	gc_scan_stack();
	gc_scan_data();
	if (ars_end) gc_scan_rs();
	if (shapes) gc_scan(shapes, shapes + shape_mask + 1);
	if (const_strings) gc_scan(const_strings, const_strings + const_strings_cap);
	gc_scan(ts_text, ts_text + 8);
	gc_scan(ts_ascii, ts_ascii + 128);
	if (class_edges) gc_scan(class_edges, class_edges + class_edges_len);
	promise_scan();
	fiber_scan();
	double td0 = debug ? gc_now() : 0, tdirty = 0;
	if (gc_minor) gc_scan_dirty();
	if (debug) tdirty = gc_now() - td0;
	if (debug) t2 = gc_now();
	gc_drain();
	if (debug) t3 = gc_now();
	gc_sweep();
	gc_protect_old();
	if (debug) fprintf(stderr, "gc: %s prepare %.2f roots %.2f dirty %.2f mark %.2f sweep %.2f ms, live %lld KB, chunks %lld\n",
		gc_minor ? "minor" : "major", t1 - t0, t2 - t1, tdirty, t3 - t2, gc_now() - t3, gc_live >> 10, heap_count);
	// stress collects every few grants, but no sooner than a quarter of live data, so the marking work stays linear in allocation
	if (gc_stress) gc_threshold = gc_live / 4;
	else {
		i64 want = gc_live * 2;
		if (want < (64LL << 20)) want = 64LL << 20;
		if (want > GC_NURSERY) want = GC_NURSERY;
		gc_threshold = want;
	}
	if (!gc_minor) {
		gc_since_major = 0;
		gc_force_major = 0;
		gc_promoted = gc_live;
		gc_major_threshold = gc_live * 8 > GC_MAJOR ? gc_live * 8 : GC_MAJOR;
	} else if (gc_live > gc_promoted + GC_NURSERY) {
		gc_force_major = 1;
	}
	gc_granted = 0;
	gc_minor = 0;
	{
		i64 mapped = 0;
		for (i64 i = 0; i < heap_count; i++) mapped += heap_chunks[i].end - heap_chunks[i].start;
		gc_prefer_grow = mapped > 0 && gc_live * 2 >= mapped;
	}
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

// Reads an f64 field or element, filling site when the container is an object.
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
	arr_kind(obj);
	return 1;
}

// SIMD pair path: AVX2, NEON, or SSE2. Other targets use portable C that the compiler can vectorize.
#if !defined(__TINYC__) && defined(__AVX2__)
#include <immintrin.h>
#define DEC_SIMD 1
#define DEC_SIMD_AVX2 1
#elif defined(ALLY_NEON)
#define DEC_SIMD 1
#elif !defined(__TINYC__) && defined(__SSE2__)
#include <emmintrin.h>
#define DEC_SIMD 1
#elif !defined(__TINYC__) && (defined(__clang__) || defined(__GNUC__))
#define DEC_SIMD 1
#define DEC_SIMD_GENERIC 1
#endif

// one decimal add or subtract, matching the operators generated loops already use
static i64 dec_add_one (i64 a, i64 b, i64 sign) {
	return sign > 0 ? any_to_add(a, b) : any_to_sub(a, b);
}

// two equal-exponent number adds or subtracts. 0 when either lane needs the ordinary path
static int dec_add_pair (i64 a0, i64 a1, i64 b0, i64 b1, i64 *r0, i64 *r1, i64 sign) {
	if (__builtin_expect(((a0 ^ b0) & 0xFF) != 0 || ((a1 ^ b1) & 0xFF) != 0, 0)) return 0;
	if (__builtin_expect((i08)a0 == -128 || (i08)a1 == -128 || (i08)b0 == -128 || (i08)b1 == -128, 0)) return 0;
	i64 x0 = a0 & ~0xFFLL, x1 = a1 & ~0xFFLL, y0 = b0 & ~0xFFLL, y1 = b1 & ~0xFFLL, s0, s1;
	int over0, over1;
	if (sign > 0) {
		over0 = __builtin_add_overflow(x0, y0, &s0);
		over1 = __builtin_add_overflow(x1, y1, &s1);
	} else {
		over0 = __builtin_sub_overflow(x0, y0, &s0);
		over1 = __builtin_sub_overflow(x1, y1, &s1);
	}
	if (__builtin_expect(over0 || over1, 0)) return 0;
	*r0 = s0 ? s0 | (a0 & 0xFF) : 0;
	*r1 = s1 ? s1 | (a1 & 0xFF) : 0;
	return 1;
}

#if defined(DEC_SIMD_AVX2)
// four equal-exponent lanes. Overflow or a mixed exponent falls back
static int dec_add_quad_simd (const i64 *a, const i64 *b, i64 *r, i64 sign) {
	__m256i va = _mm256_loadu_si256((const __m256i *)a), vb = _mm256_loadu_si256((const __m256i *)b);
	__m256i expmask = _mm256_set1_epi64x(0xFF);
	__m256i expdiff = _mm256_and_si256(_mm256_xor_si256(va, vb), expmask);
	if (_mm256_movemask_epi8(_mm256_cmpeq_epi8(expdiff, _mm256_setzero_si256())) != (int)0xFFFFFFFF) return 0;
	__m256i exp = _mm256_and_si256(va, expmask);
	if (_mm256_movemask_epi8(_mm256_cmpeq_epi8(exp, _mm256_set1_epi8((char)0x80))) & 0x01010101) return 0;
	__m256i mask = _mm256_set1_epi64x(~0xFFLL);
	__m256i xa = _mm256_and_si256(va, mask), yb = _mm256_and_si256(vb, mask);
	__m256i sum = sign > 0 ? _mm256_add_epi64(xa, yb) : _mm256_sub_epi64(xa, yb);
	__m256i ov = sign > 0
		? _mm256_and_si256(_mm256_xor_si256(sum, xa), _mm256_xor_si256(sum, yb))
		: _mm256_and_si256(_mm256_xor_si256(xa, yb), _mm256_xor_si256(sum, xa));
	if (_mm256_movemask_pd(_mm256_castsi256_pd(ov))) return 0;
	__m256i zero = _mm256_cmpeq_epi64(sum, _mm256_setzero_si256());
	__m256i kept = _mm256_or_si256(sum, exp);
	_mm256_storeu_si256((__m256i *)r, _mm256_andnot_si256(zero, kept));
	return 1;
}
#endif

#if defined(DEC_SIMD)
// the same pair on two SIMD lanes. Overflow or a mixed exponent falls back
static int dec_add_pair_simd (const i64 *a, const i64 *b, i64 *r, i64 sign) {
#if defined(ALLY_NEON)
	int64x2_t va = vld1q_s64(a), vb = vld1q_s64(b);
	uint64x2_t ua = vreinterpretq_u64_s64(va), ub = vreinterpretq_u64_s64(vb);
	uint64x2_t expdiff = vandq_u64(veorq_u64(ua, ub), vdupq_n_u64(0xFF));
	if (vgetq_lane_u64(expdiff, 0) | vgetq_lane_u64(expdiff, 1)) return 0;
	uint64x2_t exp = vandq_u64(ua, vdupq_n_u64(0xFF));
	uint64x2_t nan = ally_neon_eq64(exp, vdupq_n_u64(0x80));
	if (vgetq_lane_u64(nan, 0) | vgetq_lane_u64(nan, 1)) return 0;
	int64x2_t mask = vdupq_n_s64(~0xFFLL);
	int64x2_t xa = vandq_s64(va, mask), yb = vandq_s64(vb, mask);
	int64x2_t sum = sign > 0 ? vaddq_s64(xa, yb) : vsubq_s64(xa, yb);
	int64x2_t ov = sign > 0
		? vandq_s64(veorq_s64(sum, xa), veorq_s64(sum, yb))
		: vandq_s64(veorq_s64(xa, yb), veorq_s64(sum, xa));
	if ((vgetq_lane_s64(ov, 0) | vgetq_lane_s64(ov, 1)) < 0) return 0;
	int64x2_t zero = ally_neon_eq64s(sum, vdupq_n_s64(0));
	int64x2_t kept = vorrq_s64(sum, vandq_s64(va, vdupq_n_s64(0xFF)));
	vst1q_s64(r, vbslq_s64(vreinterpretq_u64_s64(zero), vdupq_n_s64(0), kept));
	return 1;
#elif defined(DEC_SIMD_GENERIC)
	u64 va[2], vb[2], out[2], bad = 0;
	memcpy(va, a, sizeof va); memcpy(vb, b, sizeof vb);
	for (int k = 0; k < 2; k++) {
		u64 x = va[k] & ~0xFFULL, y = vb[k] & ~0xFFULL;
		u64 sum = sign > 0 ? x + y : x - y;
		u64 ov = sign > 0 ? (sum ^ x) & (sum ^ y) : (x ^ y) & (sum ^ x);
		bad |= ((va[k] ^ vb[k]) & 0xFF) | (u64)((va[k] & 0xFF) == 0x80) | (ov >> 63);
		out[k] = sum ? sum | (va[k] & 0xFF) : 0;
	}
	if (bad) return 0;
	memcpy(r, out, sizeof out);
	return 1;
#else
	__m128i va = _mm_loadu_si128((const __m128i *)a), vb = _mm_loadu_si128((const __m128i *)b);
	__m128i expmask = _mm_set1_epi64x(0xFF);
	__m128i expdiff = _mm_and_si128(_mm_xor_si128(va, vb), expmask);
	if (_mm_movemask_epi8(_mm_cmpeq_epi8(expdiff, _mm_setzero_si128())) != 0xFFFF) return 0;
	__m128i exp = _mm_and_si128(va, expmask);
	if (_mm_movemask_epi8(_mm_cmpeq_epi8(exp, _mm_set1_epi8((char)0x80))) & 0x0101) return 0;
	__m128i mask = _mm_set1_epi64x(~0xFFLL);
	__m128i xa = _mm_and_si128(va, mask), yb = _mm_and_si128(vb, mask);
	__m128i sum = sign > 0 ? _mm_add_epi64(xa, yb) : _mm_sub_epi64(xa, yb);
	__m128i ov = sign > 0
		? _mm_and_si128(_mm_xor_si128(sum, xa), _mm_xor_si128(sum, yb))
		: _mm_and_si128(_mm_xor_si128(xa, yb), _mm_xor_si128(sum, xa));
	if (_mm_movemask_pd(_mm_castsi128_pd(ov))) return 0;
	__m128i z32 = _mm_cmpeq_epi32(sum, _mm_setzero_si128());
	__m128i zero = _mm_and_si128(z32, _mm_shuffle_epi32(z32, _MM_SHUFFLE(2, 3, 0, 1)));
	__m128i kept = _mm_or_si128(sum, exp);
	_mm_storeu_si128((__m128i *)r, _mm_andnot_si128(zero, kept));
	return 1;
#endif
}
#endif

// Scale a and b to one exponent when the gap is at most 17 and both coefficients stay in 56 bits.
static int dec_align_exps (i64 *a, i64 *b) {
	if (__builtin_expect(any_is_nan(*a) || any_is_nan(*b), 0)) return 0;
	i64 ea = (i08)*a, eb = (i08)*b;
	if (ea == eb) return ea != -128;
	if (ea == -128 || eb == -128) return 0;
	i64 gap, c, scaled, e;
	if (ea > eb) {
		gap = ea - eb;
		c = *a >> 8;
		e = eb;
	} else {
		gap = eb - ea;
		c = *b >> 8;
		e = ea;
	}
	if (gap > 17) return 0;
	if (!c) {
		if (ea > eb) *a = 0;
		else *b = 0;
		return 1;
	}
	if (__builtin_mul_overflow(c, dec_ten[gap], &scaled)) return 0;
	if (scaled > DEC_COF_MAX || scaled < DEC_COF_MIN) return 0;
	if (ea > eb) *a = cof_to_dec(scaled) | exp_to_dec(e);
	else *b = cof_to_dec(scaled) | exp_to_dec(e);
	return 1;
}

// Align each lane, then add. 0 when any lane needs the ordinary path.
static int dec_add_pair_mixed (i64 a0, i64 a1, i64 b0, i64 b1, i64 *r0, i64 *r1, i64 sign) {
	if (!dec_align_exps(&a0, &b0) || !dec_align_exps(&a1, &b1)) return 0;
#if defined(DEC_SIMD)
	i64 aa[2] = {a0, a1}, bb[2] = {b0, b1}, rr[2];
	if (dec_add_pair_simd(aa, bb, rr, sign)) {
		*r0 = rr[0];
		*r1 = rr[1];
		return 1;
	}
#endif
	return dec_add_pair(a0, a1, b0, b1, r0, r1, sign);
}

#if defined(DEC_SIMD)
// Align four mixed-exponent lanes into SIMD, then add.
static int dec_add_quad_mixed (const i64 *a, const i64 *b, i64 *r, i64 sign) {
	i64 aa[4], bb[4];
	for (int k = 0; k < 4; k++) {
		aa[k] = a[k];
		bb[k] = b[k];
		if (!dec_align_exps(&aa[k], &bb[k])) return 0;
	}
#if defined(DEC_SIMD_AVX2)
	return dec_add_quad_simd(aa, bb, r, sign);
#else
	return dec_add_pair_simd(aa, bb, r, sign) && dec_add_pair_simd(aa + 2, bb + 2, r + 2, sign);
#endif
}
#endif

// Clamps [from, to) to the shortest of the three array lengths.
static i64 dec_map_limit (u64 nx, u64 ny, u64 nz, i64 from, i64 to) {
	if (from < 0 || to < from) return from;
	u64 n = nx;
	if (ny < n) n = ny;
	if (nz < n) n = nz;
	if ((u64)from >= n) return from;
	if (to < 0 || (u64)to > n) to = (i64)n;
	return to;
}

// z[i] = x[i] +/- y[i] for i in [from, to), stopping at the shortest array
i64 num_add_map (p64 x, u64 nx, p64 y, u64 ny, p64 z, u64 nz, i64 from, i64 to, i64 sign) {
	i64 i = from, end = dec_map_limit(nx, ny, nz, from, to);
	if (!x || !y || !z) return from;
#if defined(DEC_SIMD_AVX2)
	while (i + 4 <= end) {
		if (dec_add_quad_simd(x + i, y + i, z + i, sign) || dec_add_quad_mixed(x + i, y + i, z + i, sign)) {
			i += 4;
			continue;
		}
		break;
	}
#elif defined(DEC_SIMD)
	while (i + 4 <= end) {
		if ((dec_add_pair_simd(x + i, y + i, z + i, sign) && dec_add_pair_simd(x + i + 2, y + i + 2, z + i + 2, sign))
				|| dec_add_quad_mixed(x + i, y + i, z + i, sign)) {
			i += 4;
			continue;
		}
		break;
	}
#endif
	while (i + 2 <= end) {
		i64 a0 = x[i], a1 = x[i + 1], b0 = y[i], b1 = y[i + 1], r0, r1;
		int same = ((a0 ^ b0) & 0xFF) == 0 && ((a1 ^ b1) & 0xFF) == 0
			&& (i08)a0 != -128 && (i08)a1 != -128 && (i08)b0 != -128 && (i08)b1 != -128;
		if (same) {
#if defined(DEC_SIMD)
			if (dec_add_pair_simd(x + i, y + i, z + i, sign)) {
				i += 2;
				continue;
			}
#endif
			if (dec_add_pair(a0, a1, b0, b1, &r0, &r1, sign)) {
				z[i] = r0;
				z[i + 1] = r1;
				i += 2;
				continue;
			}
		}
		if (dec_add_pair_mixed(a0, a1, b0, b1, &r0, &r1, sign)) {
			z[i] = r0;
			z[i + 1] = r1;
			i += 2;
			continue;
		}
		z[i] = dec_add_one(a0, b0, sign);
		z[i + 1] = dec_add_one(a1, b1, sign);
		i += 2;
	}
	if (i < end) {
		z[i] = dec_add_one(x[i], y[i], sign);
		i++;
	}
	return i;
}

// z[i] = x[i] +/- y, or y +/- x[i] when scalar_left
i64 num_add_map_scalar (p64 x, u64 nx, i64 y, p64 z, u64 nz, i64 from, i64 to, i64 sign, i64 scalar_left) {
	i64 i = from, end = dec_map_limit(nx, nx, nz, from, to);
	if (!x || !z) return from;
#if defined(DEC_SIMD)
	while (i + 4 <= end) {
		i64 a0[2] = {scalar_left ? y : x[i], scalar_left ? y : x[i + 1]};
		i64 b0[2] = {scalar_left ? x[i] : y, scalar_left ? x[i + 1] : y};
		i64 a1[2] = {scalar_left ? y : x[i + 2], scalar_left ? y : x[i + 3]};
		i64 b1[2] = {scalar_left ? x[i + 2] : y, scalar_left ? x[i + 3] : y};
#if defined(DEC_SIMD_AVX2)
		i64 aa[4] = {a0[0], a0[1], a1[0], a1[1]}, bb[4] = {b0[0], b0[1], b1[0], b1[1]};
		if (dec_add_quad_simd(aa, bb, z + i, sign) || dec_add_quad_mixed(aa, bb, z + i, sign)) {
			i += 4;
			continue;
		}
		break;
#else
		if ((dec_add_pair_simd(a0, b0, z + i, sign) && dec_add_pair_simd(a1, b1, z + i + 2, sign))
				|| dec_add_quad_mixed((i64[]){a0[0], a0[1], a1[0], a1[1]}, (i64[]){b0[0], b0[1], b1[0], b1[1]}, z + i, sign)) {
			i += 4;
			continue;
		}
		break;
#endif
	}
#endif
	while (i + 2 <= end) {
		i64 a0 = scalar_left ? y : x[i], b0 = scalar_left ? x[i] : y;
		i64 a1 = scalar_left ? y : x[i + 1], b1 = scalar_left ? x[i + 1] : y;
		i64 pair_a[2] = {a0, a1}, pair_b[2] = {b0, b1}, r0, r1;
		int same = ((a0 ^ b0) & 0xFF) == 0 && ((a1 ^ b1) & 0xFF) == 0
			&& (i08)a0 != -128 && (i08)a1 != -128 && (i08)b0 != -128 && (i08)b1 != -128;
		if (same) {
#if defined(DEC_SIMD)
			if (dec_add_pair_simd(pair_a, pair_b, z + i, sign)) {
				i += 2;
				continue;
			}
#endif
			if (dec_add_pair(a0, a1, b0, b1, &r0, &r1, sign)) {
				z[i] = r0;
				z[i + 1] = r1;
				i += 2;
				continue;
			}
		}
		if (dec_add_pair_mixed(a0, a1, b0, b1, &r0, &r1, sign)) {
			z[i] = r0;
			z[i + 1] = r1;
			i += 2;
			continue;
		}
		z[i] = dec_add_one(a0, b0, sign);
		z[i + 1] = dec_add_one(a1, b1, sign);
		i += 2;
	}
	if (i < end) {
		i64 a = scalar_left ? y : x[i], b = scalar_left ? x[i] : y;
		z[i] = dec_add_one(a, b, sign);
		i++;
	}
	return i;
}

// Grow obj's slot block so it can hold at least min_cap slots, copying the n live slots.
static p64 arr_grow_slots (p64 obj, p64 mem, i64 n, i64 min_cap) {
	i64 cap = mem ? (i64)arr_slot_cap(mem) * 2 : 8;
	if (cap < min_cap) cap = min_cap;
	if (cap < 8) cap = 8;
	p64 grown = arr_is_raw(obj) ? new_raw_get(cap, sizeof(i64)) : new_to_get(cap, sizeof(i64));
	if (n && mem) memcpy(grown, mem, (size_t)n * sizeof(i64));
	mem_to_set(obj, grown);
	return grown;
}

// Grow a raw integer array and store v at its new end.
int idx_grow_raw_i (i64 container, i64 v) {
	p64 obj = any_to_val(container, p64);
	i64 n = arr_raw_len(obj);
	p64 mem = arr_grow_slots(obj, mem_to_get(obj, p64), n, n + 1);
	mem[n] = v;
	obj[0] = (n + 1) << 2 | 3;
	arr_kind(obj);
	return 1;
}

// for a fast loop: stores the integer v raw at i past the cached length of an array of raw integers when
// the general path would store it there, growing it at its end or counting from the end; 0 otherwise
int idx_put_raw_i_slow (i64 container, i64 i, i64 v) {
	p64 obj = any_to_val(container, p64);
	if (!arr_is_int(obj)) return 0;
	i64 n = arr_raw_len(obj);
	p64 mem = mem_to_get(obj, p64);
	if (i < 0 && i + n >= 0) {
		mem[i + n] = v;
		return 1;
	}
	if (i != n) return 0;
	if ((u64)n >= arr_slot_cap(mem)) return idx_grow_raw_i(container, v);
	mem[n] = v;
	obj[0] = (n + 1) << 2 | 3;
	return 1;
}

// Reads an array element or object field as f64.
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
		if (arr_is_raw(obj) ? arr_raw_len(obj) == 0 : len_to_get(obj, i64) == 0) { obj[0] = 1; arr_kind(obj); }
		i64 n = arr_raw_len(obj), i = at;
		if (arr_is_f64(obj) && i == n) {
			p64 mem = mem_to_get(obj, p64);
			if ((u64)n >= arr_slot_cap(mem)) {
				mem = arr_grow_slots(obj, mem, n, n + 1);
				arr_kind(obj);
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
		return any_to_key(index, container, slot, obj, &pos, -1, writable != 0);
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
		if ((u64)i >= arr_slot_cap(mem)) {
			mem = arr_grow_slots(obj, mem, n, i + 1);
			blk_kind_set(mem, KIND_VALS);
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

// Bytes of the UTF-8 scalar starting at i.
static i64 spread_width (s32 h, i64 i, i64 units) {
	c32 cp;
	return utf8_get(h, units, i, &cp);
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
			items[k] = mkstr(h + i, width);
			i += width - 1;
		}
		src = mem_to_any(s);
	}
	s = any_is_mem(src) ? any_to_plain(src) : any_to_obj(src, 0);
	i64 m = len_to_get(s, i64);
	p64 smem = mem_to_get(s, p64);
	if (any_is_sub(src) && m) {
		p64 vals = new_to_get(m, sizeof(i64));
		blk_kind_set(vals, KIND_VALS);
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
	if (new_mem) blk_kind_set(new_mem, KIND_VALS);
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
	if (!m) return len_to_get(obj, i64);
	p64 smem = mem_to_get(s, p64), skeys = sub_keys(smem);
	i64 n = len_to_get(obj, i64);
	if (s != obj) obj_reserve(obj, n + m);
	if (!n && s != obj) {
		int unique = 1;
		if (m <= 8) {
			for (i64 i = 1; i < m && unique; i++)
				for (i64 j = 0; j < i; j++)
					if (val_eq(key_raw(skeys[i]), key_raw(skeys[j]))) { unique = 0; break; }
		} else if (heap_size(smem)) {
			p64 idx = obj_index(smem, m);
			if (idx[2] != 0) unique = 0;
			else {
				// each distinct key occupies one hash slot; compare with the first matching position
				for (i64 i = 0; i < m; i++) {
					if (obj_find(s, key_raw(skeys[i])) != i) { unique = 0; break; }
				}
			}
		} else unique = 0;
		if (unique) {
			p64 mem = mem_to_get(obj, p64), keys = sub_keys(mem);
			for (i64 i = 0; i < m; i++) {
				mem[i] = sub_val(smem, i);
				keys[i] = key_raw(skeys[i]);
			}
			sub_reshape(obj);
			len_to_set(obj, m);
			return m;
		}
	}
	for (i64 i = 0; i < m; i++) obj_put(obj, key_raw(skeys[i]), sub_val(smem, i));
	return len_to_get(obj, i64);
}

// object rest: a copy of src without the n given keys
i64 any_to_rst (i64 src, p64 keys, i64 n) {
	p64 out = new_to_get(4, sizeof(i64));
	blk_kind_set(out, KIND_SUB);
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

// Yields value from the running generator.
i64 any_to_yield (i64 value);

// Compiled jump that yields a; b is unused.
i64 any_to_jmp (i64 a, i64 b) {
	(void)b;
	return any_to_yield(a);
}

#define GEN_MARK 0x00676e656c6c7941LL

// True when v is a generator object.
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

// Value at index i for for-of: an object field or an array element.
i64 key_of_obj (p64 obj, i64 i, i64 v) {
	if (any_is_sub(v)) return sub_val(mem_to_get(obj, p64), i);
	return mem_to_get(obj, p64)[i];
}

// builtin sys module: console.print, console.write and console.clear write to standard output
// Writes the printed form of v to stdout as UTF-8.
static void out_value (i64 v) {
	if (any_is_str(v)) {
		if (any_is_chr(v)) {
			u08 one = chr_byte(v);
			fwrite(&one, 1, 1, stdout);
			return;
		}
		p64 obj = any_to_val(v, p64);
		i64 n = len_to_get(obj, i64);
		if (n) fwrite(mem_to_get(obj, s32), 1, (size_t)n, stdout);
		return;
	}
	sbuf b = {0};
	sb_value(&b, v);
	if (b.len) fwrite(b.data, 1, (size_t)b.len, stdout);
	free(b.data);
}

// Longjmps to the current try handler, or prints val and exits when nothing catches it.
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

// console.print: writes the arguments separated by spaces, then a newline.
static i64 con_print (i64 arc, p64 arv, p64 art) {
	for (i64 i = 0; i < arc; i++) {
		if (i) putchar(' ');
		out_value(arv[i]);
	}
	putchar('\n');
	return IS_NIL;
}

// console.write: writes the arguments separated by spaces, with no newline.
static i64 con_write (i64 arc, p64 arv, p64 art) {
	for (i64 i = 0; i < arc; i++) {
		if (i) putchar(' ');
		out_value(arv[i]);
	}
	return IS_NIL;
}

// console.clear: returns null and writes nothing.
static i64 con_clear (i64 arc, p64 arv, p64 art) {
	return IS_NIL;
}

// function object wrapping a native function
static i64 fun_native (x64 native) {
	p64 f = new_to_get(4, sizeof(i64));
	blk_kind_set(f, KIND_FUN);
	fun_to_set(f, native);
	return fun_to_any(f);
}

// the console object, created once: keys are the member names
i64 sys_console (void) {
	static i64 console = 0;
	if (console) return console;
	p64 obj = new_to_get(4, sizeof(i64));
	blk_kind_set(obj, KIND_SUB);
	p64 mem = new_to_get(6, sizeof(i64)), keys = sub_keys(mem);
	blk_kind_set(mem, KIND_VALS);
	mem[0] = fun_native(con_print);
	mem[1] = fun_native(con_write);
	mem[2] = fun_native(con_clear);
	keys[0] = const_str("print");
	keys[1] = const_str("write");
	keys[2] = const_str("clear");
	len_to_set(obj, 3);
	mem_to_set(obj, mem);
	fun_to_set(obj, &fun_of_sub);
	console = sub_to_any(obj);
	return console;
}

int _argc = 0;
char **_argv = NULL;

// True when bytes are well-formed UTF-8. Overlongs, surrogates, and values past U+10FFFF are rejected.
static int utf8_ok (const unsigned char *bytes, size_t count) {
	size_t i = 0;
	while (i < count) {
		unsigned char c = bytes[i];
		if (c < 0x80) { i++; continue; }
		if ((c & 0xE0) == 0xC0) {
			if (c < 0xC2 || i + 1 >= count || (bytes[i + 1] & 0xC0) != 0x80) return 0;
			i += 2;
			continue;
		}
		if ((c & 0xF0) == 0xE0) {
			if (i + 2 >= count || (bytes[i + 1] & 0xC0) != 0x80 || (bytes[i + 2] & 0xC0) != 0x80) return 0;
			if (c == 0xE0 && bytes[i + 1] < 0xA0) return 0;
			if (c == 0xED && bytes[i + 1] >= 0xA0) return 0;
			i += 3;
			continue;
		}
		if ((c & 0xF8) == 0xF0) {
			if (c > 0xF4 || i + 3 >= count || (bytes[i + 1] & 0xC0) != 0x80 || (bytes[i + 2] & 0xC0) != 0x80 || (bytes[i + 3] & 0xC0) != 0x80) return 0;
			if (c == 0xF0 && bytes[i + 1] < 0x90) return 0;
			if (c == 0xF4 && bytes[i + 1] >= 0x90) return 0;
			i += 4;
			continue;
		}
		return 0;
	}
	return 1;
}

// String value copied from UTF-8 bytes. Valid UTF-8 is stored as-is; invalid sequences become U+FFFD.
static i64 mkutf8 (const unsigned char *bytes, size_t count) {
	if (utf8_ok(bytes, count)) return mkstr(bytes, (i64)count);
	sbuf b = {0};
	size_t i = 0;
	while (i < count) {
		c32 cp;
		i64 w = utf8_get(bytes, (i64)count, (i64)i, &cp);
		if (w == 1 && bytes[i] >= 0x80) sb_push(&b, 0xFFFD);
		else sb_copy(&b, bytes + i, w);
		i += (size_t)w;
	}
	i64 r = mkstr(b.data, b.len);
	free(b.data);
	return r;
}

// Bytes of a string value, with trailing NULs stripped. A character is copied into one.
static s32 str_bytes (i64 v, u08 *one, i64 *len) {
	s32 mem = str_chars(v, one, len);
	while (*len > 0 && mem[*len - 1] == 0) (*len)--;
	return mem;
}

// NUL-terminated C string for a syscall. Heap strings are already terminated, so the
// common path returns those bytes. *copy is a malloc'd fallback and must be freed.
static const char *str_cpath (i64 v, char stack[5], char **copy) {
	*copy = NULL;
	if (!any_is_str(v)) return NULL;
	if (any_is_chr(v)) {
		stack[0] = (char)chr_byte(v);
		stack[1] = 0;
		return stack;
	}
	p64 obj = any_to_val(v, p64);
	i64 n = len_to_get(obj, i64);
	s32 mem = mem_to_get(obj, s32);
	while (n > 0 && mem[n - 1] == 0) n--;
	if (mem[n] == 0) return (const char *)mem;
	char *buf = malloc((size_t)n + 1);
	if (!buf) ally_fail("out of memory");
	if (n) memcpy(buf, mem, (size_t)n);
	buf[n] = 0;
	*copy = buf;
	return buf;
}

// File contents as an Ally string, or null when the path cannot be read.
static i64 file_read_str (const char *path) {
	FILE *f = fopen(path, "rb");
	if (!f) return IS_NIL;
	if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return IS_NIL; }
	long size = ftell(f);
	if (size < 0) { fclose(f); return IS_NIL; }
	rewind(f);
	if (size == 0) { fclose(f); return mkstr((const u08 *)"", 0); }
	s32 chars;
	i64 res = mkstr_bytes((i64)size, &chars);
	size_t got = fread(chars, 1, (size_t)size, f);
	fclose(f);
	if ((i64)got != (i64)size) {
		p64 obj = any_to_val(res, p64);
		len_to_set(obj, (i64)got);
		((p64)chars)[-1] = (i64)got;
		chars[got] = 0;
	}
	if (!utf8_ok(chars, got)) return mkutf8(chars, got);
	return res;
}

// Command-line arguments after the program name, as an array of strings.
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

// sys.read(path): file contents as a string, or null on failure.
static i64 sys_read (i64 arc, p64 arv, p64 self) {
	(void)self;
	if (arc < 1) return IS_NIL;
	char stack[5], *copy = NULL;
	const char *path = str_cpath(arv[0], stack, &copy);
	if (!path) return IS_NIL;
	i64 res = file_read_str(path);
	free(copy);
	return res;
}

// sys.write(path, text): true when the whole string was written.
static i64 sys_write (i64 arc, p64 arv, p64 self) {
	(void)self;
	if (arc < 2) return var_to_any(0);
	char stack[5], *copy = NULL;
	const char *path = str_cpath(arv[0], stack, &copy);
	if (!path) return var_to_any(0);
	if (!any_is_str(arv[1])) { free(copy); return var_to_any(0); }
	u08 one[4];
	i64 n;
	s32 data = str_bytes(arv[1], one, &n);
	FILE *f = fopen(path, "wb");
	free(copy);
	if (!f) return var_to_any(0);
	size_t wrote = n > 0 ? fwrite(data, 1, (size_t)n, f) : 0;
	fclose(f);
	return var_to_any(wrote == (size_t)n);
}

// sys.exit(code): ends the process; a missing or nan code is 0.
static i64 sys_exit (i64 arc, p64 arv, p64 self) {
	(void)self;
	int code = (arc > 0 && !any_is_nan(arv[0])) ? (int)dec_int(arv[0]) : 0;
	exit(code);
}

// sys.exists(path): true when the path exists.
static i64 sys_exists (i64 arc, p64 arv, p64 self) {
	(void)self;
	if (arc < 1) return var_to_any(0);
	char stack[5], *copy = NULL;
	const char *path = str_cpath(arv[0], stack, &copy);
	if (!path) return var_to_any(0);
	int ok = access(path, F_OK) == 0;
	free(copy);
	return var_to_any(ok);
}

// sys.mkdir(path): true when the directory was created or already exists.
static i64 sys_mkdir (i64 arc, p64 arv, p64 self) {
	(void)self;
	if (arc < 1) return var_to_any(0);
	char stack[5], *copy = NULL;
	const char *path = str_cpath(arv[0], stack, &copy);
	if (!path) return var_to_any(0);
	int ok = mkdir(path, 0777) == 0 || errno == EEXIST;
	free(copy);
	return var_to_any(ok);
}

// sys.run(cmd): shell exit status, or -1 when the command could not run.
static i64 sys_run (i64 arc, p64 arv, p64 self) {
	(void)self;
	if (arc < 1) return any_to_dec(-1, 0);
	char stack[5], *copy = NULL;
	const char *cmd = str_cpath(arv[0], stack, &copy);
	if (!cmd) return any_to_dec(-1, 0);
	int status = system(cmd);
	free(copy);
	if (status == -1) return any_to_dec(-1, 0);
	return any_to_dec(WIFEXITED(status) ? WEXITSTATUS(status) : status, 0);
}

// builtin module objects: import X as ... binds from mod_X()
// The sys module object: console, args, and the file and process helpers.
i64 mod_sys (void) {
	static i64 module = 0;
	if (module) return module;
	p64 obj = new_to_get(4, sizeof(i64));
	blk_kind_set(obj, KIND_SUB);
	p64 mem = new_to_get(16, sizeof(i64)), keys = sub_keys(mem);
	blk_kind_set(mem, KIND_VALS);
	mem[0] = sys_console();
	mem[1] = sys_args();
	mem[2] = fun_native(&sys_read);
	mem[3] = fun_native(&sys_write);
	mem[4] = fun_native(&sys_exit);
	mem[5] = fun_native(&sys_exists);
	mem[6] = fun_native(&sys_mkdir);
	mem[7] = fun_native(&sys_run);
	keys[0] = const_str("console");
	keys[1] = const_str("args");
	keys[2] = const_str("read");
	keys[3] = const_str("write");
	keys[4] = const_str("exit");
	keys[5] = const_str("exists");
	keys[6] = const_str("mkdir");
	keys[7] = const_str("run");
	len_to_set(obj, 8);
	mem_to_set(obj, mem);
	fun_to_set(obj, &fun_of_sub);
	module = sub_to_any(obj);
	return module;
}

// an object of n native functions keyed by name
static i64 mod_object (i64 n, const char **names, x64 *natives) {
	p64 obj = new_to_get(4, sizeof(i64));
	blk_kind_set(obj, KIND_SUB);
	p64 mem = new_to_get(n * 2, sizeof(i64)), keys = sub_keys(mem);
	blk_kind_set(mem, KIND_VALS);
	for (i64 i = 0; i < n; i++) {
		mem[i] = fun_native(natives[i]);
		keys[i] = const_str(names[i]);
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

// math.abs: absolute value of a number; nan when the argument is not a number.
static i64 math_abs (i64 arc, p64 arv, p64 art) { MATH_ARG(1); return dec_c(arv[0]) < 0 ? dec_pack(-dec_c(arv[0]), dec_e(arv[0])) : arv[0]; }
// math.trunc: integer part toward zero.
static i64 math_trunc (i64 arc, p64 arv, p64 art) { MATH_ARG(1); return dec_round_mode(arv[0], 0); }
// math.floor: greatest integer not above the argument.
static i64 math_floor (i64 arc, p64 arv, p64 art) { MATH_ARG(1); return dec_round_mode(arv[0], 1); }
// math.ceil: least integer not below the argument.
static i64 math_ceil (i64 arc, p64 arv, p64 art) { MATH_ARG(1); return dec_round_mode(arv[0], 2); }
// math.round: nearest integer, halves toward +infinity.
static i64 math_round (i64 arc, p64 arv, p64 art) { MATH_ARG(1); return dec_round_mode(arv[0], 3); }
// math.sign: -1, 0, or 1 from the coefficient.
static i64 math_sign (i64 arc, p64 arv, p64 art) { MATH_ARG(1); return dec_pack(dec_c(arv[0]) > 0 ? 1 : dec_c(arv[0]) < 0 ? -1 : 0, 0); }

// math.sqrt: square root; a float argument uses the C sqrt.
static i64 math_sqrt (i64 arc, p64 arv, p64 art) {
	if (arc >= 1 && any_is_flt(arv[0])) return flt_to_any(sqrt(flt_to_val(arv[0])));
	MATH_ARG(1);
	return ally_sqrt_dec(arv[0]);
}

// Square root of v: a float uses libm, a number uses the DEC64 root, anything else is nan.
i64 ally_math_sqrt (i64 v) {
	return ally_math_sqrt_inline(v);
}

// math.cbrt: cube root, computed in wide decimal.
static i64 math_cbrt (i64 arc, p64 arv, p64 art) {
	MATH_ARG(1);
	wd x = wd_from_dec(arv[0]), a = wd_abs(x);
	if (x.c == 0) return 0;
	// starting from e^(ln|x| / 3), Newton's step y = (2y + |x| / y^2) / 3
	wd y = wd_exp(wd_divi(wd_ln(a), 3));
	for (int i = 0; i < 3; i++) y = wd_divi(wd_add(wd_muli(y, 2), wd_div(a, wd_mul(y, y))), 3);
	return wd_to_dec(x.c < 0 ? wd_neg(y) : y);
}

// math.exp: e raised to the argument.
static i64 math_exp (i64 arc, p64 arv, p64 art) { MATH_ARG(1); return wd_to_dec(wd_exp(wd_from_dec(arv[0]))); }
// math.expm1: e^x - 1.
static i64 math_expm1 (i64 arc, p64 arv, p64 art) { MATH_ARG(1); return wd_to_dec(wd_expm1(wd_from_dec(arv[0]))); }

// math.log: natural log; nan when the argument is not positive.
static i64 math_log (i64 arc, p64 arv, p64 art) {
	MATH_ARG(1);
	if (dec_c(arv[0]) <= 0) return IS_NIL;
	return wd_to_dec(wd_ln(wd_from_dec(arv[0])));
}

// math.log1p: ln(1 + x); nan when x <= -1.
static i64 math_log1p (i64 arc, p64 arv, p64 art) {
	MATH_ARG(1);
	wd x = wd_from_dec(arv[0]);
	if (wd_cmp(x, wd_int(-1)) <= 0) return IS_NIL;
	return wd_to_dec(wd_log1p(x));
}

// math.log2: base-2 log; nan when the argument is not positive.
static i64 math_log2 (i64 arc, p64 arv, p64 art) {
	MATH_ARG(1);
	if (dec_c(arv[0]) <= 0) return IS_NIL;
	wd_init();
	return wd_to_dec(wd_div(wd_ln(wd_from_dec(arv[0])), W_LN2));
}

// math.log10: base-10 log; a power of ten is exact, otherwise nan when not positive.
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

// math.sin of a number, in radians.
static i64 math_sin (i64 arc, p64 arv, p64 art) { return math_trig(arc, arv, 0); }
// math.cos of a number, in radians.
static i64 math_cos (i64 arc, p64 arv, p64 art) { return math_trig(arc, arv, 1); }
// math.tan of a number; nan when the cosine is zero.
static i64 math_tan (i64 arc, p64 arv, p64 art) { return math_trig(arc, arv, 2); }

// math.atan: arctangent of a number.
static i64 math_atan (i64 arc, p64 arv, p64 art) { MATH_ARG(1); return wd_to_dec(wd_atan(wd_from_dec(arv[0]))); }

// asin x = atan(x / sqrt(1 - x^2)), with the endpoints exact
static wd wd_asin (wd x) {
	wd_init();
	wd one = W_ONE, d = wd_sub(one, wd_mul(x, x));
	if (d.c == 0) return x.c < 0 ? wd_neg(W_PI2) : W_PI2;
	return wd_atan(wd_div(x, wd_sqrt(d)));
}

// math.asin: arcsine; nan when |x| > 1.
static i64 math_asin (i64 arc, p64 arv, p64 art) {
	MATH_ARG(1);
	wd x = wd_from_dec(arv[0]);
	if (wd_cmp(wd_abs(x), W_ONE) > 0) return IS_NIL;
	return wd_to_dec(wd_asin(x));
}

// math.acos: arccosine; nan when |x| > 1.
static i64 math_acos (i64 arc, p64 arv, p64 art) {
	MATH_ARG(1);
	wd_init();
	wd x = wd_from_dec(arv[0]);
	if (wd_cmp(wd_abs(x), W_ONE) > 0) return IS_NIL;
	if (wd_cmp(x, W_ONE) == 0) return 0;
	return wd_to_dec(wd_sub(W_PI2, wd_asin(x)));
}

// math.atan2(y, x): angle of the point (x, y).
static i64 math_atan2 (i64 arc, p64 arv, p64 art) {
	MATH_ARG(2);
	wd_init();
	wd y = wd_from_dec(arv[0]), x = wd_from_dec(arv[1]);
	if (x.c == 0) return y.c == 0 ? 0 : wd_to_dec(y.c < 0 ? wd_neg(W_PI2) : W_PI2);
	wd a = wd_atan(wd_div(y, x));
	if (x.c < 0) a = y.c < 0 ? wd_sub(a, W_PI) : wd_add(a, W_PI);
	return wd_to_dec(a);
}

// math.sinh; nan when the result overflows DEC64.
static i64 math_sinh (i64 arc, p64 arv, p64 art) {
	MATH_ARG(1);
	// (e^x - e^-x) / 2 = (u + u / (u + 1)) / 2 with u = e^x - 1, which keeps small x exact
	wd x = wd_from_dec(arv[0]), u = wd_expm1(wd_abs(x));
	if (u.e > 400) return IS_NIL;
	wd r = wd_mul(wd_add(u, wd_div(u, wd_add(u, W_ONE))), W_HALF);
	return wd_to_dec(x.c < 0 ? wd_neg(r) : r);
}

// math.cosh; nan when the result overflows DEC64.
static i64 math_cosh (i64 arc, p64 arv, p64 art) {
	MATH_ARG(1);
	wd_init();
	wd t = wd_exp(wd_abs(wd_from_dec(arv[0])));
	if (t.e > 400) return IS_NIL;
	return wd_to_dec(wd_mul(wd_add(t, wd_div(W_ONE, t)), W_HALF));
}

// math.tanh; |x| past 40 is +/-1 to every DEC64 digit.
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

// math.asinh: inverse hyperbolic sine of a number.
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

// math.acosh; nan when x < 1.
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

// math.atanh; nan when |x| >= 1.
static i64 math_atanh (i64 arc, p64 arv, p64 art) {
	MATH_ARG(1);
	wd_init();
	wd x = wd_from_dec(arv[0]);
	if (wd_cmp(wd_abs(x), W_ONE) >= 0) return IS_NIL;
	// atanh x = log1p(2x / (1 - x)) / 2
	return wd_to_dec(wd_mul(wd_log1p(wd_div(wd_muli(x, 2), wd_sub(W_ONE, x))), W_HALF));
}

// math.pow(x, y); nan on a domain error.
static i64 math_pow (i64 arc, p64 arv, p64 art) {
	MATH_ARG(2);
	int bad;
	wd r = wd_pow(wd_from_dec(arv[0]), wd_from_dec(arv[1]), &bad);
	return bad ? IS_NIL : wd_to_dec(r);
}

// math.hypot: square root of the sum of squares of the arguments.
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

// math.max of the arguments; nan with no arguments or a non-number.
static i64 math_max (i64 arc, p64 arv, p64 art) { return math_extreme(arc, arv, 1); }
// math.min of the arguments; nan with no arguments or a non-number.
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

// The math module object: functions and constants, created once.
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
	blk_kind_set(obj, KIND_SUB);
	p64 mem = new_to_get(n * 2, sizeof(i64));
	blk_kind_set(mem, KIND_VALS);
	for (i64 i = 0; i < fns; i++) mem[i] = fun_native(natives[i]);
	for (i64 i = 0; i < consts; i++) mem[fns + i] = wd_to_dec(wd_text(math_constants[i]));
	for (i64 i = 0; i < n; i++) sub_keys(mem)[i] = const_str(names[i]);
	len_to_set(obj, n);
	mem_to_set(obj, mem);
	fun_to_set(obj, &fun_of_sub);
	module = sub_to_any(obj);
	return module;
}

// builtin net module: stringify writes a value as JSON, functions are left out
// Appends one character to a JSON buffer.
static inline __attribute__((always_inline)) void json_put (sbuf *b, c32 ch) {
	sb_reserve(b, 1);
	b->data[b->len++] = (u08)ch;
}

// True when ch must be escaped in a JSON string.
static inline __attribute__((always_inline)) int json_needs_escape (c32 ch) {
	return ch < 32 || ch == '"' || ch == '\\';
}

// Writes s as a quoted JSON string, escaping controls, quotes, and backslashes.
static void json_chars (sbuf *b, const u08 *s, i64 n) {
	i64 i = 0;
	sb_reserve(b, n + 2);
	b->data[b->len++] = '"';
	while (i < n) {
		i64 start = i;
		while (i < n && s[i] >= 32 && s[i] != '"' && s[i] != '\\') i++;
		if (i > start) sb_copy(b, s + start, i - start);
		if (i == n) break;
		u08 ch = s[i++];
		u08 esc[6] = {'\\', 0, 0, 0, 0, 0};
		i64 len = 2;
		switch (ch) {
			case '"': esc[1] = '"'; break;
			case '\\': esc[1] = '\\'; break;
			case '\n': esc[1] = 'n'; break;
			case '\r': esc[1] = 'r'; break;
			case '\t': esc[1] = 't'; break;
			default:
				esc[1] = 'u';
				esc[2] = '0';
				esc[3] = '0';
				esc[4] = (u08)"0123456789abcdef"[ch >> 4];
				esc[5] = (u08)"0123456789abcdef"[ch & 15];
				len = 6;
		}
		sb_copy(b, esc, len);
	}
	sb_reserve(b, 1);
	b->data[b->len++] = '"';
}

// Writes v as a JSON string; a non-string is first rendered as text.
static void sb_json_str (sbuf *b, i64 v) {
	u08 one[4];
	i64 n;
	if (__builtin_expect(any_is_str(v), 1)) {
		s32 s = str_chars(v, one, &n);
		json_chars(b, s, n);
		return;
	}
	sbuf tmp = {0};
	sb_value(&tmp, v);
	json_chars(b, tmp.data, tmp.len);
	free(tmp.data);
}

// encoded object keys for interned shapes, including a leading comma and the trailing colon
#define JSON_CACHE_BITS 7
#define JSON_CACHE_SIZE (1 << JSON_CACHE_BITS)
typedef struct { u32 enc, enc_len; } json_key_part;
typedef struct {
	i64 shape;
	u64 version;
	i64 seen;
	json_key_part *parts;
	u08 *data;
} json_key_cache;
typedef struct {
	json_key_cache slots[JSON_CACHE_SIZE];
	u64 version;
} json_key_caches;
static __thread json_key_caches json_caches;

// Cached encoded keys for a shaped object, or NULL when this object should encode keys itself.
static json_key_cache *json_keys_get (p64 obj, p64 keys, i64 len) {
	i64 shape = obj[0];
	if (!(shape & 1) || len <= 0 || len > 32) return NULL;
	json_key_caches *all = &json_caches;
	u64 h = (u64)shape * 0x9E3779B97F4A7C15ULL;
	json_key_cache *c = &all->slots[h >> (64 - JSON_CACHE_BITS)];
	if (c->shape == shape) return c;

	// build an entry when the same shape is seen again, so one-off objects skip the extra work
	if (c->seen != shape) {
		c->seen = shape;
		return NULL;
	}

	i64 raw_total = 0;
	for (i64 i = 0; i < len; i++) {
		i64 k = key_raw(keys[i]);
		if (!any_is_str(k)) return NULL;
		u08 one[4];
		i64 n;
		str_chars(k, one, &n);
		raw_total += n;
		if (raw_total > 512) return NULL;
	}
	i64 capacity = raw_total * 6 + len * 4;
	json_key_part *parts = malloc((size_t)len * sizeof(json_key_part) + (size_t)capacity);
	if (!parts) ally_fail("out of memory");
	u08 *data = (u08 *)(parts + len);
	sbuf enc = {data, 0, capacity};
	for (i64 i = 0; i < len; i++) {
		u08 one[4];
		i64 n;
		s32 s = str_chars(key_raw(keys[i]), one, &n);
		parts[i].enc = (u32)enc.len;
		enc.data[enc.len++] = ',';
		json_chars(&enc, s, n);
		enc.data[enc.len++] = ':';
		parts[i].enc_len = (u32)enc.len - parts[i].enc;
	}
	// release the unused worst-case escape space
	json_key_part *fit = realloc(parts, (size_t)len * sizeof(json_key_part) + (size_t)enc.len);
	if (fit) {
		parts = fit;
		data = (u08 *)(parts + len);
	}
	free(c->parts);
	c->shape = shape;
	c->parts = parts;
	c->data = data;
	c->version = ++all->version;
	return c;
}

// Appends the JSON form of v; functions and depth past 512 become null.
static void sb_json (sbuf *b, i64 v, int depth) {
	if (!any_is_nan(v)) { sb_dec_plain(b, v); return; }
	if (depth > 512) { SB_LIT(b, "null"); return; }
	switch (any_to_tag(v, i64)) {
		case IS_STR:
			sb_json_str(b, v);
			return;
		case IS_NIL:
			SB_LIT(b, "null");
			return;
		case IS_VAR:
			if (any_to_val(v, i64)) SB_LIT(b, "true");
			else SB_LIT(b, "false");
			return;
		case IS_MEM: {
			p64 obj = any_to_val(v, p64);
			p64 mem = mem_to_get(obj, p64);
			json_put(b, '[');
			if (arr_is_raw(obj)) {
				i64 len = arr_raw_len(obj);
				if (arr_is_int(obj)) {
					for (i64 i = 0; i < len; i++) {
						if (i) json_put(b, ',');
						sb_dec_plain(b, cof_to_dec(mem[i]));
					}
				} else {
					for (i64 i = 0; i < len; i++) {
						if (i) json_put(b, ',');
						SB_LIT(b, "null");
					}
				}
			} else {
				i64 len = len_to_get(obj, i64);
				for (i64 i = 0; i < len; i++) {
					if (i) json_put(b, ',');
					i64 val = mem[i];
					if (any_is_nan(val) && any_to_tag(val, i64) == IS_FUN) SB_LIT(b, "null");
					else sb_json(b, val, depth + 1);
				}
			}
			json_put(b, ']');
			return;
		}
		case IS_SUB: {
			if (any_is_gen(v)) { SB_LIT(b, "null"); return; }
			p64 obj = any_to_val(v, p64);
			i64 len = len_to_get(obj, i64);
			p64 mem = mem_to_get(obj, p64);
			p64 keys = len ? sub_keys(mem) : NULL;
			json_key_cache *cache = json_keys_get(obj, keys, len);
			u64 version = cache ? cache->version : 0;
			int first = 1;
			json_put(b, '{');
			for (i64 i = 0; i < len; i++) {
				i64 key = keys[i];
				int raw_flt = key_is_flt(key);
				i64 val = mem[i];
				if (!raw_flt && any_is_nan(val) && any_to_tag(val, i64) == IS_FUN) continue;
				if (cache && __builtin_expect(cache->version != version, 0)) cache = NULL;
				if (cache) {
					json_key_part *p = &cache->parts[i];
					sb_copy(b, cache->data + p->enc + first, p->enc_len - first);
				} else {
					if (!first) json_put(b, ',');
					sb_json_str(b, key_raw(key));
					json_put(b, ':');
				}
				first = 0;
				if (raw_flt) SB_LIT(b, "null");
				else sb_json(b, val, depth + 1);
			}
			json_put(b, '}');
			return;
		}
		default:
			SB_LIT(b, "null");
	}
}

// the output buffer stays with the thread for the next call, up to 1 MB
static __thread sbuf json_saved;

// net.stringify: JSON text of the first argument.
static i64 net_stringify (i64 arc, p64 arv, p64 art) {
	sbuf b = json_saved;
	json_saved = (sbuf){0};
	b.len = 0;
	sb_json(&b, arc > 0 ? arv[0] : IS_NIL, 0);
	i64 s = mkstr(b.data, b.len);
	if (b.cap <= 262144 && b.cap > json_saved.cap) {
		free(json_saved.data);
		json_saved = b;
	} else free(b.data);
	return s;
}

// JSON.parse-strict reader for net.parse. The subject is UTF-8 bytes.
typedef struct { s32 s; i64 n, i; } jparse;

// Throws "invalid JSON".
static void json_fail (void) {
	ally_throw(mkcstr("invalid JSON"));
}

// True for JSON whitespace.
static int json_ws (c32 c) {
	return c == 0x20 || c == 0x09 || c == 0x0A || c == 0x0D;
}

// Advances p past JSON whitespace.
static void json_skip (jparse *p) {
	while (p->i < p->n && json_ws(p->s[p->i])) p->i++;
}

// Current character, or 0 at the end.
static c32 json_peek (jparse *p) {
	return p->i < p->n ? p->s[p->i] : 0;
}

// Hex digit value of c, or -1.
static int json_hex (c32 c) {
	if (c >= '0' && c <= '9') return (int)(c - '0');
	if (c >= 'a' && c <= 'f') return (int)(c - 'a' + 10);
	if (c >= 'A' && c <= 'F') return (int)(c - 'A' + 10);
	return -1;
}

// Empty object used while parsing JSON.
static p64 json_object (void) {
	p64 obj = new_to_get(4, sizeof(i64));
	blk_kind_set(obj, KIND_SUB);
	p64 mem = new_to_get(8, sizeof(i64));
	blk_kind_set(mem, KIND_VALS);
	len_to_set(obj, 0);
	mem_to_set(obj, mem);
	fun_to_set(obj, &fun_of_sub);
	return obj;
}

// Appends val to a JSON array, growing its memory when needed.
static void json_push (p64 obj, i64 val) {
	i64 n = len_to_get(obj, i64);
	p64 mem = mem_to_get(obj, p64);
	i64 cap = (i64)arr_slot_cap(mem);
	if (n >= cap) {
		i64 grow = cap < 4 ? 4 : cap * 2;
		p64 next = new_to_get(grow, sizeof(i64));
		blk_kind_set(next, KIND_VALS);
		if (n) memcpy(next, mem, (size_t)n * sizeof(i64));
		mem_to_set(obj, next);
		mem = next;
	}
	mem[n] = val;
	len_to_set(obj, n + 1);
}

// Parses one JSON value; throws on invalid input or nesting past 512.
static i64 json_value (jparse *p, int depth);

// Decode buffer for escaped JSON strings. It stays with the thread across parses.
static __thread sbuf json_parse_buf;

// Parses a JSON string, including escapes. Unescaped UTF-8 is copied as bytes.
static i64 json_string (jparse *p) {
	if (json_peek(p) != '"') json_fail();
	p->i++;
	i64 start = p->i;
	while (p->i < p->n) {
		u08 c = p->s[p->i];
		if (c == '"') {
			i64 s = mkstr(p->s + start, p->i - start);
			p->i++;
			return s;
		}
		if (c == '\\' || c < 0x20) break;
		p->i++;
	}
	sbuf *b = &json_parse_buf;
	b->len = 0;
	if (p->i > start) sb_copy(b, p->s + start, p->i - start);
	while (p->i < p->n) {
		i64 run = p->i;
		while (p->i < p->n && p->s[p->i] != '"' && p->s[p->i] != '\\' && p->s[p->i] >= 0x20) p->i++;
		if (p->i > run) sb_copy(b, p->s + run, p->i - run);
		if (p->i >= p->n) json_fail();
		u08 c = p->s[p->i++];
		if (c == '"') return mkstr(b->data, b->len);
		if (c < 0x20) json_fail();
		if (p->i >= p->n) json_fail();
		u08 e = p->s[p->i++];
		if (e == '"' || e == '\\' || e == '/') sb_push(b, e);
		else if (e == 'b') sb_push(b, 0x08);
		else if (e == 'f') sb_push(b, 0x0C);
		else if (e == 'n') sb_push(b, 0x0A);
		else if (e == 'r') sb_push(b, 0x0D);
		else if (e == 't') sb_push(b, 0x09);
		else if (e == 'u') {
			int v = 0;
			for (int k = 0; k < 4; k++) {
				if (p->i >= p->n) json_fail();
				int h = json_hex(p->s[p->i++]);
				if (h < 0) json_fail();
				v = (v << 4) | h;
			}
			if (v >= 0xD800 && v <= 0xDBFF && p->i + 6 <= p->n && p->s[p->i] == '\\' && p->s[p->i + 1] == 'u') {
				int lo = 0, ok = 1;
				for (int k = 0; k < 4; k++) {
					int h = json_hex(p->s[p->i + 2 + k]);
					if (h < 0) { ok = 0; break; }
					lo = (lo << 4) | h;
				}
				if (ok && lo >= 0xDC00 && lo <= 0xDFFF) {
					p->i += 6;
					v = 0x10000 + ((v - 0xD800) << 10) + (lo - 0xDC00);
				} else v = 0xFFFD;
			} else if (v >= 0xD800 && v <= 0xDFFF) v = 0xFFFD;
			sb_push(b, (c32)v);
		} else json_fail();
	}
	json_fail();
	return IS_NIL;
}

// Parses a JSON number into DEC64.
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

// True when the upcoming characters spell word; a mismatch leaves the index on the first bad character.
static int json_word (jparse *p, const char *word) {
	for (const char *w = word; *w; w++) {
		if (p->i >= p->n || p->s[p->i] != (c32)(unsigned char)*w) return 0;
		p->i++;
	}
	return 1;
}

// Parses a JSON array.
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

// Parses a JSON object.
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

// Parses one JSON value; throws on invalid input or nesting past 512.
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

// net.parse: the value of a JSON string; throws when the argument is missing, not a string, or not JSON.
static i64 net_parse (i64 arc, p64 arv, p64 art) {
	(void)art;
	if (arc < 1 || !any_is_str(arv[0])) json_fail();
	u08 one[4];
	jparse p;
	p.s = str_chars(arv[0], one, &p.n);
	p.i = 0;
	i64 value = json_value(&p, 0);
	json_skip(&p);
	if (p.i != p.n) json_fail();
	return value;
}

extern char **environ;

// Marks promise and fetch roots so collection keeps them.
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
	i64 promise, thenable, then_fn;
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

// Marks promise and fetch roots so collection keeps them.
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
		gc_mark(t->thenable);
		gc_mark(t->then_fn);
		if (t->reaction) {
			gc_mark(t->reaction->on_ok);
			gc_mark(t->reaction->on_err);
			gc_mark(t->reaction->next);
		}
	}
	for (fetch_job *j = jobs; j; j = j->link) gc_mark(j->promise);
	if (unhandled_rejection) gc_mark(unhandled_reason);
}

// Runtime state of promise, or NULL when it is not a live promise.
static promise_state *promise_find (i64 promise) {
	if (!any_is_promise(promise)) return NULL;
	p64 obj = any_to_obj(promise, 0);
	for (promise_state *p = promises; p; p = p->link) {
		if (any_to_obj(p->promise, 0) == obj) return p;
	}
	return NULL;
}

// Waits for I/O, fetch jobs, or the listen socket, then handles ready events.
static void loop_step (int timeout_ms);
// Creates the kqueue if needed; false when that fails.
static int loop_ensure (void) {
	if (loop_kq < 0) loop_kq = kqueue();
	return loop_kq >= 0;
}

// Copies argv onto the reserved tail of the register stack when there is room, else returns argv.
static p64 ally_call_slot (i64 argc, p64 argv) {
	if (!ars_end || argc < 0 || ars_end - ars <= ALLY_CALL_STACK) return argv;
	p64 slot = ars_end - ALLY_CALL_STACK;
	for (i64 i = 0; i < argc; i++) slot[i] = argv[i];
	return slot;
}

// Appends reaction to state's reaction list.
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

// Calls fun with arg; a throw sets *threw and returns the thrown value. A non-function returns arg.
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

// Queues a reaction to run after the current turn.
static void promise_enqueue (i64 promise, promise_reaction *reaction) {
	promise_task *task = calloc(1, sizeof *task);
	if (!task) ally_fail("out of memory");
	task->promise = promise;
	task->reaction = reaction;
	if (tasks_tail) tasks_tail->link = task;
	else tasks = task;
	tasks_tail = task;
}

// Creates a pending promise.
static i64 promise_make (void);
// Settles a pending promise and wakes its reactions and awaiters.
static void promise_settle (i64 promise, int status, i64 value);
// Named field of an object, or null when container is not an object or the field is absent.
static i64 obj_field (i64 container, const char *name);
// Queues a reaction to run after the current turn.
static void promise_enqueue (i64 promise, promise_reaction *reaction);

static i64 then_key_word;

// Interned "then" key used by thenable lookup.
static i64 then_key (void) {
	if (!then_key_word) then_key_word = const_str("then");
	return then_key_word;
}

// True when value is an object with a then function, and not a runtime promise.
static int thenable_get (i64 value, i64 *then_fn) {
	if (!any_is_sub(value) || any_is_promise(value)) return 0;
	i64 key = then_key();
	p64 obj = any_to_val(value, p64);
	i64 then = IS_NIL;
	if (obj[0] & 1) {
		i64 at = pc_find(obj[0], key);
		if (at < 0) return 0;
		then = mem_to_get(obj, p64)[at >> 1];
		if (at & 1) then = flt_to_any(bits_to_f64(then));
	} else {
		p64 mem = mem_to_get(obj, p64);
		i64 n = len_to_get(obj, i64), i;
		if (!mem) return 0;
		p64 keys = sub_keys(mem);
		for (i = 0; i < n; i++) {
			i64 held = key_raw(keys[i]);
			if (held == key || key_eq(key, held)) {
				then = mem[i];
				if (key_is_flt(keys[i])) then = flt_to_any(bits_to_f64(then));
				break;
			}
		}
		if (i == n) return 0;
	}
	if (!any_is_fun(then)) return 0;
	if (then_fn) *then_fn = then;
	return 1;
}

// Queues thenable assimilation for promise.
static void thenable_enqueue (i64 promise, i64 thenable, i64 then_fn) {
	promise_task *task = calloc(1, sizeof *task);
	if (!task) ally_fail("out of memory");
	task->promise = promise;
	task->thenable = thenable;
	task->then_fn = then_fn;
	if (tasks_tail) tasks_tail->link = task;
	else tasks = task;
	tasks_tail = task;
}

// Fulfills promise with value, adopts a runtime promise, or assimilates a thenable; a cycle rejects.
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
	i64 then_fn;
	if (thenable_get(value, &then_fn)) {
		thenable_enqueue(promise, value, then_fn);
		return;
	}
	promise_settle(promise, PROMISE_FULFILLED, value);
}

// Puts fiber on the resume queue.
static void fiber_wake (fiber *fiber);
// Next fiber waiting on the same promise, or NULL.
static fiber *fiber_await_next (fiber *fiber);

// Settles a pending promise and wakes its reactions and awaiters.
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

// Function object whose environment holds promise, used for then and catch.
static i64 promise_bound (i64 promise, x64 native) {
	p64 f = new_to_get(4, sizeof(i64));
	blk_kind_set(f, KIND_FUN);
	env_to_set(f, promise);
	fun_to_set(f, native);
	return fun_to_any(f);
}

// Thenable resolve callback: assimilate the settled value into the wrapper promise.
static i64 thenable_resolve (i64 arc, p64 arv, p64 art) {
	promise_resolve(env_to_get(art, i64), arc > 0 ? arv[0] : null);
	return null;
}

// Thenable reject callback: reject the wrapper promise.
static i64 thenable_reject (i64 arc, p64 arv, p64 art) {
	promise_settle(env_to_get(art, i64), PROMISE_REJECTED, arc > 0 ? arv[0] : null);
	return null;
}

// Calls thenable.then(resolve, reject) for a queued assimilation.
static void thenable_call (i64 promise, i64 thenable, i64 then_fn) {
	promise_state *state = promise_find(promise);
	if (!state || state->status != PROMISE_PENDING) return;
	i64 resolve = promise_bound(promise, thenable_resolve);
	i64 reject = promise_bound(promise, thenable_reject);
	p64 obj = any_to_obj(then_fn, 0);
	x64 native = fun_to_get(obj, x64);
	i64 raw[2] = {resolve, reject};
	p64 argv = ally_call_slot(2, raw);
	i64 recv = call_recv_get();
	call_recv_set(thenable);
	j64 jmp, *prev = ally_jmp;
	ally_jmp = &jmp;
	int threw = 0;
	i64 err = null;
	if (ally_setjmp(jmp) == 0) native(2, argv, obj);
	else {
		threw = 1;
		err = ally_err;
	}
	ally_jmp = prev;
	call_recv_set(recv);
	if (threw) {
		state = promise_find(promise);
		if (state && state->status == PROMISE_PENDING) promise_settle(promise, PROMISE_REJECTED, err);
	}
}

// promise.then: a new promise settled from the callbacks.
static i64 promise_then (i64 arc, p64 arv, p64 art);
// promise.catch: then with only a rejection callback.
static i64 promise_catch (i64 arc, p64 arv, p64 art);

// Creates a pending promise with then and catch bound to it.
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
	obj_put(obj, const_str("then"), promise_bound(promise, promise_then));
	obj_put(obj, const_str("catch"), promise_bound(promise, promise_catch));
	return promise;
}

// A promise already rejected with reason.
static i64 promise_reject_now (i64 reason) {
	i64 promise = promise_make();
	promise_settle(promise, PROMISE_REJECTED, reason);
	return promise;
}

// Attaches callbacks that settle next from promise.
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

// promise.then: a new promise settled from the callbacks.
static i64 promise_then (i64 arc, p64 arv, p64 art) {
	i64 promise = env_to_get(art, i64);
	i64 next = promise_make();
	i64 on_ok = arc > 0 ? arv[0] : IS_NIL;
	i64 on_err = arc > 1 ? arv[1] : IS_NIL;
	promise_attach(promise, on_ok, on_err, next);
	return next;
}

// promise.catch: then with only a rejection callback.
static i64 promise_catch (i64 arc, p64 arv, p64 art) {
	i64 argv[2] = {IS_NIL, arc > 0 ? arv[0] : IS_NIL};
	return promise_then(2, argv, art);
}

// Calls thenable.then(resolve, reject) for a queued assimilation.
static void thenable_call (i64 promise, i64 thenable, i64 then_fn);

// Runs one queued reaction or thenable assimilation and settles the promise it produced.
static void promise_run_task (promise_task *task) {
	if (!task->reaction) {
		thenable_call(task->promise, task->thenable, task->then_fn);
		return;
	}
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

// Resumes fibers waiting to run; true when any ran.
static int fiber_flush (void);

// Runs queued reactions, then ready fibers, until both queues are empty.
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

// Saves callee-saved registers of from and restores those of to; implemented in assembly.
void ally_ctx_switch (fiber_ctx *from, fiber_ctx *to);

struct fiber {
	fiber_ctx ctx, ret;
	char *stack;
	p64 rs, frame;
	x64 body;
	i64 arc, promise, result;
	int threw, done, gen, started, yielded, busy, resume_kind, close_pending;
	i64 resume_value, close_value;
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
// Remembers the program register stack the first time a fiber binds.
static void fiber_roots (void) {
	if (!root_ars && ars) {
		root_ars = ars;
		root_are = are;
		root_ars_end = ars_end;
	}
}

// Points the runtime registers at item's frame and the shared register stack.
static void fiber_bind (fiber *item) {
	fiber_roots();
	ars = root_ars;
	are = root_are;
	ars_end = root_ars_end;
	arv = item->rs;
	art = item->frame;
	arc = item->arc;
}

// A fiber from the idle list, or a newly allocated one with a stack and register slots.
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

// Unlinks a finished non-generator fiber and returns it to the idle list.
static void fiber_release (fiber *item) {
	if (!item || item->gen) return;
	fiber **link = &fibers;
	while (*link && *link != item) link = &(*link)->link;
	if (*link) *link = item->link;
	item->link = fiber_idle;
	fiber_idle = item;
}

// Next fiber waiting on the same promise, or NULL.
static fiber *fiber_await_next (fiber *item) {
	return item ? item->await_link : NULL;
}

// Copies the runtime registers into regs.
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

// Restores the runtime registers from regs.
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

// Scans the C stacks of the running fiber, the main stack, and every live fiber.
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

// Marks fiber promises, results, frames, and register stacks so collection keeps them.
static void fiber_scan (void) {
	for (fiber *item = fibers; item; item = item->link) {
		gc_mark(item->promise);
		gc_mark(item->result);
		if (item->frame && item->frame != are) gc_mark(sub_to_any(item->frame));
		if (item->rs) gc_scan(item->rs, item->rs + FIBER_RS);
	}
	if (main_promise) gc_mark(main_promise);
}

// Puts item on the resume queue.
static void fiber_wake (fiber *item) {
	item->await_link = NULL;
	item->resume_link = NULL;
	if (resume_tail) resume_tail->resume_link = item;
	else resume_head = item;
	resume_tail = item;
}

// Saves the main registers and switches the runtime onto item, fresh or resumed.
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

// Restores the main registers after a fiber returns.
static void fiber_leave (void) {
	fiber_now = NULL;
	fiber_load(&main_regs);
}

// Settles the fiber's promise from its result, unless it is a generator.
static void fiber_finish (fiber *item) {
	item->done = 1;
	if (item->gen || !item->promise) return;
	if (item->threw) promise_settle(item->promise, PROMISE_REJECTED, item->result);
	else promise_resolve(item->promise, item->result);
}

// Entry point of a fiber: runs its body, then switches back.
static void fiber_run (void);

// Aborts if a fiber's C stack returns; the x86 boot path plants this as the return address.
static void fiber_abort (void) __attribute__((unused));
// Aborts if a fiber's C stack returns; the x86 boot path plants this as the return address.
static void fiber_abort (void) {
	ally_fail("fiber returned");
}

// Sets item's saved context so the first switch starts fiber_run on its stack.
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

// Runs the fiber body, records a throw, then switches back to the caller.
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

// Resumes item until it yields, awaits, or finishes.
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

// Resumes fibers waiting to run; true when any ran.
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

// True when any fiber has not finished.
static int fibers_pending (void) {
	for (fiber *item = fibers; item; item = item->link) if (!item->done) return 1;
	return 0;
}

// Runs body as an async fiber and returns its result, or a promise if it awaits.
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

// Saves the running fiber and switches back to its caller.
static void fiber_suspend (void) {
	fiber *item = fiber_now;
	if (!item) ally_fail("await outside async function");
	if (!item->gen && !item->promise) item->promise = promise_make();
	fiber_save(&item->regs);
	ally_ctx_switch(&item->ctx, &item->ret);
	fiber_now = item;
	fiber_load(&item->regs);
}

// At the top level, runs the event loop until value settles; fails if nothing can settle it.
static void await_top (i64 value) {
	for (;;) {
		promise_flush();
		promise_state *state = promise_find(value);
		if (!state || state->status != PROMISE_PENDING) return;
		if (!jobs && !tasks && !resume_head) ally_fail("await of unsettled promise");
		loop_step(jobs ? -1 : 0);
	}
}

// Waits for a promise or thenable and returns its value; a rejection is thrown. Any other value is returned as is.
i64 any_to_await (i64 value) {
	if (!any_is_promise(value)) {
		i64 then_fn;
		if (!thenable_get(value, &then_fn)) {
			return value;
		}
		i64 wrapped = promise_make();
		thenable_enqueue(wrapped, value, then_fn);
		promise_flush();
		value = wrapped;
	}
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

// Allocates a fiber for body with copies of its arguments.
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

// Switches to item, fresh or resumed, then restores the previous fiber or the main registers.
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

enum { GEN_NEXT = 0, GEN_RETURN = 1, GEN_THROW = 2 };

// Fiber stored on a generator object.
static fiber *gen_fiber (i64 gen) {
	if (!any_is_gen(gen)) ally_fail("not a generator");
	return (fiber *)env_to_get(any_to_val(gen, p64), i64);
}

// Waits until item yields, finishes, or has no remaining await work.
static void gen_wait (fiber *item) {
	while (!item->done && !item->yielded) {
		promise_flush();
		if (item->done || item->yielded) break;
		loop_step(jobs ? -1 : 0);
		promise_flush();
		if (!jobs && !tasks && !resume_head && !item->done && !item->yielded) break;
	}
}

// Resumes item with kind and arg, then waits out any await.
static void gen_resume (fiber *item, int kind, i64 arg) {
	if (item->busy) ally_fail("generator already running");
	item->busy = 1;
	item->resume_kind = kind;
	item->resume_value = arg;
	item->yielded = 0;
	fiber_jump(item, !item->started);
	item->started = 1;
	gen_wait(item);
	item->busy = 0;
}

// Iterator result {value, done}.
static i64 gen_result (i64 value, int done) {
	p64 obj = json_object();
	obj_put(obj, const_str("value"), value);
	obj_put(obj, const_str("done"), var_to_any(done ? 1 : 0));
	return sub_to_any(obj);
}

// Result after a resume: throw, a yielded value, or the completed return value.
static i64 gen_after (fiber *item) {
	if (item->threw) ally_throw(item->result);
	if (item->yielded) return gen_result(item->result, 0);
	return gen_result(item->result, 1);
}

// generator.next: start or resume, delivering arg to the waiting yield.
static i64 gen_next (i64 arc, p64 arv, p64 art) {
	fiber *item = gen_fiber(env_to_get(art, i64));
	i64 arg = arc > 0 ? arv[0] : null;
	if (!item || item->done) return gen_result(null, 1);
	gen_resume(item, GEN_NEXT, arg);
	return gen_after(item);
}

// generator.return: complete with arg, running finally at a waiting yield.
static i64 gen_return (i64 arc, p64 arv, p64 art) {
	fiber *item = gen_fiber(env_to_get(art, i64));
	i64 arg = arc > 0 ? arv[0] : null;
	if (!item || item->done) return gen_result(arg, 1);
	if (!item->started) {
		item->done = 1;
		item->result = arg;
		return gen_result(arg, 1);
	}
	gen_resume(item, GEN_RETURN, arg);
	return gen_after(item);
}

// generator.throw: raise arg at a waiting yield, or to the caller before the body starts.
static i64 gen_throw (i64 arc, p64 arv, p64 art) {
	fiber *item = gen_fiber(env_to_get(art, i64));
	i64 arg = arc > 0 ? arv[0] : null;
	if (!item || item->done || !item->started) {
		if (item) {
			item->done = 1;
			item->threw = 1;
			item->result = arg;
		}
		ally_throw(arg);
	}
	gen_resume(item, GEN_THROW, arg);
	return gen_after(item);
}

// Generator object that runs body when stepped.
i64 ally_gen (x64 body, i64 arc_in, p64 arv_in, p64 art_in) {
	fiber *item = fiber_make(body, arc_in, arv_in, art_in);
	item->gen = 1;
	item->resume_value = null;
	item->close_value = null;
	p64 obj = json_object();
	env_to_set(obj, (i64)item);
	fun_to_set(obj, GEN_MARK);
	i64 gen = sub_to_any(obj);
	obj_put(obj, const_str("next"), promise_bound(gen, gen_next));
	obj_put(obj, const_str("return"), promise_bound(gen, gen_return));
	obj_put(obj, const_str("throw"), promise_bound(gen, gen_throw));
	return gen;
}

// Yields value from the running generator.
i64 any_to_yield (i64 value) {
	if (!fiber_now || !fiber_now->gen) ally_fail("yield outside generator");
	fiber_now->yielded = 1;
	fiber_now->result = value;
	fiber_suspend();
	fiber_now->yielded = 0;
	int kind = fiber_now->resume_kind;
	i64 sent = fiber_now->resume_value;
	fiber_now->resume_kind = GEN_NEXT;
	if (kind == GEN_THROW) ally_throw(sent);
	if (kind == GEN_RETURN) {
		fiber_now->close_pending = 1;
		fiber_now->close_value = sent;
	}
	return sent;
}

// True when generator.return asked this yield to complete; clears that request.
int gen_close_pending (void) {
	if (!fiber_now || !fiber_now->close_pending) return 0;
	fiber_now->close_pending = 0;
	return 1;
}

// The value generator.return passed, used after gen_close_pending.
i64 gen_close_value (void) {
	return fiber_now ? fiber_now->close_value : null;
}

// Steps gen: stores a yielded value in *out and returns 1, or returns 0 when it is done.
i64 gen_to_step (i64 gen, i64 *out) {
	fiber *item = gen_fiber(gen);
	if (!item || item->done) return 0;
	gen_resume(item, GEN_NEXT, null);
	if (item->threw) ally_throw(item->result);
	if (item->yielded) {
		if (out) *out = item->result;
		return 1;
	}
	return 0;
}

// Starts body as the main async function.
void ally_main (x64 body) {
	main_promise = ally_async(body, 0, NULL, art);
}

// Named field of an object, or null when container is not an object or the field is absent.
static i64 obj_field (i64 container, const char *name) {
	if (!any_is_sub(container)) return IS_NIL;
	p64 slot = NULL;
	i64 pos = -1;
	p64 obj = any_to_obj(container, 0);
	return any_to_key_wide(const_str(name), container, &slot, obj, &pos, 0, 0);
}

// True when url starts with http:// or https://.
static int fetch_http_url (const char *url) {
	return strncmp(url, "http://", 7) == 0 || strncmp(url, "https://", 8) == 0;
}

// Reads path into a malloc'd buffer and sets *length; NULL on failure.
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

// Lowercases name in place.
static void fetch_header_name (char *name) {
	for (char *p = name; *p; p++) *p = (char)tolower((unsigned char)*p);
}

// End of the current line, without CR; *next is the start of the following line.
static const char *fetch_line_end (const char *line, const char *end, const char **next) {
	const char *nl = memchr(line, '\n', (size_t)(end - line));
	const char *stop = nl ? nl : end;
	if (stop > line && stop[-1] == '\r') stop--;
	*next = nl ? nl + 1 : end;
	return stop;
}

// Header object from the last HTTP header block in raw.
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
				char name_stack[128];
				char *name = nlen < sizeof name_stack ? name_stack : malloc(nlen + 1);
				if (!name) ally_fail("out of memory");
				memcpy(name, line, nlen);
				name[nlen] = 0;
				fetch_header_name(name);
				const char *val = colon + 1;
				while (val < stop && (*val == ' ' || *val == '\t')) val++;
				i64 key = mkcstr(name);
				i64 prev = obj_field(sub_to_any(obj), name);
				i64 value = mkutf8((const unsigned char *)val, (size_t)(stop - val));
				if (any_is_str(prev)) value = str_cat(str_cat(prev, mkcstr(", ")), value);
				obj_put(obj, key, value);
				if (name != name_stack) free(name);
			}
		}
		line = next;
	}
	return sub_to_any(obj);
}

// Fetch job whose pipe is fd, or NULL.
static fetch_job *fetch_job_by_pipe (int fd) {
	for (fetch_job *job = jobs; job; job = job->link) if (job->pipe_fd == fd) return job;
	return NULL;
}

// Fetch job whose curl pid is pid, or NULL.
static fetch_job *fetch_job_by_pid (pid_t pid) {
	for (fetch_job *job = jobs; job; job = job->link) if (job->pid == pid) return job;
	return NULL;
}

// Closes a fetch job, deletes its temp files, and unlinks it from the job list.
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

// Reads whatever curl has written to the job pipe into job->record.
static void fetch_job_read (fetch_job *job) {
	for (;;) {
		if (job->used + 1 >= sizeof job->record) break;
		ssize_t got = read(job->pipe_fd, job->record + job->used, sizeof job->record - 1 - job->used);
		if (got > 0) { job->used += (size_t)got; continue; }
		break;
	}
	job->record[job->used] = 0;
}

// When curl has exited, settles the fetch promise from the temp files, or rejects.
static void fetch_job_finish (fetch_job *job) {
	fetch_job_read(job);
	if (!job->exited) {
		int wait_status = 0;
		pid_t got = waitpid(job->pid, &wait_status, WNOHANG);
		if (got == 0) return;
		job->exited = 1;
		job->status = WIFEXITED(wait_status) ? WEXITSTATUS(wait_status) : 1;
	}
	size_t hdr_len = 0;
	unsigned char *hdr = NULL;
	i64 body = IS_NIL;
	char *final_url = NULL;
	int code = 0;
	if (job->status == 0) {
		char *space = strrchr(job->record, ' ');
		if (space && space[1]) {
			*space = 0;
			code = atoi(space + 1);
			final_url = job->record;
			hdr = fetch_read(job->hdr_tmp, &hdr_len);
			body = file_read_str(job->out_tmp);
		}
	}
	if (!final_url || !fetch_http_url(final_url) || !hdr || body == IS_NIL || code < 100) {
		free(hdr);
		promise_settle(job->promise, PROMISE_REJECTED, mkcstr("fetch failed"));
		fetch_job_drop(job);
		return;
	}
	p64 res = json_object();
	obj_put(res, const_str("ok"), var_to_any(code >= 200 && code <= 299));
	obj_put(res, const_str("status"), any_to_dec(code, 0));
	obj_put(res, const_str("url"), mkutf8((const unsigned char *)final_url, strlen(final_url)));
	obj_put(res, const_str("body"), body);
	obj_put(res, const_str("headers"), fetch_headers(hdr, hdr_len));
	free(hdr);
	promise_settle(job->promise, PROMISE_FULFILLED, sub_to_any(res));
	fetch_job_drop(job);
}

// net.fetch: starts curl and returns a promise for {ok, status, url, body, headers}.
static i64 net_fetch (i64 arc, p64 arv, p64 art) {
	(void)art;
	i64 reason = mkcstr("fetch failed");
	if (arc < 1 || !any_is_str(arv[0])) return promise_reject_now(reason);
	char url_stack[5], *url_copy = NULL;
	const char *url = str_cpath(arv[0], url_stack, &url_copy);
	if (!url || !fetch_http_url(url)) { free(url_copy); return promise_reject_now(reason); }

	char method_stack[5], *method_copy = NULL;
	const char *method = NULL;
	s32 body = NULL;
	u08 body_one[4];
	i64 body_len = 0;
	i64 headers = IS_NIL;
	if (arc > 1 && arv[1] != IS_NIL) {
		if (!any_is_sub(arv[1])) { free(url_copy); return promise_reject_now(reason); }
		i64 method_v = obj_field(arv[1], "method");
		if (method_v != IS_NIL) {
			method = str_cpath(method_v, method_stack, &method_copy);
			if (!method || !method[0]) { free(url_copy); free(method_copy); return promise_reject_now(reason); }
		}
		i64 body_v = obj_field(arv[1], "body");
		if (body_v != IS_NIL) {
			if (!any_is_str(body_v)) { free(url_copy); free(method_copy); return promise_reject_now(reason); }
			body = str_bytes(body_v, body_one, &body_len);
		}
		headers = obj_field(arv[1], "headers");
		if (headers != IS_NIL && !any_is_sub(headers)) {
			free(url_copy); free(method_copy); return promise_reject_now(reason);
		}
	}

	fetch_job *job = calloc(1, sizeof *job);
	if (!job) { free(url_copy); free(method_copy); return promise_reject_now(reason); }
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
		free(job); free(url_copy); free(method_copy);
		return promise_reject_now(reason);
	}
	if (body && body_len && write(body_fd, body, (size_t)body_len) != (ssize_t)body_len) {
		close(body_fd); close(out_fd); close(hdr_fd);
		unlink(job->body_tmp); unlink(job->out_tmp); unlink(job->hdr_tmp);
		free(job); free(url_copy); free(method_copy);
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
			u08 kone[4], vone[4];
			i64 kn, vn;
			s32 kb = str_bytes(key_raw(keys[i]), kone, &kn);
			s32 vb = str_bytes(mem[i], vone, &vn);
			char *line = malloc((size_t)kn + 2 + (size_t)vn + 1);
			if (!line) ally_fail("out of memory");
			if (kn) memcpy(line, kb, (size_t)kn);
			line[kn] = ':';
			line[kn + 1] = ' ';
			if (vn) memcpy(line + kn + 2, vb, (size_t)vn);
			line[kn + 2 + vn] = 0;
			job->header_args[job->header_count++] = line;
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
	free(url_copy); free(method_copy);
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

// Throws "serve failed".
static void serve_fail (void) {
	ally_throw(mkcstr("serve failed"));
}

// Puts fd in non-blocking mode; false on failure.
static int serve_nonblock (int fd) {
	int flags = fcntl(fd, F_GETFL, 0);
	return flags >= 0 && fcntl(fd, F_SETFL, flags | O_NONBLOCK) == 0;
}

// Grows *buf so it can hold need bytes; false if realloc fails.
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

// Drops conn from the kqueue, closes its socket, and frees it.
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

// Reason phrase for an HTTP status.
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

// True when the nlen bytes of name equal want, ignoring ASCII case.
static int serve_header_eq (const char *name, size_t nlen, const char *want) {
	size_t i = 0;
	for (; i < nlen && want[i]; i++) {
		if (tolower((unsigned char)name[i]) != (unsigned char)want[i]) return 0;
	}
	return i == nlen && want[i] == 0;
}

// Calls fun with argv; a throw sets serve_threw and returns the thrown value.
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

// Appends n bytes to conn's output buffer; false if it cannot grow.
static int serve_out (serve_conn *conn, const void *data, size_t n) {
	if (!serve_grow(&conn->out, &conn->out_cap, conn->out_len + n)) return 0;
	memcpy(conn->out + conn->out_len, data, n);
	conn->out_len += n;
	return 1;
}

// Appends text to conn's output buffer.
static int serve_outs (serve_conn *conn, const char *text) {
	return serve_out(conn, text, strlen(text));
}

// Pointer just past the header terminator, or NULL when the headers are incomplete.
static unsigned char *serve_headers_end (unsigned char *buf, size_t len) {
	for (size_t i = 0; i + 3 < len; i++) {
		if (buf[i] == '\r' && buf[i + 1] == '\n' && buf[i + 2] == '\r' && buf[i + 3] == '\n') return buf + i + 4;
	}
	for (size_t i = 0; i + 1 < len; i++) {
		if (buf[i] == '\n' && buf[i + 1] == '\n') return buf + i + 2;
	}
	return NULL;
}

// Parses one request from conn->in: 1 when ready, 0 when more bytes are needed, -1 on error.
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
			char name_stack[128];
			char *name = nlen < sizeof name_stack ? name_stack : malloc(nlen + 1);
			if (!name) { *status_out = 500; return -1; }
			memcpy(name, cur, nlen);
			name[nlen] = 0;
			for (char *p = name; *p; p++) *p = (char)tolower((unsigned char)*p);
			obj_put(headers, mkcstr(name), mkutf8((const unsigned char *)val, vlen));
			if (name != name_stack) free(name);
		}
		cur = nl + 1;
	}
	if (!saw_length) content_length = 0;
	if (conn->in_len < header_len + content_length) return 0;

	p64 req = json_object();
	obj_put(req, const_str("method"), mkutf8((const unsigned char *)line, method_len));
	obj_put(req, const_str("path"), mkutf8((const unsigned char *)sp1 + 1, path_len));
	char url[1024];
	const char *authority = host[0] ? host : serve_host;
	snprintf(url, sizeof url, "http://%s%.*s", authority, (int)path_len, sp1 + 1);
	if (!host[0] && !strchr(serve_host, ':')) {
		snprintf(url, sizeof url, "http://%s:%d%.*s", serve_host, serve_port, (int)path_len, sp1 + 1);
	}
	obj_put(req, const_str("url"), mkcstr(url));
	obj_put(req, const_str("headers"), sub_to_any(headers));
	obj_put(req, const_str("body"), mkutf8(conn->in + header_len, content_length));
	conn->keep = keep;
	*req_out = sub_to_any(req);
	*used_out = header_len + content_length;
	return 1;
}

// Builds an HTTP response in conn's output buffer; false if that buffer cannot grow.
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
			u08 kone[4], vone[4];
			i64 kn, vn;
			s32 kb = str_bytes(key_raw(keys[i]), kone, &kn);
			s32 vb = str_bytes(mem[i], vone, &vn);
			if (serve_header_eq((const char *)kb, (size_t)kn, "content-type")) saw_type = 1;
			if (serve_header_eq((const char *)kb, (size_t)kn, "content-length")) saw_length = 1;
			if (serve_header_eq((const char *)kb, (size_t)kn, "connection")) saw_connection = 1;
			int ok = serve_out(conn, kb, (size_t)kn) && serve_outs(conn, ": ") && serve_out(conn, vb, (size_t)vn) && serve_outs(conn, "\r\n");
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

// Turns a handler result or throw into an HTTP response on conn.
static int serve_reply (serve_conn *conn, i64 result, int threw) {
	int status = 200;
	i64 headers = IS_NIL;
	unsigned char *body = NULL;
	size_t body_len = 0;
	u08 body_one[4];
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
			i64 n;
			body = str_bytes(result, body_one, &n);
			body_len = (size_t)n;
		} else if (any_is_sub(result)) {
			i64 status_v = obj_field(result, "status");
			if (status_v != IS_NIL && !any_is_nan(status_v)) status = (int)any_to_f64(status_v);
			if (status < 100 || status > 999) status = 200;
			headers = obj_field(result, "headers");
			i64 body_v = obj_field(result, "body");
			if (any_is_str(body_v)) {
				i64 n;
				body = str_bytes(body_v, body_one, &n);
				body_len = (size_t)n;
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
	return serve_write_response(conn, status, headers, body ? body : (unsigned char *)"", body_len);
}

// Sends pending output; false when the connection should close.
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

// Handles complete requests already in conn->in; false when the connection should close.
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

// Listening socket bound to host and port, or -1 on failure.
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

// Waits for kqueue events and handles fetch jobs, accepts, reads, and writes.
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

// Runs the event loop until no fetch, promise, or fiber work remains, then throws an unhandled rejection.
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

// net.serve: listens and never returns while the server runs; throws when it cannot start.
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
			char host_stack[5], *host_copy = NULL;
			const char *host = str_cpath(host_v, host_stack, &host_copy);
			if (!host || !host[0] || strlen(host) >= sizeof serve_host) { free(host_copy); serve_fail(); }
			snprintf(serve_host, sizeof serve_host, "%s", host);
			free(host_copy);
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
		obj_put(info, const_str("hostname"), mkcstr(serve_host));
		obj_put(info, const_str("port"), any_to_dec(serve_port, 0));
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

// The net module object: stringify, parse, fetch, and serve.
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

// The date module object, with now.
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

// Records the monotonic clock origin the first time it is called.
static void performance_start (void) {
	if (performance_ready) return;
	clock_gettime(CLOCK_MONOTONIC, &performance_origin);
	performance_ready = 1;
}

// performance.now: monotonic milliseconds since the origin, as DEC64.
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

// The performance module object, with now.
i64 mod_performance (void) {
	static i64 module = 0;
	if (module) return module;
	performance_start();
	static const char *names[] = {"now"};
	static x64 natives[] = {performance_now};
	module = mod_object(1, names, natives);
	return module;
}

// regex interpreter: bytecode from the compile-time helper, UTF-8 subjects, JavaScript backtracking
#if defined(ALLY_NEON)
#define REX_NEON 1
#define REX_VECTOR 1
#elif !defined(__TINYC__) && (defined(__SSE2__) || defined(__AVX2__))
#define REX_SSE2 1
#define REX_VECTOR 1
#elif !defined(__TINYC__) && (defined(__clang__) || defined(__GNUC__))
#define REX_GENERIC 1
#define REX_VECTOR 1
#endif

typedef struct {
	i64 pc, pos;
	i64 undo;
	i64 lower;
	i64 repeat;
} RexFrame;

typedef struct {
	i64 kind, pc, a, b;
} RexDop;

enum { RF_ANY, RF_ONE, RF_FOLD, RF_RANGE, RF_SET, RF_BITMAP };

// Immutable analysis emitted with each regex. All fields are 64-bit words.
typedef struct {
	i64 anchored, boundary, fixed, literal;
	i64 filter;
	i64 offset, minlen;
	i64 a, b;
	i64 nset;
	i64 set[8];
	i64 bitmap[2];
	i64 nonascii;
	i64 nalt;
	i64 alt[16];
	i64 alt_next[16];
	i64 deterministic;
	i64 ndops;
	i64 delimited;
	i64 delim_atom;
	i64 delim;
	i64 p1, p2;
	i64 dops;
	i64 behind;
	i64 nbehind;
	i64 alt_dispatch;
} RexInfo;

typedef struct {
	const i64 *code;
	i64 ncode;
	const u08 *s;
	i64 n;
	i64 flags;
	i64 ncap;
	i64 nquant;
	i64 *caps;
	i64 *prog;
	i64 steps;
	RexFrame *stack;
	i64 sp, scap;
	i64 behind_end;
	int stop_ret;
	int limited;
	i64 *arena;
	i64 atop, acap;
	i64 *scratch;
	i64 scratch_top, scratch_cap;
	i64 delim_cache;
	const RexInfo *info;
	i64 local_caps[8];
	i64 local_prog[8];
	RexFrame local_stack[32];
	i64 local_arena[128];
	i64 local_scratch[32];
} RexMatch;

// BMP uppercase of ch, or ch when the table has no single-unit mapping.
static c32 rex_upper (c32 ch) {
	if (ch > 0xFFFF) return ch;
	i64 lo = 0, hi = REX_UPPER_N;
	while (lo < hi) {
		i64 mid = (lo + hi) / 2;
		u16 from = rex_upper_from[mid];
		if (from < (u16)ch) lo = mid + 1;
		else if (from > (u16)ch) hi = mid;
		else return rex_upper_to[mid];
	}
	return ch;
}

// Case fold for the i flag. ASCII letters fold in place; a non-ASCII unit folds only when its uppercase stays non-ASCII.
static inline __attribute__((always_inline)) c32 rex_fold (c32 ch) {
	if (ch < 128) return (ch >= 'a' && ch <= 'z') ? ch - 32 : ch;
	c32 up = rex_upper(ch);
	if (up < 128) return ch;
	return up;
}

// Canonicalize a unit when the i flag is set.
static inline __attribute__((always_inline)) c32 rex_canon (c32 ch, i64 flags) {
	return (flags & REX_FLAG_I) ? rex_fold(ch) : ch;
}

// Line terminator.
static int rex_line (c32 ch) {
	return ch == 10 || ch == 13 || ch == 0x2028 || ch == 0x2029;
}

// Word unit for \b: ASCII letter, digit, or underscore.
static int rex_word (c32 ch) {
	return (ch >= '0' && ch <= '9') || (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || ch == '_';
}

// Scalar at byte i, and its UTF-8 width. ASCII stays one byte.
static inline __attribute__((always_inline)) c32 rex_ch (const u08 *s, i64 n, i64 i, i64 *w) {
	u08 b = s[i];
	if (__builtin_expect(b < 0x80, 1)) { *w = 1; return b; }
	c32 cp;
	*w = utf8_get(s, n, i, &cp);
	return cp;
}

// Scalar that ends at byte i. Continuation bytes walk back to the lead byte.
static inline __attribute__((always_inline)) c32 rex_ch_before (const u08 *s, i64 i) {
	i64 j = i - 1;
	while (j > 0 && (s[j] & 0xC0) == 0x80) j--;
	i64 w;
	return rex_ch(s, i, j, &w);
}

// Next scalar boundary at or after i.
static inline __attribute__((always_inline)) i64 rex_align (const u08 *s, i64 n, i64 i) {
	while (i < n && (s[i] & 0xC0) == 0x80) i++;
	return i;
}

// UTF-8 bytes of one scalar. A surrogate cannot appear in a stored string.
static inline __attribute__((always_inline)) i64 rex_utf8_len (c32 cp) {
	if (cp >= 0xD800 && cp <= 0xDFFF) return -1;
	if (cp < 0x80) return 1;
	if (cp < 0x800) return 2;
	if (cp < 0x10000) return 3;
	return 4;
}

// Mark the match as over the step or stack limit.
static void rex_limit (RexMatch *m) {
	m->limited = 1;
}

// Drop backtrack frames down to base.
static inline void rex_drop (RexMatch *m, i64 base) {
	m->sp = base;
	// A successful lookaround keeps its captures, which an enclosing choice may still need to undo.
	if (base == 0) m->atop = 0;
}

// Grow the backtrack stack and undo arena. Returns 0 when the match hits a limit.
static __attribute__((noinline)) int rex_grow (RexMatch *m, i64 need) {
	if (m->sp + 1 > m->scap) {
		i64 next = m->scap * 2;
		if (next > REX_STACK_LIMIT) next = REX_STACK_LIMIT;
		RexFrame *grown;
		if (m->stack == m->local_stack) {
			grown = malloc((size_t)next * sizeof(RexFrame));
			if (grown) memcpy(grown, m->stack, (size_t)m->sp * sizeof(RexFrame));
		} else grown = realloc(m->stack, (size_t)next * sizeof(RexFrame));
		if (!grown) { rex_limit(m); return 0; }
		m->stack = grown;
		m->scap = next;
	}
	if (m->atop + need > m->acap) {
		i64 next = m->acap * 2;
		while (next < m->atop + need) next *= 2;
		i64 *grown;
		if (m->arena == m->local_arena) {
			grown = malloc((size_t)next * sizeof(i64));
			if (grown) memcpy(grown, m->arena, (size_t)m->atop * sizeof(i64));
		} else grown = realloc(m->arena, (size_t)next * sizeof(i64));
		if (!grown) { rex_limit(m); return 0; }
		m->arena = grown;
		m->acap = next;
	}
	return 1;
}

// Push a backtrack frame, remembering the undo-arena top.
static inline __attribute__((always_inline)) void rex_push_frame (RexMatch *m, i64 pc, i64 pos, i64 lower, i64 repeat) {
	if (m->limited) return;
	if (m->sp + 1 > REX_STACK_LIMIT) { rex_limit(m); return; }
	if (__builtin_expect(m->sp + 1 > m->scap, 0)) {
		if (!rex_grow(m, 0)) return;
	}
	RexFrame *f = &m->stack[m->sp++];
	f->pc = pc;
	f->pos = pos;
	f->undo = m->atop;
	f->lower = lower;
	f->repeat = repeat;
}

// Write a capture or quantifier slot, recording the old value so a failed branch can restore it.
static inline __attribute__((always_inline)) void rex_set (RexMatch *m, i64 index, i64 value) {
	i64 *slot = index >= 0 ? &m->caps[index] : &m->prog[-index - 1];
	if (*slot == value) return;
	if (m->sp) {
		if (__builtin_expect(m->atop + 2 > m->acap, 0)) {
			if (!rex_grow(m, 2)) return;
		}
		m->arena[m->atop++] = index;
		m->arena[m->atop++] = *slot;
	}
	*slot = value;
}

// Pop a backtrack frame, restore captures written since it was pushed, and step a repeat frame back one unit.
static int rex_pop (RexMatch *m, i64 *pc, i64 *pos) {
	if (!m->sp || m->limited) return 0;
	if (++m->steps > REX_STEP_LIMIT) { rex_limit(m); return 0; }
	RexFrame *f = &m->stack[m->sp - 1];
	*pc = f->pc;
	*pos = f->pos;
	while (m->atop > f->undo) {
		i64 old = m->arena[--m->atop];
		i64 index = m->arena[--m->atop];
		if (index >= 0) m->caps[index] = old;
		else m->prog[-index - 1] = old;
	}
	if (f->repeat && f->pos > f->lower) f->pos--;
	else m->sp--;
	return 1;
}

// Save the state surrounding a lookaround on a reusable scratch stack.
static i64 rex_save_state (RexMatch *m) {
	i64 nc = (m->ncap + 1) * 2;
	i64 need = nc + m->nquant;
	i64 base = m->scratch_top;
	if (base + need > m->scratch_cap) {
		i64 next = m->scratch_cap * 2;
		while (next < base + need) next *= 2;
		i64 *grown;
		if (m->scratch == m->local_scratch) {
			grown = malloc((size_t)next * sizeof(i64));
			if (grown) memcpy(grown, m->scratch, (size_t)base * sizeof(i64));
		} else grown = realloc(m->scratch, (size_t)next * sizeof(i64));
		if (!grown) { rex_limit(m); return -1; }
		m->scratch = grown;
		m->scratch_cap = next;
	}
	memcpy(m->scratch + base, m->caps, (size_t)nc * sizeof(i64));
	if (m->nquant) memcpy(m->scratch + base + nc, m->prog, (size_t)m->nquant * sizeof(i64));
	m->scratch_top += need;
	return base;
}

// Restore the snapshot taken by rex_save_state.
static void rex_restore_state (RexMatch *m, i64 base) {
	i64 nc = (m->ncap + 1) * 2;
	for (i64 i = 0; i < nc; i++) rex_set(m, i, m->scratch[base + i]);
	for (i64 i = 0; i < m->nquant; i++) rex_set(m, -i - 1, m->scratch[base + nc + i]);
}

// Whether ch is in the class at pc. ASCII units use the bitmap rex_prepare appended.
static inline __attribute__((always_inline)) int rex_class_has (const i64 *code, i64 pc, c32 ch, i64 flags) {
	i64 nranges = code[pc + 3];
	i64 bits_at = pc + 4 + nranges * 2;
	if (ch < 128) {
		u64 bits = (u64)code[bits_at + (ch >> 6)];
		return (int)((bits >> (ch & 63)) & 1);
	}
	i64 negated = code[pc + 2];
	int hit = 0;
	// Case-insensitive classes are normalized to their matching characters at compile time.
	(void)flags;
	for (i64 i = 0; i < nranges; i++) {
		i64 lo = code[pc + 4 + i * 2], hi = code[pc + 5 + i * 2];
		if ((i64)ch < lo) break;
		if ((i64)ch <= hi) { hit = 1; break; }
	}
	return negated ? !hit : hit;
}

// Bytecode length of a one-unit atom, or 0.
static inline i64 rex_atom_len(const i64 *c, i64 p) {
	if (c[p] == REX_CHAR) return 2;
	if (c[p] == REX_ANY) return 1;
	if (c[p] == REX_CLASS) return c[p+1];
	return 0;
}

// Whether the atom at p matches ch.
static inline __attribute__((always_inline)) int rex_atom_match(RexMatch *m, i64 p, c32 ch) {
	const i64 *c = m->code;
	if (c[p] == REX_CHAR) {
		if (!(m->flags & REX_FLAG_I)) return ch == (c32)c[p+1];
		return rex_canon(ch, m->flags) == rex_canon((c32)c[p+1], m->flags);
	}
	if (c[p] == REX_CLASS) {
		if (!(m->flags & REX_FLAG_I) && c[p+3] == 1 && !c[p+2])
			return (i64)ch >= c[p+4] && (i64)ch <= c[p+5];
		return rex_class_has(c, p, ch, m->flags);
	}
	return (m->flags & REX_FLAG_S) || !rex_line(ch);
}

// Whether ch is in the analysis bitmap of possible first units.
static inline int rex_bitmap_has (const RexInfo *r, c32 ch) {
	return (int)(((u64)r->bitmap[ch >> 6] >> (ch & 63)) & 1);
}

// Record a possible first unit.
static void rex_add_char (RexInfo *r, c32 ch) {
	if (ch < 128) r->bitmap[ch >> 6] = (i64)((u64)r->bitmap[ch >> 6] | (1ULL << (ch & 63)));
	else r->nonascii = 1;
	if (r->nset > 8) return;
	for (int i = 0; i < r->nset; i++) if (r->set[i] == ch) return;
	if (r->nset < 8) r->set[r->nset++] = ch;
	else r->nset = 9;
}

// Record the units an atom can start with.
static void rex_add_atom (RexInfo *r, const i64 *c, i64 p, i64 flags) {
	if (c[p] == REX_CHAR) {
		rex_add_char(r, rex_canon((c32)c[p+1], flags));
	} else if (c[p] == REX_CLASS) {
		if (flags & REX_FLAG_I) {
			// Store canonical characters so the common filter can fold its input.
			for (c32 ch = 0; ch < 128; ch++) {
				if (rex_class_has(c, p, ch, flags)) rex_add_char(r, rex_fold(ch));
			}
			if (c[p+2]) r->nonascii = 1;
			else for (i64 i = 0; i < c[p+3]; i++) if (c[p+5+2*i] >= 128) r->nonascii = 1;
			return;
		}
		for (c32 ch = 0; ch < 128; ch++) {
			if (rex_class_has(c, p, ch, flags)) rex_add_char(r, ch);
		}
		if (c[p+2]) r->nonascii = 1;
		else for (i64 i = 0; i < c[p+3]; i++) if (c[p+5+2*i] >= 128) r->nonascii = 1;
	} else r->filter = RF_ANY;
}

// Collect possible first units of the pattern from pc.
static void rex_first(RexInfo *r, const i64 *c, i64 p, i64 flags, int depth, int *budget) {
	if (depth > 64 || --*budget < 0) { r->filter = RF_ANY; return; }
	for (;;) {
		if (r->filter == RF_ANY) return;
		switch (c[p]) {
		case REX_CHAR: case REX_CLASS: case REX_ANY:
			rex_add_atom(r, c, p, flags); return;
		case REX_SAVE: case REX_PROGSAVE:
			p += 2; break;
		case REX_BOL: case REX_WORDB: case REX_NWORDB: case REX_EOL:
			p++; break;
		case REX_JMP:
			p = c[p+1]; break;
		case REX_SPLIT:
			rex_first(r, c, c[p+1], flags, depth+1, budget);
			rex_first(r, c, c[p+2], flags, depth+1, budget);
			return;
		case REX_LOOK: case REX_BEHIND:
			p = c[p+1]; break;
		default:
			r->filter = RF_ANY; return;
		}
	}
}

// Whether every alternative begins with assertion.
static int rex_all_leading(const i64 *c, i64 p, int assertion, int depth, int *budget) {
	if (depth > 32 || --*budget < 0) return 0;
	for (;;) {
		if (c[p] == assertion) return 1;
		if (c[p] == REX_SAVE || c[p] == REX_PROGSAVE) { p += 2; continue; }
		if (c[p] == REX_JMP) { p = c[p+1]; continue; }
		if (c[p] == REX_SPLIT)
			return rex_all_leading(c, c[p+1], assertion, depth+1, budget) &&
			       rex_all_leading(c, c[p+2], assertion, depth+1, budget);
		return 0;
	}
}

// Choose a first-unit filter from the collected units.
static void rex_set_filter(RexInfo *r, const i64 *c, i64 p, i64 flags) {
	r->filter = RF_BITMAP;
	r->nset = 0;
	memset(r->bitmap, 0, sizeof r->bitmap);
	r->nonascii = 0;
	if (p >= 0) rex_add_atom(r, c, p, flags);
	else { int budget = 4096; rex_first(r, c, 0, flags, 0, &budget); }
	if (r->filter == RF_ANY) return;
	if (r->nset == 1) {
		r->a = r->set[0];
		r->filter = ((flags & REX_FLAG_I) && r->a >= 'A' && r->a <= 'Z') ? RF_FOLD : RF_ONE;
	} else if (p >= 0 && c[p] == REX_CLASS && !(flags & REX_FLAG_I) && !c[p+2] && c[p+3] == 1) {
		r->filter = RF_RANGE;
		r->a = (c32)c[p+4];
		r->b = (c32)c[p+5];
	} else if (r->nset > 1 && r->nset <= 8) {
		r->filter = RF_SET;
	}
}

// A greedy or lazy loop over one atom.
static int rex_simple_loop(const i64 *c, i64 p, i64 *atom, i64 *done) {
	if (c[p] != REX_SPLIT || c[p+1] != p+3) return 0;
	i64 a = p+3;
	i64 len = rex_atom_len(c, a);
	if (!len) return 0;
	i64 l = a + len;
	if (c[l] != REX_PROGLOOP || c[l+2] != p || c[l+3] != c[p+2]) return 0;
	*atom = a;
	*done = c[p+2];
	return 1;
}

// Whether two atoms match the same units.
static int rex_same_atom(const i64 *c, i64 a, i64 b) {
	i64 n = rex_atom_len(c, a);
	return n && n == rex_atom_len(c, b) && memcmp(c+a, c+b, (size_t)n*sizeof(i64)) == 0;
}

// Consume a possessive repetition of one atom.
static int rex_possessive(RexMatch *m, i64 atom, i64 p) {
	const i64 *c = m->code;
	while (c[p] == REX_SAVE) p += 2;
	if (c[p] == REX_MATCH || c[p] == REX_LOOKRET) return 1;
	if (c[p] == REX_EOL && !(m->flags & REX_FLAG_M) && c[p+1] == REX_MATCH) return 1;
	if (c[p] == REX_CHAR) {
		c32 ch = (c32)c[p+1];
		if (!(m->flags & REX_FLAG_I)) return !rex_atom_match(m, atom, ch);
		if (c[atom] == REX_CHAR)
			return rex_canon(ch, m->flags) != rex_canon((c32)c[atom+1], m->flags);
		if (c[atom] == REX_CLASS && ch < 128) {
			c32 upper = rex_fold(ch);
			c32 lower = (upper >= 'A' && upper <= 'Z') ? upper + 32 : upper;
			return !rex_class_has(c, atom, upper, m->flags) && !rex_class_has(c, atom, lower, m->flags);
		}
	}
	return 0;
}


// Fill RexInfo: anchors, first-unit filter, literal prefix, and a deterministic opcode list when the pattern allows it.
static void rex_analyze (RexMatch *m, RexInfo *r, RexDop *out) {
	const i64 *c = m->code;
	memset(r, 0, sizeof *r);
	int budget1 = 4096, budget2 = 4096;
	r->anchored = !(m->flags & REX_FLAG_M) && rex_all_leading(c, 0, REX_BOL, 0, &budget1);
	r->boundary = rex_all_leading(c, 0, REX_WORDB, 0, &budget2);

	i64 p = 0, offset = 0, best = -1;
	int bestscore = -1;
	for (;;) {
		i64 op = c[p];
		if (op == REX_SAVE || op == REX_PROGSAVE) { p += 2; continue; }
		if (op == REX_BOL || op == REX_WORDB || op == REX_NWORDB) { p++; continue; }
		if (op == REX_LOOK || op == REX_BEHIND) {
			if (offset == 0) { p = c[p+1]; continue; }
			break;
		}
		i64 len = rex_atom_len(c, p);
		if (!len) break;
		int score = 1;
		if (op == REX_CHAR) {
			c32 ch = (c32)c[p+1];
			score = rex_word(ch) ? 80 : 100;
		} else if (op == REX_CLASS && c[p+3] == 1 && !c[p+2]) {
			i64 width = c[p+5] - c[p+4] + 1;
			score = width <= 10 ? 40 : width <= 30 ? 20 : 5;
		}
		if (score > bestscore) { bestscore = score; best = p; r->offset = offset; }
		offset++;
		p += len;
	}
	r->minlen = offset;
	rex_set_filter(r, c, best, m->flags);

	// Straight-line patterns can execute without backtracking.
	r->fixed = 1;
	r->literal = m->ncap == 0;
	i64 lit = 0;
	for (p = 0; c[p] != REX_MATCH; ) {
		i64 len = rex_atom_len(c, p);
		if (len) {
			if (c[p] != REX_CHAR) r->literal = 0;
			lit++;
			p += len;
		} else {
			r->literal = 0;
			if (c[p] == REX_SAVE) p += 2;
			else if (c[p] >= REX_BOL && c[p] <= REX_NWORDB) p++;
			else { r->fixed = 0; break; }
		}
	}
	if (!r->fixed || !lit) r->literal = 0;

	// Alternation consisting entirely of literal branches.
	if (c[0] == REX_SPLIT && m->ncap == 0) {
		p = 0;
		int ok = 1;
		for (;;) {
			if (r->nalt == 16) { ok = 0; break; }
			int split = c[p] == REX_SPLIT;
			i64 q = split ? c[p+1] : p;
			r->alt[r->nalt++] = q;
			if (c[q] != REX_CHAR) { ok = 0; break; }
			while (c[q] == REX_CHAR) q += 2;
			if (split) {
				if (c[q] != REX_JMP || c[c[q+1]] != REX_MATCH) { ok = 0; break; }
				p = c[p+2];
			} else {
				if (c[q] != REX_MATCH) ok = 0;
				break;
			}
		}
		if (!ok) r->nalt = 0;
	}

	// Compile deterministic sequences, including possessive repetitions and backreferences.
	{
		i64 q = 0;
		int ok = 1;
		while (c[q] != REX_MATCH) {
			int k = (int)r->ndops++;
			i64 op = c[q];
			RexDop dummy;
			RexDop *d = out ? &out[k] : &dummy;
			d->pc = q;
			if (op == REX_CHAR) {
				d->kind = 1; d->a = c[q+1]; q += 2;
			} else if (op == REX_CLASS && !(m->flags & REX_FLAG_I) && !c[q+2] && c[q+3] == 1) {
				d->kind = 2; d->a = c[q+4]; d->b = c[q+5]; q += c[q+1];
			} else if (op == REX_CLASS || op == REX_ANY) {
				d->kind = 3; q += rex_atom_len(c,q);
			} else if (op == REX_PROGSAVE) {
				i64 atom, done;
				if (!rex_simple_loop(c,q+2,&atom,&done)) { ok=0; break; }
				while (c[done] == REX_PROGSAVE) {
					i64 a2,d2;
					if (!rex_simple_loop(c,done+2,&a2,&d2) || !rex_same_atom(c,atom,a2)) break;
					done=d2;
				}
				if (!rex_possessive(m,atom,done)) { ok=0; break; }
				d->pc=atom;
				if (c[atom] == REX_CHAR) {
					d->kind=4; d->a=c[atom+1];
				} else if (c[atom] == REX_CLASS && !(m->flags & REX_FLAG_I) && !c[atom+2] && c[atom+3]==1) {
					d->kind=5; d->a=c[atom+4]; d->b=c[atom+5];
				} else d->kind=6;
				q=done;
			} else if (op == REX_SAVE) {
				d->kind=7; d->a=c[q+1]; q+=2;
			} else if (op == REX_BOL) {
				d->kind=8; q++;
			} else if (op == REX_EOL) {
				d->kind=9; q++;
			} else if (op == REX_WORDB || op == REX_NWORDB) {
				d->kind=op==REX_WORDB ? 10 : 11; q++;
			} else if (op == REX_BACKREF) {
				d->kind=12; d->a=c[q+1]; q+=2;
			} else { ok=0; break; }
		}
		r->deterministic=ok;
	}

	// A leading repeated atom followed by a disjoint literal delimiter.
	if (!(m->flags & REX_FLAG_I)) {
		i64 q=0;
		while (c[q]==REX_SAVE || c[q]==REX_WORDB || (c[q]==REX_BOL && !(m->flags&REX_FLAG_M)))
			q += c[q]==REX_SAVE ? 2 : 1;
		i64 al=rex_atom_len(c,q);
		if (al && c[q+al]==REX_PROGSAVE) {
			i64 atom,done;
			if (rex_simple_loop(c,q+al+2,&atom,&done) && rex_same_atom(c,q,atom)) {
				while(c[done]==REX_SAVE) done+=2;
				if(c[done]==REX_CHAR && !rex_atom_match(m,atom,(c32)c[done+1])) {
					r->delimited=1;
					r->delim_atom=atom;
					r->delim=(c32)c[done+1];
				}
			}
		}
	}
}


#define REX_INF (1LL << 40)

// Bytecode length of the instruction at p.
static i64 rex_inst_len (const i64 *c, i64 p) {
	switch (c[p]) {
	case REX_CHAR: case REX_SAVE: case REX_BACKREF: case REX_PROGSAVE: case REX_JMP:
		return 2;
	case REX_CLASS:
		return c[p+1];
	case REX_SPLIT: case REX_REPEAT: case REX_REPEAT_POSSESSIVE: case REX_LOOK:
		return 3;
	case REX_BEHIND:
		return 5;
	case REX_PROGLOOP:
		return 4;
	default:
		return 1;
	}
}

// Successor program counters of the instruction at p.
static int rex_successors (const i64 *c, i64 p, i64 *out, i64 *weight) {
	*weight = 0;
	switch (c[p]) {
	case REX_CHAR: *weight = 1; out[0] = p + 2; return 1;
	case REX_ANY: *weight = 1; out[0] = p + 1; return 1;
	case REX_CLASS: *weight = 1; out[0] = p + c[p+1]; return 1;
	case REX_BACKREF: *weight = REX_INF; out[0] = p + 2; return 1;
	case REX_SAVE: case REX_PROGSAVE: out[0] = p + 2; return 1;
	case REX_SPLIT: case REX_REPEAT: case REX_REPEAT_POSSESSIVE:
		out[0] = c[p+1]; out[1] = c[p+2]; return 2;
	case REX_JMP: out[0] = c[p+1]; return 1;
	case REX_LOOK: case REX_BEHIND: out[0] = c[p+1]; return 1;
	case REX_PROGLOOP: out[0] = c[p+2]; out[1] = c[p+3]; return 2;
	case REX_BOL: case REX_EOL: case REX_WORDB: case REX_NWORDB:
		out[0] = p + 1; return 1;
	default: return 0;
	}
}

// calloc that fails the process on out of memory.
static void *rex_alloc (size_t n, size_t size) {
	void *p = calloc(n ? n : 1, size);
	if (!p) ally_fail("out of memory");
	return p;
}

// Compute the range of lengths a lookbehind can consume, skipping nested lookarounds.
static void rex_behind_lengths (const i64 *c, i64 ncode, i64 pc, i64 *min_out, i64 *max_out) {
	i64 start = pc + 5;
	i64 terminal = c[pc+1] - 1;
	i64 *mind = rex_alloc((size_t)ncode, sizeof(i64));
	i64 *maxd = rex_alloc((size_t)ncode, sizeof(i64));
	i64 *queue = rex_alloc((size_t)ncode * 2 + 2, sizeof(i64));
	i64 *stack = rex_alloc((size_t)ncode + 1, sizeof(i64));
	unsigned char *state = rex_alloc((size_t)ncode, 1);
	unsigned char *edge = rex_alloc((size_t)ncode, 1);
	unsigned char *queued = rex_alloc((size_t)ncode, 1);
	for (i64 i = 0; i < ncode; i++) mind[i] = REX_INF;

	// Shortest path with a circular queue; each node is queued at most once at a time.
	i64 qcap = ncode * 2 + 2;
	i64 head = 0, tail = 0;
	mind[start] = 0;
	queue[tail++] = start;
	queued[start] = 1;
	while (head != tail) {
		i64 p = queue[head];
		head = (head + 1) % qcap;
		queued[p] = 0;
		if (p == terminal) continue;
		i64 next[2], w;
		int count = rex_successors(c, p, next, &w);
		if (w == REX_INF) w = 0;
		for (int k = 0; k < count; k++) {
			i64 q = next[k];
			if (q < 0 || q >= ncode) continue;
			if (mind[p] + w < mind[q]) {
				mind[q] = mind[p] + w;
				if (!queued[q]) {
					queue[tail] = q;
					tail = (tail + 1) % qcap;
					queued[q] = 1;
				}
			}
		}
	}

	int infinite = 0;
	i64 top = 0;
	stack[top++] = start;
	state[start] = 1;
	while (top && !infinite) {
		i64 p = stack[top-1];
		i64 next[2], w = 0;
		int count = p == terminal ? 0 : rex_successors(c, p, next, &w);
		if (w == REX_INF) { infinite = 1; break; }
		if (edge[p] < count) {
			i64 q = next[edge[p]++];
			if (q < 0 || q >= ncode) { infinite = 1; break; }
			if (state[q] == 1) { infinite = 1; break; }
			if (state[q] == 0) {
				state[q] = 1;
				stack[top++] = q;
			}
			continue;
		}
		i64 best = 0;
		for (int k = 0; k < count; k++) {
			i64 v = maxd[next[k]] + w;
			if (v > best) best = v;
		}
		maxd[p] = best;
		state[p] = 2;
		top--;
	}

	*min_out = mind[terminal] == REX_INF ? 0 : mind[terminal];
	*max_out = infinite ? REX_INF : maxd[start];
	free(mind); free(maxd); free(queue); free(stack); free(state); free(edge); free(queued);
}

// Rough frequency rank used to pick two rare units of a literal pattern.
static int rex_frequency (c32 ch) {
	if (ch >= 'A' && ch <= 'Z') ch += 32;
	switch (ch) {
	case ' ': return 15;
	case 'e': return 12;
	case 't': return 9;
	case 'a': return 8;
	case 'i': case 'n': case 'o': return 7;
	case 'h': case 'r': case 's': return 6;
	case 'd': case 'l': return 4;
	case 'c': case 'm': case 'u': return 3;
	case 'b': case 'f': case 'g': case 'p': case 'w': case 'y': return 2;
	default: return 1;
	}
}

// Rewrite bytecode with inline class bitmaps, normalized case-insensitive classes,
// lookbehind length bounds, and fused single-character repetitions.
int64_t *rex_prepare (int64_t **code_io, size_t *len_io, int64_t ncap, int64_t nquant, int64_t flags, size_t *meta_len) {
	i64 *old = (i64 *)*code_io;
	i64 n = (i64)*len_io;
	i64 *map = rex_alloc((size_t)n + 1, sizeof(i64));

	// First pass computes sizes. Normalized classes are stored temporarily.
	i64 **norm = NULL;
	i64 *norm_count = NULL;
	if (flags & REX_FLAG_I) {
		norm = rex_alloc((size_t)n + 1, sizeof(i64 *));
		norm_count = rex_alloc((size_t)n + 1, sizeof(i64));
	}
	unsigned char *present = NULL;
	if (flags & REX_FLAG_I) present = rex_alloc(65536, 1);

	i64 newn = 0;
	for (i64 p = 0; p < n; ) {
		map[p] = newn;
		i64 op = old[p];
		i64 len;
		if (op == REX_CLASS) {
			len = old[p+1];
			if (flags & REX_FLAG_I) {
				memset(present, 0, 65536);
				for (i64 k = 0; k < old[p+3]; k++) {
					for (i64 u = old[p+4+2*k]; u <= old[p+5+2*k]; u++)
						present[rex_fold((c32)u)] = 1;
				}
				i64 cap = 16, count = 0;
				i64 *ranges = malloc((size_t)cap * 2 * sizeof(i64));
				if (!ranges) ally_fail("out of memory");
				for (i64 ch = 0; ch < 65536; ) {
					if (!present[rex_fold((c32)ch)]) { ch++; continue; }
					i64 lo = ch++;
					while (ch < 65536 && present[rex_fold((c32)ch)]) ch++;
					if (count == cap) {
						cap *= 2;
						ranges = realloc(ranges, (size_t)cap * 2 * sizeof(i64));
						if (!ranges) ally_fail("out of memory");
					}
					ranges[count*2] = lo;
					ranges[count*2+1] = ch-1;
					count++;
				}
				norm[p] = ranges;
				norm_count[p] = count;
				newn += 4 + count*2 + 2;
			} else newn += len + 2;
		} else {
			if (op == REX_BEHIND) { len = 3; newn += 5; }
			else { len = rex_inst_len(old, p); newn += len; }
		}
		p += len;
	}
	map[n] = newn;

	i64 *c = rex_alloc((size_t)newn + 1, sizeof(i64));
	for (i64 p = 0; p < n; ) {
		i64 op = old[p];
		i64 q = map[p];
		i64 len;
		if (op == REX_CLASS) {
			len = old[p+1];
			i64 count = old[p+3];
			const i64 *ranges = old + p + 4;
			if (flags & REX_FLAG_I) {
				count = norm_count[p];
				ranges = norm[p];
			}
			c[q] = REX_CLASS;
			c[q+1] = 4 + count*2 + 2;
			c[q+2] = old[p+2];
			c[q+3] = count;
			if (count) memcpy(c+q+4, ranges, (size_t)count*2*sizeof(i64));
			u64 bits[2] = {0, 0};
			for (i64 ch = 0; ch < 128; ch++) {
				int hit = 0;
				for (i64 k = 0; k < count; k++) {
					if (ch < ranges[k*2]) break;
					if (ch <= ranges[k*2+1]) { hit = 1; break; }
				}
				if (c[q+2]) hit = !hit;
				if (hit) bits[ch >> 6] |= 1ULL << (ch & 63);
			}
			c[q+4+count*2] = (i64)bits[0];
			c[q+5+count*2] = (i64)bits[1];
		} else {
			len = op == REX_BEHIND ? 3 : rex_inst_len(old, p);
			memcpy(c+q, old+p, (size_t)len*sizeof(i64));
			if (op == REX_CHAR && (flags & REX_FLAG_I))
				c[q+1] = rex_fold((c32)c[q+1]);
			if (op == REX_SPLIT) {
				c[q+1] = map[old[p+1]];
				c[q+2] = map[old[p+2]];
			} else if (op == REX_JMP || op == REX_LOOK || op == REX_BEHIND) {
				c[q+1] = map[old[p+1]];
			} else if (op == REX_PROGLOOP) {
				c[q+2] = map[old[p+2]];
				c[q+3] = map[old[p+3]];
			}
		}
		p += len;
	}
	if (norm) {
		for (i64 p = 0; p < n; p++) free(norm[p]);
		free(norm); free(norm_count); free(present);
	}
	free(map);
	free(old);

	RexMatch m;
	memset(&m, 0, sizeof m);
	m.code = c;
	m.ncode = newn;
	m.ncap = ncap;
	m.nquant = nquant;
	m.flags = flags;

	RexInfo r;
	RexDop *dops = rex_alloc((size_t)newn + 1, sizeof(RexDop));
	rex_analyze(&m, &r, dops);

	i64 header = (i64)(sizeof(RexInfo) / sizeof(i64));
	i64 nd = r.deterministic ? r.ndops : 0;
	r.dops = header;
	r.behind = header + nd * 4;
	r.alt_dispatch = -1;
	i64 total = r.behind;
	if (r.nalt) {
		r.alt_dispatch = total;
		total += 16;
	}
	i64 *meta = rex_alloc((size_t)total, sizeof(i64));
	if (nd) memcpy(meta + r.dops, dops, (size_t)nd * sizeof(RexDop));
	free(dops);

	if (r.nalt) {
		for (i64 k = 0; k < r.nalt; k++) {
			r.alt_next[k] = -1;
			c32 ch = rex_canon((c32)c[r.alt[k]+1], flags);
			for (i64 j = k+1; j < r.nalt; j++) {
				if (rex_canon((c32)c[r.alt[j]+1], flags) == ch) { r.alt_next[k] = j; break; }
			}
		}
		for (i64 ch = 0; ch < 128; ch++) {
			i64 first = 255;
			c32 folded = rex_canon((c32)ch, flags);
			for (i64 k = 0; k < r.nalt; k++) {
				if (rex_canon((c32)c[r.alt[k]+1], flags) == folded) { first = k; break; }
			}
			meta[r.alt_dispatch + (ch >> 3)] = (i64)((u64)meta[r.alt_dispatch + (ch >> 3)] | ((u64)first << ((ch & 7)*8)));
		}
	}

	if (r.literal) {
		i64 p1 = 0, p2 = r.minlen - 1;
		int f1 = 1000, f2 = 1000;
		for (i64 j = 0; j < r.minlen; j++) {
			int f = rex_frequency((c32)c[2*j+1]);
			if (f < f1) { p2 = p1; f2 = f1; p1 = j; f1 = f; }
			else if (f < f2) { p2 = j; f2 = f; }
		}
		r.p1 = p1;
		r.p2 = p2;
	}

	for (i64 p = 0; p < newn; ) {
		i64 len = rex_inst_len(c, p);
		if (c[p] == REX_BEHIND)
			rex_behind_lengths(c, newn, p, &c[p+3], &c[p+4]);
		i64 atom, done;
		if (rex_simple_loop(c, p, &atom, &done)) {
			while (c[done] == REX_PROGSAVE) {
				i64 a2, d2;
				if (!rex_simple_loop(c, done+2, &a2, &d2) || !rex_same_atom(c, atom, a2)) break;
				done = d2;
			}
			c[p] = rex_possessive(&m, atom, done) ? REX_REPEAT_POSSESSIVE : REX_REPEAT;
			c[p+2] = done;
		}
		p += len;
	}

	memcpy(meta, &r, sizeof r);
	*code_io = (int64_t *)c;
	*len_io = (size_t)newn;
	*meta_len = (size_t)total;
	return (int64_t *)meta;
}

// Whether ch can start a match under the chosen first-unit filter.
static inline int rex_filter_char (const RexInfo *r, c32 ch, i64 flags) {
	switch (r->filter) {
	case RF_ANY: return 1;
	case RF_ONE:
		if (flags & REX_FLAG_I) ch = rex_fold(ch);
		return ch == (c32)r->a;
	case RF_FOLD: return (ch | 32) == (c32)(r->a | 32);
	case RF_RANGE: return ch >= (c32)r->a && ch <= (c32)r->b;
	case RF_SET:
		if (flags & REX_FLAG_I) ch = rex_fold(ch);
		for (int i = 0; i < r->nset; i++) if (ch == (c32)r->set[i]) return 1;
		return 0;
	default:
		if (flags & REX_FLAG_I) ch = rex_fold(ch);
		return ch < 128 ? rex_bitmap_has(r, ch) : (int)r->nonascii;
	}
}

// Whether at sits on a word boundary. Word characters are ASCII, so a non-ASCII byte is not a word unit.
static inline int rex_at_boundary (const RexMatch *m, i64 at) {
	int left = at > 0 && rex_word(m->s[at-1]);
	int right = at < m->n && rex_word(m->s[at]);
	return left != right;
}

#ifdef REX_NEON
// Bit mask of which of four NEON lanes are true. Literal search still uses 32-bit masks when needed.
static inline uint32_t rex_mask (uint32x4_t x) {
	static const uint32_t bits[4] = {1, 2, 4, 8};
#if defined(__aarch64__) || defined(_M_ARM64)
	return vaddvq_u32(vandq_u32(x, vld1q_u32(bits)));
#else
	uint32x2_t v = vget_low_u32(vandq_u32(x, vld1q_u32(bits)));
	uint32x2_t h = vget_high_u32(vandq_u32(x, vld1q_u32(bits)));
	uint32x2_t sum = vadd_u32(v, h);
	return vget_lane_u32(sum, 0) + vget_lane_u32(sum, 1);
#endif
}

// 16-bit mask of which compare lanes are set. Each hit lane is 0xFF.
static inline __attribute__((always_inline)) uint32_t rex_byte_mask (uint8x16_t hit) {
	static const int8_t shifts[16] = {0, 1, 2, 3, 4, 5, 6, 7, 0, 1, 2, 3, 4, 5, 6, 7};
	uint8x16_t bits = vshlq_u8(vshrq_n_u8(hit, 7), vld1q_s8(shifts));
	uint8x8_t lo = vpadd_u8(vget_low_u8(bits), vget_low_u8(bits));
	uint8x8_t hi = vpadd_u8(vget_high_u8(bits), vget_high_u8(bits));
	lo = vpadd_u8(lo, lo);
	hi = vpadd_u8(hi, hi);
	lo = vpadd_u8(lo, lo);
	hi = vpadd_u8(hi, hi);
	return (uint32_t)vget_lane_u8(lo, 0) | ((uint32_t)vget_lane_u8(hi, 0) << 8);
}

#define REX_BYTE_LOOP(NAME, TEST) \
static i64 NAME (RexMatch *m, i64 start, i64 last) { \
	const RexInfo *r = m->info; \
	const u08 *s = m->s + r->offset; \
	uint8x16_t t0 = vdupq_n_u8((uint8_t)(r->filter == RF_FOLD ? (r->a | 32) : r->a)); \
	uint8x16_t t1 = vdupq_n_u8((uint8_t)(r->filter == RF_FOLD ? 32 : (r->b - r->a))); \
	uint8x16_t lo = vdupq_n_u8((uint8_t)r->a); \
	(void)t1; (void)lo; \
	for (; start + 16 <= last + 1; start += 16) { \
		uint8x16_t v = vld1q_u8(s + start); \
		uint8x16_t hit = (TEST(v)); \
		if (!vmaxvq_u8(hit)) continue; \
		uint32_t mask = rex_byte_mask(hit); \
		if (!r->boundary) return start + __builtin_ctz(mask); \
		while (mask) { \
			i64 at = start + __builtin_ctz(mask); \
			if (rex_at_boundary(m, at)) return at; \
			mask &= mask - 1; \
		} \
	} \
	return start; \
}

#define REX_BYTE_ONE(v) vceqq_u8(v, t0)
#define REX_BYTE_FOLD(v) vceqq_u8(vorrq_u8(v, t1), t0)
#define REX_BYTE_RANGE(v) vandq_u8(vcgeq_u8(v, lo), vcleq_u8(vsubq_u8(v, lo), t1))
#define REX_BYTE_SET(v) rex_set_bytes(r, v)

static inline __attribute__((always_inline)) uint8x16_t rex_set_bytes (const RexInfo *r, uint8x16_t v) {
	uint8x16_t z = vdupq_n_u8(0);
	for (int i = 0; i < r->nset; i++)
		z = vorrq_u8(z, vceqq_u8(v, vdupq_n_u8((uint8_t)r->set[i])));
	return z;
}

REX_BYTE_LOOP(rex_scan_filter_one, REX_BYTE_ONE)
REX_BYTE_LOOP(rex_scan_filter_fold, REX_BYTE_FOLD)
REX_BYTE_LOOP(rex_scan_filter_range, REX_BYTE_RANGE)
REX_BYTE_LOOP(rex_scan_filter_set, REX_BYTE_SET)
#elif defined(REX_VECTOR)
// Portable byte scan used when NEON is unavailable. Sixteen bytes a step, then the scalar tail.
#define REX_BYTE_LOOP(NAME, TEST) \
static i64 NAME (RexMatch *m, i64 start, i64 last) { \
	const RexInfo *r = m->info; \
	const u08 *s = m->s + r->offset; \
	for (; start + 16 <= last + 1; start += 16) { \
		for (int k = 0; k < 16; k++) { \
			u08 ch = s[start + k]; \
			int ok = 0; \
			TEST \
			if (!ok) continue; \
			i64 at = start + k; \
			if (!r->boundary || rex_at_boundary(m, at)) return at; \
		} \
	} \
	return start; \
}
#define REX_BYTE_ONE(v) ok = ch == (u08)r->a;
#define REX_BYTE_FOLD(v) ok = (ch | 32) == (u08)(r->a | 32);
#define REX_BYTE_RANGE(v) ok = ch >= (u08)r->a && ch <= (u08)r->b;
#define REX_BYTE_SET(v) do { for (int si = 0; si < r->nset; si++) if (ch == (u08)r->set[si]) { ok = 1; break; } } while (0)
REX_BYTE_LOOP(rex_scan_filter_one, REX_BYTE_ONE)
REX_BYTE_LOOP(rex_scan_filter_fold, REX_BYTE_FOLD)
REX_BYTE_LOOP(rex_scan_filter_range, REX_BYTE_RANGE)
REX_BYTE_LOOP(rex_scan_filter_set, REX_BYTE_SET)
#endif

// Index of ch in [from, end), or -1 when it is absent. ASCII characters are one byte.
static i64 rex_scan_one (const u08 *s, i64 from, i64 end, c32 ch);

// Next index at or after start that can begin a match.
static i64 rex_candidate (RexMatch *m, i64 start) {
	const RexInfo *r = m->info;
	i64 last = m->n - r->minlen;
	if (r->anchored) {
		if (start > 0 || last < 0) return -1;
		last = 0;
	}
	if (start > last) return -1;
	start = rex_align(m->s, m->n, start);
	if (start > last) return -1;
	if (r->filter == RF_ANY && !r->boundary) return start;
	// A single ASCII byte is found with memchr, which beats a short scalar walk.
	if (r->filter == RF_ONE && r->a < 128 && r->offset == 0 && !r->boundary && !(m->flags & REX_FLAG_I)) {
		i64 at = rex_scan_one(m->s, start, last + 1, (c32)r->a);
		return at;
	}
#ifdef REX_VECTOR
	int ascii_filter = r->a < 128 && (r->filter != RF_RANGE || r->b < 128);
	if (r->filter == RF_SET) {
		for (int i = 0; i < r->nset; i++) if (r->set[i] >= 128) ascii_filter = 0;
	}
	if (ascii_filter && start + 16 <= last + 1) {
		if (r->filter == RF_FOLD) start = rex_scan_filter_fold(m, start, last);
		else if (!(m->flags & REX_FLAG_I)) {
			if (r->filter == RF_ONE) start = rex_scan_filter_one(m, start, last);
			else if (r->filter == RF_RANGE) start = rex_scan_filter_range(m, start, last);
			else if (r->filter == RF_SET) start = rex_scan_filter_set(m, start, last);
		}
		// Vector loops return a matching position or the start of the remaining tail.
	}
#endif
	while (start <= last) {
		i64 at = start + r->offset;
		i64 w = 1, fw = 1;
		if (start < m->n) rex_ch(m->s, m->n, start, &w);
		c32 ch = at < m->n ? rex_ch(m->s, m->n, at, &fw) : 0;
		int ok = r->filter == RF_ANY || rex_filter_char(r, ch, m->flags);
		if (ok && r->boundary) ok = rex_at_boundary(m, at);
		if (ok) return start;
		start += w;
	}
	return -1;
}

// Backtracking interpreter from a program counter and subject index.
static int rex_run (RexMatch *m, i64 pc, i64 pos);

// Backtracking interpreter from a program counter and subject index.
static int rex_run (RexMatch *m, i64 start_pc, i64 start_pos) {
	i64 pc = start_pc, pos = start_pos;
	i64 saved_sp = m->sp;
#if defined(__GNUC__) && !defined(__TINYC__)
	static void *dispatch[] = {
		&&op_bad, &&op_char, &&op_any, &&op_class, &&op_bol, &&op_eol, &&op_wordb, &&op_nwordb,
		&&op_save, &&op_split, &&op_jmp, &&op_match, &&op_backref, &&op_look, &&op_lookret,
		&&op_behind, &&op_behindret, &&op_progsave, &&op_progloop, &&op_repeat, &&op_repeat
	};
#define REX_NEXT() do { \
	i64 op = m->code[pc]; \
	if (m->limited) goto op_fail; \
	if (op < 1 || op > 20) goto op_bad; \
	goto *dispatch[op]; \
} while (0)
#else
#define REX_NEXT() do { if (m->limited) goto op_fail; goto dispatch; } while (0)
#endif

	REX_NEXT();

#if !(defined(__GNUC__) && !defined(__TINYC__))
dispatch:
	switch (m->code[pc]) {
		case REX_CHAR: goto op_char;
		case REX_ANY: goto op_any;
		case REX_CLASS: goto op_class;
		case REX_BOL: goto op_bol;
		case REX_EOL: goto op_eol;
		case REX_WORDB: goto op_wordb;
		case REX_NWORDB: goto op_nwordb;
		case REX_SAVE: goto op_save;
		case REX_SPLIT: goto op_split;
		case REX_JMP: goto op_jmp;
		case REX_MATCH: goto op_match;
		case REX_BACKREF: goto op_backref;
		case REX_LOOK: goto op_look;
		case REX_LOOKRET: goto op_lookret;
		case REX_BEHIND: goto op_behind;
		case REX_BEHINDRET: goto op_behindret;
		case REX_PROGSAVE: goto op_progsave;
		case REX_PROGLOOP: goto op_progloop;
		case REX_REPEAT: case REX_REPEAT_POSSESSIVE: goto op_repeat;
		default: goto op_bad;
	}
#endif

op_char:
	if (pos < m->n) {
		c32 want = (c32)m->code[pc + 1];
		u08 b = m->s[pos];
		if (__builtin_expect(b < 0x80 && want < 0x80, 1)) {
			if (b == want || ((m->flags & REX_FLAG_I) && rex_fold(b) == want)) {
				pos++;
				pc += 2;
				REX_NEXT();
			}
		} else {
			i64 w;
			c32 ch = rex_ch(m->s, m->n, pos, &w);
			if (ch == want || ((m->flags & REX_FLAG_I) && rex_fold(ch) == want)) {
				pos += w;
				pc += 2;
				REX_NEXT();
			}
		}
	}
	goto op_fail;
op_any:
	if (pos < m->n) {
		i64 w;
		c32 ch = rex_ch(m->s, m->n, pos, &w);
		if ((m->flags & REX_FLAG_S) || !rex_line(ch)) {
			pos += w;
			pc += 1;
			REX_NEXT();
		}
	}
	goto op_fail;
op_class:
	if (pos < m->n) {
		u08 b = m->s[pos];
		if (__builtin_expect(b < 0x80, 1)) {
			if (rex_class_has(m->code, pc, b, m->flags)) {
				pos++;
				pc += m->code[pc + 1];
				REX_NEXT();
			}
		} else {
			i64 w;
			c32 ch = rex_ch(m->s, m->n, pos, &w);
			if (rex_class_has(m->code, pc, ch, m->flags)) {
				pos += w;
				pc += m->code[pc + 1];
				REX_NEXT();
			}
		}
	}
	goto op_fail;
op_bol:
	if (pos == 0 || ((m->flags & REX_FLAG_M) && pos > 0 && rex_line(rex_ch_before(m->s, pos)))) {
		pc += 1;
		REX_NEXT();
	}
	goto op_fail;
op_eol:
	{
		i64 eol_w = 0;
		if (pos == m->n || ((m->flags & REX_FLAG_M) && pos < m->n && rex_line(rex_ch(m->s, m->n, pos, &eol_w)))) {
			pc += 1;
			REX_NEXT();
		}
	}
	goto op_fail;
op_wordb:
	{
		int left = pos > 0 && rex_word(m->s[pos - 1]);
		int right = pos < m->n && rex_word(m->s[pos]);
		if (left != right) { pc += 1; REX_NEXT(); }
	}
	goto op_fail;
op_nwordb:
	{
		int left = pos > 0 && rex_word(m->s[pos - 1]);
		int right = pos < m->n && rex_word(m->s[pos]);
		if (left == right) { pc += 1; REX_NEXT(); }
	}
	goto op_fail;
op_save:
	rex_set(m, m->code[pc + 1], pos);
	pc += 2;
	REX_NEXT();
op_repeat:
	{
		i64 atom = pc + 3;
		i64 done = m->code[pc + 2];
		i64 begin = pos;
		const i64 *c = m->code;
		if (c[atom] == REX_CHAR && !(m->flags & REX_FLAG_I) && (c32)c[atom+1] < 0x80) {
			c32 ch = (c32)c[atom+1];
			while (pos < m->n && m->s[pos] == ch) pos++;
		} else if (c[atom] == REX_CLASS && !c[atom+2] && c[atom+3] == 1 && c[atom+5] < 0x80) {
			uint32_t lo = (uint32_t)c[atom+4];
			uint32_t width = (uint32_t)(c[atom+5] - c[atom+4]);
			while (pos < m->n && (uint32_t)(m->s[pos] - lo) <= width) pos++;
		} else {
			while (pos < m->n) {
				u08 b = m->s[pos];
				if (__builtin_expect(b < 0x80, 1)) {
					if (!rex_atom_match(m, atom, b)) break;
					pos++;
				} else {
					i64 w;
					c32 ch = rex_ch(m->s, m->n, pos, &w);
					if (!rex_atom_match(m, atom, ch)) break;
					pos += w;
				}
			}
		}
		if (pos > begin && c[pc] == REX_REPEAT) {
			i64 prev = pos - 1;
			while (prev > begin && (m->s[prev] & 0xC0) == 0x80) prev--;
			rex_push_frame(m, done, prev, begin, 1);
		}
		pc = done;
		REX_NEXT();
	}
op_split:
	rex_push_frame(m, m->code[pc + 2], pos, 0, 0);
	pc = m->code[pc + 1];
	REX_NEXT();
op_jmp:
	pc = m->code[pc + 1];
	REX_NEXT();
op_match:
	m->caps[1] = pos;
	rex_drop(m, saved_sp);
	return 1;
op_backref:
	{
		i64 ref = m->code[pc + 1];
		i64 a = m->caps[ref * 2], b = m->caps[ref * 2 + 1];
		if (a < 0 || b < 0) { pc += 2; REX_NEXT(); }
		i64 len = b - a;
		if (pos + len > m->n) goto op_fail;
		if (!(m->flags & REX_FLAG_I)) {
			if (len && memcmp(m->s + pos, m->s + a, (size_t)len) != 0) goto op_fail;
		} else {
			i64 i = 0, j = 0;
			while (i < len) {
				i64 wi, wj;
				c32 ci = rex_ch(m->s, m->n, pos + i, &wi);
				c32 cj = rex_ch(m->s, a + len, a + j, &wj);
				if (rex_fold(ci) != rex_fold(cj) || wi != wj) goto op_fail;
				i += wi;
				j += wj;
			}
		}
		pos += len;
		pc += 2;
		REX_NEXT();
	}
op_look:
	{
		i64 after = m->code[pc + 1];
		int neg = (int)m->code[pc + 2];
		i64 saved = -1;
		if (neg) {
			saved = rex_save_state(m);
			if (saved < 0) goto op_fail;
		}
		int old_stop = m->stop_ret;
		m->stop_ret = REX_LOOKRET;
		int hit = rex_run(m, pc + 3, pos);
		m->stop_ret = old_stop;
		if (neg) {
			rex_restore_state(m, saved);
			m->scratch_top = saved;
		}
		if (m->limited) goto op_fail;
		if (neg ? hit : !hit) goto op_fail;
		pc = after;
		REX_NEXT();
	}
op_lookret:
	if (m->stop_ret == REX_LOOKRET) {
		rex_drop(m, saved_sp);
		return 1;
	}
	goto op_fail;
op_behind:
	{
		i64 after = m->code[pc + 1];
		int neg = (int)m->code[pc + 2];
		i64 end = pos;
		i64 minlen = m->code[pc + 3];
		i64 maxlen = m->code[pc + 4];

		// Fixed sequences without captures can be checked directly.
		if (minlen == maxlen) {
			i64 q = pc + 5;
			int simple = 1;
			while (q < after - 1) {
				i64 len = rex_atom_len(m->code, q);
				if (!len) { simple = 0; break; }
				q += len;
			}
			if (simple) {
				int hit = 1;
				i64 at = end;
				i64 need = 0;
				for (q = pc + 5; q < after - 1; q += rex_atom_len(m->code, q)) need++;
				for (i64 k = 0; k < need; k++) {
					if (at <= 0) { hit = 0; break; }
					i64 j = at - 1;
					while (j > 0 && (m->s[j] & 0xC0) == 0x80) j--;
					at = j;
				}
				if (hit) {
					for (q = pc + 5; q < after - 1; q += rex_atom_len(m->code, q)) {
						i64 w;
						c32 ch = rex_ch(m->s, m->n, at, &w);
						if (!rex_atom_match(m, q, ch)) { hit = 0; break; }
						at += w;
					}
					if (at != end) hit = 0;
				}
				(void)minlen;
				if (neg) hit = !hit;
				if (!hit) goto op_fail;
				pc = after;
				REX_NEXT();
			}
		}

		i64 saved = rex_save_state(m);
		if (saved < 0) goto op_fail;
		int found = 0;
		int old_stop = m->stop_ret;
		i64 old_end = m->behind_end;
		m->stop_ret = REX_BEHINDRET;
		m->behind_end = end;
		i64 first = maxlen >= REX_INF ? 0 : end - maxlen;
		if (first < 0) first = 0;
		i64 last = end - minlen;
		for (i64 start = first; start <= last; start++) {
			if (start != first) rex_restore_state(m, saved);
			if (rex_run(m, pc + 5, start)) {
				found = 1;
				break;
			}
			if (m->limited) break;
		}
		m->stop_ret = old_stop;
		m->behind_end = old_end;
		pos = end;
		if (neg || !found || m->limited) rex_restore_state(m, saved);
		m->scratch_top = saved;
		if (m->limited) goto op_fail;
		if (neg ? found : !found) goto op_fail;
		pc = after;
		REX_NEXT();
	}
op_behindret:
	if (m->stop_ret == REX_BEHINDRET && pos == m->behind_end) {
		rex_drop(m, saved_sp);
		return 1;
	}
	goto op_fail;
op_progsave:
	rex_set(m, -m->code[pc + 1] - 1, pos);
	pc += 2;
	REX_NEXT();
op_progloop:
	{
		i64 slot = m->code[pc + 1];
		if (pos != m->prog[slot]) {
			rex_set(m, -slot - 1, pos);
			pc = m->code[pc + 2];
		} else {
			pc = m->code[pc + 3];
		}
		REX_NEXT();
	}
op_bad:
	goto op_fail;
op_fail:
	if (m->sp > saved_sp && rex_pop(m, &pc, &pos)) REX_NEXT();
	rex_drop(m, saved_sp);
	return 0;
}

// Bind a regex object and subject, using stack buffers until they grow.
static void rex_open (RexMatch *m, p64 rex, const u08 *s, i64 n) {
	m->code = (const i64 *)rex[4];
	m->ncode = rex[5];
	m->s = s;
	m->n = n;
	m->ncap = rex[6];
	m->flags = rex[7];
	m->nquant = rex[8];
	m->info = (const RexInfo *)rex[9];
	m->steps = 0;
	m->sp = 0;
	m->behind_end = 0;
	m->stop_ret = 0;
	m->limited = 0;
	m->stack = m->local_stack;
	m->scap = 32;
	m->arena = m->local_arena;
	m->atop = 0;
	m->acap = 128;
	m->scratch = m->local_scratch;
	m->scratch_top = 0;
	m->scratch_cap = 32;
	m->delim_cache = -1;
	i64 nc = (m->ncap + 1) * 2;
	m->caps = nc <= 8 ? m->local_caps : malloc((size_t)nc * sizeof(i64));
	m->prog = m->nquant <= 8 ? m->local_prog : malloc((size_t)m->nquant * sizeof(i64));
	if (!m->caps || !m->prog) rex_limit(m);
}

// Free any match buffers that outgrew the stack ones.
static void rex_close (RexMatch *m) {
	if (m->stack != m->local_stack) free(m->stack);
	if (m->arena != m->local_arena) free(m->arena);
	if (m->scratch != m->local_scratch) free(m->scratch);
	if (m->caps != m->local_caps) free(m->caps);
	if (m->prog != m->local_prog) free(m->prog);
}

// Release the match and throw when a step or stack limit was hit.
static void rex_finish (RexMatch *m) {
	int limited = m->limited;
	rex_close(m);
	if (limited) ally_throw(mkcstr("regex match step limit exceeded"));
}

// Run the deterministic opcode list when analysis produced one.
static int rex_deterministic (RexMatch *m, i64 start) {
	const RexInfo *r = m->info;
	const RexDop *d = (const RexDop *)((const i64 *)r + r->dops);
	const u08 *s = m->s;
	i64 n = m->n, pos = start;
	for (i64 i = 0; i < (m->ncap + 1) * 2; i++) m->caps[i] = -1;
	m->caps[0] = start;
	for (i64 k = 0; k < r->ndops; k++) {
		switch (d[k].kind) {
		case 1: {
			if (pos >= n) return 0;
			c32 want = (c32)d[k].a;
			if (s[pos] < 0x80 && want < 0x80) {
				if (s[pos] != want && (!(m->flags & REX_FLAG_I) || rex_fold(s[pos]) != want)) return 0;
				pos++;
			} else {
				i64 w;
				c32 ch = rex_ch(s, n, pos, &w);
				if (ch != want && (!(m->flags & REX_FLAG_I) || rex_fold(ch) != want)) return 0;
				pos += w;
			}
			break;
		}
		case 2: {
			if (pos >= n) return 0;
			i64 w = 1;
			c32 ch = s[pos] < 0x80 && d[k].b < 0x80 ? s[pos] : rex_ch(s, n, pos, &w);
			if ((uint32_t)(ch - d[k].a) > (uint32_t)(d[k].b - d[k].a)) return 0;
			pos += w;
			break;
		}
		case 3: {
			if (pos >= n) return 0;
			if (__builtin_expect(s[pos] < 0x80, 1)) {
				if (!rex_atom_match(m, d[k].pc, s[pos])) return 0;
				pos++;
			} else {
				i64 w;
				c32 ch = rex_ch(s, n, pos, &w);
				if (!rex_atom_match(m, d[k].pc, ch)) return 0;
				pos += w;
			}
			break;
		}
		case 4: {
			c32 ch = (c32)d[k].a;
			if (ch < 0x80 && !(m->flags & REX_FLAG_I)) {
				while (pos < n && s[pos] == ch) pos++;
			} else if (ch < 0x80) {
				while (pos < n && s[pos] < 0x80 && rex_fold(s[pos]) == ch) pos++;
			} else {
				while (pos < n) {
					i64 w;
					c32 got = rex_ch(s, n, pos, &w);
					if (!(m->flags & REX_FLAG_I) ? got != ch : rex_fold(got) != ch) break;
					pos += w;
				}
			}
			break;
		}
		case 5: {
			uint32_t lo = (uint32_t)d[k].a;
			uint32_t width = (uint32_t)(d[k].b - d[k].a);
			if (d[k].b < 0x80) {
				while (pos < n && (uint32_t)(s[pos] - lo) <= width) pos++;
			} else {
				while (pos < n) {
					i64 w;
					c32 got = rex_ch(s, n, pos, &w);
					if ((uint32_t)(got - lo) > width) break;
					pos += w;
				}
			}
			break;
		}
		case 6:
			while (pos < n) {
				if (__builtin_expect(s[pos] < 0x80, 1)) {
					if (!rex_atom_match(m, d[k].pc, s[pos])) break;
					pos++;
				} else {
					i64 w;
					c32 ch = rex_ch(s, n, pos, &w);
					if (!rex_atom_match(m, d[k].pc, ch)) break;
					pos += w;
				}
			}
			break;
		case 7:
			m->caps[d[k].a] = pos;
			break;
		case 8:
			if (!(pos == 0 || ((m->flags & REX_FLAG_M) && pos > 0 && rex_line(rex_ch_before(s, pos))))) return 0;
			break;
		case 9: {
			i64 w = 0;
			if (!(pos == n || ((m->flags & REX_FLAG_M) && pos < n && rex_line(rex_ch(s, n, pos, &w))))) return 0;
			break;
		}
		case 10: case 11:
			if (rex_at_boundary(m, pos) != (d[k].kind == 10)) return 0;
			break;
		case 12: {
			i64 ref = d[k].a;
			i64 a = m->caps[ref*2], b = m->caps[ref*2+1];
			if (a < 0 || b < 0) break;
			i64 len = b - a;
			if (pos + len > n) return 0;
			if (!(m->flags & REX_FLAG_I)) {
				if (len && memcmp(s + pos, s + a, (size_t)len) != 0) return 0;
			} else {
				for (i64 i = 0; i < len; i++) if (rex_fold(s[pos+i]) != rex_fold(s[a+i])) return 0;
			}
			pos += len;
			break;
		}
		}
	}
	m->caps[1] = pos;
	return 1;
}

// Dispatch alternatives by the first subject unit.
static int rex_alternation (RexMatch *m, i64 start) {
	const RexInfo *r = m->info;
	const i64 *c = m->code;
	const u08 *s = m->s;
	if (start >= m->n) return 0;
	i64 first_w;
	c32 first = rex_ch(s, m->n, start, &first_w);
	i64 k = -1;
	if (first < 128) {
		k = (i64)(((u64)((const i64 *)r)[r->alt_dispatch + (first >> 3)] >> ((first & 7) * 8)) & 255);
		if (k == 255) return 0;
	} else {
		first = rex_canon(first, m->flags);
		for (i64 j = 0; j < r->nalt; j++) {
			if ((c32)c[r->alt[j]+1] == first) { k = j; break; }
		}
		if (k < 0) return 0;
	}
	for (; k >= 0; k = r->alt_next[k]) {
		i64 p = r->alt[k] + 2;
		i64 pos = start + first_w;
		int ok = rex_atom_match(m, r->alt[k], first);
		while (ok && c[p] == REX_CHAR) {
			if (pos >= m->n) { ok = 0; break; }
			i64 w;
			c32 ch = rex_ch(s, m->n, pos, &w);
			if (!rex_atom_match(m, p, ch)) { ok = 0; break; }
			pos += w;
			p += 2;
		}
		if (ok) {
			m->caps[0] = start;
			m->caps[1] = pos;
			return 1;
		}
	}
	return 0;
}

// Attempt a match at one subject index.
static int rex_try_at (RexMatch *m, i64 start) {
	if (m->limited || !m->caps || !m->prog) return 0;
	if (m->info->deterministic) return rex_deterministic(m, start);
	if (m->info->nalt) return rex_alternation(m, start);
	for (i64 i = 0; i < (m->ncap + 1) * 2; i++) m->caps[i] = -1;
	m->caps[0] = start;
	if (m->nquant) memset(m->prog, 0, (size_t)m->nquant * sizeof(i64));
	m->sp = 0;
	m->atop = 0;
	return rex_run(m, 0, start);
}

// Index of ch in [from, end), or -1 when it is absent. ASCII characters are one byte.
// 8-byte alignment keeps this scan on the fast fetch path when earlier runtime code changes size.
static i64 __attribute__((aligned(8))) rex_scan_one (const u08 *s, i64 from, i64 end, c32 ch) {
	if (from < 0) from = 0;
	if (from >= end) return -1;
	if (ch < 0x80) {
		const u08 *hit = memchr(s + from, (int)ch, (size_t)(end - from));
		return hit ? hit - s : -1;
	}
	u08 enc[4];
	i64 w = utf8_put(enc, ch);
	for (i64 i = from; i + w <= end; i++) {
		if (s[i] == enc[0] && memcmp(s + i, enc, (size_t)w) == 0) return i;
	}
	return -1;
}

// Whether the atom at p matches ch, without a full match object.
static inline __attribute__((always_inline)) int rex_raw_atom (const i64 *c, i64 flags, i64 p, c32 ch) {
	if (c[p] == REX_CHAR) {
		if (!(flags & REX_FLAG_I)) return ch == (c32)c[p+1];
		return rex_fold(ch) == rex_fold((c32)c[p+1]);
	}
	if (c[p] == REX_CLASS) {
		if (!(flags & REX_FLAG_I) && c[p+3] == 1 && !c[p+2])
			return (i64)ch >= c[p+4] && (i64)ch <= c[p+5];
		return rex_class_has(c, p, ch, flags);
	}
	return (flags & REX_FLAG_S) || !rex_line(ch);
}

// End index of a deterministic match at start, or -1. Capture writes are skipped.
static inline __attribute__((always_inline)) i64 rex_det_end (const i64 *code, const RexInfo *r, i64 flags, i64 ncap, const u08 *s, i64 n, i64 start) {
	if (ncap) return -1;
	const RexDop *d = (const RexDop *)((const i64 *)r + r->dops);
	i64 pos = start;
	for (i64 k = 0; k < r->ndops; k++) {
		// A required atom followed by the same greedy repeat is one plus-quantifier.
		if (k + 1 < r->ndops && d[k].kind == 2 && d[k+1].kind == 5 && d[k].a == d[k+1].a && d[k].b == d[k+1].b) {
			uint32_t lo = (uint32_t)d[k].a;
			uint32_t width = (uint32_t)(d[k].b - d[k].a);
			if (pos >= n) return -1;
			if (d[k].b < 0x80) {
				if ((uint32_t)(s[pos] - lo) > width) return -1;
				pos++;
				const u08 *p = s + pos, *end = s + n;
				while (p < end && (uint32_t)(*p - lo) <= width) p++;
				pos = p - s;
			} else {
				i64 w;
				c32 ch = rex_ch(s, n, pos, &w);
				if ((uint32_t)(ch - lo) > width) return -1;
				pos += w;
				while (pos < n) {
					ch = rex_ch(s, n, pos, &w);
					if ((uint32_t)(ch - lo) > width) break;
					pos += w;
				}
			}
			k++;
			continue;
		}
		switch (d[k].kind) {
		case 1: {
			if (pos >= n) return -1;
			c32 want = (c32)d[k].a;
			if (s[pos] < 0x80 && want < 0x80) {
				if (s[pos] != want && (!(flags & REX_FLAG_I) || rex_fold(s[pos]) != want)) return -1;
				pos++;
			} else {
				i64 w;
				c32 ch = rex_ch(s, n, pos, &w);
				if (ch != want && (!(flags & REX_FLAG_I) || rex_fold(ch) != want)) return -1;
				pos += w;
			}
			break;
		}
		case 2: {
			if (pos >= n) return -1;
			i64 w = 1;
			c32 ch = s[pos] < 0x80 && d[k].b < 0x80 ? (c32)s[pos] : rex_ch(s, n, pos, &w);
			if ((uint32_t)(ch - d[k].a) > (uint32_t)(d[k].b - d[k].a)) return -1;
			pos += w;
			break;
		}
		case 3: {
			if (pos >= n) return -1;
			if (__builtin_expect(s[pos] < 0x80, 1)) {
				if (!rex_raw_atom(code, flags, d[k].pc, s[pos])) return -1;
				pos++;
			} else {
				i64 w;
				c32 ch = rex_ch(s, n, pos, &w);
				if (!rex_raw_atom(code, flags, d[k].pc, ch)) return -1;
				pos += w;
			}
			break;
		}
		case 4: {
			c32 ch = (c32)d[k].a;
			if (ch < 0x80 && !(flags & REX_FLAG_I)) {
				const u08 *p = s + pos, *end = s + n;
				while (p < end && *p == ch) p++;
				pos = p - s;
			} else if (ch < 0x80) {
				while (pos < n && s[pos] < 0x80 && rex_fold(s[pos]) == ch) pos++;
			} else {
				while (pos < n) {
					i64 w;
					c32 got = rex_ch(s, n, pos, &w);
					if (!(flags & REX_FLAG_I) ? got != ch : rex_fold(got) != ch) break;
					pos += w;
				}
			}
			break;
		}
		case 5: {
			uint32_t lo = (uint32_t)d[k].a;
			uint32_t width = (uint32_t)(d[k].b - d[k].a);
			if (d[k].b < 0x80) {
				const u08 *p = s + pos, *end = s + n;
				while (p < end && (uint32_t)(*p - lo) <= width) p++;
				pos = p - s;
			} else {
				while (pos < n) {
					i64 w;
					c32 got = rex_ch(s, n, pos, &w);
					if ((uint32_t)(got - lo) > width) break;
					pos += w;
				}
			}
			break;
		}
		case 6:
			while (pos < n) {
				if (__builtin_expect(s[pos] < 0x80, 1)) {
					if (!rex_raw_atom(code, flags, d[k].pc, s[pos])) break;
					pos++;
				} else {
					i64 w;
					c32 ch = rex_ch(s, n, pos, &w);
					if (!rex_raw_atom(code, flags, d[k].pc, ch)) break;
					pos += w;
				}
			}
			break;
		case 7:
			break;
		case 8:
			if (!(pos == 0 || ((flags & REX_FLAG_M) && pos > 0 && rex_line(rex_ch_before(s, pos))))) return -1;
			break;
		case 9: {
			i64 w = 0;
			if (!(pos == n || ((flags & REX_FLAG_M) && pos < n && rex_line(rex_ch(s, n, pos, &w))))) return -1;
			break;
		}
		case 10: case 11: {
			int left = pos > 0 && rex_word(s[pos-1]);
			int right = pos < n && rex_word(s[pos]);
			if ((left != right) != (d[k].kind == 10)) return -1;
			break;
		}
		default:
			return -1;
		}
	}
	return pos;
}

// Bind a regex and subject for a search that does not backtrack.
static inline __attribute__((always_inline)) void rex_open_lite (RexMatch *m, p64 rex, const u08 *s, i64 n) {
	m->code = (const i64 *)rex[4];
	m->ncode = rex[5];
	m->s = s;
	m->n = n;
	m->ncap = rex[6];
	m->flags = rex[7];
	m->nquant = rex[8];
	m->info = (const RexInfo *)rex[9];
	m->limited = 0;
	m->caps = m->local_caps;
	m->prog = m->local_prog;
	m->stack = m->local_stack;
	m->arena = m->local_arena;
	m->scratch = m->local_scratch;
	m->delim_cache = -1;
}

// Choose the two rarest units of a literal, matching rex_prepare.
static inline __attribute__((always_inline)) void rex_pair_pick (const c32 *pat, i64 len, i64 *p1, i64 *p2) {
	i64 a = 0, b = len > 0 ? len - 1 : 0;
	int f1 = 1000, f2 = 1000;
	for (i64 j = 0; j < len; j++) {
		int f = rex_frequency(pat[j]);
		if (f < f1) { b = a; f2 = f1; a = j; f1 = f; }
		else if (f < f2) { b = j; f2 = f; }
	}
	*p1 = a;
	*p2 = b;
}

// One subject unit equals a literal unit, folding ASCII letters when asked.
static inline __attribute__((always_inline)) int rex_lit_eq (c32 ch, c32 want, int fold) {
	if (!fold || ch == want) return ch == want;
	if (want < 128) {
		if (want >= 'A' && want <= 'Z') return (ch | 32) == (c32)(want | 32);
		return 0;
	}
	return rex_fold(ch) == want;
}

#ifdef REX_NEON
// Nonzero when any 32-bit lane is set. Kept as one instruction so a miss skips mask packing.
static inline __attribute__((always_inline)) uint32_t rex_neon_hit (uint32x4_t v) {
	uint32_t hit;
	__asm__ ("umaxv %s0, %1.4s" : "=w" (hit) : "w" (v));
	return hit;
}
#endif

// Literal unit j, from a copied pattern or from CHAR bytecode.
static inline __attribute__((always_inline)) c32 rex_lit_want (const c32 *pat, const i64 *code, i64 j) {
	return pat ? pat[j] : (c32)code[2*j + 1];
}

// Bytes of a literal of len scalars.
static inline __attribute__((always_inline)) i64 rex_lit_bytes (const c32 *pat, const i64 *code, i64 len) {
	i64 n = 0;
	for (i64 j = 0; j < len; j++) {
		i64 w = rex_utf8_len(rex_lit_want(pat, code, j));
		if (w < 0) return -1;
		n += w;
	}
	return n;
}

// First byte index of a literal at or after from, or -1. pat is used when non-NULL, otherwise code.
static inline __attribute__((always_inline)) i64 rex_lit_at (const u08 *s, i64 n, i64 from, const c32 *pat, const i64 *code, i64 len, i64 p1, i64 p2, int fold) {
	if (len <= 0) return from <= n ? from : -1;
	if (from < 0) from = 0;
	i64 bytes = rex_lit_bytes(pat, code, len);
	if (bytes < 0) return -1;
	int ascii = bytes == len;
	if (!ascii) {
		u08 local[64];
		u08 *enc = local;
		if (bytes > 64) {
			enc = malloc((size_t)bytes);
			if (!enc) return -1;
		}
		i64 at = 0;
		for (i64 j = 0; j < len; j++) at += utf8_put(enc + at, rex_lit_want(pat, code, j));
		i64 found = -1;
		if (!fold) {
			for (i64 i = from; i + bytes <= n; ) {
				const u08 *hit = memchr(s + i, enc[0], (size_t)(n - bytes - i + 1));
				if (!hit) break;
				i = hit - s;
				if (memcmp(hit, enc, (size_t)bytes) == 0) { found = i; break; }
				i++;
			}
		} else {
			for (i64 i = from; i + bytes <= n; i++) {
				i64 si = i, pj = 0;
				int ok = 1;
				while (pj < len) {
					if (si >= n) { ok = 0; break; }
					i64 w;
					c32 ch = rex_ch(s, n, si, &w);
					if (!rex_lit_eq(ch, rex_lit_want(pat, code, pj), 1)) { ok = 0; break; }
					si += w;
					pj++;
				}
				if (ok) { found = i; break; }
			}
		}
		if (enc != local) free(enc);
		return found;
	}
	i64 last = n - len;
	if (from > last) return -1;
	c32 c1 = rex_lit_want(pat, code, p1), c2 = rex_lit_want(pat, code, p2);
	u08 mask1 = (fold && c1 >= 'A' && c1 <= 'Z') ? 32 : 0;
	u08 mask2 = (fold && c2 >= 'A' && c2 <= 'Z') ? 32 : 0;
	i64 i = from;
#ifdef REX_NEON
	if (c1 < 128 && c2 < 128) {
		uint8x16_t b1 = vdupq_n_u8((uint8_t)(c1 | mask1)), b2 = vdupq_n_u8((uint8_t)(c2 | mask2));
		uint8x16_t f1 = vdupq_n_u8(mask1), f2 = vdupq_n_u8(mask2);
		for (; i + 16 <= last + 1; i += 16) {
			uint8x16_t p1b = vld1q_u8(s + i + p1);
			uint8x16_t p2b = vld1q_u8(s + i + p2);
			uint8x16_t hit = vandq_u8(vceqq_u8(vorrq_u8(p1b, f1), b1), vceqq_u8(vorrq_u8(p2b, f2), b2));
			if (!vmaxvq_u8(hit)) continue;
			uint32_t mask = rex_byte_mask(hit);
			while (mask) {
				i64 at = i + __builtin_ctz(mask);
				int ok = 1;
				for (i64 j = 0; j < len; j++) if (!rex_lit_eq(s[at+j], rex_lit_want(pat, code, j), fold)) { ok = 0; break; }
				if (ok) return at;
				mask &= mask - 1;
			}
		}
	}
#endif
	for (; i <= last; i++) {
		if (((u08)s[i+p1] | mask1) != (u08)(c1 | mask1) || ((u08)s[i+p2] | mask2) != (u08)(c2 | mask2)) continue;
		int ok = 1;
		for (i64 j = 0; j < len; j++) if (!rex_lit_eq(s[i+j], rex_lit_want(pat, code, j), fold)) { ok = 0; break; }
		if (ok) return i;
	}
	return -1;
}

// First index of pat in s at or after from, or -1. fold compares ASCII letters by case.
static inline __attribute__((always_inline)) i64 rex_find_units (const u08 *s, i64 n, i64 from, const c32 *pat, i64 len, int fold) {
	i64 p1 = 0, p2 = len > 0 ? len - 1 : 0;
	if (len > 0) rex_pair_pick(pat, len, &p1, &p2);
	return rex_lit_at(s, n, from, pat, NULL, len, p1, p2, fold);
}

// Copy a run of CHAR instructions into pat. Returns the length, or -1 when the run is not only characters.
static i64 rex_copy_chars (const i64 *c, i64 p, i64 end, c32 *pat, i64 cap) {
	i64 n = 0;
	while (p < end && c[p] == REX_CHAR) {
		if (n >= cap) return -1;
		pat[n++] = (c32)c[p+1];
		p += 2;
	}
	return p == end ? n : -1;
}

// Whether the pattern is a positive fixed literal lookbehind followed by a literal.
static inline __attribute__((always_inline)) int rex_look_shape (const i64 *c, i64 ncode, i64 *look_len, i64 *suf_at, i64 *suf_len) {
	if (ncode < 2 || c[0] != REX_BEHIND || c[2]) return 0;
	i64 after = c[1];
	if (after < 6 || after > ncode) return 0;
	i64 nlook = 0, p = 5;
	while (p < after - 1) {
		if (c[p] != REX_CHAR) return 0;
		nlook++;
		p += 2;
	}
	if (p != after - 1 || c[after - 1] != REX_BEHINDRET) return 0;
	i64 ns = 0, q = after;
	while (q < ncode && c[q] == REX_CHAR) { ns++; q += 2; }
	if (q >= ncode || c[q] != REX_MATCH || nlook + ns <= 0) return 0;
	*look_len = nlook;
	*suf_at = after;
	*suf_len = ns;
	return 1;
}

// Search a positive literal lookbehind by finding the concatenated literal.
static inline __attribute__((always_inline)) int rex_look_find (RexMatch *m, i64 from) {
	i64 look_len = 0, suf_at = 0, suf_len = 0;
	if (m->ncap || !rex_look_shape(m->code, m->ncode, &look_len, &suf_at, &suf_len)) return 0;
	i64 total = look_len + suf_len;
	c32 local[64];
	c32 *pat = local;
	if (total > 64) {
		pat = malloc((size_t)total * sizeof(c32));
		if (!pat) { rex_limit(m); return 0; }
	}
	i64 n = 0;
	for (i64 p = 5; n < look_len; p += 2) pat[n++] = (c32)m->code[p+1];
	for (i64 p = suf_at; n < total; p += 2) pat[n++] = (c32)m->code[p+1];
	int fold = (int)(m->flags & REX_FLAG_I);
	// The first-unit filter already points at the suffix, so only those starts need a compare.
	for (i64 start = from; start <= m->n; ) {
		start = rex_candidate(m, start);
		if (start < 0) break;
		int ok = start >= look_len && start + suf_len <= m->n;
		if (ok && !fold) {
			for (i64 j = 0; j < total; j++) {
				if (m->s[start - look_len + j] != pat[j]) { ok = 0; break; }
			}
		} else if (ok) {
			for (i64 j = 0; j < total; j++) {
				if (rex_fold(m->s[start - look_len + j]) != rex_fold(pat[j])) { ok = 0; break; }
			}
		}
		if (ok) {
			if (pat != local) free(pat);
			m->caps[0] = start;
			m->caps[1] = start + suf_len;
			return 1;
		}
		start++;
	}
	if (pat != local) free(pat);
	return 0;
}

// Leftmost match among literal alternatives. Ties keep the earlier alternative.
static inline __attribute__((always_inline)) int rex_alt_find (RexMatch *m, i64 from) {
	const RexInfo *r = m->info;
	i64 best = -1, best_len = 0;
	int fold = (int)(m->flags & REX_FLAG_I);
	for (i64 k = 0; k < r->nalt; k++) {
		c32 local[32];
		c32 *pat = local;
		i64 p = r->alt[k], len = 0;
		while (m->code[p] == REX_CHAR) { len++; p += 2; }
		if (len > 32) {
			pat = malloc((size_t)len * sizeof(c32));
			if (!pat) { rex_limit(m); return 0; }
		}
		if (rex_copy_chars(m->code, r->alt[k], p, pat, len) != len) {
			if (pat != local) free(pat);
			return 0;
		}
		i64 at = rex_find_units(m->s, m->n, from, pat, len, fold);
		if (pat != local) free(pat);
		if (at >= 0 && (best < 0 || at < best)) {
			best = at;
			best_len = rex_lit_bytes(pat, NULL, len);
			if (best_len < 0) best_len = 0;
			if (best == from) break;
		}
	}
	if (best < 0) return 0;
	m->caps[0] = best;
	m->caps[1] = best + best_len;
	return 1;
}

// Copy a literal pattern out of bytecode. Returns NULL when allocation fails.
static c32 *rex_lit_pat (const i64 *c, i64 len, c32 *local, i64 cap) {
	c32 *pat = local;
	if (len > cap) {
		pat = malloc((size_t)len * sizeof(c32));
		if (!pat) return NULL;
	}
	for (i64 j = 0; j < len; j++) pat[j] = (c32)c[2*j + 1];
	return pat;
}

// Search a pattern that is only a literal, before falling back to the interpreter.
static int rex_literal_find (RexMatch *m, i64 from) {
	const RexInfo *r = m->info;
	i64 len = r->minlen;
	i64 at = rex_lit_at(m->s, m->n, from, NULL, m->code, len, r->p1, r->p2, (int)(m->flags & REX_FLAG_I));
	if (at < 0) return 0;
	m->caps[0] = at;
	i64 width = rex_lit_bytes(NULL, m->code, len);
	if (width < 0) return 0;
	m->caps[1] = at + width;
	return 1;
}

// Next candidate after a delimiter atom.
static i64 rex_delim_candidate (RexMatch *m, i64 start) {
	const RexInfo *r = m->info;
	while (start <= m->n) {
		i64 d = m->delim_cache;
		if (d < start + 1) {
			d = rex_scan_one(m->s, start + 1, m->n, (c32)r->delim);
			if (d < 0) return -1;
			m->delim_cache = d;
		}
		i64 l = d;
		while (l > start && rex_atom_match(m, r->delim_atom, m->s[l-1])) l--;
		for (i64 k = l; k < d; k++) {
			if (r->boundary && !rex_at_boundary(m, k)) continue;
			return k;
		}
		start = d + 1;
	}
	return -1;
}

// Find a match at or after from.
static int rex_find_from (RexMatch *m, i64 from) {
	if (m->limited || !m->caps || !m->prog) return 0;
	if (from < 0) from = 0;
	const RexInfo *r = m->info;
	if (r->literal) return rex_literal_find(m, from);
	if (r->nalt) return rex_alt_find(m, from);
	if (!m->ncap && m->ncode > 0 && m->code[0] == REX_BEHIND) {
		i64 look_len = 0, suf_at = 0, suf_len = 0;
		if (rex_look_shape(m->code, m->ncode, &look_len, &suf_at, &suf_len)) {
			int ascii = 1;
			for (i64 j = 0; j < look_len + suf_len && ascii; j++) {
				c32 ch = j < look_len ? (c32)m->code[6 + 2*j] : (c32)m->code[suf_at + 2*(j - look_len) + 1];
				if (ch >= 128) ascii = 0;
			}
			if (ascii) return rex_look_find(m, from);
		}
	}
	for (i64 start = from; start <= m->n; start++) {
		if (m->limited) return 0;
		if (r->delimited && !r->anchored) start = rex_delim_candidate(m, start);
		else start = rex_candidate(m, start);
		if (start < 0) return 0;
		if (rex_try_at(m, start)) return 1;
	}
	return 0;
}

// Full search for patterns that need a match object. Kept out of line so an anchored test stays small.
static __attribute__((noinline)) int rex_search_full (p64 rex, const u08 *s, i64 n) {
	const RexInfo *r = (const RexInfo *)rex[9];
	RexMatch m;
	i64 look_len = 0, suf_at = 0, suf_len = 0;
	int lite = r->literal || r->nalt || (!rex[6] && rex_look_shape((const i64 *)rex[4], rex[5], &look_len, &suf_at, &suf_len));
	if (lite) {
		rex_open_lite(&m, rex, s, n);
		int hit = rex_find_from(&m, 0);
		rex_finish(&m);
		return hit;
	}
	rex_open(&m, rex, s, n);
	int hit = rex_find_from(&m, 0);
	rex_finish(&m);
	return hit;
}

// Search a subject and leave captures on the match.
static inline __attribute__((always_inline)) int rex_search (p64 rex, const u08 *s, i64 n) {
	const RexInfo *r = (const RexInfo *)rex[9];
	if (r->anchored && r->deterministic && rex[6] == 0)
		return rex_det_end((const i64 *)rex[4], r, rex[7], 0, s, n, 0) >= 0;
	return rex_search_full(rex, s, n);
}


// Characters of a string value, and their count.
static inline __attribute__((always_inline)) s32 typ_units (i64 v, i64 *n);

// Receiver of the current method call.
static __thread i64 call_recv;

i64 call_recv_get (void) { return call_recv; }
void call_recv_set (i64 v) { call_recv = v; }

// Shared regex.test body: the receiver is the regex.
static i64 rex_method_test (i64 arc, p64 arv, p64 are) {
	(void)are;
	i64 pack[2];
	pack[0] = call_recv;
	pack[1] = arc >= 1 ? arv[0] : IS_NIL;
	return typ_rex_test(arc >= 1 ? 2 : 1, pack);
}

// One function object shared by every regex.
static i64 rex_test_funobj[4];
static i64 rex_test_fun;
static i64 rex_test_name;

i64 rex_test_value (void) {
	if (!rex_test_fun) {
		fun_to_set(rex_test_funobj, (i64)&rex_method_test);
		len_to_set(rex_test_funobj, 1);
		env_to_set(rex_test_funobj, 0);
		mem_to_set(rex_test_funobj, 0);
		rex_test_fun = fun_to_any(rex_test_funobj);
	}
	return rex_test_fun;
}

i64 rex_test_key (void) {
	if (!rex_test_name) rex_test_name = const_str("test");
	return rex_test_name;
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

// Adds n to a negative i, then clamps the result into [0, n].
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
	sbuf b = {0};
	for (i64 i = 0; i < arc; i++) {
		if (any_is_nan(arv[i])) {
			free(b.data);
			return IS_NIL;
		}
		i64 cp = dec_int(arv[i]) & 0xFFFF;
		if (cp >= 0xD800 && cp <= 0xDBFF && i + 1 < arc && !any_is_nan(arv[i + 1])) {
			i64 lo = dec_int(arv[i + 1]) & 0xFFFF;
			if (lo >= 0xDC00 && lo <= 0xDFFF) {
				sb_push(&b, (c32)(0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00)));
				i++;
				continue;
			}
		}
		if (cp >= 0xD800 && cp <= 0xDFFF) cp = 0xFFFD;
		sb_push(&b, (c32)cp);
	}
	i64 r = mkstr(b.data, b.len);
	free(b.data);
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
	if (m == 0) return any_to_dec(from, 0);
	if (m > n) return any_to_dec(-1, 0);
	for (i64 i = from; i + m <= n; ) {
		const u08 *hit = memchr(h + i, k[0], (size_t)(n - m - i + 1));
		if (!hit) break;
		i = hit - h;
		if (m == 1 || memcmp(hit, k, (size_t)m) == 0) return any_to_dec(i, 0);
		i++;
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
		if (i > 0 && seplen > 0) sb_copy(&b, sep, seplen);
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

// Trims whitespace from the start and/or end of a string argument.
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
// str.trimEnd(s): removes trailing whitespace.
i64 typ_str_trimEnd (i64 arc, p64 arv) { return typ_trim(arc, arv, 0, 1); }

// the string helpers below share these pieces

// characters of a string value, and their count
static inline __attribute__((always_inline)) s32 typ_units (i64 v, i64 *n) {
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
	if (m == 0) return from;
	if (m > n) return -1;
	for (i64 i = from; i + m <= n; ) {
		const u08 *hit = memchr(h + i, k[0], (size_t)(n - m - i + 1));
		if (!hit) break;
		i = hit - h;
		if (m == 1 || memcmp(hit, k, (size_t)m) == 0) return i;
		i++;
	}
	return -1;
}

// Appends n characters from src to b.
static void typ_put (sbuf *b, s32 src, i64 n) {
	sb_copy(b, src, n);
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
	c32 cp;
	utf8_get(mem, n, i, &cp);
	return any_to_dec(cp, 0);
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
		sb_push(&b, (c32)cp);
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
		if (m == 0 || memcmp(h + i, k, (size_t)m) == 0) return any_to_dec(i, 0);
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
	return var_to_any(pos + m <= n && (m == 0 || memcmp(h + pos, k, (size_t)m) == 0));
}

// str.endsWith(s, suffix, end = length): true when s has suffix ending at end
i64 typ_str_endsWith (i64 arc, p64 arv) {
	i64 end, n, m;
	if (arc < 2 || !any_is_str(arv[0]) || !any_is_str(arv[1]) || !typ_index(arc, arv, 2, INT64_MAX, &end)) return IS_NIL;
	s32 h = typ_units(arv[0], &n);
	s32 k = typ_units(arv[1], &m);
	end = typ_bound(end, n);
	i64 start = end - m;
	return var_to_any(start >= 0 && (m == 0 || memcmp(h + start, k, (size_t)m) == 0));
}

// pieces of h split by the separator k, at most limit of them; with out == NULL only counts them
static i64 typ_split (s32 h, i64 n, s32 k, i64 m, i64 limit, p64 out) {
	i64 count = 0;
	if (m == 0) {
		for (i64 i = 0; i < n && count < limit; count++) {
			c32 cp;
			i64 w = utf8_get(h, n, i, &cp);
			if (out) out[count] = mkstr(h + i, w);
			i += w;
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

static i64 rex_search_full_at (p64 rex, const u08 *h, i64 n);

// Start index of the first match, or -1. Literal and lookaround patterns take the same paths as str.search.
// Kept out of line so an anchored test does not pull this search into the matcher.
static __attribute__((noinline)) i64 rex_search_at (p64 rex, const u08 *h, i64 n) {
	const RexInfo *r = (const RexInfo *)rex[9];
	if (r->literal) {
		return rex_lit_at(h, n, 0, NULL, (const i64 *)rex[4], r->minlen, r->p1, r->p2, (int)(rex[7] & REX_FLAG_I));
	}
	if (r->anchored && r->deterministic && rex[6] == 0)
		return rex_det_end((const i64 *)rex[4], r, rex[7], 0, h, n, 0) >= 0 ? 0 : -1;
	i64 look_len = 0, suf_at = 0, suf_len = 0;
	if (!rex[6] && rex_look_shape((const i64 *)rex[4], rex[5], &look_len, &suf_at, &suf_len)) {
		int ascii = 1;
		const i64 *look_code = (const i64 *)rex[4];
		for (i64 j = 0; j < look_len + suf_len && ascii; j++) {
			c32 ch = j < look_len ? (c32)look_code[6 + 2*j] : (c32)look_code[suf_at + 2*(j - look_len) + 1];
			if (ch >= 128) ascii = 0;
		}
		if (!ascii) return rex_search_full_at(rex, h, n);
	}
	if (!rex[6] && rex_look_shape((const i64 *)rex[4], rex[5], &look_len, &suf_at, &suf_len)) {
		const i64 *code = (const i64 *)rex[4];
		i64 flags = rex[7];
		int fold = (int)(flags & REX_FLAG_I);
		i64 at = -1;
		i64 from = look_len;
		i64 last = n - suf_len;
		while (from <= last) {
			i64 start = from;
			if (suf_len > 0 && !fold) {
				start = rex_scan_one(h, from, last + 1, (c32)code[suf_at + 1]);
				if (start < 0) break;
			}
			int ok = 1;
			if (!fold) {
				for (i64 j = 0; j < suf_len && ok; j++) {
					if (h[start + j] != (c32)code[suf_at + 2*j + 1]) ok = 0;
				}
				for (i64 j = 0; j < look_len && ok; j++) {
					if (h[start - look_len + j] != (c32)code[5 + 2*j + 1]) ok = 0;
				}
			} else {
				for (i64 j = 0; j < suf_len && ok; j++) {
					if (rex_fold(h[start + j]) != rex_fold((c32)code[suf_at + 2*j + 1])) ok = 0;
				}
				for (i64 j = 0; j < look_len && ok; j++) {
					if (rex_fold(h[start - look_len + j]) != rex_fold((c32)code[5 + 2*j + 1])) ok = 0;
				}
			}
			if (ok) { at = start; break; }
			from = start + 1;
		}
		return at;
	}
	return rex_search_full_at(rex, h, n);
}

// Search that needs a match object. Kept out of line so a literal search stays small.
static __attribute__((noinline)) i64 rex_search_full_at (p64 rex, const u08 *h, i64 n) {
	const RexInfo *r = (const RexInfo *)rex[9];
	RexMatch m;
	if (r->literal || r->nalt)
		rex_open_lite(&m, rex, h, n);
	else
		rex_open(&m, rex, h, n);
	i64 at = rex_find_from(&m, 0) ? m.caps[0] : -1;
	rex_finish(&m);
	return at;
}

// str.search(s, pattern): start index of the first match, or -1; g does not change the start
i64 typ_str_search (i64 arc, p64 arv) {
	if (arc < 2 || !any_is_str(arv[0])) return IS_NIL;
	p64 rex = rex_data(arv[1]);
	if (!rex) return IS_NIL;
	i64 n;
	s32 h = typ_units(arv[0], &n);
	return any_to_dec(rex_search_at(rex, h, n), 0);
}

// Match a compiled pattern against a subject. Anchored deterministic patterns with no
// captures stay on the opcode list; every other pattern uses the full search.
i64 typ_rex_test_rx (p64 rex, i64 subject) {
	if (!rex || !any_is_str(subject)) return IS_NIL;
	i64 n;
	s32 h = typ_units(subject, &n);
	const RexInfo *r = (const RexInfo *)rex[9];
	if (r->anchored && r->deterministic && rex[6] == 0)
		return var_to_any(rex_det_end((const i64 *)rex[4], r, rex[7], 0, h, n, 0) >= 0);
	return var_to_any(rex_search_at(rex, h, n) >= 0);
}

// regex.test(subject): true or false, or null when the receiver is not a regex or the subject is not a string.
i64 typ_rex_test (i64 arc, p64 arv) {
	if (arc < 2 || !any_is_str(arv[1])) return IS_NIL;
	p64 rex = rex_data(arv[0]);
	if (!rex) return IS_NIL;
	return typ_rex_test_rx(rex, arv[1]);
}

typedef struct {
	p64 arr;
	p64 mem;
	i64 len;
	i64 cap;
} RexArray;

// Append a value to a split or match array.
static inline __attribute__((always_inline)) void rex_arr_push (RexArray *out, i64 value) {
	if (__builtin_expect(out->len >= out->cap, 0)) {
		i64 next = out->cap ? out->cap * 2 : 8;
		p64 grown = new_to_get(next, sizeof(i64));
		blk_kind_set(grown, KIND_VALS);
		if (out->len) memcpy(grown, out->mem, (size_t)out->len * sizeof(i64));
		mem_to_set(out->arr, grown);
		out->mem = grown;
		out->cap = blk_size(grown) / (i64)sizeof(i64);
	}
	out->mem[out->len++] = value;
	len_to_set(out->arr, out->len);
}

// Capture index as a string, or null when it did not participate.
static i64 rex_capture (RexMatch *m, i64 index) {
	i64 a = m->caps[index * 2], b = m->caps[index * 2 + 1];
	if (a < 0 || b < 0) return IS_NIL;
	return mkstr(m->s + a, b - a);
}

// ECMA-262 @@split for a regex separator: sticky match from each byte index, insert captures
static i64 rex_split (i64 subject, i64 needle, i64 limit) {
	i64 n;
	s32 h = typ_units(subject, &n);
	if (limit == 0) return mem_to_any(mkarr_obj(0));
	p64 data = rex_data(needle);
	const RexInfo *split_info = (const RexInfo *)data[9];
	if (data[6] == 0 && split_info->deterministic && !split_info->anchored) {
		RexMatch m;
		rex_open_lite(&m, data, h, n);
		i64 local_a[64], local_b[64];
		i64 *pa = local_a, *pb = local_b, cap = 64, np = 0;
		i64 p = 0, q = 0, count = 0;
		if (n == 0) {
			i64 end = rex_det_end(m.code, split_info, m.flags, 0, h, n, 0);
			p64 arr = mkarr_obj(end >= 0 ? 0 : 1);
			if (end < 0) mem_to_get(arr, p64)[0] = mkstr(h, 0);
			rex_finish(&m);
			return mem_to_any(arr);
		}
		while (q < n && count < limit) {
			if (split_info->delimited) q = rex_delim_candidate(&m, q);
			else q = rex_candidate(&m, q);
			if (q < 0 || q >= n) break;
			i64 e = rex_det_end(m.code, split_info, m.flags, 0, h, n, q);
			if (e < 0) { q++; continue; }
			if (e > n) e = n;
			if (e == p) { q++; continue; }
			if (np == cap) {
				i64 next = cap * 2;
				i64 *na = malloc((size_t)next * sizeof(i64));
				i64 *nb = malloc((size_t)next * sizeof(i64));
				if (!na || !nb) { free(na); free(nb); rex_limit(&m); break; }
				memcpy(na, pa, (size_t)np * sizeof(i64));
				memcpy(nb, pb, (size_t)np * sizeof(i64));
				if (pa != local_a) { free(pa); free(pb); }
				pa = na; pb = nb; cap = next;
			}
			pa[np] = p;
			pb[np] = q - p;
			np++;
			count++;
			if (count == limit) break;
			p = e;
			q = p;
		}
		if (!m.limited && count < limit) {
			if (np == cap) {
				i64 next = cap * 2;
				i64 *na = malloc((size_t)next * sizeof(i64));
				i64 *nb = malloc((size_t)next * sizeof(i64));
				if (!na || !nb) { free(na); free(nb); rex_limit(&m); }
				else {
					memcpy(na, pa, (size_t)np * sizeof(i64));
					memcpy(nb, pb, (size_t)np * sizeof(i64));
					if (pa != local_a) { free(pa); free(pb); }
					pa = na; pb = nb; cap = next;
				}
			}
			if (!m.limited) {
				pa[np] = p;
				pb[np] = n - p;
				np++;
			}
		}
		p64 arr = mkarr_obj(m.limited ? 0 : np);
		if (!m.limited) {
			p64 mem = mem_to_get(arr, p64);
			for (i64 i = 0; i < np; i++) mem[i] = mkstr(h + pa[i], pb[i]);
		}
		if (pa != local_a) { free(pa); free(pb); }
		rex_finish(&m);
		return mem_to_any(arr);
	}
	RexMatch m;
	rex_open(&m, data, h, n);
	p64 arr = mkarr_obj(0);
	RexArray out = {arr, mem_to_get(arr, p64), 0, 0};
	if (out.mem) out.cap = heap_size(out.mem) / (i64)sizeof(i64);
	i64 count = 0;
	if (n == 0) {
		if (!rex_try_at(&m, 0)) rex_arr_push(&out, mkstr(h, 0));
		rex_finish(&m);
		return mem_to_any(arr);
	}
	const RexInfo *r = m.info;
	i64 p = 0, q = 0;
	while (q < n && count < limit) {
		if (m.limited) break;
		if (r->delimited && !r->anchored) q = rex_delim_candidate(&m, q);
		else q = rex_candidate(&m, q);
		if (q < 0 || q >= n) break;
		if (!rex_try_at(&m, q)) {
			q++;
			continue;
		}
		i64 e = m.caps[1];
		if (e > n) e = n;
		if (e == p) {
			q++;
			continue;
		}
		rex_arr_push(&out, mkstr(h + p, q - p));
		count++;
		if (count == limit) {
			rex_finish(&m);
			return mem_to_any(arr);
		}
		p = e;
		for (i64 i = 1; i <= m.ncap; i++) {
			rex_arr_push(&out, rex_capture(&m, i));
			count++;
			if (count == limit) {
				rex_finish(&m);
				return mem_to_any(arr);
			}
		}
		q = p;
	}
	if (!m.limited && count < limit) rex_arr_push(&out, mkstr(h + p, n - p));
	rex_finish(&m);
	return mem_to_any(arr);
}

enum { RS_LITERAL = 0, RS_MATCH = -1, RS_PREFIX = -2, RS_SUFFIX = -3 };

// A replacement template piece. Positive kinds are capture groups.
typedef struct {
	i64 kind;
	i64 from;
	i64 len;
} RexSubst;

// Record a literal span of a replacement string.
static inline void rex_subst_literal (RexSubst *parts, i64 *count, i64 from, i64 len) {
	if (*count) {
		RexSubst *prev = &parts[*count - 1];
		if (prev->kind == RS_LITERAL && prev->from + prev->len == from) {
			prev->len += len;
			return;
		}
	}
	parts[*count] = (RexSubst){RS_LITERAL, from, len};
	(*count)++;
}

// ECMA-262 GetSubstitution for $$, $&, $`, $', and $n; $< is copied because named captures are deferred
static i64 rex_parse_subst (RexSubst *parts, const u08 *w, i64 wn, i64 ncap) {
	i64 i = 0, count = 0;
	while (i < wn) {
		if (w[i] != '$' || i + 1 >= wn) {
			i64 from = i++;
			while (i < wn && (w[i] != '$' || i + 1 >= wn)) i++;
			rex_subst_literal(parts, &count, from, i - from);
			continue;
		}
		c32 next = w[i + 1];
		i64 kind = 1;
		if (next == '$') {
			rex_subst_literal(parts, &count, i, 1);
			i += 2;
			continue;
		} else if (next == '`') kind = RS_PREFIX;
		else if (next == '&') kind = RS_MATCH;
		else if (next == '\'') kind = RS_SUFFIX;
		else if (next >= '0' && next <= '9') {
			i64 digits = 1;
			i64 index = next - '0';
			if (i + 2 < wn && w[i + 2] >= '0' && w[i + 2] <= '9') {
				digits = 2;
				index = index * 10 + (w[i + 2] - '0');
			}
			if (index > ncap && digits == 2) {
				digits = 1;
				index = next - '0';
			}
			if (index >= 1 && index <= ncap) parts[count++] = (RexSubst){index, 0, 0};
			else rex_subst_literal(parts, &count, i, 1 + digits);
			i += 1 + digits;
			continue;
		} else if (next == '<') {
			rex_subst_literal(parts, &count, i, 2);
			i += 2;
			continue;
		} else {
			rex_subst_literal(parts, &count, i, 1);
			i += 1;
			continue;
		}
		parts[count++] = (RexSubst){kind, 0, 0};
		i += 2;
	}
	return count;
}

// Replacement output is written directly into the character buffer of the resulting string.
static __attribute__((noinline)) void rex_out_grow (sbuf *b, p64 obj, i64 n) {
	i64 need = b->len + n;
	i64 cap = b->cap ? b->cap * 2 : 32;
	while (cap < need) cap *= 2;
	u08 *data = (u08 *)new_to_get(cap + 1, 1);
	blk_kind_set((p64)data, KIND_CHARS);
	if (b->len) memcpy(data, b->data, (size_t)b->len);
	mem_to_set(obj, data);
	b->data = data;
	b->cap = blk_size(data) - 1;
}

// Append bytes to a replacement buffer.
static inline __attribute__((always_inline)) void rex_out_copy (sbuf *b, p64 obj, const u08 *src, i64 n) {
	if (__builtin_expect(b->cap - b->len < n, 0)) rex_out_grow(b, obj, n);
	u08 *d = b->data + b->len;
	if (n <= 8) {
		for (i64 i = 0; i < n; i++) d[i] = src[i];
	} else memcpy(d, src, (size_t)n);
	b->len += n;
}

// replace or replaceAll with a regex needle.
static i64 rex_replace (i64 subject, i64 needle, i64 replacement, int all) {
	i64 n, wn;
	s32 h = typ_units(subject, &n);
	s32 w = typ_units(replacement, &wn);
	RexMatch m;
	rex_open(&m, rex_data(needle), h, n);
	int global = all || (m.flags & REX_FLAG_G);
	RexSubst local[16];
	RexSubst *parts = local;
	i64 nparts = 0;
	p64 obj = NULL;
	sbuf b = {0};
	i64 last = 0, from = 0;
	for (;;) {
		if (!rex_find_from(&m, from)) break;
		if (!obj) {
			if (wn > 16) {
				parts = malloc((size_t)wn * sizeof(RexSubst));
				if (!parts) ally_fail("out of memory");
			}
			nparts = rex_parse_subst(parts, w, wn, m.ncap);
			obj = new_to_get(4, sizeof(i64));
			blk_kind_set(obj, KIND_STR);
			fun_to_set(obj, &fun_of_str);
			rex_out_grow(&b, obj, n + wn);
		}
		i64 start = m.caps[0], end = m.caps[1];
		rex_out_copy(&b, obj, h + last, start - last);
		for (i64 k = 0; k < nparts; k++) {
			i64 kind = parts[k].kind;
			if (kind == RS_LITERAL) rex_out_copy(&b, obj, w + parts[k].from, parts[k].len);
			else if (kind > 0) {
				i64 a = m.caps[kind * 2], z = m.caps[kind * 2 + 1];
				if (a >= 0 && z >= 0) rex_out_copy(&b, obj, h + a, z - a);
			} else if (kind == RS_MATCH) rex_out_copy(&b, obj, h + start, end - start);
			else if (kind == RS_PREFIX) rex_out_copy(&b, obj, h, start);
			else rex_out_copy(&b, obj, h + end, n - end);
		}
		last = end;
		if (!global) break;
		if (start == end) {
			from = end + 1;
			if (from > n) break;
		} else from = end;
	}
	if (parts != local) free(parts);
	if (!obj) {
		rex_finish(&m);
		return mkstr(h, n);
	}
	rex_out_copy(&b, obj, h + last, n - last);
	rex_finish(&m);
	b.data[b.len] = 0;
	((p64)b.data)[-1] = b.len * (i64)1;
	len_to_set(obj, b.len);
	return str_to_any(obj);
}

// str.split(s, sep, limit): the pieces of s between sep; with no string sep the whole string is one piece
i64 typ_str_split (i64 arc, p64 arv) {
	i64 n, limit;
	if (arc < 1 || !any_is_str(arv[0]) || !typ_index(arc, arv, 2, 4294967295LL, &limit)) return IS_NIL;
	limit = (i64)(uint32_t)limit;
	s32 h = typ_units(arv[0], &n);
	if (arc >= 2 && rex_data(arv[1])) return rex_split(arv[0], arv[1], limit);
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
	if (arc >= 2 && any_is_str(arv[0]) && rex_data(arv[1])) {
		if (arc < 3 || !any_is_str(arv[2])) return IS_NIL;
		return rex_replace(arv[0], arv[1], arv[2], 0);
	}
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
	if (arc >= 2 && any_is_str(arv[0]) && rex_data(arv[1])) {
		if (arc < 3 || !any_is_str(arv[2])) return IS_NIL;
		return rex_replace(arv[0], arv[1], arv[2], 1);
	}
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
		if (m == 0) {
			c32 cp;
			start = at + utf8_get(h, n, at, &cp);
		} else start = at + m;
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

// Uppercases one character for Latin-1, Latin Extended-A, Greek, and Cyrillic; others stay unchanged.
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

// Maps each character of a string argument to upper or lower case.
static i64 typ_map (i64 arc, p64 arv, int upper) {
	i64 n;
	if (arc < 1 || !any_is_str(arv[0])) return IS_NIL;
	s32 h = typ_units(arv[0], &n);
	int ascii = 1;
	for (i64 i = 0; i < n; i++) if (h[i] >= 0x80) { ascii = 0; break; }
	if (ascii) {
		sbuf b = {0};
		sb_copy(&b, h, n);
		for (i64 i = 0; i < n; i++) {
			u08 c = b.data[i];
			if (upper && c >= 'a' && c <= 'z') b.data[i] = (u08)(c - 32);
			else if (!upper && c >= 'A' && c <= 'Z') b.data[i] = (u08)(c + 32);
		}
		return typ_done(&b);
	}
	sbuf b = {0};
	for (i64 i = 0; i < n; ) {
		c32 cp;
		i64 w = utf8_get(h, n, i, &cp);
		if (upper && cp == 0xDF) {
			sb_push(&b, 'S');
			sb_push(&b, 'S');
		} else {
			sb_push(&b, upper ? typ_upper(cp) : typ_lower(cp));
		}
		i += w;
	}
	return typ_done(&b);
}

// str.toLowerCase(s), str.toUpperCase(s) and their locale variants (the same mapping for every locale)
i64 typ_str_toLowerCase (i64 arc, p64 arv) { return typ_map(arc, arv, 0); }
// str.toUpperCase(s): uppercase mapping; null when s is not a string.
i64 typ_str_toUpperCase (i64 arc, p64 arv) { return typ_map(arc, arv, 1); }
// str.toLocaleLowerCase(s): same mapping as toLowerCase.
i64 typ_str_toLocaleLowerCase (i64 arc, p64 arv) { return typ_map(arc, arv, 0); }
// str.toLocaleUpperCase(s): same mapping as toUpperCase.
i64 typ_str_toLocaleUpperCase (i64 arc, p64 arv) { return typ_map(arc, arv, 1); }

// str.padStart(s, length, fill = " ") and str.padEnd(s, length, fill = " ")
static i64 typ_pad (i64 arc, p64 arv, int start) {
	i64 n, target, fm = 1;
	if (arc < 1 || !any_is_str(arv[0])) return IS_NIL;
	s32 h = typ_units(arv[0], &n);
	if (!typ_index(arc, arv, 1, 0, &target)) return IS_NIL;
	static u08 space[1] = {' '};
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
	for (i64 left = need; left > 0; ) {
		i64 take = left < fm ? left : fm;
		sb_copy(&b, fill, take);
		left -= take;
	}
	if (start) typ_put(&b, h, n);
	return typ_done(&b);
}

// str.padStart(s, length, fill = " "): pads on the left to length.
i64 typ_str_padStart (i64 arc, p64 arv) { return typ_pad(arc, arv, 1); }
// str.padEnd(s, length, fill = " "): pads on the right to length.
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

// Prototype of var.toString: any value as text, branching on the runtime tag.
i64 typ_var_toString (i64 arc, p64 arv);

// str.toString(s) and str.valueOf(s): s itself
i64 typ_str_toString (i64 arc, p64 arv) {
	if (arc < 1 || !any_is_str(arv[0])) return IS_NIL;
	return any_to_str(arv[0]);
}

// str.valueOf(s): s itself.
i64 typ_str_valueOf (i64 arc, p64 arv) { return typ_str_toString(arc, arv); }

// str.isWellFormed(s): true when s is well-formed UTF-8. Stored strings are kept well-formed.
i64 typ_str_isWellFormed (i64 arc, p64 arv) {
	i64 n;
	if (arc < 1 || !any_is_str(arv[0])) return IS_NIL;
	s32 h = typ_units(arv[0], &n);
	return var_to_any(utf8_ok(h, (size_t)n));
}

// str.toWellFormed(s): stored strings are already well-formed UTF-8.
i64 typ_str_toWellFormed (i64 arc, p64 arv) {
	i64 n;
	if (arc < 1 || !any_is_str(arv[0])) return IS_NIL;
	s32 h = typ_units(arv[0], &n);
	return mkstr(h, n);
}

// ---- number helpers: dec is the one number type. All operations follow DEC64 directly
// (56-bit signed coefficient in [-2^55, 2^55 - 1], 8-bit signed exponent in [-127, 127], nan = 0x80).
// There are no infinities; overflow produces nan (null). Rounding is half-away-from-zero.

// the static properties: DEC64's own limits
// Number.EPSILON: 10^-16.
i64 typ_num_EPSILON (i64 arc, p64 arv) { (void)arc; (void)arv; return dec_pack(1, -16); }
// Number.MAX_SAFE_INTEGER: DEC64's largest coefficient.
i64 typ_num_MAX_SAFE_INTEGER (i64 arc, p64 arv) { (void)arc; (void)arv; return dec_pack(DEC_HI, 0); }
// Number.MIN_SAFE_INTEGER: DEC64's smallest coefficient.
i64 typ_num_MIN_SAFE_INTEGER (i64 arc, p64 arv) { (void)arc; (void)arv; return dec_pack(DEC_LO, 0); }
// Number.MAX_VALUE: largest finite DEC64 value.
i64 typ_num_MAX_VALUE (i64 arc, p64 arv) { (void)arc; (void)arv; return dec_pack(DEC_HI, 127); }
// Number.MIN_VALUE: smallest positive DEC64 value.
i64 typ_num_MIN_VALUE (i64 arc, p64 arv) { (void)arc; (void)arv; return dec_pack(1, -127); }
// Number.NaN: null, DEC64's nan.
i64 typ_num_NaN (i64 arc, p64 arv) { (void)arc; (void)arv; return IS_NIL; }
// Number.POSITIVE_INFINITY: null, because DEC64 has no infinities.
i64 typ_num_POSITIVE_INFINITY (i64 arc, p64 arv) { (void)arc; (void)arv; return IS_NIL; }
// Number.NEGATIVE_INFINITY: null, because DEC64 has no infinities.
i64 typ_num_NEGATIVE_INFINITY (i64 arc, p64 arv) { (void)arc; (void)arv; return IS_NIL; }

// Number.isNaN: only the nan value itself (null), so a string is not nan
i64 typ_num_isNaN (i64 arc, p64 arv) { return var_to_any(arc >= 1 && any_is_nil(arv[0])); }

// Number.isFinite: any DEC64 number (there are no infinities)
i64 typ_num_isFinite (i64 arc, p64 arv) { return var_to_any(arc >= 1 && !any_is_nan(arv[0])); }

// True when v is a number whose value is an integer.
static int typ_integer (i64 v) {
	if (any_is_nan(v)) return 0;
	__int128 c = dec_c(v);
	i64 e = dec_e(v);
	if (c == 0 || e >= 0) return 1;
	while (e < 0 && c % 10 == 0) { c /= 10; e++; }
	return e >= 0;
}

// Number.isInteger: true when the argument is an integer number.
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

// Digit value of c in bases up to 36, or 99 when c is not a digit.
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

// Number.valueOf: the number argument itself, or null.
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

// Prototype of Number.toString.
i64 typ_num_toString (i64 arc, p64 arv);

// Number.toExponential: exponential text, optionally with a fraction-digit count.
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

// Number.toFixed: fixed-point text; a float uses printf, a large exponent uses exponential form.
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

// Writes v in fixed-point with digits fractional places into out; false if it does not fit.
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

// Speculative output of a certified program that also prints logs or clock readings.
// Nothing is written until the whole certified attempt succeeds.
static int cf_capture = 0;
static char *cf_out = NULL;
static size_t cf_out_len = 0, cf_out_cap = 0;
static i64 cf_clock_values[32];

// Appends len bytes to the capture buffer, growing it when needed.
static void cf_capture_add (const char *data, size_t len) {
	if (cf_out_len + len > cf_out_cap) {
		size_t cap = cf_out_cap ? cf_out_cap * 2 : 256;
		while (cap < cf_out_len + len) cap *= 2;
		char *next = realloc(cf_out, cap);
		if (!next) { fprintf(stderr, "ally: out of memory\n"); exit(1); }
		cf_out = next;
		cf_out_cap = cap;
	}
	memcpy(cf_out + cf_out_len, data, len);
	cf_out_len += len;
}

// Starts capturing printed output and clears the saved clock readings.
void cf_capture_begin (void) {
	cf_capture = 1;
	cf_out_len = 0;
	for (int i = 0; i < 32; i++) cf_clock_values[i] = nil_to_any(0);
}

// If success, writes the captured output to stdout, then ends capture.
void cf_capture_end (int success) {
	if (success && cf_out_len) fwrite(cf_out, 1, cf_out_len, stdout);
	free(cf_out);
	cf_out = NULL;
	cf_out_len = cf_out_cap = 0;
	cf_capture = 0;
}

// Wall-clock milliseconds when wall is set, otherwise monotonic performance milliseconds.
i64 cf_clock_now (int wall) {
	if (wall) {
		mod_date();
		return date_now(0, NULL, NULL);
	}
	mod_performance();
	return performance_now(0, NULL, NULL);
}

// Saved clock reading at index.
i64 cf_clock_get (int index) { return cf_clock_values[index]; }
// Stores a clock reading at index.
void cf_clock_set (int index, i64 value) { cf_clock_values[index] = value; }

// Appends the printed arguments and a newline to the capture buffer.
void cf_capture_print (i64 argc, p64 argv) {
	for (i64 i = 0; i < argc; i++) {
		if (i) cf_capture_add(" ", 1);
		sbuf b = {0};
		sb_value(&b, argv[i]);
		cf_capture_add((char *)b.data, (size_t)b.len);
		free(b.data);
	}
	cf_capture_add("\n", 1);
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
	if (cf_capture) {
		cf_capture_add(a, strlen(a));
		cf_capture_add("\n", 1);
		return 1;
	}
	fputs(a, stdout);
	fputc('\n', stdout);
	return 1;
}

// Number.toPrecision: p significant digits, switching to exponential form when needed.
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
	if (radix == 10) return dec_plain_str(arv[0]);
	if (radix < 2 || radix > 36) return IS_NIL;
	return typ_radix_text(arv[0], (int)radix);
}

// a float as text: the same observation console.print uses, including IEEE inaccuracies
static i64 typ_flt_text (i64 arc, p64 arv) {
	i64 radix = 10;
	if (arc >= 2 && !any_is_nil(arv[1])) {
		if (any_is_nan(arv[1])) return IS_NIL;
		radix = dec_int(arv[1]);
	}
	if (radix == 10) return flt_plain_str(arv[0]);
	if (radix < 2 || radix > 36) return IS_NIL;
	i64 d = f64_to_dec(flt_to_val(arv[0]));
	if (any_is_nan(d)) return IS_NIL;
	return typ_radix_text(d, (int)radix);
}

// Any value as text. Numbers may take a radix; every other tag uses the printed form of that value.
i64 typ_var_toString (i64 arc, p64 arv) {
	if (arc < 1) return IS_NIL;
	if (arc >= 2 && !any_is_nil(arv[1])) {
		if (!any_is_nan(arv[0])) return typ_num_toString(arc, arv);
		if (any_is_flt(arv[0])) return typ_flt_text(arc, arv);
	}
	return any_to_str(arv[0]);
}

// dec.toString: a decimal number, then the shared formatter
i64 typ_dec_toString (i64 arc, p64 arv) {
	if (arc < 1 || any_is_nan(arv[0])) return IS_NIL;
	return typ_var_toString(arc, arv);
}

// int.toString: an observed int is a decimal number
i64 typ_int_toString (i64 arc, p64 arv) {
	if (arc < 1 || any_is_nan(arv[0])) return IS_NIL;
	return typ_var_toString(arc, arv);
}

// flt.toString: a float, formatted on its own binary value
i64 typ_flt_toString (i64 arc, p64 arv) {
	if (arc < 1 || !any_is_flt(arv[0])) return IS_NIL;
	return typ_var_toString(arc, arv);
}

// nil.toString: null, true, and false
i64 typ_nil_toString (i64 arc, p64 arv) {
	if (arc < 1 || !(any_is_nil(arv[0]) || any_is_var(arv[0]))) return IS_NIL;
	return typ_var_toString(arc, arv);
}

// obj.toString: objects, arrays, and regexes
i64 typ_obj_toString (i64 arc, p64 arv) {
	if (arc < 1 || !any_is_obj(arv[0])) return IS_NIL;
	return typ_var_toString(arc, arv);
}

// Formats the number argument in scientific or engineering mode.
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

// Tail-call state. A body stores the next call here and returns; ally_enter runs it without growing the stack.
static _Thread_local i64 ally_tail_args[ALLY_TAIL_CAP];
static _Thread_local i64 ally_tail_arc;
static _Thread_local p64 ally_tail_art;
static _Thread_local i64 (*ally_tail_fn)(i64, p64, p64);
static _Thread_local int ally_tail_via_wrapper;

// Argument area the current thread fills before a tail call.
p64 ally_tail_buf (void) {
	return ally_tail_args;
}

// Record the function, argument count and environment of the next tail call.
void ally_tail_start (i64 arc, p64 art, i64 (*fn)(i64, p64, p64)) {
	ally_tail_arc = arc;
	ally_tail_art = art;
	ally_tail_fn = fn;
}

// Mark that the pending tail target is a public wrapper, not a body.
void ally_tail_via (void) {
	ally_tail_via_wrapper = 1;
}

// A wrapper uses this to run its body without starting a nested ally_enter.
int ally_tail_body (void) {
	if (!ally_tail_via_wrapper) return 0;
	ally_tail_via_wrapper = 0;
	return 1;
}

// Run body, then each tail call it left pending, and return the final value.
i64 ally_enter (i64 (*body)(i64, p64, p64), i64 arc, p64 arv, p64 art) {
	i64 (*saved_fn)(i64, p64, p64) = ally_tail_fn;
	i64 saved_arc = ally_tail_arc;
	p64 saved_art = ally_tail_art;
	int saved_via = ally_tail_via_wrapper;
	ally_tail_fn = 0;
	ally_tail_via_wrapper = 0;
	i64 r = body(arc, arv, art);
	while (ally_tail_fn) {
		i64 (*next)(i64, p64, p64) = ally_tail_fn;
		int via = ally_tail_via_wrapper;
		ally_tail_fn = 0;
		r = next(ally_tail_arc, ally_tail_args, ally_tail_art);
		/* a body may set via for the next hop; a wrapper or host must not leave it set */
		if (via) ally_tail_via_wrapper = 0;
	}
	ally_tail_fn = saved_fn;
	ally_tail_arc = saved_arc;
	ally_tail_art = saved_art;
	ally_tail_via_wrapper = saved_via;
	return r;
}

// Run each tail call the body left pending. A direct body call uses this on tcc, where the body cannot jump.
i64 ally_tail_finish (i64 result) {
	while (ally_tail_fn) {
		i64 (*next)(i64, p64, p64) = ally_tail_fn;
		int via = ally_tail_via_wrapper;
		ally_tail_fn = 0;
		result = next(ally_tail_arc, ally_tail_args, ally_tail_art);
		if (via) ally_tail_via_wrapper = 0;
	}
	return result;
}

// pure-call memo: one growable dense table per function id, keyed by whole-number arguments
MemoTab memo_tabs[MEMO_FIDS];

// True when v is a whole number in 0..MEMO_CAP-1; stores that integer in *out.
static int memo_index (i64 v, i64 *out) {
	if ((v & 0xFF) != 0) return 0;
	i64 c = v >> 8;
	if (c < 0 || c >= MEMO_CAP) return 0;
	*out = c;
	return 1;
}

// Grows t so indexes below need fit; false when that would pass MEMO_CAP or allocation fails.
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

// Online CPU count, clamped to 1..8, cached after the first call.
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

// Runs one parallel-for slice.
static void *ally_par_worker (void *arg) {
	AllyPar *job = arg;
	job->fn(job->i0, job->i1, job->ctx);
	return NULL;
}

// Runs fn over [0, n), splitting across threads when n is at least 64 and more than one thread is available.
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

// Stores value in the memo table of fid at whole-number keys a and, for arity 2, b.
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

