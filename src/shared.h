/* Shared types and declarations for the native Ally compiler. */
#ifndef SHARED_H
#define SHARED_H

#include <stddef.h>
#include <stdint.h>

/* Compile-time token hash matching lexer_hash / src/Lexer.js token_hash. */
#define TOKEN_STEP(v, c, i) \
	((int64_t)(c) \
	+ (int64_t)(int32_t)((uint32_t)(int32_t)(v) << 6) \
	+ (int64_t)(int32_t)((uint32_t)(int32_t)(v) << 16) \
	- (int64_t)(v) + (int64_t)(i))

#define TOKEN_H1(a) TOKEN_STEP(2166136261LL, a, 0)
#define TOKEN_H2(a, b) TOKEN_STEP(TOKEN_H1(a), b, 1)
#define TOKEN_H3(a, b, c) TOKEN_STEP(TOKEN_H2(a, b), c, 2)
#define TOKEN_H4(a, b, c, d) TOKEN_STEP(TOKEN_H3(a, b, c), d, 3)
#define TOKEN_H5(a, b, c, d, e) TOKEN_STEP(TOKEN_H4(a, b, c, d), e, 4)
#define TOKEN_H6(a, b, c, d, e, f) TOKEN_STEP(TOKEN_H5(a, b, c, d, e), f, 5)
#define TOKEN_H7(a, b, c, d, e, f, g) TOKEN_STEP(TOKEN_H6(a, b, c, d, e, f), g, 6)
#define TOKEN_H8(a, b, c, d, e, f, g, h) TOKEN_STEP(TOKEN_H7(a, b, c, d, e, f, g), h, 7)
#define TOKEN_H9(a, b, c, d, e, f, g, h, i) TOKEN_STEP(TOKEN_H8(a, b, c, d, e, f, g, h), i, 8)
#define TOKEN_H10(a, b, c, d, e, f, g, h, i, j) TOKEN_STEP(TOKEN_H9(a, b, c, d, e, f, g, h, i), j, 9)

/* Token nodes */
#define token_typings (0LL)
#define token_literal (1LL)
#define token_keyword (2LL)
#define token_operator (3LL)
#define token_statement (4LL)
#define token_identifier (5LL)
#define token_enviroment (6LL)
#define token_builtin (7LL)
#define token_method (8LL)
#define token_expression (40LL)
#define token_parameters (41LL)
#define token_membership (91LL)
#define token_subroutine (123LL)

/* Token types */
#define token_decimal TOKEN_H3('d','e','c')
#define token_float TOKEN_H3('f','l','t')
#define token_integer TOKEN_H3('i','n','t')
#define token_number token_decimal
#define token_nil TOKEN_H3('n','i','l')
#define token_string TOKEN_H3('s','t','r')
#define token_regex TOKEN_H5('r','e','g','e','x')
#define token_rex TOKEN_H3('r','e','x')
#define token_object TOKEN_H3('o','b','j')
#define token_definite TOKEN_H3('d','e','f')
#define token_function TOKEN_H3('f','u','n')
#define token_variable TOKEN_H3('v','a','r')

/* Token literals */
#define token_null TOKEN_H4('n','u','l','l')
#define token_true TOKEN_H4('t','r','u','e')
#define token_false TOKEN_H5('f','a','l','s','e')

/* Token keywords */
#define token_do TOKEN_H2('d','o')
#define token_if TOKEN_H2('i','f')
#define token_for TOKEN_H3('f','o','r')
#define token_for_in (-TOKEN_H2('i','n'))
#define token_for_of (-TOKEN_H2('o','f'))
#define token_try TOKEN_H3('t','r','y')
#define token_else TOKEN_H4('e','l','s','e')
#define token_case TOKEN_H4('c','a','s','e')
#define token_catch TOKEN_H5('c','a','t','c','h')
#define token_while TOKEN_H5('w','h','i','l','e')
#define token_switch TOKEN_H6('s','w','i','t','c','h')
#define token_extends TOKEN_H7('e','x','t','e','n','d','s')
#define token_finally TOKEN_H7('f','i','n','a','l','l','y')
#define token_throw TOKEN_H5('t','h','r','o','w')
#define token_break TOKEN_H5('b','r','e','a','k')
#define token_return TOKEN_H6('r','e','t','u','r','n')
#define token_continue TOKEN_H8('c','o','n','t','i','n','u','e')
#define token_import TOKEN_H6('i','m','p','o','r','t')
#define token_export TOKEN_H6('e','x','p','o','r','t')
#define token_from TOKEN_H4('f','r','o','m')
#define token_async TOKEN_H5('a','s','y','n','c')
#define token_asm TOKEN_H3('a','s','m')

