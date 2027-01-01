/* Parser: recursive-descent + precedence-climbing parser and scope verifier. */
#include <stdio.h>
#include <string.h>

#include "shared.h"

#define TOKEN_SUPER TOKEN_H5('s','u','p','e','r')

typedef struct LookHit LookHit;
static LookHit **look_tab;
static int look_cap, look_n;
static void look_reset (void);
static void look_push (Node *entry, long pos);
static void const_hash_put (Node *node, int at);

/* ------------------------------------------------------------------ helpers */

/* Empty node list. */
static NodeList *list0 (void) {
	return nodes_new();
}

/* Keep fixed-arity children next to the list header. Later pushes can still
   grow the list through nodes_reserve. */
static NodeList *small_list (size_t length) {
	NodeList *list = arena_alloc(ally_arena, sizeof(NodeList) + length * sizeof(Node *));
	list->items = (Node **)(list + 1);
	list->length = list->capacity = length;
	return list;
}

/* Node list of one child. */
static NodeList *list1 (Node *a) {
	NodeList *list = small_list(1);
	list->items[0] = a;
	return list;
}

/* Node list of two children. */
static NodeList *list2 (Node *a, Node *b) {
	NodeList *list = small_list(2);
	list->items[0] = a;
	list->items[1] = b;
	return list;
}

/* Node list of three children. */
static NodeList *list3 (Node *a, Node *b, Node *c) {
	NodeList *list = small_list(3);
	list->items[0] = a;
	list->items[1] = b;
	list->items[2] = c;
	return list;
}

/* Text as a NUL-terminated UTF-8 string in the arena. */
static char *utf8_text (Text *text) {
	unsigned char *bytes = NULL;
	size_t count = text_to_utf8(ally_arena, *text, &bytes);
	char *out = arena_alloc(ally_arena, count + 1);
	memcpy(out, bytes, count);
	out[count] = 0;
	return out;
}

/* Prefix a parser message with ally: and report it at a source position. */
static void report_at (const char *message, long line, long column) {
	char buffer[512];
	snprintf(buffer, sizeof buffer, "ally: %s", message);
	ally_error_at(buffer, line, column);
}

/* Report a parser message at a node, or at the lexer cursor when the node is missing. */
static void report_node (const char *message, Node *node) {
	if (node) report_at(message, node->line, node->column);
	else report_at(message, state_line, state_column);
}

/* Report prefix plus a name at a node. */
static void report_name_at (const char *prefix, Text *name, Node *at) {
	char *tail = utf8_text(name);
	size_t len = strlen(prefix) + strlen(tail) + 16;
	char *buffer = arena_alloc(ally_arena, len);
	snprintf(buffer, len, "ally: %s%s", prefix, tail);
	if (at) ally_error_at(buffer, at->line, at->column);
	else ally_error(buffer);
}

/* Builtin modules and their members. */
static const char *sys_members[] = {"console", "args", "read", "write", "exit", "exists", "mkdir", "run", NULL};
static const char *net_members[] = {"stringify", "parse", "fetch", "serve", NULL};
static const char *date_members[] = {"now", NULL};
static const char *performance_members[] = {"now", NULL};
static const char *math_members[] = {"random", "abs", "ceil", "floor", "round", "sign", "trunc", "sqrt", "cbrt", "log", "cos", "cosh", "sin", "tan", "max", "min", "hypot", "acos", "acosh", "asin", "asinh", "atan", "atanh", "atan2", "clz32", "exp", "expm1", "fround", "imul", "log1p", "log2", "log10", "pow", "sinh", "tanh", "E", "LN10", "LN2", "LOG10E", "LOG2E", "PI", "SQRT1_2", "SQRT2", NULL};

/* Members of a builtin module, or NULL when the name is not one. */
static const char **module_members (Text *name) {
	if (text_eq(name, "sys")) return sys_members;
	if (text_eq(name, "net")) return net_members;
	if (text_eq(name, "date")) return date_members;
	if (text_eq(name, "performance")) return performance_members;
	if (text_eq(name, "math")) return math_members;
	return NULL;
}

/* Whether text equals one of the C strings in list. */
static int text_in_list (const char **list, Text *text) {
	for (size_t i = 0; list[i]; i++) {
		if (text_eq(text, list[i])) return 1;
	}
	return 0;
}

/* Whether text begins with an ASCII prefix. */
static int starts_with (Text *text, const char *prefix) {
	size_t len = strlen(prefix);
	if (text->length < len) return 0;
	for (size_t i = 0; i < len; i++) {
		unsigned unit = text->bytes ? text->bytes[i] : (text->units ? text->units[i] : 0);
		if (unit != (unsigned char)prefix[i]) return 0;
	}
	return 1;
}

/* ------------------------------------------------------------------ forward declarations */

/* Scan the next token into a node. */
static Node *parse_node (void);
/* Next node without consuming it. */
static Node *parse_peek (void);
/* Consume and return the next node. */
static Node *parse_next (void);
/* Put a node back so the next peek returns it. */
static Node *parse_prev (Node *value);
/* Dispatch a scanned character to a literal, group, or operator node. */
static Node *parse_scan (long value);
/* Number literal, with exact DEC64 coefficient and exponent when the spelling allows. */
static Node *parse_number (double value, long start);
/* Regex literal: pattern and flags as two strings on the node. */
static Node *parse_regex (void);
/* String or template pieces collected by the lexer. */
static Node *parse_string (double props, TextList *child);
/* Synthetic literal used as a default condition, such as while (true). */
static Node *parse_variable (int64_t value);
/* Template or interpolated string; a negative value continues the concatenation. */
static Node *parse_template (double value, double props, TextList *child);
/* Identifier, keyword, or type keyword from a hashed name. */
static Node *parse_identity (double value, double props, double child);
/* Operator token. */
static Node *parse_operator (double value);
/* Function literal: parameters and body. */
static Node *parse_function (NodeList *child);
/* Statement node. */
static Node *parse_statement (int64_t value, int64_t props, NodeList *child);
/* Control statement wrapped as a procedure. */
static Node *parse_procedure (int64_t value, NodeList *child);
/* Operator expression. */
static Node *parse_operation (int64_t props, NodeList *child);
/* Expression node. */
static Node *parse_expression (int64_t value, int64_t props, NodeList *child);
/* Continue a template as string concatenation. */
static Node *parse_substrings (double value, Node *child);
/* Block or function body. */
static Node *parse_subroutine (int64_t value, int64_t props, NodeList *child);
/* Sequence of nodes until a closer. */
static Node *parse_collection (int64_t props);
/* Stamp a literal with the surrounding type. */
static Node *parse_literal (int64_t value, Node *child);
/* Type keyword followed by a name, function, class, or initializer. */
static Node *parse_typings (int64_t value, Node *child, Node *right, int64_t props);
/* Function or class body written without parentheses: fun name a b { ... } or =>. */
static Node *parse_bare_function (int64_t props);
/* Arrow function after an assignment or parameter list. */
static Node *parse_lambda (int64_t value, Node *child, Node *right, int64_t props);
/* After '.', a name is an identifier even when it looks like a keyword. */
static Node *parse_property (int64_t value, Node *child);
/* <type>.<name>(args): a helper method of a type keyword. */
static Node *parse_method (int64_t value, Node *child, int64_t props);
/* Parse one child, then climb precedence. */
static Node *parse_dispatch (int64_t value, Node *child, int64_t props);
/* Route a node by token kind: literal, typing, keyword, operator, or identifier. */
static Node *parse_children (int64_t value, Node *child, int64_t props);
/* Precedence climbing: bind the next operator when it outranks the current one. */
static Node *parse_priority (int64_t value, Node *child, Node *right, int64_t props);
/* Collect comma-separated items into child. */
static void parse_separate (Node *child, int64_t props);
/* if, for, while, switch, try, import, and the other statement keywords. */
static Node *parse_keywords (int64_t value, Node *child, Node *right, int64_t props);
/* Fold a[i][j] into nested membership operations. */
static Node *parse_indexation (Node *child, Node *right);
/* Call expression: callee and argument list. */
static Node *parse_invocation (Node *child, Node *right);
/* Identifier followed by a call, index, or arrow body. */
static Node *parse_identifier (int64_t value, Node *child, Node *right, int64_t props);
/* Mark a binding target: name, rest, default, or destructuring pattern. */
static Node *parse_identifiee (int64_t value, Node *child, Node *right, int64_t props);
/* Mark every parameter in a list as a binding. */
static void parse_parameters (int64_t value, Node *child, Node *right, int64_t props);
/* Walk the tree, assign frames and slots, and resolve names. */
static Node *parse_verify (int64_t value, Node *child, Node *frame, NodeList *stack, int64_t index, int64_t count, int64_t state, Node *scope, NodeList *queue);
/* Find a name on the verify stack and record its slot, frame, and constant flags. */
static Node *parse_lookup (int64_t value, Node *child, Node *frame, NodeList *stack, int64_t index, int64_t count);
/* Bind super to the enclosing class frame. */
static Node *parse_super (Node *child, Node *frame);
/* Export is only valid at module top level. */
static void parse_export (Node *child, Node *frame);
/* Load a module or builtin and bind its names. */
static void parse_import (Node *child, Node *frame);
/* Turn a builtin module name into a string literal typed as a builtin. */
static Node *parse_specifier (Node *child);
/* After verify: collect declarations, propagate aliases, then reject illegal writes. */
static void parse_constants (Node *child);

