/* Lexer: source text, arena, UTF-16 text, and AST node helpers, plus the port of src/Lexer.js.
 * Function names and the order of side effects follow the JavaScript, including the sticky
 * state_token: once a lookup reads past the end, state_token stays 0. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "shared.h"

/* ------------------------------------------------------------------ arena, errors, text */

Text state_value;
Node *state_child = NULL;
long state_token = 1;
long state_index = 0;
long state_line = 1;
long state_column = 1;
static long state_line_start = 0;
static int state_ascii = 1;
/* Character classes for units 0..127: 1 digit, 2 word, 4 sign. */
static unsigned char lex_class[128];
static int lex_class_ready;

static void lex_class_init (void) {
	if (lex_class_ready) return;
	for (int c = 0; c < 128; c++) {
		unsigned char k = 0;
		if (c >= '0' && c <= '9') k |= 1;
		if (c == '_' || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) k |= 2;
		if (c == '!' || c == '%' || c == '&' || c == '^' || c == '|' || c == '~' || (c > 41 && c < 48) || (c > 57 && c < 65)) k |= 4;
		lex_class[c] = k;
	}
	lex_class_ready = 1;
}
double state_caret = 0;
int64_t state_count = 0;
Text *state_path = NULL;
TextList *state_files = NULL;
int state_url_depth = 0;
Loaded (*state_loader) (Text *spec, Text *from) = NULL;

/* charCodeAt(i): -1 past either end. Callers that need a unit treat that as absent. */
static long raw_char (long i) {
	if ((unsigned long)i >= state_value.length) return -1;
	if (state_value.bytes) return state_value.bytes[i];
	return state_value.units ? state_value.units[i] : -1;
}

/* Source unit at i, or 0 when the cursor is past the end. */
static long src_unit (long i) {
	long c = raw_char(i);
	return c < 0 ? 0 : c;
}

/* lexer_code() uses charCodeAt(i) | 0, so out-of-range reads become 0. */
static long code_or_zero (long i) {
	long c = raw_char(i);
	return c < 0 ? 0 : c;
}

static long *lex_nl;
static int lex_nl_n, lex_nl_cap;

/* Index every newline so a non-adjacent jump can recover line and column without rescanning from the start. */
static void lex_index_lines (void) {
	lex_nl_n = 0;
	if (!state_value.units && !state_value.bytes) return;
	for (size_t i = 0; i < state_value.length; i++) {
		if (src_unit((long)i) != '\n') continue;
		if (lex_nl_n == lex_nl_cap) {
			int next = lex_nl_cap ? lex_nl_cap * 2 : 64;
			long *grown = realloc(lex_nl, (size_t)next * sizeof(long));
			if (!grown) ally_fatal("ally: out of memory");
			lex_nl = grown;
			lex_nl_cap = next;
		}
		lex_nl[lex_nl_n++] = (long)i;
	}
}

/* Recompute line and column from the newline index. */
static void locate_index (long index) {
	size_t limit = state_value.length;
	if (index < 0) index = 0;
	if ((size_t)index > limit) index = (long)limit;
	int lo = 0, hi = lex_nl_n;
	while (lo < hi) {
		int mid = (lo + hi) / 2;
		if (lex_nl[mid] < index) lo = mid + 1;
		else hi = mid;
	}
	long start = lo ? lex_nl[lo - 1] + 1 : 0;
	state_line = lo + 1;
	state_column = index - start + 1;
	state_line_start = start;
}

/* Move the cursor to an absolute index and keep line and column in step. */
long lexer_jump (long value) {
	long next = value;
	long prev = state_index;
	state_index = next;
	if (next == prev + 1) {
		if (prev >= 0 && (size_t)prev < state_value.length && src_unit(prev) == '\n') {
			state_line++;
			state_column = 1;
			state_line_start = next;
		} else if ((size_t)next <= state_value.length) {
			state_column++;
		}
	} else if (next == prev - 1) {
		if (next < state_line_start) {
			locate_index(next);
		} else {
			state_column--;
		}
	} else if (next != prev) {
		locate_index(next);
	}
	return value;
}

/* Restore the cursor after a failed lookahead. */
void lexer_restore_index (long index) {
	state_index = index;
	locate_index(index);
}

/* Restore a saved cursor, including the line and column already known for that index. */
void lexer_restore_at (long index, long line, long column, long line_start) {
	state_index = index;
	state_line = line;
	state_column = column;
	state_line_start = line_start;
	lex_index_lines();
}

long lexer_line_start (void) {
	return state_line_start;
}

/* Advance one unit. */
long lexer_move (long value) {
	lexer_jump(state_index + 1);
	return value;
}

/* Step back one unit. */
long lexer_back (long value) {
	lexer_jump(state_index - 1);
	return value;
}

/* Read the unit at value into state_token. Once a read passes the end, state_token stays 0. */
long lexer_code (long value) {
	if (state_token) {
		if (state_value.bytes) {
			state_token = ((unsigned long)value < state_value.length) ? state_value.bytes[value] : 0;
		} else {
			state_token = code_or_zero(value);
		}
	}
	return state_token;
}

/* Look ahead value units and store the result in state_token. */
long lexer_char (long value) {
	state_token = lexer_look(value);
	return state_token;
}

/* Last unit stored by lexer_char or lexer_code. */
long lexer_scan (void) {
	return state_token;
}

/* Unit at the cursor plus value, without moving. */
long lexer_look (long value) {
	return lexer_code(state_index + value);
}

/* lexer_hash: the hash step, with ToInt32 for the << operands (KTD3).
   Integer shifts, then the same double sum the token table compares against. */
double lexer_hash (double value, double index) {
	if (!(value != 0 && !isnan(value))) {
		value = 2166136261.0;
	}
	int32_t low = to_int32(value);
	double shifted6 = (double)(int32_t)((uint32_t)low << 6);
	double shifted16 = (double)(int32_t)((uint32_t)low << 16);
	return (double)lexer_scan() + shifted6 + shifted16 - value + index;
}

/* Hash step using the unit just read, without a second scan. */
static double lex_hash_unit (double value, long unit, double index) {
	if (!(value != 0 && !isnan(value))) {
		value = 2166136261.0;
	}
	int32_t low = to_int32(value);
	double shifted6 = (double)(int32_t)((uint32_t)low << 6);
	double shifted16 = (double)(int32_t)((uint32_t)low << 16);
	return (double)unit + shifted6 + shifted16 - value + index;
}

/* Source slice from value to index, swapping the ends if needed. */
Text *lexer_subs (long value, long index) {
	long start = value;
	long end = index;
	long length = (long)state_value.length;
	if (start < 0) start = 0;
	if (end < 0) end = 0;
	if (start > length) start = length;
	if (end > length) end = length;
	if (start > end) {
		long swap = start;
		start = end;
		end = swap;
	}
	if (state_value.bytes) {
		size_t count = (size_t)(end - start);
		return text_intern_ascii(state_value.bytes + start, count);
	}
	return text_intern(state_value.units + start, (size_t)(end - start));
}

/* Decimal digit. */
long lexer_numb (long value) {
	if ((unsigned long)value < 128) return (lex_class[value] & 1) != 0;
	return 0;
}

/* Identifier unit: letter, underscore, or a unit above 127. */
long lexer_word (long value) {
	if ((unsigned long)value < 128) return (lex_class[value] & 2) != 0;
	return value > 127;
}

/* Operator punctuation. */
long lexer_sign (long value) {
	if ((unsigned long)value < 128) return (lex_class[value] & 4) != 0;
	return 0;
}

/* Node pushed back by the parser, or NULL. */
Node *lexer_next_get (void) {
	return state_child;
}

/* Push a node back for the next parse_peek. */
Node *lexer_next_set (Node *value) {
	state_child = value;
	return value;
}

