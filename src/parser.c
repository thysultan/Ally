/* Parser: recursive-descent + precedence-climbing parser and scope verifier. */
#include <stdio.h>
#include <string.h>

#include "shared.h"

#define TOKEN_SUPER TOKEN_H5('s','u','p','e','r')

/* ------------------------------------------------------------------ helpers */

static NodeList *list0 (void) {
	return nodes_new();
}

static NodeList *list1 (Node *a) {
	NodeList *list = nodes_new();
	nodes_push(list, a);
	return list;
}

static NodeList *list2 (Node *a, Node *b) {
	NodeList *list = nodes_new();
	nodes_push(list, a);
	nodes_push(list, b);
	return list;
}

static NodeList *list3 (Node *a, Node *b, Node *c) {
	NodeList *list = nodes_new();
	nodes_push(list, a);
	nodes_push(list, b);
	nodes_push(list, c);
	return list;
}

static char *utf8_text (Text *text) {
	unsigned char *bytes = NULL;
	size_t count = text_to_utf8(ally_arena, *text, &bytes);
	char *out = arena_alloc(ally_arena, count + 1);
	memcpy(out, bytes, count);
	out[count] = 0;
	return out;
}

static void report_at (const char *message, long line, long column) {
	char buffer[512];
	snprintf(buffer, sizeof buffer, "ally: %s", message);
	ally_error_at(buffer, line, column);
}

static void report_node (const char *message, Node *node) {
	if (node) report_at(message, node->line, node->column);
	else report_at(message, state_line, state_column);
}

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

static const char **module_members (Text *name) {
	if (text_eq(name, "sys")) return sys_members;
	if (text_eq(name, "net")) return net_members;
	if (text_eq(name, "date")) return date_members;
	if (text_eq(name, "performance")) return performance_members;
	if (text_eq(name, "math")) return math_members;
	return NULL;
}

static int text_in_list (const char **list, Text *text) {
	for (size_t i = 0; list[i]; i++) {
		if (text_eq(text, list[i])) return 1;
	}
	return 0;
}

static int starts_with (Text *text, const char *prefix) {
	size_t len = strlen(prefix);
	if (text->length < len) return 0;
	for (size_t i = 0; i < len; i++) {
		if (text->units[i] != (unsigned char)prefix[i]) return 0;
	}
	return 1;
}

/* ------------------------------------------------------------------ forward declarations */

static Node *parse_node (void);
static Node *parse_peek (void);
static Node *parse_next (void);
static Node *parse_prev (Node *value);
static Node *parse_scan (double value);
static Node *parse_number (double value, long start);
static Node *parse_string (double props, TextList *child);
static Node *parse_variable (int64_t value);
static Node *parse_template (double value, double props, TextList *child);
static Node *parse_identity (double value, double props, double child);
static Node *parse_operator (double value);
static Node *parse_function (NodeList *child);
static Node *parse_statement (int64_t value, int64_t props, NodeList *child);
static Node *parse_procedure (int64_t value, NodeList *child);
static Node *parse_operation (int64_t props, NodeList *child);
static Node *parse_expression (int64_t value, int64_t props, NodeList *child);
static Node *parse_substrings (double value, Node *child);
static Node *parse_subroutine (int64_t value, int64_t props, NodeList *child);
static Node *parse_collection (int64_t props);
static Node *parse_literal (int64_t value, Node *child);
static Node *parse_typings (int64_t value, Node *child, Node *right, int64_t props);
static Node *parse_bare_function (int64_t props);
static Node *parse_lambda (int64_t value, Node *child, Node *right, int64_t props);
static Node *parse_property (int64_t value, Node *child);
static Node *parse_method (int64_t value, Node *child, int64_t props);
static Node *parse_dispatch (int64_t value, Node *child, int64_t props);
static Node *parse_children (int64_t value, Node *child, int64_t props);
static Node *parse_priority (int64_t value, Node *child, Node *right, int64_t props);
static void parse_separate (Node *child, int64_t props);
static Node *parse_keywords (int64_t value, Node *child, Node *right, int64_t props);
static Node *parse_indexation (Node *child, Node *right);
static Node *parse_invocation (Node *child, Node *right);
static Node *parse_identifier (int64_t value, Node *child, Node *right, int64_t props);
static Node *parse_identifiee (int64_t value, Node *child, Node *right, int64_t props);
static void parse_parameters (int64_t value, Node *child, Node *right, int64_t props);
static Node *parse_verify (int64_t value, Node *child, Node *frame, NodeList *stack, int64_t index, int64_t count, int64_t state, Node *scope, NodeList *queue);
static Node *parse_lookup (int64_t value, Node *child, Node *frame, NodeList *stack, int64_t index, int64_t count);
static Node *parse_super (Node *child, Node *frame);
static void parse_export (Node *child, Node *frame);
static void parse_import (Node *child, Node *frame);
static Node *parse_specifier (Node *child);
static void parse_constants (Node *child);