/* ------------------------------------------------------------------ scan */

/* Scan the next token into a node. */
static Node *parse_node (void) {
	for (;;) {
		long value = lexer_char(0);
		if (value == 9 || value == 10 || value == 32) {
			lexer_whitespace(lexer_move(value));
			continue;
		}
		if (value == 47 && lexer_comment(lexer_look(1))) continue;
		return parse_scan(value);
	}
}

/* Next node without consuming it. */
static Node *parse_peek (void) {
	Node *next = lexer_next_get();
	return next ? next : lexer_next_set(parse_node());
}

/* Consume and return the next node. */
static Node *parse_next (void) {
	Node *next = parse_peek();
	lexer_next_set(NULL);
	return next;
}

/* Put a node back so the next peek returns it. */
static Node *parse_prev (Node *value) {
	return lexer_next_set(value);
}

/* Source unit at i, or 0 outside the file. Does not move the lexer cursor. */
static long parse_src (long i) {
	if (i < 0 || (unsigned long)i >= state_value.length) return 0;
	if (state_value.bytes) return state_value.bytes[i];
	return state_value.units ? state_value.units[i] : 0;
}

/* Last index at or before i that is not whitespace. */
static long parse_back (long i) {
	while (i >= 0) {
		long c = parse_src(i);
		if (c == 9 || c == 10 || c == 32) i--;
		else break;
	}
	return i;
}

static int parse_ident_unit (long c) {
	return c == '_' || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c > 127;
}

/* First index of the identifier or keyword that ends at i. */
static long parse_word_start (long i) {
	while (i > 0 && parse_ident_unit(parse_src(i - 1))) i--;
	return i;
}

static int parse_word_eq (long start, long end, const char *word) {
	long n = end - start + 1;
	for (long i = 0; i < n; i++) if (parse_src(start + i) != (unsigned char)word[i]) return 0;
	return word[n] == 0;
}

/* Statement labels and duplicate checks are scoped to one function. */
#define PARSE_LABEL_MAX 64
static Text *parse_label_used[PARSE_LABEL_MAX];
static int parse_label_used_n;
static Text *parse_label_vis[PARSE_LABEL_MAX];
static int parse_label_loop[PARSE_LABEL_MAX];
static int parse_label_vis_n;
static int parse_label_used_stack[16];
static int parse_label_vis_stack[16];
static int parse_label_scope_n;
static int parse_in_statement;
static int parse_after_label;

static int parse_label_same (Text *a, Text *b) {
	return a && b && text_equal(a, b);
}

static void parse_label_scope_push (void) {
	if (parse_label_scope_n < 16) {
		parse_label_used_stack[parse_label_scope_n] = parse_label_used_n;
		parse_label_vis_stack[parse_label_scope_n] = parse_label_vis_n;
		parse_label_scope_n++;
	}
	parse_label_used_n = 0;
	parse_label_vis_n = 0;
}

static void parse_label_scope_pop (void) {
	if (!parse_label_scope_n) return;
	parse_label_scope_n--;
	parse_label_used_n = parse_label_used_stack[parse_label_scope_n];
	parse_label_vis_n = parse_label_vis_stack[parse_label_scope_n];
}

/* A function body starts a new label scope. Control braces stay in the current function. */
static int parse_brace_function (void) {
	long i = parse_back(state_index - 2);
	if (i < 0) return 0;
	if (parse_src(i) == '>') {
		long eq = parse_back(i - 1);
		return eq >= 0 && parse_src(eq) == '=';
	}
	if (parse_src(i) == ')') {
		int depth = 1;
		long j = i - 1;
		while (j >= 0 && depth) {
			long c = parse_src(j);
			if (c == ')') depth++;
			else if (c == '(') depth--;
			j--;
		}
		j = parse_back(j);
		if (j < 0 || !parse_ident_unit(parse_src(j))) return 0;
		long start = parse_word_start(j);
		long before = parse_back(start - 1);
		if (before < 0 || !parse_ident_unit(parse_src(before))) return 0;
		long kw = parse_word_start(before);
		return parse_word_eq(kw, before, "fun") || parse_word_eq(kw, before, "def");
	}
	if (!parse_ident_unit(parse_src(i))) return 0;
	long j = i;
	while (j >= 0) {
		j = parse_back(j);
		if (j < 0) return 0;
		if (parse_ident_unit(parse_src(j))) {
			long start = parse_word_start(j);
			if (parse_word_eq(start, j, "fun") || parse_word_eq(start, j, "def")) return 1;
			if (parse_word_eq(start, j, "while") || parse_word_eq(start, j, "for") || parse_word_eq(start, j, "if")
					|| parse_word_eq(start, j, "switch") || parse_word_eq(start, j, "catch") || parse_word_eq(start, j, "else")) return 0;
			j = start - 1;
			continue;
		}
		return 0;
	}
	return 0;
}

/* `{` is a statement block unless the previous token starts an expression. */
static int parse_brace_block (void) {
	if (parse_after_label) return 1;
	long i = parse_back(state_index - 2);
	if (i < 0) return 1;
	long c = parse_src(i);
	if (c == ')' || c == '}' || c == '{' || c == ';' || c == ']') return 1;
	if (c == '=' || c == '(' || c == '[' || c == ',' || c == ':' || c == '?' || c == '.'
			|| c == '+' || c == '-' || c == '*' || c == '/' || c == '%' || c == '!' || c == '~'
			|| c == '&' || c == '|' || c == '^' || c == '<' || c == '>') return 0;
	if (parse_ident_unit(c)) {
		long start = parse_word_start(i);
		if (parse_word_eq(start, i, "return") || parse_word_eq(start, i, "throw")
				|| parse_word_eq(start, i, "yield") || parse_word_eq(start, i, "await")
				|| parse_word_eq(start, i, "var") || parse_word_eq(start, i, "dec")
				|| parse_word_eq(start, i, "flt") || parse_word_eq(start, i, "int")
				|| parse_word_eq(start, i, "str") || parse_word_eq(start, i, "obj")
				|| parse_word_eq(start, i, "nil") || parse_word_eq(start, i, "in")
				|| parse_word_eq(start, i, "keyof")) return 0;
	}
	return 1;
}

/* A label is continuable when its statement, after nested labels, is a loop. */
static int parse_upcoming_loop (void) {
	long i = state_index;
	for (;;) {
		while (i >= 0 && (unsigned long)i < state_value.length) {
			long c = parse_src(i);
			if (c == 9 || c == 10 || c == 32) i++;
			else break;
		}
		if ((unsigned long)i >= state_value.length || !parse_ident_unit(parse_src(i)) || (parse_src(i) >= '0' && parse_src(i) <= '9')) break;
		long start = i;
		while ((unsigned long)i < state_value.length && parse_ident_unit(parse_src(i))) i++;
		long end = i - 1;
		if (parse_word_eq(start, end, "while") || parse_word_eq(start, end, "for") || parse_word_eq(start, end, "do")) return 1;
		long colon = i;
		while ((unsigned long)colon < state_value.length) {
			long c = parse_src(colon);
			if (c == 9 || c == 10 || c == 32) colon++;
			else break;
		}
		if ((unsigned long)colon < state_value.length && parse_src(colon) == ':') {
			i = colon + 1;
			continue;
		}
		return 0;
	}
	return 0;
}

static int parse_label_continuable (Node *stmt) {
	while (stmt && stmt->token == token_statement && stmt->value == token_label && stmt->child.nodes && stmt->child.nodes->length > 1) {
		stmt = stmt->child.nodes->items[1];
	}
	if (stmt && stmt->token == token_subroutine && stmt->child.nodes && stmt->child.nodes->length == 1) {
		stmt = stmt->child.nodes->items[0];
	}
	return stmt && stmt->token == token_statement
		&& (stmt->value == token_while || stmt->value == token_for || stmt->value == token_do);
}

static Node *parse_labeled_statement (Node *name, int64_t props);