/* Token keyword operators */
#define token_as TOKEN_H2('a','s')
#define token_in TOKEN_H2('i','n')
#define token_of TOKEN_H2('o','f')
#define token_is TOKEN_H2('i','s')
#define token_or TOKEN_H2('o','r')
#define token_not TOKEN_H3('n','o','t')
#define token_and TOKEN_H3('a','n','d')
#define token_void TOKEN_H4('v','o','i','d')
#define token_yield TOKEN_H5('y','i','e','l','d')
#define token_await TOKEN_H5('a','w','a','i','t')
#define token_keyof TOKEN_H5('k','e','y','o','f')
#define token_typeof TOKEN_H6('t','y','p','e','o','f')
#define token_sizeof TOKEN_H6('s','i','z','e','o','f')
#define token_instanceof TOKEN_H10('i','n','s','t','a','n','c','e','o','f')

/* Token symbol operators */
#define token_terminate TOKEN_H1(';')
#define token_separator TOKEN_H1(',')
#define token_direction TOKEN_H2('=','>')
#define token_initialize TOKEN_H1(':')
#define token_assignment TOKEN_H1('=')
#define token_assignment_addition TOKEN_H2('+','=')
#define token_assignment_subtract TOKEN_H2('-','=')
#define token_assignment_division TOKEN_H2('/','=')
#define token_assignment_modulous TOKEN_H2('%','=')
#define token_assignment_bitwise_or TOKEN_H2('|','=')
#define token_assignment_bitwise_xor TOKEN_H2('^','=')
#define token_assignment_bitwise_and TOKEN_H2('&','=')
#define token_assignment_multiply TOKEN_H2('*','=')
#define token_assignment_exponent TOKEN_H3('*','*','=')
#define token_assignment_shift_arithmetic_left TOKEN_H3('<','<','=')
#define token_assignment_shift_arithmetic_right TOKEN_H3('>','>','=')
#define token_assignment_shift_logical_left TOKEN_H4('<','<','<','=')
#define token_assignment_shift_logical_right TOKEN_H4('>','>','>','=')
#define token_assignment_optional TOKEN_H2('?','=')
#define token_assignment_logical_and TOKEN_H3('&','&','=')
#define token_assignment_logical_or TOKEN_H3('|','|','=')
#define token_assignment_logical_null TOKEN_H3('?','?','=')
#define token_assignment_membership (-91LL)
#define token_assignment_properties (-TOKEN_H1('.'))
#define token_assignment_properties_optional (-TOKEN_H2('?','.'))
#define token_less_than TOKEN_H1('<')
#define token_greater_than TOKEN_H1('>')
#define token_equal_less_than TOKEN_H2('<','=')
#define token_equal_greater_than TOKEN_H2('>','=')
#define token_logical_if TOKEN_H1('?')
#define token_logical_or TOKEN_H2('|','|')
#define token_logical_and TOKEN_H2('&','&')
#define token_logical_null TOKEN_H2('?','?')
#define token_bitwise_or TOKEN_H1('|')
#define token_bitwise_xor TOKEN_H1('^')
#define token_bitwise_and TOKEN_H1('&')
#define token_compare TOKEN_H2('=','=')
#define token_uncompare TOKEN_H2('!','=')
#define token_deep_compare TOKEN_H3('=','=','=')
#define token_deep_uncompare TOKEN_H3('!','=','=')
#define token_shift_arithmetic_left TOKEN_H2('<','<')
#define token_shift_arithmetic_right TOKEN_H2('>','>')
#define token_shift_logical_left TOKEN_H3('<','<','<')
#define token_shift_logical_right TOKEN_H3('>','>','>')
#define token_addition TOKEN_H1('+')
#define token_subtract TOKEN_H1('-')
#define token_modulous TOKEN_H1('%')
#define token_division TOKEN_H1('/')
#define token_multiply TOKEN_H1('*')
#define token_exponent TOKEN_H2('*','*')
#define token_logical_not TOKEN_H1('!')
#define token_bitwise_not TOKEN_H1('~')
#define token_increment TOKEN_H2('+','+')
#define token_decrement TOKEN_H2('-','-')
#define token_properties TOKEN_H1('.')
#define token_properties_optional TOKEN_H2('?','.')
#define token_membership_optional TOKEN_H3('?','[',']')
#define token_call_optional TOKEN_H3('?','(',')')
#define token_generate TOKEN_H2('.','.')
#define token_iterable TOKEN_H3('.','.','.')
/* Allocations for the whole compile (KTD7), in chunks of `chunk` bytes. Nothing is freed until the
 * process exits. base, used and capacity describe the current chunk. */
