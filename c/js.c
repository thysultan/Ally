/* JavaScript-shaped helpers: truthiness, loose equality, ToInt32, arrays, strings, and nodes. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "js.h"

Arena *js_arena = NULL;

void js_init (Arena *arena) {
	js_arena = arena;
}

void js_throw (const char *message) {
	fprintf(stderr, "%s\n", message);
	exit(1);
}

int veq_num (Value v, double n) {
	switch (v.kind) {
		case K_NUM:
			return v.as.n == n;
		case K_BOOL:
			return (v.as.b ? 1.0 : 0.0) == n;
		case K_STR: {
			/* ToNumber of a string: an empty or blank string is 0, otherwise a full numeric parse */
			size_t i = 0;
			size_t length = v.as.s->length;
			while (i < length && v.as.s->units[i] <= 32) i++;
			if (i == length) return n == 0;
			char buffer[64];
			if (length - i >= sizeof buffer) return 0;
			for (size_t j = i; j < length; j++) {
				if (v.as.s->units[j] > 127) return 0;
				buffer[j - i] = (char)v.as.s->units[j];
			}
			buffer[length - i] = 0;
			char *end = NULL;
			double parsed = strtod(buffer, &end);
			while (end && *end && *end <= 32) end++;
			if (!end || *end) return 0;
			return parsed == n;
		}
		case K_ARR:
			/* [] is "" which is 0, [x] is String(x) for a number x */
			if (v.as.a->length == 0) return n == 0;
			if (v.as.a->length == 1 && v.as.a->items[0].kind == K_NUM) return v.as.a->items[0].as.n == n;
			return 0;
		default:
			/* undefined, null, and objects never equal a number under ==, except null and undefined,
			 * which equal only each other */
			return 0;
	}
}

int truthy (Value v) {
	switch (v.kind) {
		case K_UNDEF:
		case K_NULL:
			return 0;
		case K_BOOL:
			return v.as.b;
		case K_NUM:
			return v.as.n != 0 && !isnan(v.as.n);
		case K_STR:
			return v.as.s->length > 0;
		default:
			return 1;
	}
}

double dbl (Value v) {
	return v.kind == K_NUM ? v.as.n : NAN;
}

int32_t to_int32 (double d) {
	if (!isfinite(d)) return 0;
	d = trunc(d);
	d = fmod(d, 4294967296.0);
	if (d < 0) d += 4294967296.0;
	return (int32_t)(uint32_t)d;
}

Node *node_of (Value v) {
	if (v.kind != K_NODE) js_throw("ally: TypeError: cannot read a property of a non-node");
	return v.as.o;
}

Arr *arr_of (Value v) {
	if (v.kind != K_ARR) js_throw("ally: TypeError: expected an array");
	return v.as.a;
}

Node *node_opt (Value v) {
	return v.kind == K_NODE ? v.as.o : NULL;
}

Arr *arr_new (void) {
	Arr *arr = arena_alloc(js_arena, sizeof(Arr));
	return arr;
}

static void arr_reserve (Arr *arr, size_t capacity) {
	if (capacity <= arr->capacity) return;
	size_t next = arr->capacity ? arr->capacity * 2 : 8;
	if (next < capacity) next = capacity;
	Value *items = arena_alloc(js_arena, next * sizeof(Value));
	if (arr->length) memcpy(items, arr->items, arr->length * sizeof(Value));
	arr->items = items;
	arr->capacity = next;
}

void arr_push (Arr *arr, Value value) {
	arr_reserve(arr, arr->length + 1);
	arr->items[arr->length++] = value;
}

void arr_unshift (Arr *arr, Value value) {
	arr_reserve(arr, arr->length + 1);
	memmove(arr->items + 1, arr->items, arr->length * sizeof(Value));
	arr->items[0] = value;
	arr->length++;
}

Value arr_get (Arr *arr, double index) {
	if (!(index >= 0) || index >= (double)arr->length || index != trunc(index)) return V_undef();
	return arr->items[(size_t)index];
}

/* JavaScript a[i] = v: writing past the end grows the array, leaving holes as undefined. */
void arr_set (Arr *arr, double index, Value value) {
	size_t at = (size_t)index;
	if (at >= arr->length) {
		arr_reserve(arr, at + 1);
		arr->length = at + 1;
	}
	arr->items[at] = value;
}

Text *text_make (const uint16_t *units, size_t length) {
	Text *text = arena_alloc(js_arena, sizeof(Text));
	uint16_t *copy = arena_alloc(js_arena, (length ? length : 1) * sizeof(uint16_t));
	if (length) memcpy(copy, units, length * sizeof(uint16_t));
	text->units = copy;
	text->length = length;
	return text;
}

Text *text_ascii (const char *s) {
	size_t length = strlen(s);
	uint16_t *units = arena_alloc(js_arena, (length ? length : 1) * sizeof(uint16_t));
	for (size_t i = 0; i < length; i++) units[i] = (unsigned char)s[i];
	Text *text = arena_alloc(js_arena, sizeof(Text));
	text->units = units;
	text->length = length;
	return text;
}

Text *text_concat (Text *a, Text *b) {
	size_t length = a->length + b->length;
	uint16_t *units = arena_alloc(js_arena, (length ? length : 1) * sizeof(uint16_t));
	if (a->length) memcpy(units, a->units, a->length * sizeof(uint16_t));
	if (b->length) memcpy(units + a->length, b->units, b->length * sizeof(uint16_t));
	Text *text = arena_alloc(js_arena, sizeof(Text));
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
	return a->length == 0 || memcmp(a->units, b->units, a->length * sizeof(uint16_t)) == 0;
}

Node *node_new (void) {
	return arena_alloc(js_arena, sizeof(Node));
}

Node *node_copy (Node *node) {
	Node *copy = node_new();
	memcpy(copy, node, sizeof(Node));
	return copy;
}

/* src/Lexer.js lexer_node: the node shape every parser path starts from. */
Value lexer_node (Value token, Value value, Value props, Value child) {
	Node *node = node_new();
	node->token = token;
	node->value = value;
	node->props = props;
	node->child = child;
	node->caret = V_num((double)state_index);
	node->types = V_num(0);
	node->index = V_num(0);
	node->count = V_num(0);
	node->state = V_num(0);
	node->stack = V_num(0);
	node->frame = V_null();
	node->scope = V_null();
	return V_node(node);
}
