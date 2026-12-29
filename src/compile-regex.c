/* Compile-time regular-expression pattern compiler. Emits bytecode for the runtime interpreter.
   The helper is compile-safe: it returns an error string instead of throwing, and it allocates
   with malloc rather than the Ally GC heap. */
#include "../etc/runtime.h"

#include <stdlib.h>
#include <string.h>

/* Pattern compiler state: UTF-16 cursor, emitted bytecode, capture and quantifier counts. */
typedef struct {
	const uint16_t *p;
	size_t n;
	size_t i;
	int64_t *code;
	size_t len;
	size_t cap;
	int ncap;
	int cap_seen;
	int nquant;
	int flags;
	const char *error;
} RexC;

/* Record the first error and return 0 so the caller can unwind. */
static int rex_fail (RexC *c, const char *message) {
	if (!c->error) c->error = message;
	return 0;
}

/* Whether the cursor still has a unit to read. */
static int rex_more (RexC *c) {
	return c->i < c->n;
}

/* Current unit, or 0 past the end. */
static uint16_t rex_peek (RexC *c) {
	return c->i < c->n ? c->p[c->i] : 0;
}

/* Unit n places ahead, or 0 past the end. */
static uint16_t rex_peekn (RexC *c, size_t n) {
	return c->i + n < c->n ? c->p[c->i + n] : 0;
}

/* Consume and return the current unit. */
static uint16_t rex_take (RexC *c) {
	return c->i < c->n ? c->p[c->i++] : 0;
}

/* Consume ch when it is next. */
static int rex_eat (RexC *c, uint16_t ch) {
	if (rex_peek(c) != ch) return 0;
	c->i++;
	return 1;
}

/* Decimal digit. */
static int rex_digit (uint16_t ch) {
	return ch >= '0' && ch <= '9';
}

/* Hex digit. */
static int rex_hex (uint16_t ch) {
	return rex_digit(ch) || (ch >= 'A' && ch <= 'F') || (ch >= 'a' && ch <= 'f');
}

/* Value of a hex digit. */
static int rex_hexval (uint16_t ch) {
	if (ch >= '0' && ch <= '9') return ch - '0';
	if (ch >= 'A' && ch <= 'F') return ch - 'A' + 10;
	return ch - 'a' + 10;
}

/* Units that start a production and cannot stand as a literal atom. */
static int rex_syntax (uint16_t ch) {
	return ch == '^' || ch == '$' || ch == '\\' || ch == '.' || ch == '*' || ch == '+'
		|| ch == '?' || ch == '(' || ch == ')' || ch == '[' || ch == ']' || ch == '{'
		|| ch == '}' || ch == '|';
}

/* Append one bytecode word, growing the buffer as needed. */
static int rex_emit (RexC *c, int64_t word) {
	if (c->len + 1 > c->cap) {
		size_t next = c->cap ? c->cap * 2 : 64;
		int64_t *grown = realloc(c->code, next * sizeof(int64_t));
		if (!grown) return rex_fail(c, "invalid regular expression");
		c->code = grown;
		c->cap = next;
	}
	c->code[c->len++] = word;
	return 1;
}

/* Append two bytecode words. */
static int rex_emit2 (RexC *c, int64_t a, int64_t b) {
	return rex_emit(c, a) && rex_emit(c, b);
}

/* Append three bytecode words. */
static int rex_emit3 (RexC *c, int64_t a, int64_t b, int64_t d) {
	return rex_emit(c, a) && rex_emit(c, b) && rex_emit(c, d);
}

/* Current bytecode length, used as an absolute program counter. */
static size_t rex_here (RexC *c) {
	return c->len;
}

/* Write a bytecode word at an earlier offset. */
static void rex_patch (RexC *c, size_t at, int64_t word) {
	c->code[at] = word;
}