static int state_loaded = 0;
static int entry_path_set = 0;
static Text entry_path;
static int state_error_placed = 0;
static long state_error_line = 1;
static long state_error_column = 1;

/* Start lexing a source text. */
void lexer_open (Text *value) {
	lex_class_init();
	state_value = *value;
	state_child = NULL;
	state_token = 1;
	state_index = 0;
	state_line = 1;
	state_column = 1;
	state_line_start = 0;
	state_ascii = state_value.bytes != NULL;
	if (!state_ascii && state_value.units) {
		state_ascii = 1;
		for (size_t i = 0; i < state_value.length; i++) {
			if (state_value.units[i] > 127) { state_ascii = 0; break; }
		}
	}
	lex_index_lines();
	state_loaded = 1;
	if (!entry_path_set && state_path) {
		entry_path = *state_path;
		entry_path_set = 1;
	}
}

/* Pin the next error to a source position instead of the lexer cursor. */
void ally_locate (long line, long column) {
	state_error_placed = line > 0;
	state_error_line = line;
	state_error_column = column;
}

/* Error position: the located one when set, otherwise the lexer cursor. */
static void error_position (long *line, long *column) {
	if (state_error_placed) {
		*line = state_error_line;
		*column = state_error_column;
	} else {
		*line = state_line;
		*column = state_column;
	}
}

/* Entry-file errors keep the CLI path; imported modules use the path the loader interned. */
static const char *error_source_name (void) {
	if (!state_path || !entry_path_set || text_equal(state_path, &entry_path)) {
		return ally_source_name;
	}
	unsigned char *bytes = NULL;
	size_t count = text_to_utf8(ally_arena, *state_path, &bytes);
	char *out = malloc(count + 1);
	if (!out) ally_fatal("ally: out of memory");
	memcpy(out, bytes, count);
	out[count] = 0;
	return out;
}

/* Advance the cursor across one unit and keep line and column in step. */
static void lex_step (void) {
	long prev = state_index;
	state_index = prev + 1;
	if (prev >= 0 && (size_t)prev < state_value.length && src_unit(prev) == '\n') {
		state_line++;
		state_column = 1;
		state_line_start = state_index;
	} else if ((size_t)state_index <= state_value.length) {
		state_column++;
	}
}

/* Skip units at or below space. Returns 10 when a newline was skipped. */
long lexer_whitespace (long value) {
	size_t n = state_value.length;
	if (state_value.bytes) {
		const unsigned char *src = state_value.bytes;
		while ((size_t)state_index < n) {
			unsigned scanned = src[state_index];
			if (!scanned || scanned > 32) break;
			if (scanned == 10) {
				value = 10;
				state_index++;
				state_line++;
				state_column = 1;
				state_line_start = state_index;
			} else {
				state_index++;
				state_column++;
			}
		}
		state_token = (size_t)state_index < n ? src[state_index] : 0;
		return value;
	}
	while ((size_t)state_index < n) {
		long scanned = src_unit(state_index);
		if (!scanned || scanned > 32) break;
		if (scanned == 10) value = 10;
		lex_step();
	}
	state_token = (size_t)state_index < n ? src_unit(state_index) : 0;
	(void)state_ascii;
	return value;
}

/* Skip a line comment or a block comment. Block comments are not nested: the first closing pair ends them. */
long lexer_comment (long value) {
	size_t n = state_value.length;
	if (value == 47) {
		lex_step();
		lex_step();
		while ((size_t)state_index < n) {
			long scanned = src_unit(state_index);
			if (!scanned) break;
			lex_step();
			if (scanned == 10) break;
		}
		state_token = (size_t)state_index < n ? src_unit(state_index) : 0;
		return 1;
	}
	if (value == 42) {
		/* Same steps as the JavaScript port: a non-star unit advances twice. */
		lex_step();
		lex_step();
		while ((size_t)state_index < n && src_unit(state_index)) {
			long scanned = src_unit(state_index);
			lex_step();
			if (scanned == 42) {
				if ((size_t)state_index < n && src_unit(state_index) == 47) {
					lex_step();
					state_token = (size_t)state_index < n ? src_unit(state_index) : 0;
					return 1;
				}
			} else {
				lex_step();
			}
		}
		state_token = (size_t)state_index < n ? src_unit(state_index) : 0;
		return 1;
	}
	lexer_look(0);
	return 0;
}

static int64_t lex_num_coef, lex_num_exp, lex_num_int;
static int lex_num_exact, lex_num_whole;

/* Record exact fields for the number spelling that ends at the cursor. */
static void lex_note_number (long start) {
	lexer_number_info(start, state_index, &lex_num_coef, &lex_num_exp, &lex_num_int, &lex_num_exact, &lex_num_whole);
}

/* Number literal: decimal, hex, binary, or octal.
   Lookahead through lexer_char is part of the exponent path: a signed exponent
   such as e-03 leaves state_token on the digit, and the octal branch then consumes the sign. */
double lexer_number (double value) {
	long start = state_index;
	double got;
	if (lexer_scan() > 48) {
		got = lexer_decimal(0, 0);
	} else if (lexer_scan() == 48 && (raw_char(state_index + 1) == 46 || raw_char(state_index + 1) == 101 || raw_char(state_index + 1) == 69)) {
		/* 0.4 and 0e-2 are decimals, not an octal prefix */
		got = lexer_decimal(0, 0);
	} else if (lexer_scan() == 35) {
		got = lexer_hexadecimal(lexer_move(0));
	} else if (lexer_char(1) == 120) {
		got = lexer_hexadecimal(lexer_move(lexer_move(0)));
	} else if (lexer_char(1) == 98) {
		got = lexer_binary(lexer_move(lexer_move(0)), 1);
	} else if (lexer_char(1) == 111) {
		lexer_move(lexer_move(0));
		/* lexer_scan reads the last lexer_char, so refresh it past the prefix. JavaScript's `& 0` is always 0. */
		lexer_char(0);
		got = lexer_octal(0);
	} else if (lexer_numb(lexer_scan())) {
		got = lexer_octal(lexer_move(0));
	} else {
		lexer_move(0);
		got = value;
	}
	lex_note_number(start);
	return got;
}

/* Octal digits, skipping identifier letters the way the JavaScript lexer did. */
double lexer_octal (double value) {
	do {
		if (lexer_numb(lexer_scan())) {
			long digit = lexer_scan();
			value = value * 8 + (double)digit - 48;
			lexer_move(0);
		} else if (lexer_word(lexer_scan())) {
			lexer_move(0);
		} else {
			break;
		}
	} while (lexer_char(0));
	return value;
}

/* Binary digits after 0b. */
double lexer_binary (double value, double index) {
	(void)index;
	while (lexer_char(0)) {
		if (lexer_numb(lexer_scan())) {
			long digit = lexer_scan() == 49 ? 1 : 0;
			value = value * 2 + (double)digit;
			lexer_move(0);
		} else if (lexer_word(lexer_scan())) {
			lexer_move(0);
		} else {
			break;
		}
	}
	return value;
}

/* Decimal digits, optional fraction, separators, and exponent. */
double lexer_decimal (double value, double index) {
	do {
		if (lexer_numb(lexer_scan())) {
			long digit = lexer_scan();
			value = value * 10 + (double)(digit - 48);
			lexer_move(0);
		} else if (lexer_scan() == 46 && lexer_numb(lexer_look(1))) {
			lexer_move(0);
			index = state_index;
		} else if (lexer_scan() == 95) {
			lexer_move(0);
			if (index) index++;
		} else if (lexer_word(lexer_scan())) {
			/* Advance before classifying the letter, matching the original move-and-compare. */
			if (lexer_move(lexer_scan()) == 101) {
				if (lexer_numb(lexer_char(0)) || lexer_scan() == 45 || lexer_scan() == 43) {
					/* the JavaScript try/finally always returns value here */
					double before = state_caret;
					double offset = (index ? index - state_index + 1 : 0);
					double exponent = lexer_number(0);
					state_caret = before + (offset + exponent);
					return value;
				}
			} else {
				state_caret += 1;
			}
		} else {
			break;
		}
	} while (lexer_char(0));

	/* state_caret += index ? index - state_index : index  (the right side reads before the store) */
	double before = state_caret;
	double tail = index ? index - (double)state_index : index;
	state_caret = before + tail;
	return value;
}