/* Dispatch a scanned character to a literal, group, or operator node. */
static Node *parse_scan (long value) {
	switch ((int)value) {
		case 93: case 125: case 41: case 0:
			return NULL;
		case 91: case 123: case 40: {
			lexer_move(value);
			int saved_stmt = parse_in_statement;
			int block = value == 123 && parse_brace_block();
			int fn = block && parse_brace_function();
			parse_in_statement = block;
			if (fn) parse_label_scope_push();
			Node *node = parse_collection((int64_t)value);
			if (fn) parse_label_scope_pop();
			parse_in_statement = saved_stmt;
			lexer_move(0);
			return node;
		}
		case 36:
			if (lexer_look(1) == 123) {
				/* `${expr}` is a grouped expression inside a template literal. */
				lexer_move(36);
				lexer_move(123);
				int saved_stmt = parse_in_statement;
				parse_in_statement = 0;
				Node *node = parse_collection(40);
				parse_in_statement = saved_stmt;
				lexer_move(0);
				return node;
			}
			break;
		case 64:
			lexer_move(value);
			return parse_node();
		case 9: case 10: case 32:
			lexer_whitespace(lexer_move(value));
			return parse_scan(lexer_char(0));
		case 34: case 39: case 96: case -34: case -39: case -96: {
			long delim = value < 0 ? -value : lexer_move(value);
			long start = state_index;
			TextList *parts = texts_new();
			double result = lexer_template(delim, start, parts);
			return parse_template(result, (double)start, parts);
		}
		case 35:
			if (lexer_look(1) == 47) {
				return parse_regex();
			}
			lexer_char(0);
			state_caret = 0;
			return parse_number(lexer_number(0), -1);
		case 47:
			if (lexer_comment(lexer_look(1))) {
				return parse_node();
			}
			/* fall through */
		default:
			if (lexer_numb(value)) {
				long start = state_index;
				state_caret = 0;
				return parse_number(lexer_number(0), start);
			}
			if (lexer_ident_start(value)) {
				long start = state_index;
				double hash = lexer_identity(0, start, 0);
				return parse_identity(hash, (double)start, (double)state_index);
			}
			{
				long start = state_index;
				double hash = lexer_operator(0, start, 0);
				return parse_operator(hash);
			}
	}
}

/* ------------------------------------------------------------------ nodes */

/* Number literal, with exact DEC64 coefficient and exponent when the spelling allows. */
static Node *parse_number (double value, long start) {
	Node *node = lexer_node_num(token_literal, token_number, (int64_t)state_caret, value);
	int64_t coef = 0, exponent = 0, integer = 0;
	int exact = 0, whole = 0;
	node->literal_exact = 0;
	node->literal_integer = 0;
	if (start >= 0) lexer_number_cached(&coef, &exponent, &integer, &exact, &whole);
	node->literal_exact = exact;
	node->literal_integer = whole;
	node->literal_int = integer;
	if (node->literal_exact) {
		node->literal_coef = coef;
		node->props = exponent;
	}
	return node;
}

/* String or template pieces collected by the lexer. */
static Node *parse_string (double props, TextList *child) {
	return lexer_node_strs(token_literal, token_string, (int64_t)(state_index - (long)props - 1), child);
}

/* Regex literal: pattern and flags as two strings on the node. */
static Node *parse_regex (void) {
	Text *flags = NULL;
	Text *pattern = lexer_regex(&flags);
	TextList *parts = texts_new();
	texts_push(parts, pattern);
	texts_push(parts, flags);
	return lexer_node_strs(token_literal, token_regex, 0, parts);
}

/* Synthetic literal used as a default condition, such as while (true). */
static Node *parse_variable (int64_t value) {
	return lexer_node_num(token_literal, token_variable, value, (double)value);
}

/* Template or interpolated string; a negative value continues the concatenation. */
static Node *parse_template (double value, double props, TextList *child) {
	Node *str = parse_string(props, child);
	return value < 0 ? parse_substrings(value, str) : str;
}

/* Identifier, keyword, or type keyword from a hashed name. */
static Node *parse_identity (double value, double props, double child) {
	int64_t hash = (int64_t)value;
	return lexer_node_str(token_identity(hash), token_identifier, token_identify(hash), lexer_ident_text());
}

/* Operator token. */
static Node *parse_operator (double value) {
	return lexer_node_num(token_operator, token_operator, (int64_t)value, 0);
}

/* Function literal: parameters and body. */
static Node *parse_function (NodeList *child) {
	return lexer_node_nodes(token_literal, token_function, token_enviroment, child);
}

/* Statement node. */
static Node *parse_statement (int64_t value, int64_t props, NodeList *child) {
	return lexer_node_nodes(token_statement, value, props, child);
}

/* Control statement wrapped as a procedure. */
static Node *parse_procedure (int64_t value, NodeList *child) {
	return lexer_node_nodes(token_subroutine, token_enviroment, value, list1(parse_statement(value, value, child)));
}

/* Operator expression. */
static Node *parse_operation (int64_t props, NodeList *child) {
	return lexer_node_nodes(token_expression, token_operator, props, child);
}

/* Expression node. */
static Node *parse_expression (int64_t value, int64_t props, NodeList *child) {
	return lexer_node_nodes(token_expression, value, props, child);
}

/* Continue a template as string concatenation. */
static Node *parse_substrings (double value, Node *child) {
	Node *left = parse_node();
	Node *right = parse_scan(value);
	return lexer_node_nodes(token_expression, token_operator, token_addition, list2(child, parse_operation(token_addition, list2(left, right))));
}

/* Block or function body. */
static Node *parse_subroutine (int64_t value, int64_t props, NodeList *child) {
	return lexer_node_nodes(token_subroutine, value, props, child);
}

/* Sequence of nodes until a closer. */
static Node *parse_collection (int64_t props) {
	NodeList *items = list0();
	Node *item;
	while ((item = parse_next()) != NULL) {
		item = parse_dispatch(props, item, props);
		if (item) nodes_push(items, item);
	}
	return lexer_node_nodes(props, props, props, items);
}

/* ------------------------------------------------------------------ parse */

/* Parse the file, verify scopes, then check constant bindings. */
Node *parse_program (int64_t value, Node *child) {
	LookHit **saved_tab = look_tab;
	int saved_cap = look_cap, saved_n = look_n;
	look_reset();
	parse_label_used_n = 0;
	parse_label_vis_n = 0;
	parse_label_scope_n = 0;
	parse_in_statement = 1;
	child = parse_collection(token_subroutine);
	parse_in_statement = 0;
	child = parse_verify(value, child, child, list0(), 0, 0, 0, child, list0());
	parse_constants(child);
	look_tab = saved_tab;
	look_cap = saved_cap;
	look_n = saved_n;
	return child;
}

/* Stamp a literal with the surrounding type. */
static Node *parse_literal (int64_t value, Node *child) {
	if (child->token == token_literal) value = child->value;
	child->types = value;
	return child;
}

/* Type keyword followed by a name, function, class, or initializer. */
static Node *parse_typings (int64_t value, Node *child, Node *right, int64_t props) {
	if (right && right->token == token_typings && value != token_function && value != token_definite) {
		Node *peek = parse_peek();
		if (!peek || peek->token != token_expression) {
			char message[64];
			snprintf(message, sizeof message, "%s is a type keyword and cannot be a name", type_name(right->props));
			report_node(message, right);
		}
	}
	if (value == token_function && right) {
		switch (right->token) {
			case token_expression: {
				Node *peek = parse_peek();
				if (peek && (peek->token == token_subroutine || (peek->token == token_operator && peek->props == token_direction))) {
					return parse_identifier(props, right, peek, props);
				}
				break;
			}
			case token_typings:
			case token_subroutine:
				parse_prev(right);
				return parse_bare_function(props);
		}
	}
	if (!right) {
		report_node("invalid variable", child);
		return NULL;
	}
	switch (right->token) {
		case token_literal:
		case token_expression:
			return parse_operation(value, list2(child, right));
		case token_identifier:
			right->types = value;
			if (value == token_function || value == token_definite) {
				Node *superclass = NULL;
				if (value == token_definite && parse_peek() && parse_peek()->props == token_extends) {
					parse_next();
					superclass = parse_next();
				}
				Node *body = parse_peek();
				if (body) {
					switch (body->token) {
						case token_expression:
							body = parse_dispatch(props, parse_next(), token_properties);
							break;
						case token_subroutine:
							body = parse_identifier(props, parse_expression(token_expression, props, list0()), body, props);
							break;
						case token_typings:
						case token_identifier:
							body = parse_bare_function(props);
							break;
						case token_operator:
							if (body->props == token_direction) {
								body = parse_bare_function(props);
							}
							break;
					}
					if (body && body->value == token_function) {
						if (superclass) {
							body->superclass = superclass;
							Node *sup = lexer_node_str(token_identifier, token_identifier, TOKEN_SUPER, text_ascii("super"));
							sup->types = token_variable;
							nodes_unshift(nodes_req(node_at(body, 1)), sup);
						}
						/* fun name ... and def Name ... bind a constant. fun name = ... stays reassignable. */
						right->constant = 1;
						return parse_operation(token_assignment, list2(right, body));
					}
					parse_prev(body);
				}
			} else {
				Node *peek = parse_peek();
				if (peek && peek->token == token_membership && !(peek->child_kind == CHILD_NODES && peek->child.nodes && peek->child.nodes->length)) {
					parse_next();
					peek = parse_peek();
				}
				/* Optional parameter marker: `var a?` (omitted arguments default to null). */
				if (peek && peek->token == token_operator && peek->props == token_logical_if) {
					parse_next();
				}
			}
			break;
		case token_operator:
			if (right->props == token_iterable) {
				Node *id = parse_next();
				if (id && id->token == token_identifier) {
					id->types = value;
					if (parse_peek() && parse_peek()->token == token_operator && parse_peek()->props == token_logical_if) {
						parse_next();
					}
					return parse_operation(token_iterable, list2(right, id));
				}
			}
			report_node("invalid variable", right);
			break;
		case token_membership:
		case token_subroutine:
			parse_identifiee(value, right, right, props);
			break;
		default:
			report_node("invalid variable", right);
			break;
	}
	return right;
}