typedef struct Arena {
	unsigned char *base;
	size_t used;
	size_t capacity;
	size_t chunk;
} Arena;

/* First arena chunk. */
void arena_init (Arena *arena, size_t capacity);
/* A full chunk is left in place, since earlier allocations still point into it, and a new zeroed
 * chunk takes over. Allocations are zeroed because callers rely on calloc'd memory. */
void *arena_alloc (Arena *arena, size_t bytes);

/* Process-wide arena (set by ally_init). */
extern Arena *ally_arena;
/* Bind the process arena. */
void ally_init (Arena *arena);

/* Error exits: ally_error prints an explicit message (e.g. "ally: undefined variable");
 * ally_fail prints "ally: syntax error in <file>"; ally_fatal prints an internal error.
 * After the source is opened, both prefix file:line:column stored on the node or lexer.
 * ally_error / ally_fail use the lexer cursor, or the position set by ally_locate;
 * *_at uses the given 1-based line and column. */
extern const char *ally_source_name;
/* Pin the next error to a source position instead of the lexer cursor. */
void ally_locate (long line, long column);
/* Restore the cursor after a failed lookahead. */
void lexer_restore_index (long index);
/* Restore a cursor saved with its line, column, and line start. */
void lexer_restore_at (long index, long line, long column, long line_start);
long lexer_line_start (void);
/* User-facing error at the current error position. */
void ally_error (const char *message);
/* User-facing error at a source position. */
void ally_error_at (const char *message, long line, long column);
/* Syntax error at the current error position. */
void ally_fail (void);
/* Syntax error at a source position. */
void ally_fail_at (long line, long column);
/* Internal error: print the message and exit. */
void ally_fatal (const char *message);

/* Source text as UTF-16 code units (KTD4). ASCII source may keep the original bytes and leave units NULL. */
typedef struct Text {
	uint16_t *units;
	size_t length;
	unsigned char *bytes;
} Text;