/* ------------------------------------------------------------------ scan */

static Node *parse_node (void) {
	return parse_scan(lexer_char(0));
}

static Node *parse_peek (void) {
	Node *next = lexer_next_get();
	return next ? next : lexer_next_set(parse_node());
}

static Node *parse_next (void) {
	Node *next = parse_peek();
	lexer_next_set(NULL);
	return next;
}

static Node *parse_prev (Node *value) {
	return lexer_next_set(value);
}

static Node *parse_scan (double value) {
	switch ((int)value) {
		case 93: case 125: case 41: case 0:
			return NULL;
		case 91: case 123: case 40: {
			lexer_move(value);
			Node *node = parse_collection((int64_t)value);
			lexer_move(0);
			return node;
		}
		case 64:
			lexer_move(value);
			return parse_node();
		case 9: case 10: case 32:
			lexer_whitespace(lexer_move(value));
			return parse_node();
		case 34: case 39: case -34: case -39: {
			double delim = value < 0 ? -value : lexer_move(value);
			double start = (double)state_index;
			TextList *parts = texts_new();
			double result = lexer_template(delim, start, parts);
			return parse_template(result, start, parts);
		}
		case 35:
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
			if (lexer_word(value)) {
				double start = (double)state_index;
				double hash = lexer_identity(0, start, 0);
				return parse_identity(hash, start, (double)state_index);
			}
			{
				double start = (double)state_index;
				double hash = lexer_operator(0, start, 0);
				return parse_operator(hash);
			}
	}
}

/* ------------------------------------------------------------------ nodes */

static Node *parse_number (double value, long start) {
	Node *node = lexer_node_num(token_literal, token_number, (int64_t)state_caret, value);
	int64_t coef, exponent;
	node->literal_exact = start >= 0 ? lexer_exact_number(start, state_index, &coef, &exponent) : 0;
	node->literal_integer = start >= 0 && lexer_integer_number(start, state_index, &node->literal_int);
	if (node->literal_exact) {
		node->literal_coef = coef;
		node->props = exponent;
	}
	return node;
}

static Node *parse_string (double props, TextList *child) {
	return lexer_node_strs(token_literal, token_string, (int64_t)(state_index - (long)props - 1), child);
}

static Node *parse_variable (int64_t value) {
	return lexer_node_num(token_literal, token_variable, value, (double)value);
}

static Node *parse_template (double value, double props, TextList *child) {
	Node *str = parse_string(props, child);
	return value < 0 ? parse_substrings(value, str) : str;
}

static Node *parse_identity (double value, double props, double child) {
	int64_t hash = (int64_t)value;
	return lexer_node_str(token_identity(hash), token_identifier, token_identify(hash), lexer_subs(props, child));
}

static Node *parse_operator (double value) {
	return lexer_node_num(token_operator, token_operator, (int64_t)value, 0);
}

static Node *parse_function (NodeList *child) {
	return lexer_node_nodes(token_literal, token_function, token_enviroment, child);
}

static Node *parse_statement (int64_t value, int64_t props, NodeList *child) {
	return lexer_node_nodes(token_statement, value, props, child);
}

static Node *parse_procedure (int64_t value, NodeList *child) {
	return lexer_node_nodes(token_subroutine, token_enviroment, value, list1(parse_statement(value, value, child)));
}

static Node *parse_operation (int64_t props, NodeList *child) {
	return lexer_node_nodes(token_expression, token_operator, props, child);
}