/* Hex digits after # or 0x. */
double lexer_hexadecimal (double value) {
	while (lexer_char(0)) {
		if (lexer_scan() == 95) {
			lexer_move(0);
		} else if (lexer_numb(lexer_scan()) || lexer_word(lexer_scan())) {
			long digit = lexer_scan() & 15;
			long letter = lexer_scan() >= 65 ? 9 : 0;
			value = value * 16 + (double)(digit + letter);
			lexer_move(0);
		} else {
			break;
		}
	}
	return value;
}

/* Line terminators that cannot appear in a regex literal. */
static int regex_line_terminator (long value) {
	return value == 10 || value == 13 || value == 0x2028 || value == 0x2029;
}

/* Characters the lexer accepts while scanning regex flags. */
static int regex_flag_char (long value) {
	return lexer_word(value) || lexer_numb(value) || value == 36;
}

/* Report a regex literal error at a source position. */
static void regex_error (const char *message, long line, long column) {
	char buffer[128];
	snprintf(buffer, sizeof buffer, "ally: %s", message);
	ally_error_at(buffer, line, column);
}

/* Scan `#/pattern/flags`. The cursor is on `#` and the next unit is `/`. */
Text *lexer_regex (Text **flags) {
	long start_line = state_line;
	long start_column = state_column;
	lexer_move(0);
	lexer_move(0);
	long pattern_start = state_index;
	int in_class = 0;
	int escaped = 0;

	for (;;) {
		long scanned = lexer_char(0);
		if (!scanned) {
			regex_error("unterminated regular expression", start_line, start_column);
		}
		if (regex_line_terminator(scanned)) {
			regex_error("line terminator in regular expression", state_line, state_column);
		}
		if (escaped) {
			escaped = 0;
			lexer_move(0);
			continue;
		}
		if (scanned == 92) {
			escaped = 1;
			lexer_move(0);
			continue;
		}
		if (in_class) {
			if (scanned == 93) {
				in_class = 0;
			}
			lexer_move(0);
			continue;
		}
		if (scanned == 91) {
			in_class = 1;
			lexer_move(0);
			if (lexer_char(0) == 94) {
				lexer_move(0);
			}
			continue;
		}
		if (scanned == 47) {
			break;
		}
		if (scanned == 40 && lexer_look(1) == 63 && lexer_look(2) == 60) {
			long lead = lexer_look(3);
			if (lead != 61 && lead != 33) {
				regex_error("named groups are not supported", state_line, state_column);
			}
		}
		lexer_move(0);
	}

	Text *pattern = lexer_subs(pattern_start, state_index);
	lexer_move(0);

	long flags_start = state_index;
	int seen_g = 0, seen_i = 0, seen_m = 0, seen_s = 0;
	while (regex_flag_char(lexer_char(0))) {
		long flag = lexer_scan();
		long flag_line = state_line;
		long flag_column = state_column;
		int *seen = NULL;
		if (flag == 'g') seen = &seen_g;
		else if (flag == 'i') seen = &seen_i;
		else if (flag == 'm') seen = &seen_m;
		else if (flag == 's') seen = &seen_s;
		else regex_error("invalid regular expression flag", flag_line, flag_column);
		if (*seen) regex_error("duplicate regular expression flag", flag_line, flag_column);
		*seen = 1;
		lexer_move(0);
	}
	if (flags) *flags = lexer_subs(flags_start, state_index);
	return pattern;
}

/* String or template body, collecting pieces and escape rewrites. */
double lexer_template (long value, long index_start, TextList *props) {
	long index = index_start;
	while (lexer_char(0)) {
		if (lexer_scan() == value || value < 0) {
			break;
		}
		long scanned = lexer_scan();
		if (scanned == 34 || scanned == 39) {
			/* " and ' : the JavaScript reads index before reassigning it to state_index */
			long start = index;
			index = state_index;
			lexer_move(0);
			Text *head = lexer_subs(start, index);
			texts_push(props, text_concat(head, text_ascii("\\")));
		} else if (scanned == 10) {
			/* \n */
			long start = index;
			index = state_index;
			lexer_move(0);
			Text *head = lexer_subs(start, index);
			texts_push(props, text_concat(head, text_ascii("\\n\\")));
		} else if (scanned == 64 && value != 96 && value != -96) {
			/* @ */
			if (lexer_look(1) == 40) {
				value = -value;
			} else {
				lexer_move(value);
			}
		} else if ((value == 96 || value == -96) && scanned == 36 && lexer_look(1) == 123) {
			/* ${ in a template literal */
			value = -96;
		} else if (scanned == 92) {
			/* a backslash moves twice: the JavaScript case 92 falls through to default */
			lexer_move(value);
			lexer_move(value);
		} else {
			lexer_move(value);
		}
	}

	long end = state_index;
	lexer_move(0);
	texts_push(props, lexer_subs(index, end));
	return (double)value;
}

/* Decoded identifier units from the last lexer_identity scan. */
static uint16_t *ident_units;
static size_t ident_len, ident_cap;
static Text *ident_text;

static int ident_hex (long unit) {
	if (unit >= '0' && unit <= '9') return (int)unit - '0';
	if (unit >= 'a' && unit <= 'f') return (int)unit - 'a' + 10;
	if (unit >= 'A' && unit <= 'F') return (int)unit - 'A' + 10;
	return -1;
}

/* Decode `\uXXXX` or `\u{H}` at the cursor. The cursor is on `\`. */
static int ident_escape (uint32_t *out) {
	if (lexer_look(0) != 92 || lexer_look(1) != 117) return 0;
	lexer_move(0);
	lexer_move(0);
	uint32_t value = 0;
	int digits = 0;
	if (lexer_look(0) == 123) {
		lexer_move(0);
		while (ident_hex(lexer_look(0)) >= 0) {
			if (digits == 6) ally_error("ally: invalid unicode escape");
			value = value * 16 + (uint32_t)ident_hex(lexer_look(0));
			digits++;
			lexer_move(0);
		}
		if (digits < 1 || lexer_look(0) != 125 || value > 0x10FFFF) ally_error("ally: invalid unicode escape");
		lexer_move(0);
	} else {
		for (; digits < 4; digits++) {
			int hex = ident_hex(lexer_look(0));
			if (hex < 0) ally_error("ally: invalid unicode escape");
			value = value * 16 + (uint32_t)hex;
			lexer_move(0);
		}
	}
	*out = value;
	return 1;
}

static void ident_push (uint16_t unit) {
	if (ident_len == ident_cap) {
		size_t next = ident_cap ? ident_cap * 2 : 16;
		uint16_t *grown = realloc(ident_units, next * sizeof(uint16_t));
		if (!grown) ally_fatal("ally: out of memory");
		ident_units = grown;
		ident_cap = next;
	}
	ident_units[ident_len++] = unit;
}

static void ident_push_scalar (uint32_t value) {
	if (value >= 0x10000) {
		value -= 0x10000;
		ident_push((uint16_t)(0xD800 + (value >> 10)));
		ident_push((uint16_t)(0xDC00 + (value & 0x3FF)));
	} else ident_push((uint16_t)value);
}

/* Whether value can start an identifier, including a `\u` escape. */
long lexer_ident_start (long value) {
	return lexer_word(value) || (value == 92 && lexer_look(1) == 117);
}

/* Decoded text of the identifier just scanned. */
Text *lexer_ident_text (void) {
	return ident_text;
}

