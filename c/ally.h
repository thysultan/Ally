/* Shared types and declarations for the native Ally compiler. */
#ifndef ALLY_H
#define ALLY_H

#include <stddef.h>
#include <stdint.h>

#include "tokens.h"

/* One allocation for the whole compile (KTD7). Nothing is freed until the process exits. */
typedef struct Arena {
	unsigned char *base;
	size_t used;
	size_t capacity;
} Arena;

void arena_init (Arena *arena, size_t capacity);
void *arena_alloc (Arena *arena, size_t bytes);

/* Process-wide arena (set by ally_init). */
extern Arena *ally_arena;
void ally_init (Arena *arena);

/* Error exits: ally_error prints an explicit message (e.g. "ally: undefined variable");
 * ally_fail prints "ally: syntax error in <file>"; ally_fatal prints an internal error. */
extern const char *ally_source_name;
void ally_error (const char *message);
void ally_fail (void);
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
	int64_t types;
	int64_t declared;
	int64_t index;
	int64_t count;
	int64_t state;
	int64_t stack;
	Node *frame;
	Node *scope;
	Node *superclass;
	Node *target;
	Node *module;
	int global;
	int self;
	int first_load;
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
extern double state_caret;
extern int64_t state_count;
extern Text *state_path;
extern TextList *state_files;

/* Loader for imports: maps (spec, fromPath) to the resolved path and source. */
typedef struct Loaded {
	Text *path;
	Text *source;
} Loaded;
extern Loaded (*state_loader) (Text *spec, Text *from);

/* Pipeline entry points. */
Node *parse_program (int64_t value, Node *child);
Text *compile_program (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);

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

#endif