static Node *parse_expression (int64_t value, int64_t props, NodeList *child) {
	return lexer_node_nodes(token_expression, value, props, child);
}

static Node *parse_substrings (double value, Node *child) {
	Node *left = parse_node();
	Node *right = parse_scan(value);
	return lexer_node_nodes(token_expression, token_operator, token_addition, list2(child, parse_operation(token_addition, list2(left, right))));
}

static Node *parse_subroutine (int64_t value, int64_t props, NodeList *child) {
	return lexer_node_nodes(token_subroutine, value, props, child);
}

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

Node *parse_program (int64_t value, Node *child) {
	child = parse_collection(token_subroutine);
	child = parse_verify(value, child, child, list0(), 0, 0, 0, child, list0());
	parse_constants(child);
	return child;
}

static Node *parse_literal (int64_t value, Node *child) {
	if (child->token == token_literal) value = child->value;
	child->types = value;
	return child;
}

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

static Node *parse_dispatch (int64_t value, Node *child, int64_t props) {
	Node *inner = parse_children(value, child, props);
	return parse_priority(value, inner, parse_peek(), props);
}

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
		if (props == token_yield && (lexer_whitespace((double)value) == 10 || !parse_peek())) {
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
				Node *rhs = op ? parse_dispatch(props, parse_property(props, parse_next()), token_expression) : NULL;
				return parse_dispatch(value, parse_operation(props, list2(child, rhs)), props);
			}
			break;
	}
	return child;
}

static void parse_separate (Node *child, int64_t props) {
	do {
		if (parse_next()) {
			Node *item = parse_dispatch(props, parse_next(), token_expression);
			if (item) nodes_push(nodes_req(child), item);
		}
	} while (parse_peek() && props == parse_peek()->props);
}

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
			if (lexer_whitespace((double)value) == (double)value) {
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
			return parse_statement(value, value, list1(parse_dispatch(token_expression, parse_next(), token_expression)));
	}
	report_node("keyword syntax", child ? child : right);
	return NULL;
}

static Node *parse_indexation (Node *child, Node *right) {
	NodeList *indexes = nodes_req(right);
	Node *acc = child;
	for (size_t i = 0; i < indexes->length; i++) {
		acc = parse_operation(token_membership, list2(acc, indexes->items[i]));
	}
	return acc;
}

static Node *parse_invocation (Node *child, Node *right) {
	node_req(right)->props = token_membership;
	return parse_operation(token_expression, list2(child, right));
}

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

