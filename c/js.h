/* JavaScript-shaped values and the lexer/parser state shared by lexer.c, parser.c, and compiler.c.
 * The JavaScript sources in src/ use dynamic objects. This header models the parts they use:
 * undefined, null, booleans, numbers (doubles), UTF-16 strings, nodes, and arrays (KTD5).
 * Node fields are fixed names, since the final output does not depend on property order. */
#ifndef ALLY_JS_H
#define ALLY_JS_H

#include <math.h>
#include <stddef.h>
#include <stdint.h>

#include "ally.h"
#include "tokens.h"

typedef enum {
	K_UNDEF = 0, /* zeroed arena memory is undefined, so unset fields read as undefined */
	K_NULL,
	K_BOOL,
	K_NUM,
	K_STR,
	K_NODE,
	K_ARR
} Kind;

typedef struct Value Value;
typedef struct Node Node;
typedef struct Arr Arr;

struct Value {
	Kind kind;
	union {
		int b;
		double n;
		Text *s;
		Node *o;
		Arr *a;
	} as;
};

struct Arr {
	Value *items;
	size_t length;
	size_t capacity;
};

/* Every field the JavaScript parser and compiler set on a node. Fields not set stay undefined. */
struct Node {
	Value token, value, props, child, caret, types, index, count, state, stack;
	Value frame, scope, declared, superclass, global, target, self, module, module_index, first_load;
};

static inline Value V_undef (void) { Value v = {K_UNDEF, {0}}; return v; }
static inline Value V_null (void) { Value v = {K_NULL, {0}}; return v; }
static inline Value V_bool (int b) { Value v = {K_BOOL, {0}}; v.as.b = b != 0; return v; }
static inline Value V_num (double n) { Value v = {K_NUM, {0}}; v.as.n = n; return v; }
static inline Value V_str (Text *s) { Value v = {K_STR, {0}}; v.as.s = s; return v; }
static inline Value V_node (Node *o) { Value v = {K_NODE, {0}}; v.as.o = o; return v; }
static inline Value V_arr (Arr *a) { Value v = {K_ARR, {0}}; v.as.a = a; return v; }

/* Shorthands for a token constant as a Value. */
#define NUM(x) V_num((double)(x))

/* JavaScript loose equality against a number, as used by `==` with token constants. */
int veq_num (Value v, double n);
/* JavaScript truthiness. */
int truthy (Value v);
/* Numeric value for switch and arithmetic. Non-numbers map to NaN, which no case matches. */
double dbl (Value v);
/* JavaScript equality: == (loose) and === (strict) */
int leq (Value a, Value b);
int same (Value a, Value b);
/* switch key: an integer for numbers that are whole, LLONG_MIN for everything else (no case matches) */
long long js_key (Value v);
/* property read through ?. : undefined when the base is not a node */
Value js_field (Value v, size_t offset);
#define FIELD(v, name) js_field((v), offsetof(Node, name))
/* property read that throws when the base is not a node, like a JavaScript `.` access */
#define NFIELD(v, name) (node_of(v)->name)
/* v[index] for arrays and strings; throws for undefined and null */
Value js_index (Value v, double index);
/* v.length for arrays and strings; throws for undefined and null, undefined for other values */
Value js_length (Value v);
/* ToString and ToNumber, and the + operator */
Text *to_str (Value v);
double to_num (Value v);
Value js_add (Value a, Value b);
/* String(number) */
Text *num_text (double d);
/* Converts to ToInt32, as the JavaScript << operator does. */
int32_t to_int32 (double d);

/* Field access that throws like JavaScript for null and undefined bases. */
Node *node_of (Value v);
Arr *arr_of (Value v);
/* Optional chaining base: NULL for undefined and null, otherwise the node. */
Node *node_opt (Value v);

/* Arrays */
Arr *arr_new (void);
void arr_push (Arr *arr, Value value);
Value arr_get (Arr *arr, double index);
void arr_set (Arr *arr, double index, Value value);
void arr_unshift (Arr *arr, Value value);

/* Strings */
Text *text_make (const uint16_t *units, size_t length);
Text *text_ascii (const char *s);
Text *text_concat (Text *a, Text *b);
int text_eq (Text *s, const char *ascii);
int text_equal (Text *a, Text *b);

/* Nodes */
Node *node_new (void);
Node *node_copy (Node *node);
Value lexer_node (Value token, Value value, Value props, Value child);

/* Process-wide arena (set by js_init). */
void js_init (Arena *arena);
extern Arena *js_arena;

/* A SyntaxError from the JavaScript (parse_report): prints the message on its own line and exits 1. */
void js_throw (const char *message);
/* Any other JavaScript error (TypeError, ReferenceError, failed read): prints ally: syntax error in <file> and exits 1. */
void js_fail (void);
/* The program file as given on the command line, used by js_fail. */
extern const char *ally_source_name;

/* Lexer state, shared with the parser (src/Lexer.js state_*). */
extern Text state_value;
extern Value state_child;
extern double state_token;
extern long state_index;
extern double state_caret;
extern double state_count;
extern Text *state_path;
extern Arr *state_files;

/* Loader for imports: maps (spec, fromPath) to the resolved path and source. */
typedef struct Loaded {
	Text *path;
	Text *source;
} Loaded;
extern Loaded (*state_loader) (Text *spec, Text *from);

/* Parses the whole program and returns the top-level node (src/Parser.js parse_program). */
Value parse_program (double value, Value child);

/* Compiles the parsed program to C text (src/Compiler.js compile_program). */
Text *compile_program (Value value, Value child, Value frame, Value stack, Value index);

/* Lexer functions (src/Lexer.js), double-valued like their JavaScript counterparts. */
double lexer_jump (double value);
double lexer_move (double value);
double lexer_back (double value);
double lexer_code (double value);
double lexer_char (double value);
double lexer_scan (void);
double lexer_look (double value);
double lexer_hash (double value, double index);
Text *lexer_subs (double value, double index);
double lexer_numb (double value);
double lexer_word (double value);
double lexer_sign (double value);
Value lexer_next_get (void);
Value lexer_next_set (Value value);
void lexer_open (Text *value);
double lexer_whitespace (double value);
double lexer_comment (double value);
double lexer_number (double value);
double lexer_octal (double value);
double lexer_binary (double value, double index);
double lexer_decimal (double value, double index);
double lexer_hexadecimal (double value);
double lexer_template (double value, double index, Arr *props);
double lexer_identity (double value, double index, double props);
double lexer_operator (double value, double index, double props);

/* Token functions (src/Lexer.js). */
double token_priority (double value);
int token_rightward (double value);
double token_identity (double value);
double token_identify (double value);
double token_property (double value);
double token_argument (double value);
int token_assignee (Value value);

#endif