/* Hash an identifier or keyword as it is scanned, decoding `\u` escapes. */
double lexer_identity (double value, long index, double props) {
	(void)index;
	ident_len = 0;
	int first = 1;
	while (lexer_char(0)) {
		long scanned = lexer_scan();
		uint32_t unit = (uint32_t)scanned;
		if (scanned == 92 && lexer_look(1) == 117) {
			if (!ident_escape(&unit)) break;
		} else if (lexer_word(scanned) || (!first && lexer_numb(scanned))) {
			lexer_move(0);
		} else break;
		if (first) {
			if (unit >= 0x10000) {
				if (!lexer_word(0xD800)) ally_error("ally: invalid variable");
			} else if (!lexer_word((long)unit)) ally_error("ally: invalid variable");
			first = 0;
		} else if (unit < 0x10000 && !lexer_word((long)unit) && !lexer_numb((long)unit)) {
			ally_error("ally: invalid variable");
		}
		size_t before = ident_len;
		ident_push_scalar(unit);
		for (size_t i = before; i < ident_len; i++) {
			props = value;
			value = lex_hash_unit(props, (long)ident_units[i], (double)i);
		}
	}
	if (first) ally_error("ally: invalid variable");
	ident_text = text_intern(ident_units, ident_len);
	return value;
}

/* Hash an operator, stopping at the longest token the table knows. */
double lexer_operator (double value, long index, double props) {
	if (!state_token) return value;
	if (state_value.bytes) {
		const unsigned char *src = state_value.bytes;
		size_t n = state_value.length;
		for (;;) {
			if ((size_t)state_index >= n) { state_token = 0; break; }
			unsigned scanned = src[state_index];
			state_token = scanned;
			if (value && scanned == 44) break;
			if (!(scanned < 128 && (lex_class[scanned] & 4))) break;
			props = value;
			value = lex_hash_unit(props, (long)scanned, (double)(state_index - index));
			state_index++;
			state_column++;
			if (token_argument(value) < 2) {
				long next = (size_t)state_index < n ? src[state_index] : 0;
				if (value != token_logical_not || next != 61) {
					state_token = next;
					return value;
				}
			}
		}
		if ((size_t)state_index < n) state_token = src[state_index];
		return value;
	}
	do {
		if (value && lexer_scan() == 44) break;
		if (lexer_sign(lexer_scan())) {
			props = value;
			value = lexer_hash(props, (double)(state_index - index));
			lexer_move(0);
			if (token_argument(value) < 2) {
				if (value != token_logical_not || lexer_look(0) != 61) {
					return value;
				}
			}
		} else {
			break;
		}
	} while (lexer_char(0));
	return value;
}

/* Token table (src/Lexer.js token_priority). */
double token_priority (int64_t value) {
	switch (value) {
		case token_expression:
		case token_membership:
		case token_subroutine:
		case token_enviroment:
		case token_separator:
		case token_terminate:
			return 0;
		case token_direction:
			return 10;
		case token_generate:
			return 19.5;
		case token_iterable:
			return 11;
		case token_assignment_optional:
		case token_assignment_logical_and:
		case token_assignment_logical_or:
		case token_assignment_logical_null:
		case token_assignment:
		case token_assignment_addition:
		case token_assignment_subtract:
		case token_assignment_division:
		case token_assignment_modulous:
		case token_assignment_bitwise_or:
		case token_assignment_bitwise_xor:
		case token_assignment_bitwise_and:
		case token_assignment_multiply:
		case token_assignment_exponent:
		case token_assignment_shift_arithmetic_left:
		case token_assignment_shift_arithmetic_right:
		case token_assignment_shift_logical_left:
		case token_assignment_shift_logical_right:
			return 12;
		case token_logical_if:
		case token_initialize:
			return 13;
		case token_logical_or:
			return 14;
		case token_logical_and:
			return 15;
		case token_logical_null:
			return 16;
		case token_compare:
		case token_uncompare:
		case token_deep_compare:
		case token_deep_uncompare:
			return 17;
		case token_less_than:
		case token_greater_than:
		case token_equal_less_than:
		case token_equal_greater_than:
			return 18;
		case token_as:
		case token_in:
		case token_of:
		case token_instanceof:
			return 19;
		case token_addition:
			return 20;
		case token_subtract:
			return 21;
		case token_modulous:
		case token_division:
		case token_multiply:
			return 22;
		case token_exponent:
			return 23;
		case token_bitwise_or:
			return 24;
		case token_bitwise_xor:
			return 25;
		case token_bitwise_and:
			return 26;
		case token_shift_arithmetic_left:
		case token_shift_arithmetic_right:
		case token_shift_logical_left:
		case token_shift_logical_right:
			return 27;
		case token_void:
		case token_yield:
		case token_await:
		case token_keyof:
		case token_typeof:
		case token_sizeof:
			return 28;
		case token_logical_not:
		case token_bitwise_not:
		case token_increment:
		case token_decrement:
			return 29;
		case token_properties:
		case token_properties_optional:
			return 30;
		default:
			/* value == token_keyword ? value : 32 */
			return value == token_keyword ? value : 32;
	}
}

/* Right associative operators: a = b = c is a = (b = c). */
int token_rightward (int64_t value) {
	switch ((long long)token_priority(value)) {
		case 10:
		case 11:
		case 12:
		case 13:
		case 23:
			return 1;
		default:
			return 0;
	}
}

/* Classify a hashed name as a type, literal, keyword, operator, or identifier. */
int64_t token_identity (int64_t value) {
	switch (value) {
		case token_decimal:
		case token_float:
		case token_integer:
		case token_nil:
		case token_string:
		case token_object:
		case token_definite:
		case token_function:
		case token_variable:
			return token_typings;
		case token_null:
		case token_true:
		case token_false:
			return token_literal;
		case token_do:
		case token_if:
		case token_for:
		case token_try:
		case token_else:
		case token_case:
		case token_catch:
		case token_while:
		case token_switch:
		case token_extends:
		case token_finally:
		case token_throw:
		case token_break:
		case token_return:
		case token_continue:
		case token_import:
		case token_export:
		case token_async:
		case token_asm:
			return token_keyword;
		case token_as:
		case token_in:
		case token_of:
		case token_is:
		case token_or:
		case token_not:
		case token_and:
		case token_void:
		case token_yield:
		case token_await:
		case token_keyof:
		case token_typeof:
		case token_sizeof:
		case token_instanceof:
			return token_operator;
		default:
			return token_identifier;
	}
}

/* Map is, or, not, and and onto the operator they stand for. */
int64_t token_identify (int64_t value) {
	switch (value) {
		case token_is:
			return token_compare;
		case token_or:
			return token_logical_or;
		case token_not:
			return token_uncompare;
		case token_and:
			return token_logical_and;
		default:
			return value;
	}
}

/* Whether value is . or ?. */
int64_t token_property (int64_t value) {
	switch (value) {
		case token_properties:
		case token_properties_optional:
			return 1;
		default:
			return 0;
	}
}

/* Operator arity: 0 prefix, 1 postfix, 2 infix. */
int64_t token_argument (int64_t value) {
	switch (value) {
		case token_void:
		case token_yield:
		case token_keyof:
		case token_typeof:
		case token_sizeof:
		case token_direction:
		case token_iterable:
		case token_logical_not:
		case token_bitwise_not:
			return 0;
		case token_increment:
		case token_decrement:
			return 1;
		default:
			return 2;
	}
}

