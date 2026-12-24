/* JavaScript-shaped helpers: truthiness, loose equality, ToInt32, arrays, strings, and nodes. */
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "js.h"

Arena *js_arena = NULL;

void js_init (Arena *arena) {
	js_arena = arena;
}

const char *ally_source_name = "";

void js_throw (const char *message) {
	fprintf(stderr, "%s\n", message);
	exit(1);
}

void js_fail (void) {
	fprintf(stderr, "ally: syntax error in %s\n", ally_source_name);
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
	if (v.kind != K_NODE) js_fail();
	return v.as.o;
}

Arr *arr_of (Value v) {
	if (v.kind != K_ARR) js_fail();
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

int leq (Value a, Value b) {
	if (a.kind == K_NUM) return veq_num(b, a.as.n);
	if (b.kind == K_NUM) return veq_num(a, b.as.n);
	if ((a.kind == K_UNDEF || a.kind == K_NULL) && (b.kind == K_UNDEF || b.kind == K_NULL)) return 1;
	if (a.kind != b.kind) return 0;
	switch (a.kind) {
		case K_BOOL: return a.as.b == b.as.b;
		case K_STR: return text_equal(a.as.s, b.as.s);
		case K_NODE: return a.as.o == b.as.o;
		case K_ARR: return a.as.a == b.as.a;
		default: return 0;
	}
}

int same (Value a, Value b) {
	if (a.kind != b.kind) return 0;
	switch (a.kind) {
		case K_UNDEF:
		case K_NULL: return 1;
		case K_BOOL: return a.as.b == b.as.b;
		case K_NUM: return a.as.n == b.as.n;
		case K_STR: return text_equal(a.as.s, b.as.s);
		case K_NODE: return a.as.o == b.as.o;
		case K_ARR: return a.as.a == b.as.a;
	}
	return 0;
}

long long js_key (Value v) {
	if (v.kind != K_NUM || isnan(v.as.n) || v.as.n != trunc(v.as.n)) return LLONG_MIN;
	return (long long)v.as.n;
}

Value js_field (Value v, size_t offset) {
	Node *n = node_opt(v);
	return n ? *(Value *)((char *)n + offset) : V_undef();
}

Value js_index (Value v, double index) {
	if (v.kind == K_UNDEF || v.kind == K_NULL) js_fail();
	if (v.kind == K_ARR) return arr_get(v.as.a, index);
	if (v.kind == K_STR) {
		if (index < 0 || index >= (double)v.as.s->length || index != trunc(index)) return V_undef();
		return V_str(text_make(v.as.s->units + (size_t)index, 1));
	}
	return V_undef();
}

Value js_length (Value v) {
	if (v.kind == K_UNDEF || v.kind == K_NULL) js_fail();
	if (v.kind == K_ARR) return V_num((double)v.as.a->length);
	if (v.kind == K_STR) return V_num((double)v.as.s->length);
	return V_undef();
}

/* JavaScript Number::toString(10), shortest round-trip digits */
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
	/* buffer is d.ddde[+-]xx: collect the digits and the exponent */
	char digits[32];
	size_t count = 0;
	char *at = buffer;
	for (; *at && *at != 'e'; at++) {
		if (*at >= '0' && *at <= '9') digits[count++] = *at;
	}
	int exponent = atoi(at + 1);
	while (count > 1 && digits[count - 1] == '0') count--;
	int n = exponent + 1; /* the decimal point sits after n digits */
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

static Text *array_join (Arr *arr) {
	Text *joined = text_make(NULL, 0);
	for (size_t i = 0; i < arr->length; i++) {
		if (i) joined = text_concat(joined, text_ascii(","));
		Value item = arr->items[i];
		if (item.kind != K_UNDEF && item.kind != K_NULL) joined = text_concat(joined, to_str(item));
	}
	return joined;
}

Text *to_str (Value v) {
	switch (v.kind) {
		case K_UNDEF: return text_ascii("undefined");
		case K_NULL: return text_ascii("null");
		case K_BOOL: return text_ascii(v.as.b ? "true" : "false");
		case K_NUM: return num_text(v.as.n);
		case K_STR: return v.as.s;
		case K_NODE: return text_ascii("[object Object]");
		case K_ARR: return array_join(v.as.a);
	}
	return text_ascii("");
}

static double text_to_number (Text *s) {
	size_t i = 0;
	size_t end = s->length;
	while (i < end && s->units[i] <= 32) i++;
	while (end > i && s->units[end - 1] <= 32) end--;
	if (i == end) return 0;
	char buffer[128];
	if (end - i >= sizeof buffer) return NAN;
	for (size_t j = i; j < end; j++) {
		if (s->units[j] > 127) return NAN;
		buffer[j - i] = (char)s->units[j];
	}
	buffer[end - i] = 0;
	char *stop = NULL;
	double parsed = strtod(buffer, &stop);
	return (stop && *stop == 0) ? parsed : NAN;
}

double to_num (Value v) {
	switch (v.kind) {
		case K_UNDEF: return NAN;
		case K_NULL: return 0;
		case K_BOOL: return v.as.b ? 1 : 0;
		case K_NUM: return v.as.n;
		case K_STR: return text_to_number(v.as.s);
		case K_NODE: return NAN;
		case K_ARR:
			if (v.as.a->length == 0) return 0;
			if (v.as.a->length == 1) return to_num(v.as.a->items[0]);
			return NAN;
	}
	return NAN;
}

Value js_add (Value a, Value b) {
	/* objects and arrays convert to strings first, so either side being a string makes the + a concatenation */
	int stringy = a.kind == K_STR || b.kind == K_STR || a.kind == K_NODE || b.kind == K_NODE || a.kind == K_ARR || b.kind == K_ARR;
	if (stringy) {
		return V_str(text_concat(to_str(a), to_str(b)));
	}
	return V_num(to_num(a) + to_num(b));
}