/* Decode UTF-8 into UTF-16. Invalid sequences become U+FFFD. */
Text text_from_utf8 (Arena *arena, const unsigned char *bytes, size_t count);
/* Drop leading and trailing whitespace. */
Text text_trim (Text text);
/* Encode UTF-16 as UTF-8, combining a surrogate pair into one scalar. An unpaired surrogate is written as its own 3-byte sequence. */
size_t text_to_utf8 (Arena *arena, Text text, unsigned char **out);
/* Copy UTF-16 units into the arena. */
Text *text_make (const uint16_t *units, size_t length);
/* Same units share one Text for the rest of the compile. */
Text *text_intern (const uint16_t *units, size_t length);
/* Same ASCII bytes share one Text, widening only on the first sighting. */
Text *text_intern_ascii (const unsigned char *bytes, size_t length);
/* ASCII C string as Text. */
Text *text_ascii (const char *s);
/* Concatenate two texts. */
Text *text_concat (Text *a, Text *b);
/* Whether text equals an ASCII C string. */
int text_eq (Text *s, const char *ascii);
/* Whether two texts have the same units. */
int text_equal (Text *a, Text *b);
/* Shortest round-trip decimal formatting matching JavaScript Number::toString(10). */
Text *num_text (double d);
/* A plain decimal literal as DEC64. Digits are kept exactly and rounded once, half away from zero. */
int lexer_exact_number (long start, long end, int64_t *coef, int64_t *exponent);
/* Whether the number spelled from start to end is an integer that fits an i64, stored to *value. */
int lexer_integer_number (long start, long end, int64_t *value);
/* Pack a non-negative coefficient and exponent into DEC64 with one rounding, half away from zero. */
int dec_literal_pack (__int128 c, int64_t e, int64_t *coef, int64_t *exponent);
/* Pack the shortest round-trip digits of a double, times 10^scale, like dec_literal_pack. */
int dec_double_pack (double d, int64_t scale, int64_t *coef, int64_t *exponent);
/* Compile-time DEC64 helpers in src/compile-decimal.c. Each call uses the same runtime the generated program links. */
/* Pack a coefficient and exponent as the DEC64 word any_to_dec would store. */
int64_t dec_fold_word (int64_t coef, int64_t exp);
/* Rewrite a finite word so a whole number sits at exponent 0 when that fits. */
int64_t dec_fold_norm (int64_t word);
/* Fold +, -, *, /, % through the runtime operators. Unknown ops become nan. */
int64_t dec_fold_bin (int64_t op, int64_t a, int64_t b);
/* Fold a comparison. Ops 10..15 are <, <=, >, >=, ==, !=. */
int dec_fold_cmp (int64_t op, int64_t a, int64_t b);
/* Unpack a finite word into coefficient and exponent. Returns 0 for nan. */
int dec_fold_coef (int64_t word, int64_t *coef, int64_t *exp);
/* JavaScript ToInt32. */
int32_t to_int32 (double d);

/* Compile-time regex pattern helper. Returns 1 and a malloc'd bytecode, or 0 and an error string.
 * Does not throw and does not allocate on the Ally GC heap. */
int rex_compile (const uint16_t *pattern, size_t pattern_len, const uint16_t *flags, size_t flags_len, int64_t **code, size_t *code_len, int64_t *ncaptures, int64_t *nquant, int64_t *flag_bits, const char **error);
/* Rewrite compiled bytecode and return the analysis metadata the interpreter uses. Lives in runtime.c. */
int64_t *rex_prepare (int64_t **code_io, size_t *len_io, int64_t ncap, int64_t nquant, int64_t flags, size_t *meta_len);

/* AST nodes and typed lists. */
typedef struct Node Node;
typedef struct NodeList NodeList;
typedef struct TextList TextList;

struct NodeList {
	Node **items;
	size_t length;
	size_t capacity;
};

struct TextList {
	Text **items;
	size_t length;
	size_t capacity;
};

typedef enum {
	CHILD_NONE = 0,
	CHILD_NUM,
	CHILD_STR,
	CHILD_NODES,
	CHILD_STRS
} ChildKind;

/* Nonzero sentinel for declared identifiers in Node.types, distinct from all token hashes. */
#define TYPE_DECLARED (1LL)