/* Whether value is an assignment operator. */
int token_assignee (int64_t value) {
	switch (value) {
		case token_assignment:
		case token_assignment_addition:
		case token_assignment_subtract:
		case token_assignment_division:
		case token_assignment_modulous:
		case token_assignment_bitwise_xor:
		case token_assignment_bitwise_or:
		case token_assignment_multiply:
		case token_assignment_exponent:
		case token_assignment_shift_arithmetic_left:
		case token_assignment_shift_arithmetic_right:
		case token_assignment_shift_logical_left:
		case token_assignment_shift_logical_right:
		case token_assignment_optional:
		case token_assignment_logical_and:
		case token_assignment_logical_or:
		case token_assignment_logical_null:
			return 1;
		default:
			return 0;
	}
}

Arena *ally_arena = NULL;
const char *ally_source_name = "";

/* Bind the process arena. */
void ally_init (Arena *arena) {
	ally_arena = arena;
}

/* Internal error: print the message and exit. */
void ally_fatal (const char *message) {
	fprintf(stderr, "%s\n", message);
	exit(1);
}

/* User-facing error at a source position. */
void ally_error_at (const char *message, long line, long column) {
	if (state_loaded) {
		fprintf(stderr, "%s:%ld:%ld: %s\n", error_source_name(), line, column, message);
	} else {
		fprintf(stderr, "%s\n", message);
	}
	exit(1);
}

/* User-facing error at the current error position. */
void ally_error (const char *message) {
	long line, column;
	error_position(&line, &column);
	ally_error_at(message, line, column);
}

/* Syntax error at a source position. */
void ally_fail_at (long line, long column) {
	if (state_loaded) {
		fprintf(stderr, "%s:%ld:%ld: ally: syntax error\n", error_source_name(), line, column);
	} else {
		fprintf(stderr, "ally: syntax error in %s\n", ally_source_name);
	}
	exit(1);
}

/* Syntax error at the current error position. */
void ally_fail (void) {
	long line, column;
	error_position(&line, &column);
	ally_fail_at(line, column);
}

/* First arena chunk. */
void arena_init (Arena *arena, size_t capacity) {
	arena->base = calloc(1, capacity);
	if (!arena->base) ally_fatal("ally: out of memory");
	arena->used = 0;
	arena->capacity = capacity;
	arena->chunk = capacity;
}

/* A full chunk is left in place, since earlier allocations still point into it, and a new zeroed
 * chunk takes over. Allocations are zeroed because callers rely on calloc'd memory. */
void *arena_alloc (Arena *arena, size_t bytes) {
	size_t aligned = (bytes + 15) & ~(size_t)15;
	if (aligned > arena->capacity - arena->used) {
		size_t capacity = aligned > arena->chunk ? aligned : arena->chunk;
		unsigned char *base = calloc(1, capacity);
		if (!base) ally_fatal("ally: out of memory");
		arena->base = base;
		arena->used = 0;
		arena->capacity = capacity;
	}
	void *pointer = arena->base + arena->used;
	arena->used += aligned;
	return pointer;
}

/* ------------------------------------------------------------------ UTF-8 / UTF-16 text */

/* Next Unicode scalar from UTF-8, or U+FFFD for an invalid sequence. */
static uint32_t utf8_next (const unsigned char *bytes, size_t count, size_t *at) {
	unsigned char first = bytes[*at];
	size_t need = first < 0x80 ? 0 : (first & 0xE0) == 0xC0 ? 1 : (first & 0xF0) == 0xE0 ? 2 : (first & 0xF8) == 0xF0 ? 3 : 0xFF;
	if (need == 0) {
		*at += 1;
		return first;
	}
	if (need == 0xFF || *at + need >= count) {
		*at += 1;
		return 0xFFFD;
	}
	uint32_t code = first & (0x3F >> need);
	for (size_t i = 1; i <= need; i++) {
		unsigned char next = bytes[*at + i];
		if ((next & 0xC0) != 0x80) {
			*at += 1;
			return 0xFFFD;
		}
		code = (code << 6) | (next & 0x3F);
	}
	*at += need + 1;
	return code;
}

/* Decode UTF-8 into UTF-16. Invalid sequences become U+FFFD. */
Text text_from_utf8 (Arena *arena, const unsigned char *bytes, size_t count) {
	uint16_t *units = arena_alloc(arena, (count + 1) * sizeof(uint16_t));
	size_t length = 0;
	size_t at = 0;
	int ascii = 1;
	for (size_t i = 0; i < count; i++) {
		if (bytes[i] >= 0x80) { ascii = 0; break; }
	}
	if (ascii) {
		for (size_t i = 0; i < count; i++) units[i] = bytes[i];
		Text text = {units, count};
		return text;
	}
	while (at < count) {
		uint32_t code = utf8_next(bytes, count, &at);
		if (code >= 0x10000) {
			code -= 0x10000;
			units[length++] = (uint16_t)(0xD800 + (code >> 10));
			units[length++] = (uint16_t)(0xDC00 + (code & 0x3FF));
		} else {
			units[length++] = (uint16_t)code;
		}
	}
	Text text = {units, length};
	return text;
}

/* Trim whitespace: space, tab, CR, LF, and a few Unicode spaces. */
static int is_space (uint16_t unit) {
	switch (unit) {
		case 9: case 10: case 11: case 12: case 13: case 32: case 0xA0: case 0x1680:
		case 0x2028: case 0x2029: case 0x202F: case 0x205F: case 0x3000: case 0xFEFF:
			return 1;
		default:
			return unit >= 0x2000 && unit <= 0x200A;
	}
}

/* Drop leading and trailing whitespace. */
Text text_trim (Text text) {
	size_t start = 0;
	size_t end = text.length;
	if (text.bytes && !text.units) {
		while (start < end && is_space(text.bytes[start])) start++;
		while (end > start && is_space(text.bytes[end - 1])) end--;
		Text trimmed = {NULL, end - start, text.bytes + start};
		return trimmed;
	}
	while (start < end && is_space(text.units[start])) start++;
	while (end > start && is_space(text.units[end - 1])) end--;
	Text trimmed = {text.units + start, end - start, text.bytes ? text.bytes + start : NULL};
	return trimmed;
}

/* Encode UTF-16 as UTF-8, combining a surrogate pair into one scalar. An unpaired surrogate is written as its own 3-byte sequence. */
size_t text_to_utf8 (Arena *arena, Text text, unsigned char **out) {
	if (text.bytes) {
		unsigned char *bytes = arena_alloc(arena, text.length + 1);
		if (text.length) memcpy(bytes, text.bytes, text.length);
		*out = bytes;
		return text.length;
	}
	unsigned char *bytes = arena_alloc(arena, text.length * 3 + 1);
	size_t length = 0;
	for (size_t i = 0; i < text.length; i++) {
		uint32_t code = text.units[i];
		if (code >= 0xD800 && code <= 0xDBFF && i + 1 < text.length && text.units[i + 1] >= 0xDC00 && text.units[i + 1] <= 0xDFFF) {
			code = 0x10000 + ((code - 0xD800) << 10) + (text.units[i + 1] - 0xDC00);
			i++;
		}
		if (code < 0x80) {
			bytes[length++] = (unsigned char)code;
		} else if (code < 0x800) {
			bytes[length++] = (unsigned char)(0xC0 | (code >> 6));
			bytes[length++] = (unsigned char)(0x80 | (code & 0x3F));
		} else if (code < 0x10000) {
			bytes[length++] = (unsigned char)(0xE0 | (code >> 12));
			bytes[length++] = (unsigned char)(0x80 | ((code >> 6) & 0x3F));
			bytes[length++] = (unsigned char)(0x80 | (code & 0x3F));
		} else {
			bytes[length++] = (unsigned char)(0xF0 | (code >> 18));
			bytes[length++] = (unsigned char)(0x80 | ((code >> 12) & 0x3F));
			bytes[length++] = (unsigned char)(0x80 | ((code >> 6) & 0x3F));
			bytes[length++] = (unsigned char)(0x80 | (code & 0x3F));
		}
	}
	*out = bytes;
	return length;
}

static Text **intern_tab;
static int intern_cap, intern_n;