/* Count capturing groups so a later backreference can be checked against that count. */
static int rex_count_caps (const uint16_t *p, size_t n) {
	int count = 0;
	int in_class = 0;
	for (size_t i = 0; i < n; i++) {
		uint16_t ch = p[i];
		if (ch == '\\') {
			i++;
			continue;
		}
		if (in_class) {
			if (ch == ']') in_class = 0;
			continue;
		}
		if (ch == '[') {
			in_class = 1;
			if (i + 1 < n && p[i + 1] == '^') i++;
			continue;
		}
		if (ch == '(' && i + 1 < n && p[i + 1] == '?') continue;
		if (ch == '(') count++;
	}
	return count;
}

/* Set one UTF-16 unit in a 64K-bit class bitmap. */
static void rex_bit_set (uint8_t *bits, int ch) {
	bits[ch >> 3] |= (uint8_t)(1u << (ch & 7));
}

/* Set every unit in [lo, hi] in a class bitmap. */
static void rex_bit_range (uint8_t *bits, int lo, int hi) {
	if (lo < 0) lo = 0;
	if (hi > 65535) hi = 65535;
	for (int ch = lo; ch <= hi; ch++) rex_bit_set(bits, ch);
}

/* ECMA WhiteSpace and LineTerminator units. */
static int rex_is_space (int ch) {
	return ch == 0x09 || ch == 0x0A || ch == 0x0B || ch == 0x0C || ch == 0x0D || ch == 0x20
		|| ch == 0xA0 || ch == 0x1680 || (ch >= 0x2000 && ch <= 0x200A) || ch == 0x2028
		|| ch == 0x2029 || ch == 0x202F || ch == 0x205F || ch == 0x3000 || ch == 0xFEFF;
}

