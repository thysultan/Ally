/* Arena and UTF-16 text helpers. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ally.h"

void ally_fatal (const char *message) {
	fprintf(stderr, "%s\n", message);
	exit(1);
}

void arena_init (Arena *arena, size_t capacity) {
	arena->base = calloc(1, capacity);
	if (!arena->base) ally_fatal("ally: out of memory");
	arena->used = 0;
	arena->capacity = capacity;
}

void *arena_alloc (Arena *arena, size_t bytes) {
	size_t aligned = (bytes + 15) & ~(size_t)15;
	if (aligned > arena->capacity - arena->used) ally_fatal("ally: out of memory");
	void *pointer = arena->base + arena->used;
	arena->used += aligned;
	return pointer;
}

/* Reads one UTF-8 sequence starting at bytes[*at]. Returns the code point, or 0xFFFD when invalid. */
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

Text text_from_utf8 (Arena *arena, const unsigned char *bytes, size_t count) {
	/* at most one UTF-16 unit per byte, so this bound is exact enough */
	uint16_t *units = arena_alloc(arena, (count + 1) * sizeof(uint16_t));
	size_t length = 0;
	size_t at = 0;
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

/* JavaScript WhiteSpace and LineTerminator code units, as used by String.prototype.trim. */
static int js_space (uint16_t unit) {
	switch (unit) {
		case 9: case 10: case 11: case 12: case 13: case 32: case 0xA0: case 0x1680:
		case 0x2028: case 0x2029: case 0x202F: case 0x205F: case 0x3000: case 0xFEFF:
			return 1;
		default:
			return unit >= 0x2000 && unit <= 0x200A;
	}
}

Text text_trim (Text text) {
	size_t start = 0;
	size_t end = text.length;
	while (start < end && js_space(text.units[start])) start++;
	while (end > start && js_space(text.units[end - 1])) end--;
	Text trimmed = {text.units + start, end - start};
	return trimmed;
}

size_t text_to_utf8 (Arena *arena, Text text, unsigned char **out) {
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