static void intern_fit (void);

static uint32_t intern_hash (const uint16_t *units, size_t length) {
	uint32_t h = 2166136261u ^ (uint32_t)length;
	for (size_t i = 0; i < length; i++) {
		h ^= units[i];
		h *= 16777619u;
	}
	return h;
}

/* Same units share one Text for the rest of the compile. */
Text *text_intern (const uint16_t *units, size_t length) {
	intern_fit();
	uint32_t mask = (uint32_t)intern_cap - 1;
	for (uint32_t s = intern_hash(units, length) & mask;; s = (s + 1) & mask) {
		Text *text = intern_tab[s];
		if (!text) break;
		if (text->length == length && (!length || memcmp(text->units, units, length * sizeof(uint16_t)) == 0)) return text;
	}
	Text *text = text_make(units, length);
	for (uint32_t s = intern_hash(units, length) & mask;; s = (s + 1) & mask) {
		if (!intern_tab[s]) {
			intern_tab[s] = text;
			intern_n++;
			return text;
		}
	}
}

static uint32_t intern_hash_bytes (const unsigned char *bytes, size_t length) {
	uint32_t h = 2166136261u ^ (uint32_t)length;
	for (size_t i = 0; i < length; i++) {
		h ^= bytes[i];
		h *= 16777619u;
	}
	return h;
}

static int intern_same_ascii (Text *text, const unsigned char *bytes, size_t length) {
	if (!text || text->length != length) return 0;
	if (!length) return 1;
	if (text->bytes) return memcmp(text->bytes, bytes, length) == 0;
	if (!text->units) return 0;
	for (size_t i = 0; i < length; i++) if (text->units[i] != bytes[i]) return 0;
	return 1;
}

static void intern_fit (void) {
	if (intern_cap && (intern_n + 1) * 2 <= intern_cap) return;
	int next = intern_cap ? intern_cap * 2 : 1024;
	Text **grown = calloc((size_t)next, sizeof(Text *));
	if (!grown) ally_fatal("ally: out of memory");
	if (intern_tab) {
		for (int i = 0; i < intern_cap; i++) {
			Text *text = intern_tab[i];
			if (!text) continue;
			uint32_t mask = (uint32_t)next - 1;
			uint32_t h = text->bytes ? intern_hash_bytes(text->bytes, text->length) : intern_hash(text->units, text->length);
			for (uint32_t s = h & mask;; s = (s + 1) & mask) {
				if (!grown[s]) { grown[s] = text; break; }
			}
		}
		free(intern_tab);
	}
	intern_tab = grown;
	intern_cap = next;
}

/* Same ASCII bytes share one Text, widening only on the first sighting. */
Text *text_intern_ascii (const unsigned char *bytes, size_t length) {
	intern_fit();
	uint32_t mask = (uint32_t)intern_cap - 1;
	uint32_t h = intern_hash_bytes(bytes, length);
	for (uint32_t s = h & mask;; s = (s + 1) & mask) {
		Text *text = intern_tab[s];
		if (!text) break;
		if (intern_same_ascii(text, bytes, length)) return text;
	}
	Text *text = arena_alloc(ally_arena, sizeof(Text));
	uint16_t *units = arena_alloc(ally_arena, (length ? length : 1) * sizeof(uint16_t));
	for (size_t i = 0; i < length; i++) units[i] = bytes[i];
	text->bytes = (unsigned char *)bytes;
	text->units = units;
	text->length = length;
	for (uint32_t s = h & mask;; s = (s + 1) & mask) {
		if (!intern_tab[s]) {
			intern_tab[s] = text;
			intern_n++;
			return text;
		}
	}
}

/* Copy UTF-16 units into the arena. */
Text *text_make (const uint16_t *units, size_t length) {
	Text *text = arena_alloc(ally_arena, sizeof(Text));
	uint16_t *copy = arena_alloc(ally_arena, (length ? length : 1) * sizeof(uint16_t));
	if (length) memcpy(copy, units, length * sizeof(uint16_t));
	text->units = copy;
	text->length = length;
	return text;
}

/* ASCII C string as Text. */
Text *text_ascii (const char *s) {
	size_t length = strlen(s);
	uint16_t *units = arena_alloc(ally_arena, (length ? length : 1) * sizeof(uint16_t));
	for (size_t i = 0; i < length; i++) units[i] = (unsigned char)s[i];
	Text *text = arena_alloc(ally_arena, sizeof(Text));
	text->units = units;
	text->length = length;
	return text;
}

/* Concatenate two texts. */
Text *text_concat (Text *a, Text *b) {
	size_t length = a->length + b->length;
	uint16_t *units = arena_alloc(ally_arena, (length ? length : 1) * sizeof(uint16_t));
	if (a->length) {
		if (a->units) memcpy(units, a->units, a->length * sizeof(uint16_t));
		else if (a->bytes) for (size_t i = 0; i < a->length; i++) units[i] = a->bytes[i];
	}
	if (b->length) {
		if (b->units) memcpy(units + a->length, b->units, b->length * sizeof(uint16_t));
		else if (b->bytes) for (size_t i = 0; i < b->length; i++) units[a->length + i] = b->bytes[i];
	}
	Text *text = arena_alloc(ally_arena, sizeof(Text));
	text->units = units;
	text->length = length;
	return text;
}

/* Unit or byte at i. Generated C keeps bytes; source keeps UTF-16. */
static unsigned text_at (Text *s, size_t i) {
	if (s->bytes) return s->bytes[i];
	return s->units ? s->units[i] : 0;
}

/* Whether text equals an ASCII C string. */
int text_eq (Text *s, const char *ascii) {
	size_t length = strlen(ascii);
	if (!s || s->length != length) return 0;
	for (size_t i = 0; i < length; i++) {
		if (text_at(s, i) != (unsigned char)ascii[i]) return 0;
	}
	return 1;
}

/* Whether two texts have the same units or bytes. */
int text_equal (Text *a, Text *b) {
	if (!a || !b || a->length != b->length) return 0;
	if (!a->length) return 1;
	if (a->bytes && b->bytes) return memcmp(a->bytes, b->bytes, a->length) == 0;
	if (!a->bytes && !b->bytes && a->units && b->units)
		return memcmp(a->units, b->units, a->length * sizeof(uint16_t)) == 0;
	for (size_t i = 0; i < a->length; i++) if (text_at(a, i) != text_at(b, i)) return 0;
	return 1;
}

/* JavaScript ToInt32. */
int32_t to_int32 (double d) {
	if (!isfinite(d)) return 0;
	d = trunc(d);
	d = fmod(d, 4294967296.0);
	if (d < 0) d += 4294967296.0;
	return (int32_t)(uint32_t)d;
}

/* whether the number spelled from start to end is an integer (decimal, or 0x, 0b or 0o) that fits an i64,
   stored to *value exactly */
int lexer_integer_number (long start, long end, int64_t *value) {
	if (start < 0 || start >= end || (size_t)end > state_value.length) return 0;
	uint64_t base = 10, v = 0;
	long i = start;
	if (end - start > 2 && src_unit(start) == '0') {
		long b = src_unit(start + 1);
		base = b == 'x' || b == 'X' ? 16 : b == 'b' || b == 'B' ? 2 : b == 'o' || b == 'O' ? 8 : 10;
		if (base != 10) i += 2;
	}
	int digits = 0;
	for (; i < end; i++) {
		long u = src_unit(i);
		uint64_t d;
		if (u == '_') continue;
		if (u >= '0' && u <= '9') d = u - '0';
		else if (u >= 'a' && u <= 'f') d = u - 'a' + 10;
		else if (u >= 'A' && u <= 'F') d = u - 'A' + 10;
		else return 0;
		if (d >= base) return 0;
		if (v > (UINT64_C(9223372036854775807) - d) / base) return 0;
		v = v * base + d;
		digits++;
	}
	if (!digits) return 0;
	*value = (int64_t)v;
	return 1;
}

