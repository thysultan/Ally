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

void arena_init (Arena *arena, size_t capacity);
void *arena_alloc (Arena *arena, size_t bytes);

/* Process-wide arena (set by ally_init). */
extern Arena *ally_arena;
void ally_init (Arena *arena);

/* Error exits: ally_error prints an explicit message (e.g. "ally: undefined variable");
 * ally_fail prints "ally: syntax error in <file>"; ally_fatal prints an internal error.
 * After the source is opened, both prefix file:line:column stored on the node or lexer.
 * ally_error / ally_fail use the lexer cursor, or the position set by ally_locate;
 * *_at uses the given 1-based line and column. */
extern const char *ally_source_name;
void ally_locate (long line, long column);
void lexer_restore_index (long index);
void ally_error (const char *message);
void ally_error_at (const char *message, long line, long column);
void ally_fail (void);
void ally_fail_at (long line, long column);
void ally_fatal (const char *message);

/* Source text as UTF-16 code units (KTD4). */
typedef struct Text {
	uint16_t *units;
	size_t length;
} Text;

Text text_from_utf8 (Arena *arena, const unsigned char *bytes, size_t count);
Text text_trim (Text text);
size_t text_to_utf8 (Arena *arena, Text text, unsigned char **out);
Text *text_make (const uint16_t *units, size_t length);
Text *text_ascii (const char *s);
Text *text_concat (Text *a, Text *b);
int text_eq (Text *s, const char *ascii);
int text_equal (Text *a, Text *b);
Text *num_text (double d);
int lexer_exact_number (long start, long end, int64_t *coef, int64_t *exponent);
int lexer_integer_number (long start, long end, int64_t *value);
int dec_literal_pack (__int128 c, int64_t e, int64_t *coef, int64_t *exponent);
int dec_double_pack (double d, int64_t scale, int64_t *coef, int64_t *exponent);
int32_t to_int32 (double d);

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
	union {
		double num;
		Text *str;
		NodeList *nodes;
		TextList *strs;
	} child;
	long caret;
	long line;
	long column;
	int64_t literal_exact; /* 1: a decimal literal rounded once to DEC64, literal_coef * 10^props; 2: too large (nan) */
	int64_t literal_coef;
	int64_t literal_integer; /* 1: a number spelled as an integer that fits an i64, literal_int */
	int64_t literal_int;
	int64_t types;
	int64_t declared;
	int64_t index;
	int64_t count;
	int64_t state;
	int64_t stack;
	int64_t frame_name; /* n when this scope's frame is the C stack array fn with no header, else 0 */
	int64_t frame_keys; /* for such a frame, where its keys start within its slots */
	Node *frame;
	Node *scope;
	Node *superclass;
	Node *target;
	Node *module;
	int global;
	int self;
	int first_load;
	int constant; /* binding cannot be reassigned: import, fun declaration, or class */
	int frozen; /* import object: properties cannot be written */
	long module_index;
};

/* Lists */
NodeList *nodes_new (void);
void nodes_push (NodeList *list, Node *node);
void nodes_unshift (NodeList *list, Node *node);
Node *nodes_get (NodeList *list, long index);
void nodes_set (NodeList *list, long index, Node *node);

TextList *texts_new (void);
void texts_push (TextList *list, Text *text);
Text *texts_join (TextList *list);

/* Nodes */
Node *node_new (void);
Node *node_copy (Node *node);
Node *node_req (Node *node);
NodeList *nodes_req (Node *node);
TextList *strs_req (Node *node);
Node *node_at (Node *node, long index);

/* Node constructors for each child kind. */
Node *lexer_node_none (int64_t token, int64_t value, int64_t props);
Node *lexer_node_num (int64_t token, int64_t value, int64_t props, double num);
Node *lexer_node_str (int64_t token, int64_t value, int64_t props, Text *str);
Node *lexer_node_nodes (int64_t token, int64_t value, int64_t props, NodeList *nodes);
Node *lexer_node_strs (int64_t token, int64_t value, int64_t props, TextList *strs);

/* Lexer state, shared with the parser and compiler. */
extern Text state_value;
extern Node *state_child;
extern double state_token;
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
const char *type_property (int64_t type, Text *name);
const char *type_name (int64_t type);

/* Pipeline entry points. */
Node *parse_program (int64_t value, Node *child);
Text *compile_program (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
/* After compile_program: part `part` of the same program as `parts` C files built separately. */
Text *compile_part (size_t part, size_t parts);

/* Lexer functions. */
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
Node *lexer_next_get (void);
Node *lexer_next_set (Node *value);
void lexer_open (Text *value);
double lexer_whitespace (double value);
double lexer_comment (double value);
double lexer_number (double value);
double lexer_octal (double value);
double lexer_binary (double value, double index);
double lexer_decimal (double value, double index);
double lexer_hexadecimal (double value);
double lexer_template (double value, double index, TextList *props);
double lexer_identity (double value, double index, double props);
double lexer_operator (double value, double index, double props);

/* Token classification functions. */
double token_priority (int64_t value);
int token_rightward (int64_t value);
int64_t token_identity (int64_t value);
int64_t token_identify (int64_t value);
int64_t token_property (int64_t value);
int64_t token_argument (int64_t value);
int token_assignee (int64_t value);

#endif /* SHARED_H */