/* Function or class body written without parentheses: fun name a b { ... } or =>. */
static Node *parse_bare_function (int64_t props) {
	Node *params = lexer_node_nodes(token_expression, token_expression, token_expression, list0());
	while (parse_peek() && parse_peek()->token != token_subroutine && parse_peek()->props != token_direction) {
		Node *entry = parse_dispatch(token_expression, parse_next(), token_expression);
		if (entry) nodes_push(params->child.nodes, entry);
	}
	Node *body;
	if (parse_peek() && parse_peek()->props == token_direction) {
		Node *arrow = parse_next();
		Node *expr = arrow ? parse_dispatch(token_expression, parse_next(), token_expression) : NULL;
		body = parse_subroutine(props, props, list1(expr));
	} else {
		body = parse_next();
	}
	params->props = token_parameters;
	parse_parameters(token_parameters, params, body, props);
	node_req(body)->token = body->props = body->value = token_expression;
	return parse_function(list2(params, body));
}

/* Arrow function after an assignment or parameter list. */
static Node *parse_lambda (int64_t value, Node *child, Node *right, int64_t props) {
	Node *parent = NULL;
	Node *node = child;
	while (node->child_kind == CHILD_NODES) {
		Node *second = nodes_get(node->child.nodes, 1);
		if (second && second->value == token_operator && second->props == token_assignment) {
			parent = node;
			node = second;
		} else {
			break;
		}
	}
	if (node->value != token_operator || node->props != token_assignment || node_req(node_at(node, 0))->token != token_identifier) {
		return NULL;
	}
	Node *params = parse_expression(token_expression, value, list1(node));
	Node *arrow = parse_next();
	Node *body = parse_dispatch(value, arrow ? parse_next() : NULL, props);
	Node *after = parse_peek();
	(void)right;
	Node *lambda = parse_identifier(value, params, parse_subroutine(value, value, list1(parse_prev(body))), props);
	parse_prev(after);
	if (parent) {
		nodes_set(parent->child.nodes, 1, lambda);
		return child;
	}
	return lambda;
}

/* <type>.<name>(args), i.e str.charCodeAt(s, 0): a helper method of a type keyword, checked here
 * so an unknown method is a compile error and the compiler can emit a direct call */
static Node *parse_method (int64_t value, Node *child, int64_t props) {
	parse_next();
	Node *name = parse_next();
	if (!name || name->child_kind != CHILD_STR) {
		report_node("invalid variable", name ? name : child);
		return NULL;
	}
	int is_method = type_method(child->props, name->child.str) != NULL;
	int is_property = type_property(child->props, name->child.str) != NULL;
	if (!is_method && !is_property) {
		char prefix[64];
		snprintf(prefix, sizeof prefix, "unknown %s method ", type_name(child->props));
		report_name_at(prefix, name->child.str, name);
	}
	Node *peek = parse_peek();
	if (is_property && !is_method) {
		if (peek && peek->token == token_expression) {
			char prefix[64];
			snprintf(prefix, sizeof prefix, "%s property cannot be called: ", type_name(child->props));
			report_name_at(prefix, name->child.str, name);
		}
		/* a static property is read by calling its function with no arguments */
		Node *read = lexer_node_str(token_method, token_method, child->props, name->child.str);
		read->caret = child->caret;
		read->line = child->line;
		read->column = child->column;
		return parse_invocation(read, parse_expression(token_expression, token_membership, list0()));
	}
	if (!peek || peek->token != token_expression) {
		char prefix[64];
		snprintf(prefix, sizeof prefix, "%s method must be called: ", type_name(child->props));
		report_name_at(prefix, name->child.str, name);
	}
	Node *method = lexer_node_str(token_method, token_method, child->props, name->child.str);
	method->caret = child->caret;
	method->line = child->line;
	method->column = child->column;
	return parse_identifier(value, method, peek, props);
}

/* After '.', a name is an identifier even when it looks like a keyword. */
static Node *parse_property (int64_t value, Node *child) {
	if (token_property(value) && child && child->token == token_typings) {
		char message[64];
		snprintf(message, sizeof message, "%s is a type keyword and cannot be a name", type_name(child->props));
		report_node(message, child);
	}
	if (token_property(value) && child && child->child_kind == CHILD_STR) {
		child->token = child->value = token_identifier;
	}
	return child;
}

/* `name: statement` when a colon follows an identifier in statement position. */
static Node *parse_labeled_statement (Node *name, int64_t props) {
	parse_next();
	if (!name->child.str) report_node("keyword syntax", name);
	for (int i = 0; i < parse_label_used_n; i++) {
		if (parse_label_same(parse_label_used[i], name->child.str)) report_node("duplicate label", name);
	}
	if (parse_label_used_n < PARSE_LABEL_MAX) parse_label_used[parse_label_used_n++] = name->child.str;
	name->types = token_label;
	int slot = parse_label_vis_n;
	if (parse_label_vis_n < PARSE_LABEL_MAX) {
		parse_label_vis[parse_label_vis_n] = name->child.str;
		parse_label_loop[parse_label_vis_n] = 0;
		parse_label_vis_n++;
	}
	if (slot < PARSE_LABEL_MAX) parse_label_loop[slot] = parse_upcoming_loop();
	parse_after_label = 1;
	Node *stmt = parse_next();
	parse_after_label = 0;
	if (stmt) stmt = parse_dispatch(token_keyword, stmt, token_keyword);
	if (slot < PARSE_LABEL_MAX) parse_label_loop[slot] = parse_label_continuable(stmt);
	if (parse_label_vis_n) parse_label_vis_n--;
	Node *labeled = parse_statement(token_label, token_label, list2(name, stmt));
	labeled->declared = parse_label_continuable(stmt);
	(void)props;
	return labeled;
}

/* Parse one child, then climb precedence. */
static Node *parse_dispatch (int64_t value, Node *child, int64_t props) {
	if (child && child->token == token_identifier && (props == token_keyword || (parse_in_statement && (props == token_subroutine || props == 123)))) {
		Node *peek = parse_peek();
		if (peek && peek->token == token_operator && peek->props == token_initialize) {
			return parse_labeled_statement(child, props);
		}
	}
	Node *inner = parse_children(value, child, props);
	return parse_priority(value, inner, parse_peek(), props);
}

/* Route a node by token kind: literal, typing, keyword, operator, or identifier. */
static Node *parse_children (int64_t value, Node *child, int64_t props) {
	if (!child) return NULL;
	switch (child->token) {
		case token_literal:
			return parse_literal(value, child);
		case token_typings: {
			Node *peek = parse_peek();
			if (peek && peek->token == token_operator && peek->props == token_properties) {
				return parse_method(value, child, props);
			}
			return parse_typings(child->props, child, parse_next(), props);
		}
		case token_keyword:
			return parse_keywords(child->props, child, child, value);
		case token_operator:
			return parse_priority(value, child, child, props);
		case token_expression:
		case token_identifier:
			return parse_identifier(value, child, parse_peek(), props);
		case token_membership:
		case token_subroutine:
			if (props == token_membership || props == token_expression) {
				child->types = child->token;
				if (parse_peek() && parse_peek()->token == token_membership) {
					return parse_identifier(value, child, parse_peek(), props);
				}
			}
			return child;
		default:
			return child;
	}
}