struct Node {
	int64_t token;
	int64_t value;
	int64_t props;
	ChildKind child_kind;
	uint16_t subtree_flags; /* syntax present in this subtree, collected by dead_analyze */
	unsigned char literal_exact; /* 1: rounded once to DEC64, literal_coef * 10^props; 2: too large (nan) */
	unsigned char literal_integer; /* 1: a number spelled as an integer that fits in literal_int */
	union {
		double num;
		Text *str;
		NodeList *nodes;
		TextList *strs;
	} child;
	int64_t types;
	int64_t declared;
	int64_t index;
	Node *frame;
	Node *target;
	Node *scope;
	int64_t state;
	int64_t stack;
	int64_t count;
	int64_t literal_coef;
	int64_t literal_int;
	int caret;
	int line;
	int column;
	int heap_frame; /* a constructor frame allocated directly on the heap */
	Node *superclass;
	Node *module;
	int64_t frame_name; /* n when this scope's frame is the C stack array fn with no header, else 0 */
	int64_t frame_keys; /* for such a frame, where its keys start within its slots */
	int64_t extra_cap; /* properties the compiler sees being added after this object is built */
	int static_id; /* index in the compiler's static site table */
	int scalar_id; /* index in the compiler's scalar site table */
	long module_index;
	unsigned char global;
	unsigned char self;
	unsigned char first_load;
	unsigned char statik; /* 1: this regex or object literal is a static object */
	unsigned char scalar; /* 1: this object literal is replaced by scalar field slots */
	unsigned char constant; /* binding cannot be reassigned: import, fun declaration, or class */
	unsigned char frozen; /* import object: properties cannot be written */
	int jump_depth; /* 1 for break or continue, 2 for break.break, and so on */
	unsigned char has_continue; /* a continue targets this loop */
	unsigned char has_break; /* a break targets this loop or switch */
};

/* Lists */
/* Empty node list. */
NodeList *nodes_new (void);
/* Append a node. */
void nodes_push (NodeList *list, Node *node);
/* Insert a node at the front. */
void nodes_unshift (NodeList *list, Node *node);
/* Node at index, or NULL when out of range. */
Node *nodes_get (NodeList *list, long index);
/* Replace the node at index. */
void nodes_set (NodeList *list, long index, Node *node);

/* Empty text list. */
TextList *texts_new (void);
/* Append a text. */
void texts_push (TextList *list, Text *text);
/* Concatenate every text in the list. */
Text *texts_join (TextList *list);

/* Nodes */
/* Zeroed node. */
Node *node_new (void);
/* Shallow copy of a node. */
Node *node_copy (Node *node);
/* Node, or a syntax error when it is missing. */
Node *node_req (Node *node);
/* Child node list, or a syntax error. */
NodeList *nodes_req (Node *node);
/* Child text list, or a syntax error. */
TextList *strs_req (Node *node);
/* Child node at index. */
Node *node_at (Node *node, long index);

/* Node constructors for each child kind. */
/* Node with no child. */
Node *lexer_node_none (int64_t token, int64_t value, int64_t props);
/* Node whose child is a number. */
Node *lexer_node_num (int64_t token, int64_t value, int64_t props, double num);
/* Node whose child is a string. */
Node *lexer_node_str (int64_t token, int64_t value, int64_t props, Text *str);
/* Node whose child is a node list. */
Node *lexer_node_nodes (int64_t token, int64_t value, int64_t props, NodeList *nodes);
/* Node whose child is a text list. */
Node *lexer_node_strs (int64_t token, int64_t value, int64_t props, TextList *strs);

/* Lexer state, shared with the parser and compiler. */
extern Text state_value;
extern Node *state_child;
extern long state_token;
extern long state_index;
extern long state_line;
extern long state_column;
extern double state_caret;
extern int64_t state_count;
extern Text *state_path;
extern TextList *state_files;
extern int state_url_depth;

/* Loader for imports: maps (spec, fromPath) to the resolved path and source.
 * URL modules intern the canonical final URL as path, never a temp fetch file. */
typedef struct Loaded {
	Text *path;
	Text *source;
} Loaded;
extern Loaded (*state_loader) (Text *spec, Text *from);

/* Type helper methods, i.e str.charCodeAt(s, i): the runtime C function for a type keyword and
 * method name, or NULL when the type has no such method. */
const char *type_method (int64_t type, Text *name);
/* Runtime C function for a type keyword and property name, or NULL when the type has no such property. */
const char *type_property (int64_t type, Text *name);
/* Source spelling of a type keyword, such as dec or str. */
const char *type_name (int64_t type);