/* A plain decimal literal (digits, '_' separators, one '.', an e exponent) as DEC64. The digits are kept
   exactly and rounded once, half away from zero, to the 56-bit coefficient, so a long literal is not
   first rounded to a binary double. Returns 0 for anything else (hex, octal, binary, suffixes). */
int lexer_exact_number (long start, long end, int64_t *coef, int64_t *exponent) {
	if (start >= end || start < 0 || (size_t)end > state_value.length) return 0;
	long first = src_unit(start);
	if (first < '0' || first > '9') return 0;
	if (first == '0' && start + 1 < end && src_unit(start + 1) != '.' && src_unit(start + 1) != 'e' && src_unit(start + 1) != 'E') return 0;
	__int128 c = 0;
	int64_t e = 0;
	int digits = 0, point = 0;
	long i = start;
	for (; i < end; i++) {
		long u = src_unit(i);
		if (u >= '0' && u <= '9') {
			if (digits < 36) {
				c = c * 10 + (u - '0');
				if (c) digits++;
				if (point) e--;
			} else if (!point) e++;
		} else if (u == '.' && !point) point = 1;
		else if (u == '_') continue;
		else break;
	}
	if (i < end) {
		long u = src_unit(i++);
		if (u != 'e' && u != 'E') return 0;
		int negative = 0;
		if (i < end && (src_unit(i) == '-' || src_unit(i) == '+')) negative = src_unit(i++) == '-';
		if (i >= end) return 0;
		int64_t x = 0;
		for (; i < end; i++) {
			long d = src_unit(i);
			if (d < '0' || d > '9') return 0;
			if (x < 100000) x = x * 10 + (d - '0');
		}
		e += negative ? -x : x;
	}
	return dec_literal_pack(c, e, coef, exponent);
}

/* One walk of a number spelling: exact DEC64 fields, and the integer value when it fits. */
void lexer_number_info (long start, long end, int64_t *coef, int64_t *exponent, int64_t *integer, int *exact, int *whole) {
	*exact = 0;
	*whole = 0;
	*coef = 0;
	*exponent = 0;
	*integer = 0;
	if (start < 0 || start >= end || (size_t)end > state_value.length) return;
	long first = src_unit(start);
	uint64_t base = 10;
	long i = start;
	if (end - start > 2 && first == '0') {
		long b = src_unit(start + 1);
		base = b == 'x' || b == 'X' ? 16 : b == 'b' || b == 'B' ? 2 : b == 'o' || b == 'O' ? 8 : 10;
		if (base != 10) i += 2;
	}
	int digits = 0, point = 0, plain = first >= '0' && first <= '9' && base == 10;
	if (plain && first == '0' && start + 1 < end && src_unit(start + 1) != '.' && src_unit(start + 1) != 'e' && src_unit(start + 1) != 'E') plain = 0;
	__int128 c = 0;
	int64_t e = 0, digits_seen = 0;
	uint64_t v = 0;
	int int_ok = 1, int_digits = 0;
	for (; i < end; i++) {
		long u = src_unit(i);
		if (u == '_') continue;
		if (plain && !point && u == '.') { point = 1; int_ok = 0; continue; }
		if (plain && (u == 'e' || u == 'E')) break;
		uint64_t d;
		if (u >= '0' && u <= '9') d = u - '0';
		else if (u >= 'a' && u <= 'f') d = u - 'a' + 10;
		else if (u >= 'A' && u <= 'F') d = u - 'A' + 10;
		else { int_ok = 0; plain = 0; break; }
		if (d >= base) { int_ok = 0; plain = 0; break; }
		if (plain) {
			if (digits < 36) {
				c = c * 10 + (int64_t)d;
				if (c) digits++;
				if (point) e--;
			} else if (!point) e++;
		}
		if (int_ok) {
			if (v > (UINT64_C(9223372036854775807) - d) / base) int_ok = 0;
			else { v = v * base + d; int_digits++; }
		}
		digits_seen++;
	}
	if (plain && i < end) {
		long u = src_unit(i++);
		if (u != 'e' && u != 'E') plain = 0;
		else {
			int negative = 0;
			if (i < end && (src_unit(i) == '-' || src_unit(i) == '+')) negative = src_unit(i++) == '-';
			if (i >= end) plain = 0;
			int64_t x = 0;
			for (; plain && i < end; i++) {
				long d = src_unit(i);
				if (d < '0' || d > '9') { plain = 0; break; }
				if (x < 100000) x = x * 10 + (d - '0');
			}
			if (plain) e += negative ? -x : x;
		}
		int_ok = 0;
	} else if (i < end) {
		int_ok = 0;
		plain = 0;
	}
	if (plain) *exact = dec_literal_pack(c, e, coef, exponent);
	if (int_ok && int_digits) {
		*integer = (int64_t)v;
		*whole = 1;
	}
	(void)digits_seen;
}

/* Fields recorded by the last lexer_number call. */
void lexer_number_cached (int64_t *coef, int64_t *exponent, int64_t *integer, int *exact, int *whole) {
	*coef = lex_num_coef;
	*exponent = lex_num_exp;
	*integer = lex_num_int;
	*exact = lex_num_exact;
	*whole = lex_num_whole;
}

/* Packs a non-negative coefficient and exponent into DEC64 with one rounding, half away from zero.
   Returns 1 when packed (values too small become 0) and 2 when too large for DEC64 (nan). */
int dec_literal_pack (__int128 c, int64_t e, int64_t *coef, int64_t *exponent) {
	const __int128 hi = (__int128)36028797018963967LL;
	*coef = 0;
	*exponent = 0;
	if (c == 0) return 1;
	while (e < 0 && c % 10 == 0) { c /= 10; e++; }
	int64_t k = e < -127 ? -127 - e : 0;
	if (k > 38) return 1;
	__int128 p = 1;
	for (int64_t j = 0; j < k; j++) p *= 10;
	while (c / p > hi) { p *= 10; k++; }
	if (k > 38) return 1;
	if (k > 0) {
		for (;;) {
			__int128 q = c / p, r = c % p;
			if (r >= p - r) q++;
			if (q <= hi) { c = q; break; }
			p *= 10;
			k++;
		}
		e += k;
		while (e < 0 && c != 0 && c % 10 == 0) { c /= 10; e++; }
	}
	while (e > 127 && c * 10 <= hi) { c *= 10; e--; }
	if (e > 127) return 2;
	if (c == 0 || e < -127) return 1;
	/* a proven integer that fits the coefficient stays at exponent 0 */
	if (e > 0) {
		__int128 scaled = c;
		int64_t left = e;
		while (left > 0 && scaled <= hi / 10) { scaled *= 10; left--; }
		if (left == 0) { c = scaled; e = 0; }
	} else if (e < 0) {
		__int128 scaled = c;
		int64_t left = e;
		while (left < 0 && scaled % 10 == 0) { scaled /= 10; left++; }
		if (left == 0) { c = scaled; e = 0; }
	}
	*coef = (int64_t)c;
	*exponent = e;
	return 1;
}

/* Packs the shortest round-trip digits of a double, times 10^scale, like dec_literal_pack. */
int dec_double_pack (double d, int64_t scale, int64_t *coef, int64_t *exponent) {
	if (isnan(d) || isinf(d)) { *coef = 0; *exponent = 0; return 2; }
	char buffer[64];
	int precision = 1;
	for (; precision < 17; precision++) {
		snprintf(buffer, sizeof buffer, "%.*e", precision - 1, fabs(d));
		if (strtod(buffer, NULL) == fabs(d)) break;
	}
	snprintf(buffer, sizeof buffer, "%.*e", precision - 1, fabs(d));
	__int128 c = 0;
	int64_t e = scale;
	char *p = buffer;
	for (; *p && *p != 'e'; p++) {
		if (*p == '.') continue;
		c = c * 10 + (*p - '0');
	}
	e += (*p == 'e' ? strtol(p + 1, NULL, 10) : 0) - (precision - 1);
	int packed = dec_literal_pack(c, e, coef, exponent);
	if (d < 0) *coef = -*coef;
	return packed;
}