/* Precedence climbing: bind the next operator when it outranks the current one. */
static Node *parse_priority (int64_t value, Node *child, Node *right, int64_t props) {
	if (!right) return child;
	int is_op = 0;
	if (right->value == token_identifier) {
		if (right->token == token_operator) {
			if (token_property(value)) {
				node_req(child)->token = token_identifier;
				return parse_children(value, child, props);
			}
			is_op = 1;
		}
	} else if (right->value == token_operator) {
		is_op = 1;
	}
	if (!is_op) return child;

	if (props == token_keyword) value = props;
	props = right->props;
	if (props == token_terminate || props == token_separator) {
		if (child != right) {
			if (value != props) {
				if (value == token_keyword) {
					child = parse_expression(token_expression, props, list1(child));
					parse_separate(child, props);
				} else if (value == token_expression || value == token_membership || value == token_subroutine) {
					parse_next();
				}
			}
		} else {
			return parse_expression(token_expression, token_expression, list1(parse_prev(right)));
		}
		return child;
	}

	if (child == right) {
		if (props == token_iterable || props == token_direction) {
			return parse_operation(props, list2(child, parse_dispatch(props, parse_next(), token_expression)));
		}
		if (props == token_yield && (lexer_whitespace(value) == 10 || !parse_peek())) {
			return parse_operation(props, list0());
		}
		int64_t prec = token_priority(props) < 28 ? token_logical_not : props;
		return parse_operation(props, list2(child, parse_dispatch(prec, parse_next(), token_expression)));
	}

	switch (token_argument(props)) {
		case 0:
			if (props == token_direction) {
				Node *lambda = parse_lambda(value, child, right, props);
				if (lambda) return parse_priority(value, lambda, parse_peek(), props);
			}
			if (props == token_iterable && token_priority(token_generate) > token_priority(value)) {
				Node *spread = parse_next();
				Node *end = parse_next();
				/* a parenthesised end is taken as-is: a following { ... } belongs to the loop, not to (end) */
				Node *endValue = end && end->token == token_expression ? end : parse_dispatch(token_generate, end, token_expression);
				Node *range = parse_operation(token_generate, list2(child, endValue));
				Node *res = value == token_membership ? parse_operation(props, list2(spread, range)) : range;
				return parse_dispatch(value, res, props);
			}
			break;
		case 1: {
			int prev_ch = (int)lexer_look(-3);
			if (prev_ch == 9 || prev_ch == 10 || prev_ch == 32) return child;
			return parse_dispatch(value, parse_operation(props, list2(child, parse_next())), props);
		}
		case 2:
			if (token_priority(props) > token_priority(value) || (token_priority(props) == token_priority(value) && token_rightward(props))) {
				Node *op = parse_next();
				Node *peek = parse_peek();
				if (props == token_properties_optional && peek && peek->token == token_expression) {
					Node *args = parse_next();
					Node *call = parse_invocation(child, args);
					call->props = token_call_optional;
					return parse_dispatch(value, call, props);
				}
				if (props == token_properties_optional && peek && peek->token == token_membership) {
					Node *indexes = parse_next();
					Node *acc = child;
					NodeList *items = nodes_req(indexes);
					for (size_t i = 0; i < items->length; i++) {
						acc = parse_operation(i ? token_membership : token_membership_optional, list2(acc, items->items[i]));
					}
					return parse_dispatch(value, acc, props);
				}
				Node *rhs = op ? parse_dispatch(props, parse_property(props, parse_next()), token_expression) : NULL;
				NodeList *operands = list2(child, rhs);
				/* A consumed punctuation token has no other owner. Give it the
				   same end position as a newly built operation. */
				if (op && op->token == token_operator && op->value == token_operator) {
					op->token = token_expression;
					op->child_kind = CHILD_NODES;
					op->child.nodes = operands;
					op->caret = state_index;
					op->line = state_line;
					op->column = state_column;
				} else {
					op = parse_operation(props, operands);
				}
				return parse_dispatch(value, op, props);
			}
			break;
	}
	return child;
}

/* Collect comma-separated items into child. */
static void parse_separate (Node *child, int64_t props) {
	do {
		if (parse_next()) {
			Node *item = parse_dispatch(props, parse_next(), token_expression);
			if (item) nodes_push(nodes_req(child), item);
		}
	} while (parse_peek() && props == parse_peek()->props);
}

/* if, for, while, switch, try, import, and the other statement keywords. */
static Node *parse_keywords (int64_t value, Node *child, Node *right, int64_t props) {
	switch (value) {
		case token_do:
			if ((child = parse_dispatch(value, parse_next(), token_keyword)) != NULL) {
				if ((right = parse_next()) != NULL && right->props == token_while) {
					if ((right = parse_dispatch(value, parse_next(), token_keyword)) != NULL) {
						if (parse_peek() && parse_peek()->props == token_else) {
							return parse_procedure(value, list3(child, right, parse_dispatch(value, parse_next(), token_keyword)));
						}
						return parse_procedure(value, list2(child, right));
					}
				}
			}
			break;
		case token_if:
		case token_for:
		case token_while:
		case token_switch:
			if ((child = parse_dispatch(value, parse_next(), token_keyword)) != NULL) {
				if (child->token == token_statement || child->token == token_subroutine) {
					right = child;
					child = parse_variable(token_true);
				}
				if (right->token == token_keyword) {
					right = parse_dispatch(value, parse_next(), token_keyword);
				}
				if (right) {
					if (parse_peek() && parse_peek()->props == token_else) {
						return parse_procedure(value, list3(child, right, parse_dispatch(value, parse_next(), token_keyword)));
					}
					return parse_procedure(value, list2(child, right));
				}
			}
			break;
		case token_case:
			if ((child = parse_dispatch(value, parse_next(), token_keyword)) != NULL) {
				if ((right = parse_dispatch(value, parse_next(), token_keyword)) != NULL) {
					if (child->props == token_separator) {
						NodeList *items = nodes_req(child);
						NodeList *mapped = list0();
						for (size_t i = 0; i < items->length; i++) {
							nodes_push(mapped, parse_statement(value, value, list1(items->items[i])));
						}
						child = parse_expression(token_expression, value, mapped);
					}
					if (parse_peek() && (parse_peek()->props == token_case || parse_peek()->props == token_else)) {
						return parse_statement(value, value, list3(child, right, parse_dispatch(value, parse_next(), token_keyword)));
					}
					return parse_statement(value, value, list2(child, right));
				}
			}
			break;
		case token_else:
			if ((child = parse_dispatch(value, parse_next(), token_keyword)) != NULL) {
				return parse_statement(value, value, list1(child));
			}
			break;
		case token_try:
			if ((child = parse_dispatch(value, parse_next(), token_keyword)) != NULL) {
				if (child->props != token_catch && child->props != token_finally) {
					if ((right = parse_dispatch(value, parse_next(), token_keyword)) != NULL) {
						if (right->props == token_catch) {
							if (parse_peek() && parse_peek()->props == token_finally) {
								return parse_procedure(value, list3(child, right, parse_dispatch(value, parse_next(), token_keyword)));
							}
							return parse_procedure(value, list2(child, right));
						}
						if (right->props == token_finally) {
							return parse_procedure(value, list2(child, right));
						}
					}
				}
			}
			break;
		case token_catch:
			if (props == token_try || props == token_catch) {
				if ((child = parse_dispatch(value, parse_next(), token_keyword)) != NULL) {
					Node *bound = (child->token == token_expression && child->props == token_assignment) ? node_at(child, 0) : child;
					if (bound && bound->token == token_identifier && !bound->types) {
						bound->types = token_variable;
					}
					if (child->token == token_statement || child->token == token_subroutine) {
						right = child;
						child = parse_expression(token_expression, value, list0());
					}
					if (right->token == token_keyword) {
						right = parse_dispatch(value, parse_next(), token_keyword);
					}
					if (right) {
						if (parse_peek() && parse_peek()->props == token_catch) {
							return parse_statement(value, value, list3(child, right, parse_dispatch(value, parse_next(), token_keyword)));
						}
						return parse_statement(value, value, list2(child, right));
					}
				}
			}
			break;
		case token_finally:
			if ((child = parse_dispatch(value, parse_next(), token_keyword)) != NULL) {
				if (props == token_try || props == token_finally) {
					if (parse_peek() && parse_peek()->props == token_finally) {
						return parse_statement(value, value, list2(child, parse_dispatch(value, parse_next(), token_keyword)));
					}
					return parse_statement(value, value, list1(child));
				}
			}
			break;
		case token_export:
			if ((child = parse_next()) != NULL) {
				if (child->token == token_identifier) {
					child = parse_subroutine(value, value, list1(parse_dispatch(value, parse_next(), token_keyword)));
				}
				if (child->token == token_subroutine) {
					child->types = token_subroutine;
					if (parse_peek() && parse_peek()->props == token_from) {
						parse_next();
						if ((right = parse_next()) != NULL && (right->token == token_literal || right->token == token_identifier)) {
							Node *imp = parse_statement(token_import, token_import, list2(right, parse_identifiee(value, child, right, props)));
							Node *copy = node_copy(child);
							NodeList *kept = list0();
							NodeList *items = nodes_req(child);
							for (size_t i = 0; i < items->length; i++) {
								if (items->items[i] && items->items[i]->token == token_identifier) {
									nodes_push(kept, node_copy(items->items[i]));
								}
							}
							copy->child.nodes = kept;
							return parse_statement(value, value, list2(imp, copy));
						}
					} else {
						return parse_statement(value, value, list2(parse_expression(token_expression, value, list0()), child));
					}
				}
			}
			break;
		case token_import:
			if ((child = parse_next()) != NULL && (child->token == token_literal || child->token == token_identifier)) {
				Node *as_tok = parse_next();
				if (as_tok && as_tok->props == token_as) {
					if ((right = parse_next()) != NULL && (right->token == token_identifier || right->token == token_subroutine)) {
						parse_identifiee(value, right, right, props);
						return parse_statement(value, value, list2(parse_specifier(child), right));
					}
				}
			}
			break;
		case token_throw:
		case token_break:
		case token_return:
		case token_continue:
			if (lexer_whitespace(value) == value) {
				if ((child = parse_peek()) != NULL) {
					if (child->token == token_keyword) {
						if (child->props == token_else || child->props == token_case || child->props == token_catch || child->props == token_finally) {
							child = right;
						}
					} else if (child->token == token_operator) {
						if (child->props == token_terminate || child->props == token_separator) {
							child = right;
							parse_next();
						} else if (child->props == token_properties) {
							parse_next();
						}
					}
				} else {
					child = right;
				}
			}
			if (child == right) {
				return parse_statement(value, value, list0());
			}
			{
				Node *operand = parse_next();
				int labeled = 0;
				if (operand && operand->token == token_identifier && operand->child.str) {
					for (int i = parse_label_vis_n - 1; i >= 0; i--) {
						if (!parse_label_same(parse_label_vis[i], operand->child.str)) continue;
						if (value == token_continue && !parse_label_loop[i]) report_node("continue label is not a loop", operand);
						operand->types = token_label;
						labeled = 1;
						break;
					}
				}
				if (labeled) {
					Node *jump = parse_statement(value, token_label, list1(operand));
					return jump;
				}
				return parse_statement(value, value, list1(parse_dispatch(token_expression, operand, token_expression)));
			}
	}
	report_node("keyword syntax", child ? child : right);
	return NULL;
}