static Node *parse_identifiee (int64_t value, Node *child, Node *right, int64_t props) {
	node_req(child);
	switch (child->token) {
		case token_membership:
		case token_subroutine:
			child->token = token_expression;
			child->types = 0;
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
				case token_assignment:
					child->props = token_assignment_optional;
					/* fall through */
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
					nodes_set(stack, (long)count++, entry);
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
						if (first->value == token_membership || first->value == token_subroutine) {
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

static Node *parse_lookup (int64_t value, Node *child, Node *frame, NodeList *stack, int64_t index, int64_t count) {
	while (count > index) {
		Node *entry = nodes_get(stack, (long)--count);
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

static void parse_export (Node *child, Node *frame) {
	if (frame->frame) report_node("invalid export", child);
}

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
		double saved_token = state_token;
		long saved_index = state_index;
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
		lexer_restore_index(saved_index);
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

static void const_decl_add (Node *node) {
	if (const_decl_n == const_decl_cap) {
		size_t next = const_decl_cap ? const_decl_cap * 2 : 32;
		Node **grown = arena_alloc(ally_arena, next * sizeof(Node *));
		if (const_decl_n) memcpy(grown, const_decls, const_decl_n * sizeof(Node *));
		const_decls = grown;
		const_decl_cap = next;
	}
	const_decls[const_decl_n++] = node;
}

static Node *const_unwrap (Node *node) {
	while (node && node->token == token_expression && node->child_kind == CHILD_NODES && node->child.nodes
			&& node->child.nodes->length == 1 && node->value != token_operator) {
		node = node->child.nodes->items[0];
	}
	return node;
}

static Node *const_decl_of (Node *use) {
	if (!use || use->token != token_identifier) return NULL;
	for (size_t i = 0; i < const_decl_n; i++) {
		Node *decl = const_decls[i];
		if (use->global) {
			if (decl->state == 0 && decl->index == use->index && decl->value == use->value) return decl;
		} else if (decl->index == use->index && decl->frame == (use->target ? use->target : use->frame)) {
			return decl;
		}
	}
	return NULL;
}

static int const_writes (int64_t props) {
	return token_assignee(props) || props == token_initialize || props == token_increment || props == token_decrement
		|| props == token_for_in || props == token_for_of;
}

static void const_collect (Node *node) {
	if (!node) return;
	if (node->token == token_identifier && node->types == TYPE_DECLARED) const_decl_add(node);
	if (node->child_kind == CHILD_NODES && node->child.nodes) {
		for (size_t i = 0; i < node->child.nodes->length; i++) const_collect(node->child.nodes->items[i]);
	}
	if (node->superclass) const_collect(node->superclass);
}

static int const_alias_pass (Node *node) {
	int changed = 0;
	if (!node) return 0;
	if (node->token == token_expression && node->value == token_operator && node->child_kind == CHILD_NODES
			&& node->child.nodes && node->child.nodes->length > 1
			&& (node->props == token_initialize || node->props == token_assignment)) {
		Node *lhs = const_unwrap(node->child.nodes->items[0]);
		Node *rhs = const_unwrap(node->child.nodes->items[1]);
		if (lhs && lhs->token == token_identifier && rhs && rhs->token == token_identifier && rhs->frozen) {
			Node *decl = lhs->types == TYPE_DECLARED ? lhs : const_decl_of(lhs);
			if (decl && !decl->frozen) {
				decl->frozen = 1;
				changed = 1;
			}
		}
	}
	if (node->child_kind == CHILD_NODES && node->child.nodes) {
		for (size_t i = 0; i < node->child.nodes->length; i++) changed |= const_alias_pass(node->child.nodes->items[i]);
	}
	if (node->superclass) changed |= const_alias_pass(node->superclass);
	return changed;
}

static void const_copy_frozen (Node *node) {
	if (!node) return;
	if (node->token == token_identifier && node->types != TYPE_DECLARED) {
		Node *decl = const_decl_of(node);
		if (decl && decl->frozen) node->frozen = 1;
	}
	if (node->child_kind == CHILD_NODES && node->child.nodes) {
		for (size_t i = 0; i < node->child.nodes->length; i++) const_copy_frozen(node->child.nodes->items[i]);
	}
	if (node->superclass) const_copy_frozen(node->superclass);
}

static void const_reject_id (Node *id, const char *message) {
	id = const_unwrap(id);
	if (id && id->token == token_identifier && id->constant && id->types != TYPE_DECLARED) report_node(message, id);
}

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

static void const_check (Node *node) {
	if (!node) return;
	if (node->token == token_expression && node->value == token_operator && node->child_kind == CHILD_NODES && node->child.nodes
			&& node->child.nodes->length) {
		Node *lhs = node->child.nodes->items[0];
		if (const_writes(node->props) || node->props == token_assignment_properties
				|| node->props == token_assignment_properties_optional || node->props == token_assignment_membership) {
			const_reject_write(lhs);
		}
	}
	if ((node->props == token_for_in || node->props == token_for_of || node->value == token_for_in || node->value == token_for_of)
			&& node->child_kind == CHILD_NODES && node->child.nodes && node->child.nodes->length) {
		Node *head = node->child.nodes->items[0];
		if (head && head->child_kind == CHILD_NODES && head->child.nodes && head->child.nodes->length) {
			const_reject_id(head->child.nodes->items[0], "constant binding cannot be reassigned");
		} else {
			const_reject_id(head, "constant binding cannot be reassigned");
		}
	}
	if (node->child_kind == CHILD_NODES && node->child.nodes) {
		for (size_t i = 0; i < node->child.nodes->length; i++) const_check(node->child.nodes->items[i]);
	}
	if (node->superclass) const_check(node->superclass);
}

static void parse_constants (Node *child) {
	const_decls = NULL;
	const_decl_n = 0;
	const_decl_cap = 0;
	const_collect(child);
	while (const_alias_pass(child)) {}
	const_copy_frozen(child);
	const_check(child);
}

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
