/* Arena, UTF-16 text, AST node, and list helpers. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ally.h"

Arena *ally_arena = NULL;
const char *ally_source_name = "";

void ally_init (Arena *arena) {
	ally_arena = arena;
}

void ally_fatal (const char *message) {
	fprintf(stderr, "%s\n", message);
	exit(1);
}

void ally_error (const char *message) {
	fprintf(stderr, "%s\n", message);
	exit(1);
}

void ally_fail (void) {
	fprintf(stderr, "ally: syntax error in %s\n", ally_source_name);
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

/* ------------------------------------------------------------------ UTF-8 / UTF-16 text */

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

static int is_space (uint16_t unit) {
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
	while (start < end && is_space(text.units[start])) start++;
	while (end > start && is_space(text.units[end - 1])) end--;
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

Text *text_make (const uint16_t *units, size_t length) {
	Text *text = arena_alloc(ally_arena, sizeof(Text));
	uint16_t *copy = arena_alloc(ally_arena, (length ? length : 1) * sizeof(uint16_t));
	if (length) memcpy(copy, units, length * sizeof(uint16_t));
	text->units = copy;
	text->length = length;
	return text;
}

Text *text_ascii (const char *s) {
	size_t length = strlen(s);
	uint16_t *units = arena_alloc(ally_arena, (length ? length : 1) * sizeof(uint16_t));
	for (size_t i = 0; i < length; i++) units[i] = (unsigned char)s[i];
	Text *text = arena_alloc(ally_arena, sizeof(Text));
	text->units = units;
	text->length = length;
	return text;
}

Text *text_concat (Text *a, Text *b) {
	size_t length = a->length + b->length;
	uint16_t *units = arena_alloc(ally_arena, (length ? length : 1) * sizeof(uint16_t));
	if (a->length) memcpy(units, a->units, a->length * sizeof(uint16_t));
	if (b->length) memcpy(units + a->length, b->units, b->length * sizeof(uint16_t));
	Text *text = arena_alloc(ally_arena, sizeof(Text));
	text->units = units;
	text->length = length;
	return text;
}

int text_eq (Text *s, const char *ascii) {
	size_t length = strlen(ascii);
	if (s->length != length) return 0;
	for (size_t i = 0; i < length; i++) {
		if (s->units[i] != (unsigned char)ascii[i]) return 0;
	}
	return 1;
}

int text_equal (Text *a, Text *b) {
	if (a->length != b->length) return 0;
	if (!a->length) return 1;
	return memcmp(a->units, b->units, a->length * sizeof(uint16_t)) == 0;
}

int32_t to_int32 (double d) {
	if (!isfinite(d)) return 0;
	d = trunc(d);
	d = fmod(d, 4294967296.0);
	if (d < 0) d += 4294967296.0;
	return (int32_t)(uint32_t)d;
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

NodeList *nodes_new (void) {
	return arena_alloc(ally_arena, sizeof(NodeList));
}

static void nodes_reserve (NodeList *list, size_t need) {
	if (need <= list->capacity) return;
	size_t next = list->capacity ? list->capacity * 2 : 8;
	while (next < need) next *= 2;
	Node **items = arena_alloc(ally_arena, next * sizeof(Node *));
	if (list->length) memcpy(items, list->items, list->length * sizeof(Node *));
	list->items = items;
	list->capacity = next;
}

void nodes_push (NodeList *list, Node *node) {
	nodes_reserve(list, list->length + 1);
	list->items[list->length++] = node;
}

void nodes_unshift (NodeList *list, Node *node) {
	nodes_reserve(list, list->length + 1);
	if (list->length) memmove(list->items + 1, list->items, list->length * sizeof(Node *));
	list->items[0] = node;
	list->length++;
}

Node *nodes_get (NodeList *list, long index) {
	if (!list || index < 0 || (size_t)index >= list->length) return NULL;
	return list->items[index];
}

void nodes_set (NodeList *list, long index, Node *node) {
	if (!list || index < 0) return;
	size_t at = (size_t)index;
	if (at >= list->length) {
		nodes_reserve(list, at + 1);
		list->length = at + 1;
	}
	list->items[at] = node;
}

TextList *texts_new (void) {
	return arena_alloc(ally_arena, sizeof(TextList));
}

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

Text *texts_join (TextList *list) {
	size_t total = 0;
	for (size_t i = 0; i < list->length; i++) {
		if (list->items[i]) total += list->items[i]->length;
	}
	uint16_t *units = arena_alloc(ally_arena, (total ? total : 1) * sizeof(uint16_t));
	size_t at = 0;
	for (size_t i = 0; i < list->length; i++) {
		if (list->items[i] && list->items[i]->length) {
			memcpy(units + at, list->items[i]->units, list->items[i]->length * sizeof(uint16_t));
			at += list->items[i]->length;
		}
	}
	Text *text = arena_alloc(ally_arena, sizeof(Text));
	text->units = units;
	text->length = total;
	return text;
}

/* ------------------------------------------------------------------ nodes */

Node *node_new (void) {
	return arena_alloc(ally_arena, sizeof(Node));
}

Node *node_copy (Node *node) {
	Node *copy = node_new();
	*copy = *node;
	return copy;
}

Node *node_req (Node *node) {
	if (!node) ally_fail();
	return node;
}

NodeList *nodes_req (Node *node) {
	if (!node || node->child_kind != CHILD_NODES || !node->child.nodes) ally_fail();
	return node->child.nodes;
}

TextList *strs_req (Node *node) {
	if (!node || node->child_kind != CHILD_STRS || !node->child.strs) ally_fail();
	return node->child.strs;
}

Node *node_at (Node *node, long index) {
	return nodes_get(nodes_req(node), index);
}

static Node *make_node (int64_t token, int64_t value, int64_t props) {
	Node *node = node_new();
	node->token = token;
	node->value = value;
	node->props = props;
	node->caret = state_index;
	return node;
}

Node *lexer_node_none (int64_t token, int64_t value, int64_t props) {
	return make_node(token, value, props);
}

Node *lexer_node_num (int64_t token, int64_t value, int64_t props, double num) {
	Node *node = make_node(token, value, props);
	node->child_kind = CHILD_NUM;
	node->child.num = num;
	return node;
}

Node *lexer_node_str (int64_t token, int64_t value, int64_t props, Text *str) {
	Node *node = make_node(token, value, props);
	node->child_kind = CHILD_STR;
	node->child.str = str;
	return node;
}

Node *lexer_node_nodes (int64_t token, int64_t value, int64_t props, NodeList *nodes) {
	Node *node = make_node(token, value, props);
	node->child_kind = CHILD_NODES;
	node->child.nodes = nodes;
	return node;
}

Node *lexer_node_strs (int64_t token, int64_t value, int64_t props, TextList *strs) {
	Node *node = make_node(token, value, props);
	node->child_kind = CHILD_STRS;
	node->child.strs = strs;
	return node;
}