/* Fold a[i][j] into nested membership operations. */
static Node *parse_indexation (Node *child, Node *right) {
	NodeList *indexes = nodes_req(right);
	Node *acc = child;
	for (size_t i = 0; i < indexes->length; i++) {
		acc = parse_operation(token_membership, list2(acc, indexes->items[i]));
	}
	return acc;
}

/* Call expression: callee and argument list. */
static Node *parse_invocation (Node *child, Node *right) {
	node_req(right)->props = token_membership;
	return parse_operation(token_expression, list2(child, right));
}

/* Identifier followed by a call, index, or arrow body. */
static Node *parse_identifier (int64_t value, Node *child, Node *right, int64_t props) {
	if (!right) return child;
	switch (right->token) {
		case token_operator:
			if (props != token_keyword && right->props == token_direction && value != token_iterable) {
				if (child->value == token_identifier) {
					child = parse_expression(token_expression, value, list1(child));
				}
				if (child->value == token_expression) {
					parse_next();
					Node *body = parse_dispatch(value, parse_next(), props);
					Node *after = parse_peek();
					child = parse_identifier(value, child, parse_subroutine(value, value, list1(parse_prev(body))), props);
					parse_prev(after);
				}
			}
			break;
		case token_subroutine:
			if (child->value == token_expression) {
				if (props == token_keyword) return child;
				child->props = token_parameters;
				parse_parameters(token_parameters, child, right, props);
				right->token = right->props = right->value = token_expression;
				return parse_function(list2(child, parse_next()));
			}
			break;
		case token_membership:
			if (token_property(value)) break;
			return parse_identifier(value, parse_indexation(child, parse_next()), parse_peek(), props);
		case token_expression:
			if (token_property(value)) break;
			return parse_identifier(value, parse_invocation(child, parse_next()), parse_peek(), props);
	}
	return child;
}

/* A destructuring right-hand side that names a binding, a nested pattern, or a defaulted name. */
static int parse_binding_target (Node *child) {
	if (!child) return 0;
	if (child->token == token_identifier || child->token == token_membership || child->token == token_subroutine) return 1;
	if (child->token == token_expression && (child->value == token_membership || child->value == token_subroutine)) return 1;
	if (child->token == token_expression && (child->props == token_iterable || child->props == token_initialize
			|| child->props == token_assignment || child->props == token_assignment_optional)) return 1;
	return 0;
}

/* Mark a binding target: name, rest, default, or destructuring pattern. */
static Node *parse_identifiee (int64_t value, Node *child, Node *right, int64_t props) {
	node_req(child);
	switch (child->token) {
		case token_membership:
		case token_subroutine:
			child->token = token_expression;
			child->types = 0;
			child->declared = token_variable;
			parse_parameters(value, child, child, props);
			break;
		case token_identifier:
			if (value && !child->types) child->types = token_variable;
			break;
		case token_expression:
			switch (child->props) {
				case token_iterable:
					parse_identifiee(value, node_at(child, 1), right, props);
					break;
				case token_as: {
					NodeList *items = nodes_req(child);
					for (size_t i = 0; i < items->length; i++) {
						if (!items->items[i] || items->items[i]->token != token_identifier) return NULL;
					}
					ally_fail_at(child->line, child->column);
					break;
				}
				case token_initialize:
					if (parse_binding_target(node_at(child, 1))) {
						/* `{a: b}`, `{a: {b}}`, and `{a: b = 1}` bind the right-hand side. */
						parse_identifiee(value, node_at(child, 1), right, props);
						break;
					}
					child->props = token_assignment_optional;
					parse_identifiee(value, node_at(child, 0), right, props);
					break;
				case token_assignment:
				case token_assignment_optional: {
					Node *pair = node_at(child, 0);
					if (pair && pair->token == token_expression && pair->props == token_initialize) {
						/* `a: d = 1` parses as `(a: d) = 1`; bind it as `a: (d = 1)`. */
						Node *target = node_at(pair, 1);
						Node *fallback = node_at(child, 1);
						Node *optional = parse_operation(token_assignment_optional, list2(target, fallback));
						child->props = token_initialize;
						nodes_set(child->child.nodes, 0, node_at(pair, 0));
						nodes_set(child->child.nodes, 1, optional);
						parse_identifiee(value, optional, right, props);
						break;
					}
					if (child->props == token_assignment) child->props = token_assignment_optional;
					parse_identifiee(value, node_at(child, 0), right, props);
					break;
				}
				default:
					if (token_assignee(child->props)) {
						parse_identifiee(value, node_at(child, 0), right, props);
					}
					break;
			}
			break;
	}
	return child;
}

/* Mark every parameter in a list as a binding. */
static void parse_parameters (int64_t value, Node *child, Node *right, int64_t props) {
	NodeList *items = nodes_req(child);
	for (size_t i = 0; i < items->length; i++) {
		parse_identifiee(value, items->items[i], right, props);
	}
}

/* ------------------------------------------------------------------ verify */

/* The declaration whose initializer is being verified. Lookups skip it, so `{sq: sq}` and `dec x = x`
   read the enclosing binding instead of the slot not yet assigned; function bodies are verified after
   their frame, so a function can still name the binding it initializes. */
static Node *parse_declaring;

/* Walk the tree, assign frames and slots, and resolve names. */
static Node *parse_verify (int64_t value, Node *child, Node *frame, NodeList *stack, int64_t index, int64_t count, int64_t state, Node *scope, NodeList *queue) {
	NodeList *items = nodes_req(child);
	Node *outer_declaring = parse_declaring;
	Node *declared_here = NULL;
	for (size_t i = 0; i < items->length; i++) {
		if (declared_here) parse_declaring = declared_here;
		Node *entry = node_req(items->items[i]);
		entry->frame = frame;
		entry->scope = scope;
		entry->state = state;
		entry->stack = count;
		entry->index = count - frame->stack;

		switch (entry->token) {
			case token_typings:
			case token_operator:
			case token_method:
				break;
			case token_literal:
				if (entry->value == token_function) {
					nodes_push(queue, entry);
					if (entry->superclass) {
						entry->superclass->frame = frame;
						entry->superclass->scope = scope;
						entry->superclass->state = state;
						if (!parse_lookup(value, entry->superclass, frame, stack, 0, count)) {
							report_name_at("unknown superclass ", entry->superclass->child_kind == CHILD_STR ? entry->superclass->child.str : text_ascii(""), entry->superclass);
						}
					}
					if (index && (child->props == token_initialize || child->props == token_assignment)) {
						Node *first = node_req(node_at(child, 0));
						int64_t declared = first->declared ? first->declared : first->types;
						if (declared == token_definite) {
							Node *target = node_req(node_at(entry, (long)index));
							target->types = token_subroutine;
							target->superclass = entry->superclass;
							entry->types = token_subroutine;
						}
					}
				}
				break;
			case token_identifier: {
				int declare = 1;
				if (!entry->types) {
					if (index && (token_property(child->props) || token_property(-child->props))) {
						declare = 0;
					} else if (parse_lookup(value, entry, frame, stack, 0, count)) {
						if (child->types == token_subroutine) {
							Node *copy = node_copy(entry);
							copy->index = index;
							copy->state = state;
							copy->global = 0;
							Node *existing = items->items[index];
							items->items[index] = parse_operation(token_assignment, list2(copy, existing));
							entry = copy;
						} else {
							declare = 0;
						}
					} else if (entry->child_kind == CHILD_STR && text_eq(entry->child.str, "super") && parse_super(entry, frame)) {
						declare = 0;
					} else if (child->props == token_initialize && index == 0 && parse_binding_target(node_at(child, 1))) {
						/* `{a: b}` keeps `a` as the property key. */
						declare = 0;
					} else {
						if (!index && (child->props == token_for_in || child->props == token_for_of || child->props == token_initialize || child->props == token_assignment)) {
							entry->value = value + entry->index;
						} else {
							Node *sup = lexer_node_str(token_identifier, token_identifier, TOKEN_SUPER, text_ascii("super"));
							Node *cls = parse_super(sup, frame);
							if (cls && cls->superclass) {
								int64_t op = (!index && token_assignee(child->props)) ? token_assignment_properties : token_properties;
								sup->frame = frame;
								sup->scope = scope;
								sup->state = state;
								Node *access = parse_operation(op, list2(sup, entry));
								access->frame = frame;
								access->scope = scope;
								access->state = state;
								items->items[index] = access;
								declare = 0;
							} else {
								report_node("undefined variable", entry);
							}
						}
					}
				} else if (parse_lookup(value, entry, frame, stack, child->types == token_subroutine ? frame->stack : count, count)) {
					declare = 0;
				} else {
					entry->value = value + entry->index;
				}
				if (declare) {
					entry->declared = entry->types;
					entry->types = TYPE_DECLARED;
					nodes_set(stack, (long)count, entry);
					look_push(entry, (long)count++);
					if (!index && (child->props == token_initialize || child->props == token_assignment)) {
						declared_here = entry;
					}
				}
				break;
			}
			case token_subroutine:
				/* a statement's scope and its bodies number their variables after the enclosing frame's, since
				   a frame kept in the argument area addresses both from the same base, and calls place their
				   frames past them */
				if (entry->value == token_enviroment || (child->token == token_statement
						&& (index > 0 || child->value == token_do || child->value == token_else))) {
					entry->stack = frame->stack;
				}
				parse_verify(value, entry, entry, stack, 0, count, state + 1, scope, list0());
				break;
			default:
				switch (entry->props) {
					case token_as:
						parse_identifiee(value, entry, child, value);
						break;
					case token_in:
					case token_of:
						if (child->props == token_for) entry->props = -entry->props;
						/* fall through */
					case token_initialize:
					case token_assignment:
					case token_assignment_optional: {
						Node *first = node_req(node_at(entry, 0));
						if (entry->props == token_initialize
								&& (child->types == token_subroutine || child->declared)
								&& (first->token == token_membership || first->value == token_membership)) {
							/* `{[expr]: value}` is a computed key. A destructure pattern keeps the colon
							   so `{[k]: name}` binds `name` from that key. */
							break;
						} else if (first->value == token_membership || first->value == token_subroutine) {
							entry->value = entry->props;
							parse_identifiee(0, first, child, entry->value);
						} else if (first->value == token_identifier && child->types == token_subroutine && !first->types) {
							first->types = token_variable;
						}
						break;
					}
					case token_export:
						parse_export(entry, frame);
						break;
					case token_import:
						parse_import(entry, frame);
						break;
					case token_membership:
					case token_properties:
					case token_properties_optional:
						if (token_assignee(child->props) && index == 0) {
							entry->props = -entry->props;
						}
						break;
				}
				count = parse_verify(value, entry, frame, stack, 0, count, state, scope, queue)->count;
				break;
		}
		index++;
	}
	parse_declaring = outer_declaring;

	if (child == frame) {
		parse_declaring = NULL;
		for (size_t i = 0; i < queue->length; i++) {
			Node *fn = queue->items[i];
			fn->stack = count;
			parse_verify(value, fn, fn, stack, 0, count, state + 1, fn, list0());
		}
		parse_declaring = outer_declaring;
		child->count = count - child->stack;
	} else {
		child->count = count;
	}
	return child;
}