/* Shortest round-trip decimal formatting matching JavaScript Number::toString(10). */
Text *num_text (double d) {
	if (isnan(d)) return text_ascii("NaN");
	if (d == 0) return text_ascii("0");
	if (isinf(d)) return text_ascii(d < 0 ? "-Infinity" : "Infinity");
	char buffer[64];
	int precision = 1;
	for (; precision <= 17; precision++) {
		snprintf(buffer, sizeof buffer, "%.*e", precision - 1, fabs(d));
		if (strtod(buffer, NULL) == fabs(d)) break;
	}
	char digits[32];
	size_t count = 0;
	char *at = buffer;
	for (; *at && *at != 'e'; at++) {
		if (*at >= '0' && *at <= '9') digits[count++] = *at;
	}
	int exponent = atoi(at + 1);
	while (count > 1 && digits[count - 1] == '0') count--;
	int n = exponent + 1;
	int k = (int)count;
	char out[128];
	size_t length = 0;
	if (d < 0) out[length++] = '-';
	if (k <= n && n <= 21) {
		for (int i = 0; i < k; i++) out[length++] = digits[i];
		for (int i = 0; i < n - k; i++) out[length++] = '0';
	} else if (0 < n && n <= 21) {
		for (int i = 0; i < n; i++) out[length++] = digits[i];
		out[length++] = '.';
		for (int i = n; i < k; i++) out[length++] = digits[i];
	} else if (-6 < n && n <= 0) {
		out[length++] = '0';
		out[length++] = '.';
		for (int i = 0; i < -n; i++) out[length++] = '0';
		for (int i = 0; i < k; i++) out[length++] = digits[i];
	} else {
		out[length++] = digits[0];
		if (k > 1) {
			out[length++] = '.';
			for (int i = 1; i < k; i++) out[length++] = digits[i];
		}
		out[length++] = 'e';
		out[length++] = n - 1 >= 0 ? '+' : '-';
		length += (size_t)snprintf(out + length, sizeof out - length, "%d", abs(n - 1));
	}
	out[length] = 0;
	return text_ascii(out);
}

/* ------------------------------------------------------------------ lists */

/* Empty node list. */
NodeList *nodes_new (void) {
	return arena_alloc(ally_arena, sizeof(NodeList));
}

/* Grow a node list. */
static void nodes_reserve (NodeList *list, size_t need) {
	if (need <= list->capacity) return;
	size_t next = list->capacity ? list->capacity * 2 : 8;
	while (next < need) next *= 2;
	Node **items = arena_alloc(ally_arena, next * sizeof(Node *));
	if (list->length) memcpy(items, list->items, list->length * sizeof(Node *));
	list->items = items;
	list->capacity = next;
}

/* Append a node. */
void nodes_push (NodeList *list, Node *node) {
	nodes_reserve(list, list->length + 1);
	list->items[list->length++] = node;
}

/* Insert a node at the front. */
void nodes_unshift (NodeList *list, Node *node) {
	nodes_reserve(list, list->length + 1);
	if (list->length) memmove(list->items + 1, list->items, list->length * sizeof(Node *));
	list->items[0] = node;
	list->length++;
}

/* Node at index, or NULL when out of range. */
Node *nodes_get (NodeList *list, long index) {
	if (!list || index < 0 || (size_t)index >= list->length) return NULL;
	return list->items[index];
}

/* Replace the node at index. */
void nodes_set (NodeList *list, long index, Node *node) {
	if (!list || index < 0) return;
	size_t at = (size_t)index;
	if (at >= list->length) {
		nodes_reserve(list, at + 1);
		list->length = at + 1;
	}
	list->items[at] = node;
}

/* Empty text list. */
TextList *texts_new (void) {
	return arena_alloc(ally_arena, sizeof(TextList));
}

/* Append a text. */
void texts_push (TextList *list, Text *text) {
	if (list->length + 1 > list->capacity) {
		size_t next = list->capacity ? list->capacity * 2 : 8;
		Text **items = arena_alloc(ally_arena, next * sizeof(Text *));
		if (list->length) memcpy(items, list->items, list->length * sizeof(Text *));
		list->items = items;
		list->capacity = next;
	}
	list->items[list->length++] = text;
}

/* Concatenate every text in the list. */
Text *texts_join (TextList *list) {
	size_t total = 0;
	for (size_t i = 0; i < list->length; i++) {
		if (list->items[i]) total += list->items[i]->length;
	}
	uint16_t *units = arena_alloc(ally_arena, (total ? total : 1) * sizeof(uint16_t));
	size_t at = 0;
	for (size_t i = 0; i < list->length; i++) {
		Text *item = list->items[i];
		if (!item || !item->length) continue;
		if (item->units) memcpy(units + at, item->units, item->length * sizeof(uint16_t));
		else if (item->bytes) {
			for (size_t k = 0; k < item->length; k++) units[at + k] = item->bytes[k];
		}
		at += item->length;
	}
	Text *text = arena_alloc(ally_arena, sizeof(Text));
	text->units = units;
	text->length = total;
	return text;
}

/* ------------------------------------------------------------------ nodes */

/* Zeroed node. */
Node *node_new (void) {
	return arena_alloc(ally_arena, sizeof(Node));
}

/* Shallow copy of a node. */
Node *node_copy (Node *node) {
	Node *copy = node_new();
	*copy = *node;
	return copy;
}

/* Node, or a syntax error when it is missing. */
Node *node_req (Node *node) {
	if (!node) ally_fail();
	return node;
}

/* Child node list, or a syntax error. */
NodeList *nodes_req (Node *node) {
	if (!node || node->child_kind != CHILD_NODES || !node->child.nodes) ally_fail();
	return node->child.nodes;
}

/* Child text list, or a syntax error. */
TextList *strs_req (Node *node) {
	if (!node || node->child_kind != CHILD_STRS || !node->child.strs) ally_fail();
	return node->child.strs;
}

/* Child node at index. */
Node *node_at (Node *node, long index) {
	return nodes_get(nodes_req(node), index);
}

/* Node with token fields filled and the current source position. */
static Node *make_node (int64_t token, int64_t value, int64_t props) {
	Node *node = node_new();
	node->token = token;
	node->value = value;
	node->props = props;
	node->caret = state_index;
	node->line = state_line;
	node->column = state_column;
	return node;
}

/* Node with no child. */
Node *lexer_node_none (int64_t token, int64_t value, int64_t props) {
	return make_node(token, value, props);
}

/* Node whose child is a number. */
Node *lexer_node_num (int64_t token, int64_t value, int64_t props, double num) {
	Node *node = make_node(token, value, props);
	node->child_kind = CHILD_NUM;
	node->child.num = num;
	return node;
}

/* Node whose child is a string. */
Node *lexer_node_str (int64_t token, int64_t value, int64_t props, Text *str) {
	Node *node = make_node(token, value, props);
	node->child_kind = CHILD_STR;
	node->child.str = str;
	return node;
}

/* Node whose child is a node list. */
Node *lexer_node_nodes (int64_t token, int64_t value, int64_t props, NodeList *nodes) {
	Node *node = make_node(token, value, props);
	node->child_kind = CHILD_NODES;
	node->child.nodes = nodes;
	return node;
}

/* Node whose child is a text list. */
Node *lexer_node_strs (int64_t token, int64_t value, int64_t props, TextList *strs) {
	Node *node = make_node(token, value, props);
	node->child_kind = CHILD_STRS;
	node->child.strs = strs;
	return node;
}