/* Pipeline entry points. */
/* Parse the file, verify scopes, then check constant bindings. */
Node *parse_program (int64_t value, Node *child);
/* Walk the parsed program and emit C source. */
Text *compile_program (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
/* After compile_program: part `part` of the same program as `parts` C files built separately. */
Text *compile_part (size_t part, size_t parts);

/* Lexer functions. */
/* Move the cursor to an absolute index and keep line and column in step. */
long lexer_jump (long value);
/* Advance one unit. */
long lexer_move (long value);
/* Step back one unit. */
long lexer_back (long value);
/* Read the unit at value into state_token. Once a read passes the end, state_token stays 0. */
long lexer_code (long value);
/* Look ahead value units and store the result in state_token. */
long lexer_char (long value);
/* Last unit stored by lexer_char or lexer_code. */
long lexer_scan (void);
/* Unit at the cursor plus value, without moving. */
long lexer_look (long value);
/* Hash step, with ToInt32 for the << operands. */
double lexer_hash (double value, double index);
/* Source slice from value to index, swapping the ends if needed. */
Text *lexer_subs (long value, long index);
/* Decimal digit. */
long lexer_numb (long value);
/* Identifier unit: letter, underscore, or a unit above 127. */
long lexer_word (long value);
/* Operator punctuation. */
long lexer_sign (long value);
/* Node pushed back by the parser, or NULL. */
Node *lexer_next_get (void);
/* Push a node back for the next parse_peek. */
Node *lexer_next_set (Node *value);
/* Start lexing a source text. */
void lexer_open (Text *value);
/* Skip units at or below space. Returns 10 when a newline was skipped. */
long lexer_whitespace (long value);
/* Skip a line comment or a block comment. */
long lexer_comment (long value);
/* Number literal: decimal, hex, binary, or octal. */
double lexer_number (double value);
/* Octal digits. */
double lexer_octal (double value);
/* Binary digits after 0b. */
double lexer_binary (double value, double index);
/* Decimal digits, optional fraction, separators, and exponent. */
double lexer_decimal (double value, double index);
/* Hex digits after # or 0x. */
double lexer_hexadecimal (double value);
/* Scan `#/pattern/flags`. The cursor is on `#` and the next unit is `/`. */
Text *lexer_regex (Text **flags);
/* String or template body, collecting pieces and escape rewrites. */
double lexer_template (long value, long index, TextList *props);
/* Whether value can start an identifier, including a `\u` escape. */
long lexer_ident_start (long value);
/* Decoded text of the identifier just scanned. */
Text *lexer_ident_text (void);
/* Hash an identifier or keyword as it is scanned. */
double lexer_identity (double value, long index, double props);
/* Hash an operator, stopping at the longest token the table knows. */
double lexer_operator (double value, long index, double props);
/* Exact DEC64 fields and the integer value of the number just scanned, when the spelling allows. */
void lexer_number_info (long start, long end, int64_t *coef, int64_t *exponent, int64_t *integer, int *exact, int *whole);
/* Fields recorded by the last lexer_number call. */
void lexer_number_cached (int64_t *coef, int64_t *exponent, int64_t *integer, int *exact, int *whole);

/* Token classification functions. */
/* Binding strength of a token. */
double token_priority (int64_t value);
/* Right associative operators: a = b = c is a = (b = c). */
int token_rightward (int64_t value);
/* Classify a hashed name as a type, literal, keyword, operator, or identifier. */
int64_t token_identity (int64_t value);
/* Map is, or, not, and and onto the operator they stand for. */
int64_t token_identify (int64_t value);
/* Whether value is . or ?. */
int64_t token_property (int64_t value);
/* Operator arity: 0 prefix, 1 postfix, 2 infix. */
int64_t token_argument (int64_t value);
/* Whether value is an assignment operator. */
int token_assignee (int64_t value);

#endif /* SHARED_H */