/* Declarations on the verify stack, newest first, hashed by name. */
typedef struct LookHit {
	long pos;
	Node *node;
	struct LookHit *prev;
} LookHit;

static uint32_t look_hash (int64_t props) {
	uint64_t x = (uint64_t)props;
	x ^= x >> 33;
	x *= 0xff51afd7ed558ccdULL;
	x ^= x >> 33;
	return (uint32_t)x;
}

/* Drop the lookup table so a nested parse starts empty. */
static void look_reset (void) {
	look_tab = NULL;
	look_cap = 0;
	look_n = 0;
}

/* Remember a declaration at this stack position. */
static void look_push (Node *entry, long pos) {
	if (!entry) return;
	if (!look_cap || (look_n + 1) * 2 > look_cap) {
		int next = look_cap ? look_cap * 2 : 1024;
		LookHit **grown = arena_alloc(ally_arena, (size_t)next * sizeof(LookHit *));
		memset(grown, 0, (size_t)next * sizeof(LookHit *));
		if (look_tab) {
			for (int i = 0; i < look_cap; i++) {
				/* Walk newest-first, then prepend oldest-first so the grown chain stays newest-first. */
				LookHit *ordered = NULL;
				for (LookHit *hit = look_tab[i]; hit; ) {
					LookHit *prev = hit->prev;
					hit->prev = ordered;
					ordered = hit;
					hit = prev;
				}
				for (LookHit *hit = ordered; hit; ) {
					LookHit *prev = hit->prev;
					uint32_t slot = look_hash(hit->node->props) & (uint32_t)(next - 1);
					hit->prev = grown[slot];
					grown[slot] = hit;
					hit = prev;
				}
			}
		}
		look_tab = grown;
		look_cap = next;
	}
	LookHit *hit = arena_alloc(ally_arena, sizeof(LookHit));
	hit->pos = pos;
	hit->node = entry;
	uint32_t slot = look_hash(entry->props) & (uint32_t)(look_cap - 1);
	hit->prev = look_tab[slot];
	look_tab[slot] = hit;
	look_n++;
}

/* Find a name on the verify stack and record its slot, frame, and constant flags. */
static Node *parse_lookup (int64_t value, Node *child, Node *frame, NodeList *stack, int64_t index, int64_t count) {
	if (!look_tab || !child) return NULL;
	uint32_t slot = look_hash(child->props) & (uint32_t)(look_cap - 1);
	for (LookHit *hit = look_tab[slot]; hit; hit = hit->prev) {
		Node *entry = hit->node;
		if (hit->pos >= count || hit->pos < index) continue;
		/* A later scope reuses stack slots. The hash still names the old node, but the live stack does not. */
		if (nodes_get(stack, hit->pos) != entry) continue;
		if (entry && entry != parse_declaring && child->props == entry->props) {
			child->types = 0;
			child->declared = entry->declared;
			child->constant = entry->constant;
			child->frozen = entry->frozen;
			child->index = entry->index;
			child->state = frame->state - entry->state;
			if (entry->state) {
				if (entry->frame != frame) {
					Node *s = frame;
					while (s && s != entry->frame) {
						s = s->frame;
						if (s && !s->types) s->types = token_enviroment;
					}
				}
				child->target = entry->frame;
			} else {
				child->value = value + entry->index;
				child->global = 1;
			}
			return entry;
		}
	}
	return NULL;
}

/* Bind super to the enclosing class frame. */
static Node *parse_super (Node *child, Node *frame) {
	Node *target = frame ? frame->frame : NULL;
	while (target && target->types != token_subroutine) {
		target = target->frame;
	}
	if (target) {
		for (Node *s = frame; s && s != target;) {
			s = s->frame;
			if (s && !s->types) s->types = token_enviroment;
		}
		child->target = target;
		child->self = 1;
	}
	return target;
}

/* Export is only valid at module top level. */
static void parse_export (Node *child, Node *frame) {
	if (frame->frame) report_node("invalid export", child);
}

/* Imported names are constant and frozen. */
static void mark_import_binding (Node *node) {
	if (!node) return;
	if (node->token == token_identifier) {
		node->constant = 1;
		node->frozen = 1;
		return;
	}
	if (node->child_kind == CHILD_NODES && node->child.nodes) {
		for (size_t i = 0; i < node->child.nodes->length; i++) mark_import_binding(node->child.nodes->items[i]);
	}
}

/* Load a module or builtin and bind its names. */
static void parse_import (Node *child, Node *frame) {
	if (frame->frame) report_node("invalid import", child);
	mark_import_binding(node_at(child, 1));

	Node *spec = node_req(node_at(child, 0));
	if (spec->types == token_builtin) {
		Text *name = texts_join(strs_req(spec));
		Node *members = node_req(node_at(child, 1));
		if (members->token != token_identifier) {
			NodeList *entries = nodes_req(members);
			const char **known = module_members(name);
			for (size_t i = 0; i < entries->length; i++) {
				Node *entry = node_req(entries->items[i]);
				if (!known) ally_fail_at(members->line, members->column);
				if (!(entry->child_kind == CHILD_STR && text_in_list(known, entry->child.str))) {
					char *head = utf8_text(name);
					char *tail = utf8_text(entry->child_kind == CHILD_STR ? entry->child.str : text_ascii(""));
					size_t len = strlen(head) + strlen(tail) + 32;
					char *message = arena_alloc(ally_arena, len);
					snprintf(message, len, "ally: unknown %s member %s", head, tail);
					ally_error_at(message, entry->line, entry->column);
				}
			}
		}
		return;
	}

	Text *path = texts_join(strs_req(spec));
	if (!state_loader) {
		report_node("file imports require a loader", child);
	}
	ally_locate(child->line, child->column);
	Loaded loaded = state_loader(path, state_path);
	ally_locate(0, 0);
	long idx = -1;
	for (size_t i = 0; i < state_files->length; i++) {
		if (text_equal(state_files->items[i], loaded.path)) {
			idx = (long)i;
			break;
		}
	}
	if (idx == -1) {
		idx = (long)state_files->length;
		texts_push(state_files, loaded.path);
		Text saved_value = state_value;
		Node *saved_child = state_child;
		long saved_token = state_token;
		long saved_index = state_index;
		long saved_line = state_line, saved_column = state_column, saved_line_start = lexer_line_start();
		Text *saved_path = state_path;

		state_path = loaded.path;
		int url_module = starts_with(loaded.path, "http://") || starts_with(loaded.path, "https://");
		if (url_module) state_url_depth++;
		lexer_open(loaded.source);
		Node *module = parse_program(state_count, NULL);
		state_count += module->count;
		if (url_module) state_url_depth--;

		state_value = saved_value;
		state_child = saved_child;
		state_token = saved_token;
		lexer_restore_at(saved_index, saved_line, saved_column, saved_line_start);
		state_path = saved_path;

		child->module = module;
		child->first_load = 1;
	} else {
		child->first_load = 0;
	}
	child->module_index = idx;
}