/* ECMA word units: ASCII letters, digits, and underscore. */
static int rex_is_word (int ch) {
	return (ch >= '0' && ch <= '9') || (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || ch == '_';
}

/* Fill a class bitmap with \d or \D. */
static void rex_bit_digit (uint8_t *bits, int neg) {
	for (int ch = 0; ch < 65536; ch++) {
		int hit = ch >= '0' && ch <= '9';
		if (neg) hit = !hit;
		if (hit) rex_bit_set(bits, ch);
	}
}

/* Fill a class bitmap with \w or \W. */
static void rex_bit_word (uint8_t *bits, int neg) {
	for (int ch = 0; ch < 65536; ch++) {
		int hit = rex_is_word(ch);
		if (neg) hit = !hit;
		if (hit) rex_bit_set(bits, ch);
	}
}

/* Fill a class bitmap with \s or \S. */
static void rex_bit_space (uint8_t *bits, int neg) {
	for (int ch = 0; ch < 65536; ch++) {
		int hit = rex_is_space(ch);
		if (neg) hit = !hit;
		if (hit) rex_bit_set(bits, ch);
	}
}

/* Dispatch a shorthand class letter to its bitmap fill. */
static void rex_bit_kind (uint8_t *bits, int kind) {
	if (kind == 'd') rex_bit_digit(bits, 0);
	else if (kind == 'D') rex_bit_digit(bits, 1);
	else if (kind == 'w') rex_bit_word(bits, 0);
	else if (kind == 'W') rex_bit_word(bits, 1);
	else if (kind == 's') rex_bit_space(bits, 0);
	else rex_bit_space(bits, 1);
}

/* Emit a character class as ranges, with a skip length patched after the ranges. */
static int rex_emit_class (RexC *c, const uint8_t *bits, int negated) {
	int nranges = 0;
	for (int ch = 0; ch < 65536; ) {
		if (!(bits[ch >> 3] & (1u << (ch & 7)))) { ch++; continue; }
		while (ch < 65536 && (bits[ch >> 3] & (1u << (ch & 7)))) ch++;
		nranges++;
	}
	size_t skip_at = rex_here(c) + 1;
	if (!rex_emit2(c, REX_CLASS, 0) || !rex_emit2(c, negated, nranges)) return 0;
	for (int ch = 0; ch < 65536; ) {
		if (!(bits[ch >> 3] & (1u << (ch & 7)))) { ch++; continue; }
		int start = ch;
		while (ch < 65536 && (bits[ch >> 3] & (1u << (ch & 7)))) ch++;
		if (!rex_emit2(c, start, ch - 1)) return 0;
	}
	rex_patch(c, skip_at, (int64_t)(rex_here(c) - (skip_at - 1)));
	return 1;
}

/* Read exactly `digits` hex units into *out. */
static int rex_parse_hex (RexC *c, int digits, int *out) {
	int value = 0;
	for (int i = 0; i < digits; i++) {
		if (!rex_more(c) || !rex_hex(rex_peek(c))) return 0;
		value = (value << 4) | rex_hexval(rex_take(c));
	}
	*out = value;
	return 1;
}

/* Letter that \c maps to a control unit. */
static int rex_control_letter (uint16_t ch) {
	return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z');
}

/* CharacterEscape / ClassEscape shared body after the backslash. Returns 1 and a code unit,
   2 and a shorthand bitset fill, or 0 on error. kind: 0 atom, 1 class. */
static int rex_escape_unit (RexC *c, int in_class, int *unit, int *short_kind) {
	*short_kind = 0;
	if (!rex_more(c)) return rex_fail(c, "invalid regular expression");
	uint16_t ch = rex_take(c);
	if (ch == 'd' || ch == 'D' || ch == 'w' || ch == 'W' || ch == 's' || ch == 'S') {
		*short_kind = (int)ch;
		return 2;
	}
	if (in_class && ch == 'b') {
		*unit = 8;
		return 1;
	}
	if (ch == 'f') { *unit = 12; return 1; }
	if (ch == 'n') { *unit = 10; return 1; }
	if (ch == 'r') { *unit = 13; return 1; }
	if (ch == 't') { *unit = 9; return 1; }
	if (ch == 'v') { *unit = 11; return 1; }
	if (ch == 'c') {
		if (!rex_more(c) || !rex_control_letter(rex_peek(c))) return rex_fail(c, "invalid regular expression");
		*unit = rex_take(c) % 32;
		return 1;
	}
	if (ch == '0') {
		if (rex_more(c) && rex_digit(rex_peek(c))) return rex_fail(c, "invalid regular expression");
		*unit = 0;
		return 1;
	}
	if (ch == 'x') {
		int value;
		if (!rex_parse_hex(c, 2, &value)) return rex_fail(c, "invalid regular expression");
		*unit = value;
		return 1;
	}
	if (ch == 'u') {
		if (rex_peek(c) == '{') return rex_fail(c, "invalid regular expression");
		int value;
		if (!rex_parse_hex(c, 4, &value)) return rex_fail(c, "invalid regular expression");
		*unit = value;
		return 1;
	}
	if (ch == 'k' && rex_peek(c) == '<') return rex_fail(c, "invalid regular expression");
	if ((ch == 'p' || ch == 'P') && rex_peek(c) == '{') return rex_fail(c, "invalid regular expression");
	if (rex_digit(ch)) {
		if (!in_class && ch != '0') {
			int ref = ch - '0';
			while (rex_more(c) && rex_digit(rex_peek(c))) {
				ref = ref * 10 + (rex_take(c) - '0');
				if (ref > 1000000) return rex_fail(c, "invalid regular expression");
			}
			if (ref < 1 || ref > c->ncap) return rex_fail(c, "invalid regular expression");
			*unit = ref;
			*short_kind = -1;
			return 3;
		}
		return rex_fail(c, "invalid regular expression");
	}
	*unit = ch;
	return 1;
}

/* Parse [ ... ] into a class bitmap and emit it. */
static int rex_parse_class (RexC *c) {
	uint8_t bits[8192];
	memset(bits, 0, sizeof bits);
	int negated = rex_eat(c, '^');
	while (rex_more(c) && rex_peek(c) != ']') {
		int lo, hi, kind = 0, unit = 0;
		if (rex_peek(c) == '\\') {
			c->i++;
			int got = rex_escape_unit(c, 1, &unit, &kind);
			if (!got) return 0;
			if (got == 2) {
				rex_bit_kind(bits, kind);
				continue;
			}
			lo = unit;
		} else {
			lo = rex_take(c);
		}
		if (rex_peek(c) == '-' && rex_peekn(c, 1) != ']' && rex_peekn(c, 1) != 0) {
			c->i++;
			if (rex_peek(c) == '\\') {
				c->i++;
				int got = rex_escape_unit(c, 1, &unit, &kind);
				if (!got) return 0;
				if (got != 1) return rex_fail(c, "invalid regular expression");
				hi = unit;
			} else if (!rex_more(c) || rex_peek(c) == ']') {
				return rex_fail(c, "invalid regular expression");
			} else {
				hi = rex_take(c);
			}
			if (hi < lo) return rex_fail(c, "invalid regular expression");
			rex_bit_range(bits, lo, hi);
		} else {
			rex_bit_set(bits, lo);
		}
	}
	if (!rex_eat(c, ']')) return rex_fail(c, "invalid regular expression");
	return rex_emit_class(c, bits, negated);
}

/* Alternatives joined by |, rewritten as nested splits. */
static int parse_disjunction (RexC *c);

/* Parse {n}, {n,}, or {n,m}. max is -1 when the upper bound is open. */
static int rex_parse_quant_bounds (RexC *c, int *min, int *max) {
	if (!rex_eat(c, '{')) return 0;
	if (!rex_more(c) || !rex_digit(rex_peek(c))) return rex_fail(c, "invalid regular expression");
	int n = 0;
	while (rex_more(c) && rex_digit(rex_peek(c))) {
		n = n * 10 + (rex_take(c) - '0');
		if (n > 10000) return rex_fail(c, "invalid regular expression");
	}
	*min = n;
	*max = n;
	if (rex_eat(c, ',')) {
		if (rex_peek(c) == '}') *max = -1;
		else {
			if (!rex_more(c) || !rex_digit(rex_peek(c))) return rex_fail(c, "invalid regular expression");
			n = 0;
			while (rex_more(c) && rex_digit(rex_peek(c))) {
				n = n * 10 + (rex_take(c) - '0');
				if (n > 10000) return rex_fail(c, "invalid regular expression");
			}
			*max = n;
			if (*max < *min) return rex_fail(c, "invalid regular expression");
		}
	}
	if (!rex_eat(c, '}')) return rex_fail(c, "invalid regular expression");
	return 1;
}

/* Shift absolute program counters inside a copied bytecode fragment. */
static void rex_reloc (int64_t *code, size_t len, int64_t delta) {
	size_t i = 0;
	while (i < len) {
		int64_t op = code[i];
		if (op == REX_CLASS) {
			i += (size_t)code[i + 1];
		} else if (op == REX_SPLIT) {
			code[i + 1] += delta;
			code[i + 2] += delta;
			i += 3;
		} else if (op == REX_JMP) {
			code[i + 1] += delta;
			i += 2;
		} else if (op == REX_LOOK || op == REX_BEHIND) {
			code[i + 1] += delta;
			i += 3;
		} else if (op == REX_PROGLOOP) {
			code[i + 2] += delta;
			code[i + 3] += delta;
			i += 4;
		} else if (op == REX_CHAR || op == REX_SAVE || op == REX_BACKREF || op == REX_PROGSAVE) {
			i += 2;
		} else {
			i += 1;
		}
	}
}

/* Copy an atom and relocate its jumps when the copy moved. */
static int rex_emit_atom (RexC *c, const int64_t *atom, size_t atom_len, size_t old_base) {
	size_t new_base = rex_here(c);
	for (size_t k = 0; k < atom_len; k++) {
		if (!rex_emit(c, atom[k])) return 0;
	}
	if ((int64_t)new_base != (int64_t)old_base) rex_reloc(c->code + new_base, atom_len, (int64_t)new_base - (int64_t)old_base);
	return 1;
}

/* Rewrite an atom for *, +, ?, or {n,m}, including a trailing non-greedy ?. */
static int rex_emit_repeat (RexC *c, size_t atom_from, size_t atom_to, int min, int max, int greedy) {
	size_t atom_len = atom_to - atom_from;
	int64_t *atom = malloc(atom_len * sizeof(int64_t));
	if (!atom) return rex_fail(c, "invalid regular expression");
	memcpy(atom, c->code + atom_from, atom_len * sizeof(int64_t));
	c->len = atom_from;
	for (int i = 0; i < min; i++) {
		if (!rex_emit_atom(c, atom, atom_len, atom_from)) { free(atom); return 0; }
	}
	if (max == min) {
		free(atom);
		return 1;
	}
	int slot = c->nquant++;
	int extra = max < 0 ? -1 : max - min;
	if (extra < 0) {
		if (!rex_emit2(c, REX_PROGSAVE, slot)) { free(atom); return 0; }
		size_t loop = rex_here(c);
		size_t split_at = rex_here(c);
		if (!rex_emit3(c, REX_SPLIT, 0, 0)) { free(atom); return 0; }
		size_t body = rex_here(c);
		if (!rex_emit_atom(c, atom, atom_len, atom_from)) { free(atom); return 0; }
		size_t after_atom = rex_here(c);
		if (!rex_emit(c, REX_PROGLOOP) || !rex_emit3(c, slot, (int64_t)loop, 0)) { free(atom); return 0; }
		size_t done = rex_here(c);
		if (greedy) {
			rex_patch(c, split_at + 1, (int64_t)body);
			rex_patch(c, split_at + 2, (int64_t)done);
		} else {
			rex_patch(c, split_at + 1, (int64_t)done);
			rex_patch(c, split_at + 2, (int64_t)body);
		}
		rex_patch(c, after_atom + 3, (int64_t)done);
		free(atom);
		return 1;
	}
	for (int i = 0; i < extra; i++) {
		if (!rex_emit2(c, REX_PROGSAVE, slot)) { free(atom); return 0; }
		size_t split_at = rex_here(c);
		if (!rex_emit3(c, REX_SPLIT, 0, 0)) { free(atom); return 0; }
		size_t body = rex_here(c);
		if (!rex_emit_atom(c, atom, atom_len, atom_from)) { free(atom); return 0; }
		size_t skip = rex_here(c);
		if (!rex_emit2(c, REX_JMP, 0)) { free(atom); return 0; }
		size_t done = rex_here(c);
		if (greedy) {
			rex_patch(c, split_at + 1, (int64_t)body);
			rex_patch(c, split_at + 2, (int64_t)done);
		} else {
			rex_patch(c, split_at + 1, (int64_t)done);
			rex_patch(c, split_at + 2, (int64_t)body);
		}
		rex_patch(c, skip + 1, (int64_t)done);
	}
	free(atom);
	return 1;
}

/* Atom: ., class, escape, group, lookaround, or a literal unit. */
static int parse_atom (RexC *c) {
	if (!rex_more(c)) return rex_fail(c, "invalid regular expression");
	uint16_t ch = rex_peek(c);
	if (ch == '.') {
		c->i++;
		return rex_emit(c, REX_ANY);
	}
	if (ch == '[') {
		c->i++;
		return rex_parse_class(c);
	}
	if (ch == '\\') {
		c->i++;
		int unit = 0, kind = 0;
		int got = rex_escape_unit(c, 0, &unit, &kind);
		if (!got) return 0;
		if (got == 3) return rex_emit2(c, REX_BACKREF, unit);
		if (got == 2) {
			uint8_t bits[8192];
			memset(bits, 0, sizeof bits);
			rex_bit_kind(bits, kind);
			return rex_emit_class(c, bits, 0);
		}
		if (unit >= 0xD800 && unit <= 0xDBFF && c->i + 6 <= c->n && c->p[c->i] == '\\' && c->p[c->i + 1] == 'u') {
			int lo = 0, ok = 1;
			for (int d = 0; d < 4; d++) {
				uint16_t digit = c->p[c->i + 2 + d];
				int h = digit >= '0' && digit <= '9' ? digit - '0' : digit >= 'a' && digit <= 'f' ? digit - 'a' + 10 : digit >= 'A' && digit <= 'F' ? digit - 'A' + 10 : -1;
				if (h < 0) { ok = 0; break; }
				lo = (lo << 4) | h;
			}
			if (ok && lo >= 0xDC00 && lo <= 0xDFFF) {
				c->i += 6;
				unit = 0x10000 + ((unit - 0xD800) << 10) + (lo - 0xDC00);
			}
		}
		return rex_emit2(c, REX_CHAR, unit);
	}
	if (ch == '(') {
		c->i++;
		int capture = 0;
		int look = 0;
		int behind = 0;
		int neg = 0;
		if (rex_eat(c, '?')) {
			if (rex_eat(c, ':')) {
				capture = 0;
			} else if (rex_eat(c, '=')) {
				look = 1;
			} else if (rex_eat(c, '!')) {
				look = 1;
				neg = 1;
			} else if (rex_peek(c) == '<' && (rex_peekn(c, 1) == '=' || rex_peekn(c, 1) == '!')) {
				behind = 1;
				neg = rex_peekn(c, 1) == '!';
				c->i += 2;
			} else {
				return rex_fail(c, "invalid regular expression");
			}
		} else {
			capture = ++c->cap_seen;
		}
		size_t look_at = 0;
		if (look) {
			look_at = rex_here(c);
			if (!rex_emit3(c, REX_LOOK, 0, neg)) return 0;
		} else if (behind) {
			look_at = rex_here(c);
			if (!rex_emit3(c, REX_BEHIND, 0, neg)) return 0;
		} else if (capture) {
			if (!rex_emit2(c, REX_SAVE, capture * 2)) return 0;
		}
		if (!parse_disjunction(c)) return 0;
		if (!rex_eat(c, ')')) return rex_fail(c, "invalid regular expression");
		if (look) {
			if (!rex_emit(c, REX_LOOKRET)) return 0;
			rex_patch(c, look_at + 1, (int64_t)rex_here(c));
		} else if (behind) {
			if (!rex_emit(c, REX_BEHINDRET)) return 0;
			rex_patch(c, look_at + 1, (int64_t)rex_here(c));
		} else if (capture) {
			if (!rex_emit2(c, REX_SAVE, capture * 2 + 1)) return 0;
		}
		return 1;
	}
	if (rex_syntax(ch)) return rex_fail(c, "invalid regular expression");
	c->i++;
	if (ch >= 0xD800 && ch <= 0xDBFF && rex_more(c) && rex_peek(c) >= 0xDC00 && rex_peek(c) <= 0xDFFF) {
		uint16_t lo = rex_take(c);
		return rex_emit2(c, REX_CHAR, 0x10000 + ((ch - 0xD800) << 10) + (lo - 0xDC00));
	}
	return rex_emit2(c, REX_CHAR, ch);
}

/* ^, $, \b, or \B. Returns 0 when the next unit is not an assertion. */
static int parse_assertion (RexC *c) {
	uint16_t ch = rex_peek(c);
	if (ch == '^') {
		c->i++;
		return rex_emit(c, REX_BOL);
	}
	if (ch == '$') {
		c->i++;
		return rex_emit(c, REX_EOL);
	}
	if (ch == '\\' && (rex_peekn(c, 1) == 'b' || rex_peekn(c, 1) == 'B')) {
		int neg = rex_peekn(c, 1) == 'B';
		c->i += 2;
		return rex_emit(c, neg ? REX_NWORDB : REX_WORDB);
	}
	return 0;
}

/* Atom or assertion, then an optional quantifier. Quantified lookaround is rejected. */
static int parse_term (RexC *c) {
	if (parse_assertion(c)) {
		uint16_t q = rex_peek(c);
		if (q == '*' || q == '+' || q == '?' || q == '{') return rex_fail(c, "invalid regular expression");
		return 1;
	}
	if (c->error) return 0;
	size_t from = rex_here(c);
	if (!parse_atom(c)) return 0;
	size_t to = rex_here(c);
	uint16_t q = rex_peek(c);
	int min = -1, max = -1;
	if (q == '*') { c->i++; min = 0; max = -1; }
	else if (q == '+') { c->i++; min = 1; max = -1; }
	else if (q == '?') { c->i++; min = 0; max = 1; }
	else if (q == '{') {
		if (!rex_parse_quant_bounds(c, &min, &max)) return 0;
	} else {
		return 1;
	}
	/* lookaround is an assertion in core grammar, but `(?=a)` is parsed as an atom here.
	   A following quantifier is rejected to stay with core ECMA. */
	if (to - from >= 1 && (c->code[from] == REX_LOOK || c->code[from] == REX_BEHIND)) {
		return rex_fail(c, "invalid regular expression");
	}
	int greedy = !rex_eat(c, '?');
	return rex_emit_repeat(c, from, to, min, max, greedy);
}

/* Sequence of terms until | or ). */
static int parse_alternative (RexC *c) {
	while (rex_more(c) && rex_peek(c) != '|' && rex_peek(c) != ')') {
		if (!parse_term(c)) return 0;
	}
	return 1;
}

/* Alternatives joined by |, rewritten as nested splits. */
static int parse_disjunction (RexC *c) {
	size_t start = rex_here(c);
	if (!parse_alternative(c)) return 0;
	if (rex_peek(c) != '|') return 1;
	/* rewrite as nested splits: first alternative already emitted */
	size_t first_end = rex_here(c);
	size_t first_len = first_end - start;
	int64_t *first = malloc(first_len * sizeof(int64_t));
	if (!first) return rex_fail(c, "invalid regular expression");
	memcpy(first, c->code + start, first_len * sizeof(int64_t));
	c->len = start;
	size_t split_at = rex_here(c);
	if (!rex_emit3(c, REX_SPLIT, 0, 0)) { free(first); return 0; }
	size_t left = rex_here(c);
	if (!rex_emit_atom(c, first, first_len, start)) { free(first); return 0; }
	free(first);
	size_t jmp_at = rex_here(c);
	if (!rex_emit2(c, REX_JMP, 0)) return 0;
	size_t right = rex_here(c);
	rex_patch(c, split_at + 1, (int64_t)left);
	rex_patch(c, split_at + 2, (int64_t)right);
	c->i++; /* consume | */
	if (!parse_disjunction(c)) return 0;
	rex_patch(c, jmp_at + 1, (int64_t)rex_here(c));
	return 1;
}

/* Compile a pattern and the g, i, m, s flags the lexer accepted. */
int rex_compile (const uint16_t *pattern, size_t pattern_len, const uint16_t *flags, size_t flags_len, int64_t **code, size_t *code_len, int64_t *ncaptures, int64_t *nquant, int64_t *flag_bits, const char **error) {
	RexC c;
	memset(&c, 0, sizeof c);
	c.p = pattern;
	c.n = pattern_len;
	c.ncap = rex_count_caps(pattern, pattern_len);
	int bits = 0;
	for (size_t i = 0; i < flags_len; i++) {
		if (flags[i] == 'g') bits |= REX_FLAG_G;
		else if (flags[i] == 'i') bits |= REX_FLAG_I;
		else if (flags[i] == 'm') bits |= REX_FLAG_M;
		else if (flags[i] == 's') bits |= REX_FLAG_S;
	}
	c.flags = bits;
	if (!parse_disjunction(&c) || c.i != c.n || c.error) {
		free(c.code);
		if (error) *error = c.error ? c.error : "invalid regular expression";
		return 0;
	}
	if (!rex_emit(&c, REX_MATCH)) {
		free(c.code);
		if (error) *error = "invalid regular expression";
		return 0;
	}
	if (code) *code = c.code;
	else free(c.code);
	if (code_len) *code_len = c.len;
	if (ncaptures) *ncaptures = c.ncap;
	if (nquant) *nquant = c.nquant;
	if (flag_bits) *flag_bits = bits;
	if (error) *error = NULL;
	return 1;
}