/* Declarations collected while checking that constant bindings stay unchanged. */
static Node **const_decls;
static size_t const_decl_n, const_decl_cap;

/* Remember a declaration for the constant-binding check. */
static void const_decl_add (Node *node) {
	if (const_decl_n == const_decl_cap) {
		size_t next = const_decl_cap ? const_decl_cap * 2 : 32;
		Node **grown = arena_alloc(ally_arena, next * sizeof(Node *));
		if (const_decl_n) memcpy(grown, const_decls, const_decl_n * sizeof(Node *));
		const_decls = grown;
		const_decl_cap = next;
	}
	const_decls[const_decl_n++] = node;
	const_hash_put(node, (int)const_decl_n - 1);
}

static int *const_tab, const_tab_cap;
static uint32_t const_mix (Node *decl) {
	uint64_t x = decl->state == 0 ? (uint64_t)decl->value : (uint64_t)(uintptr_t)decl->frame;
	x ^= (uint64_t)decl->index * 0x9e3779b97f4a7c15ULL;
	x ^= x >> 33;
	x *= 0xff51afd7ed558ccdULL;
	return (uint32_t)x;
}
static int const_decl_match (Node *decl, Node *use) {
	if (use->global) return decl->state == 0 && decl->index == use->index && decl->value == use->value;
	return decl->index == use->index && decl->frame == (use->target ? use->target : use->frame);
}
static void const_hash_put (Node *node, int at) {
	if (!const_tab_cap || (int)const_decl_n * 2 > const_tab_cap) {
		int next = const_tab_cap ? const_tab_cap * 2 : 64;
		while ((int)const_decl_n * 2 > next) next *= 2;
		const_tab = arena_alloc(ally_arena, (size_t)next * sizeof(int));
		for (int i = 0; i < next; i++) const_tab[i] = -1;
		const_tab_cap = next;
		for (size_t i = 0; i + 1 < const_decl_n; i++) {
			uint32_t mask = (uint32_t)const_tab_cap - 1;
			for (uint32_t s = const_mix(const_decls[i]) & mask;; s = (s + 1) & mask) {
				if (const_tab[s] < 0) { const_tab[s] = (int)i; break; }
			}
		}
	}
	uint32_t mask = (uint32_t)const_tab_cap - 1;
	for (uint32_t s = const_mix(node) & mask;; s = (s + 1) & mask) {
		if (const_tab[s] < 0) { const_tab[s] = at; return; }
	}
}

/* Drop wrapper expressions that only hold one child. */
static Node *const_unwrap (Node *node) {
	while (node && node->token == token_expression && node->child_kind == CHILD_NODES && node->child.nodes
			&& node->child.nodes->length == 1 && node->value != token_operator) {
		node = node->child.nodes->items[0];
	}
	return node;
}

/* Declaration a use refers to, if any. */
static Node *const_decl_of (Node *use) {
	if (!use || use->token != token_identifier || !const_tab) return NULL;
	uint32_t mask = (uint32_t)const_tab_cap - 1;
	Node key = {0};
	key.state = use->global ? 0 : 1;
	key.value = use->value;
	key.index = use->index;
	key.frame = use->target ? use->target : use->frame;
	for (uint32_t s = const_mix(&key) & mask;; s = (s + 1) & mask) {
		int at = const_tab[s];
		if (at < 0) return NULL;
		if (const_decl_match(const_decls[at], use)) return const_decls[at];
	}
}

/* Assignment operators that would change a constant binding. */
static int const_writes (int64_t props) {
	return token_assignee(props) || props == token_initialize || props == token_increment || props == token_decrement
		|| props == token_for_in || props == token_for_of;
}

typedef struct {
	NodeList aliases;
	NodeList uses;
	NodeList writes;
} ConstWork;

/* Collect in tree order so diagnostics still report the first illegal write.
   A declaration can introduce an alias but cannot reassign its own name. */
static void const_collect (Node *node, ConstWork *work) {
	if (!node) return;
	if (node->token == token_identifier) {
		if (node->types == TYPE_DECLARED) const_decl_add(node);
		else nodes_push(&work->uses, node);
	}
	if (node->child_kind == CHILD_NODES && node->child.nodes) {
		NodeList *items = node->child.nodes;
		int write = node->props == token_for_in || node->props == token_for_of
			|| node->value == token_for_in || node->value == token_for_of;
		if (items->length && node->token == token_expression && node->value == token_operator) {
			Node *lhs = items->items[0];
			if (items->length > 1 && (node->props == token_initialize || node->props == token_assignment)) {
				Node *rhs = const_unwrap(items->items[1]);
				if (rhs && rhs->token == token_identifier) nodes_push(&work->aliases, node);
			}
			if (!lhs || lhs->token != token_identifier || lhs->types != TYPE_DECLARED) {
				write |= const_writes(node->props) || node->props == token_assignment_properties
					|| node->props == token_assignment_properties_optional || node->props == token_assignment_membership;
			}
		}
		if (write && items->length) nodes_push(&work->writes, node);
		for (size_t i = 0; i < items->length; i++) const_collect(items->items[i], work);
	}
	if (node->superclass) const_collect(node->superclass, work);
}

/* One pass that copies constant flags through aliases. Returns 1 when something changed. */
static int const_alias_pass (NodeList *aliases) {
	int changed = 0;
	for (size_t i = 0; i < aliases->length; i++) {
		Node *node = aliases->items[i];
		Node *lhs = const_unwrap(node->child.nodes->items[0]);
		Node *rhs = const_unwrap(node->child.nodes->items[1]);
		if (lhs && lhs->token == token_identifier && rhs->frozen) {
			Node *decl = lhs->types == TYPE_DECLARED ? lhs : const_decl_of(lhs);
			if (decl && !decl->frozen) {
				decl->frozen = 1;
				changed = 1;
			}
		}
	}
	return changed;
}

/* Report a write to a constant or frozen binding. */
static void const_reject_id (Node *id, const char *message) {
	id = const_unwrap(id);
	if (id && id->token == token_identifier && id->constant && id->types != TYPE_DECLARED) report_node(message, id);
}

/* Reject a write whose left side names a constant or frozen binding. */
static void const_reject_write (Node *lhs) {
	lhs = const_unwrap(lhs);
	if (!lhs) return;
	if (lhs->token == token_identifier) {
		const_reject_id(lhs, "constant binding cannot be reassigned");
		return;
	}
	if (lhs->token == token_expression && lhs->value == token_operator && lhs->child_kind == CHILD_NODES && lhs->child.nodes
			&& (lhs->props == token_properties || lhs->props == token_assignment_properties
				|| lhs->props == token_properties_optional || lhs->props == token_assignment_properties_optional
				|| lhs->props == token_membership || lhs->props == token_assignment_membership)) {
		Node *object = const_unwrap(lhs->child.nodes->items[0]);
		if (object && object->token == token_identifier && object->frozen) {
			report_node("import object is constant", object);
		}
		return;
	}
	if (lhs->child_kind == CHILD_NODES && lhs->child.nodes) {
		for (size_t i = 0; i < lhs->child.nodes->length; i++) const_reject_write(lhs->child.nodes->items[i]);
	}
}

/* Check one recorded assignment or loop head. */
static void const_check (Node *node) {
	Node *head = node->child.nodes->items[0];
	if (node->token == token_expression && node->value == token_operator) const_reject_write(head);
	if (node->props == token_for_in || node->props == token_for_of || node->value == token_for_in || node->value == token_for_of) {
		if (head && head->child_kind == CHILD_NODES && head->child.nodes && head->child.nodes->length) {
			const_reject_id(head->child.nodes->items[0], "constant binding cannot be reassigned");
		} else {
			const_reject_id(head, "constant binding cannot be reassigned");
		}
	}
}

/* After verify: collect declarations, propagate aliases, then reject illegal writes. */
static void parse_constants (Node *child) {
	const_decls = NULL;
	const_decl_n = 0;
	const_decl_cap = 0;
	const_tab = NULL;
	const_tab_cap = 0;
	ConstWork work = {0};
	const_collect(child, &work);
	while (const_alias_pass(&work.aliases)) {}
	for (size_t i = 0; i < work.uses.length; i++) {
		Node *use = work.uses.items[i];
		Node *decl = const_decl_of(use);
		if (decl && decl->frozen) use->frozen = 1;
	}
	for (size_t i = 0; i < work.writes.length; i++) const_check(work.writes.items[i]);
}

/* Turn a builtin module name into a string literal typed as a builtin. */
static Node *parse_specifier (Node *child) {
	if (child->token == token_identifier) {
		if (child->child_kind != CHILD_STR || !module_members(child->child.str)) {
			report_name_at("unknown module ", child->child_kind == CHILD_STR ? child->child.str : text_ascii(""), child);
		}
		Text *name = child->child.str;
		child->token = token_literal;
		child->value = token_string;
		child->types = token_builtin;
		TextList *list = texts_new();
		texts_push(list, name);
		child->child_kind = CHILD_STRS;
		child->child.strs = list;
	}
	return child;
}
