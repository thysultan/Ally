/* Port of src/Parser.js. Function names match the JavaScript. Where the JavaScript evaluates
 * several calls in one expression, each call is sequenced into a temporary in the same order,
 * because C leaves argument evaluation order unspecified. Only the parts of the tree that the
 * compiler reads are kept; see js.h. */
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "js.h"

#define TOKEN_SUPER (-678666376LL) /* token_hash('super'), the binding injected into subclass bodies */

/* ------------------------------------------------------------------ helpers */

/* switch key: strict equality with integer case labels. Non-numbers match no case. */
static long long sw (Value v) {
	if (v.kind != K_NUM || isnan(v.as.n)) return LLONG_MIN;
	return (long long)v.as.n;
}

/* a == b, JavaScript loose equality */
static int leq (Value a, Value b) {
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

/* a === b, JavaScript strict equality */
static int same (Value a, Value b) {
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

/* a field read through ?. : undefined when the base is undefined or null */
static Value opt_field (Value v, size_t offset) {
	Node *n = node_opt(v);
	return n ? *(Value *)((char *)n + offset) : V_undef();
}
#define OPT(v, field) opt_field((v), offsetof(Node, field))

/* a node, throwing like JavaScript when the base is not a node */
#define GET(v) node_of(v)

/* value.length through ?. for arrays and strings */
static Value opt_length (Value v) {
	if (v.kind == K_ARR) return V_num((double)v.as.a->length);
	if (v.kind == K_STR) return V_num((double)v.as.s->length);
	return V_undef();
}

/* token_property / token_priority / token_argument take a number, and undefined arrives as NaN */
static int is_property (Value v) {
	return token_property(dbl(v)) != 0;
}

static Value arr1 (Value a) {
	Arr *arr = arr_new();
	arr_push(arr, a);
	return V_arr(arr);
}

static Value arr2 (Value a, Value b) {
	Arr *arr = arr_new();
	arr_push(arr, a);
	arr_push(arr, b);
	return V_arr(arr);
}

static Value arr3 (Value a, Value b, Value c) {
	Arr *arr = arr_new();
	arr_push(arr, a);
	arr_push(arr, b);
	arr_push(arr, c);
	return V_arr(arr);
}

static Value arr0 (void) {
	return V_arr(arr_new());
}

/* child.child.push(value) for a node's child array */
static void push (Value array, Value value) {
	arr_push(arr_of(array), value);
}

/* src/Parser.js parse_report: throws an error with the message ally: <message> */
static void report (const char *message) {
	char buffer[512];
	snprintf(buffer, sizeof buffer, "ally: %s", message);
	js_throw(buffer);
}

/* report with an identifier name appended, i.e `unknown module ${name}` */
static void report_name (const char *prefix, Text *name) {
	unsigned char *bytes = NULL;
	size_t count = text_to_utf8(js_arena, *name, &bytes);
	size_t prefix_length = strlen(prefix);
	char *buffer = arena_alloc(js_arena, prefix_length + count + 16);
	memcpy(buffer, "ally: ", 6);
	memcpy(buffer + 6, prefix, prefix_length);
	memcpy(buffer + 6 + prefix_length, bytes, count);
	buffer[6 + prefix_length + count] = 0;
	js_throw(buffer);
}

/* String.prototype.join('') on an array of strings */
static Text *join_text (Arr *items) {
	for (size_t i = 0; i < items->length; i++) {
		if (items->items[i].kind != K_STR) js_throw("ally: TypeError: join expects strings");
	}
	Text *joined = text_make(NULL, 0);
	for (size_t i = 0; i < items->length; i++) {
		joined = text_concat(joined, items->items[i].as.s);
	}
	return joined;
}

/* src/Lexer.js state_modules: builtin modules and their members */
static const char *sys_members[] = {"console", NULL};
static const char *net_members[] = {"stringify", NULL};
static const char *math_members[] = {"random", "abs", "ceil", "floor", "round", "sign", "trunc", "sqrt", "cbrt", "log", "cos", "cosh", "sin", "tan", "max", "min", "hypot", NULL};

static const char **module_members (Text *name) {
	if (text_eq(name, "sys")) return sys_members;
	if (text_eq(name, "net")) return net_members;
	if (text_eq(name, "math")) return math_members;
	return NULL;
}

static int starts_with (Text *text, const char *prefix) {
	size_t length = strlen(prefix);
	if (text->length < length) return 0;
	for (size_t i = 0; i < length; i++) {
		if (text->units[i] != (unsigned char)prefix[i]) return 0;
	}
	return 1;
}

static int text_in_list (const char **list, Text *text) {
	for (size_t i = 0; list[i]; i++) {
		if (text_eq(text, list[i])) return 1;
	}
	return 0;
}

/* ------------------------------------------------------------------ prototypes */

static Value parse_number (Value value);
static Value parse_string (Value value, Value props, Value child);
static Value parse_variable (Value value);
static Value parse_template (Value value, Value props, Value child);
static Value parse_identity (Value value, Value props, Value child);
static Value parse_operator (Value value, Value props, Value child);
static Value parse_function (Value value, Value props, Value child);
static Value parse_statement (Value value, Value props, Value child);
static Value parse_procedure (Value value, Value props, Value child);
static Value parse_operation (Value value, Value props, Value child);
static Value parse_expression (Value value, Value props, Value child);
static Value parse_substrings (Value value, Value props, Value child);
static Value parse_subroutine (Value value, Value props, Value child);
static Value parse_literal (Value value, Value child);
static Value parse_property (Value value, Value child);
static Value parse_indexation (Value value, Value child, Value right, Value props);
static Value parse_invocation (Value value, Value child, Value right, Value props);
static Value dispatch_keyword (Value value, Value child);
static Value parse_node (void);
static Value parse_peek (void);
static Value parse_next (void);
static Value parse_prev (Value value);
static Value parse_scan (Value value, Value child);
static Value parse_collection (Value value, Value props, Value child);
static Value parse_dispatch (Value value, Value child, Value right, Value props);
static Value parse_priority (Value value, Value child, Value right, Value props);
static Value parse_children (Value value, Value child, Value right, Value props);
static Value parse_identifier (Value value, Value child, Value right, Value props);
static Value parse_identifiee (Value value, Value child, Value right, Value props);
static void parse_parameters (Value value, Value child, Value right, Value props);
static Value parse_keywords (Value value, Value child, Value right, Value props);
static Value parse_typings (Value value, Value child, Value right, Value props);
static Value parse_bare_function (Value props);
static Value parse_lambda (Value value, Value child, Value right, Value props);
static void parse_separate (Value value, Value child, Value right, Value props);
static Value parse_specifier (Value child);
static Node *parse_verify (double value, Node *child, Node *frame, Arr *stack, double index, double count, double state, Node *scope, Arr *queue);
static Node *parse_lookup (double value, Node *child, Node *frame, Arr *stack, double index, double count, double state, Node *scope);
static Value parse_super (Node *child, Node *frame);
static void parse_export (Node *frame);
static void parse_import (double value, Node *child, Node *frame);

/* ------------------------------------------------------------------ scan */

static Value parse_node (void) {
	return parse_scan(V_num((double)lexer_char(0)), V_null());
}

static Value parse_peek (void) {
	Value current = lexer_next_get();
	if (!truthy(current)) {
		current = lexer_next_set(parse_node());
	}
	return current;
}

static Value parse_next (void) {
	Value value = parse_peek();
	lexer_next_set(V_null());
	return value;
}

static Value parse_prev (Value value) {
	return lexer_next_set(value);
}

/* lexer_move(value) and return the node the caller already holds */
static Value move_v (Value value) {
	lexer_move(0);
	return value;
}

static Value parse_scan (Value value, Value child) {
	(void)child;
	switch (sw(value)) {
		/* ] } ) \0 */
		case 93: case 125: case 41: case 0:
			return V_undef();
		/* [ { ( */
		case 91: case 123: case 40: {
			double ch = dbl(value);
			lexer_move(ch);
			Value collection = parse_collection(V_num(ch), value, arr0());
			return move_v(collection);
		}
		/* @ */
		case 64:
			lexer_move(dbl(value));
			return parse_node();
		/* \t \n \s */
		case 9: case 10: case 32:
			lexer_whitespace(lexer_move(dbl(value)));
			return parse_node();
		/* " ' and the continuation after an interpolation */
		case 34: case 39: case -34: case -39: {
			double quote = dbl(value) < 0 ? -dbl(value) : lexer_move(dbl(value));
			double start = (double)state_index;
			Value parts = arr0();
			double result = lexer_template(quote, start, arr_of(parts));
			return parse_template(V_num(result), V_num(start), parts);
		}
		/* # */
		case 35:
			state_caret = 0;
			return parse_number(V_num(lexer_number(0)));
		/* / */
		case 47:
			if (lexer_comment(lexer_look(1))) {
				return parse_node();
			}
			/* a '/' that starts no comment is an operator: the JavaScript falls through to default */
			break;
		default:
			break;
	}

	if (lexer_numb(dbl(value))) {
		state_caret = 0;
		return parse_number(V_num(lexer_number(0)));
	} else if (lexer_word(dbl(value))) {
		double start = (double)state_index;
		double hash = lexer_identity(0, start, 0);
		return parse_identity(V_num(hash), V_num(start), V_num((double)state_index));
	} else {
		double start = (double)state_index;
		double hash = lexer_operator(0, start, 0);
		return parse_operator(V_num(hash), V_num(start), V_num((double)state_index));
	}
}

/* ------------------------------------------------------------------ node */

static Value parse_number (Value value) {
	return lexer_node(NUM(token_literal), NUM(token_number), V_num((double)state_caret), value);
}

static Value parse_string (Value value, Value props, Value child) {
	(void)value;
	return lexer_node(NUM(token_literal), NUM(token_string), V_num((double)state_index - dbl(props) - 1), child);
}

static Value parse_variable (Value value) {
	return lexer_node(NUM(token_literal), NUM(token_variable), value, value);
}

static Value parse_template (Value value, Value props, Value child) {
	if (dbl(value) < 0) {
		Value string = parse_string(value, props, child);
		return parse_substrings(value, props, string);
	}
	return parse_string(value, props, child);
}

static Value parse_identity (Value value, Value props, Value child) {
	double hash = dbl(value);
	Value token = V_num(token_identity(hash));
	Value identify = V_num(token_identify(hash));
	Text *name = lexer_subs(dbl(props), dbl(child));
	return lexer_node(token, NUM(token_identifier), identify, V_str(name));
}

static Value parse_operator (Value value, Value props, Value child) {
	(void)props;
	(void)child;
	return lexer_node(NUM(token_operator), NUM(token_operator), value, V_num(0));
}

static Value parse_function (Value value, Value props, Value child) {
	(void)value;
	(void)props;
	return lexer_node(NUM(token_literal), NUM(token_function), NUM(token_enviroment), child);
}

static Value parse_statement (Value value, Value props, Value child) {
	return lexer_node(NUM(token_statement), value, props, child);
}

static Value parse_procedure (Value value, Value props, Value child) {
	(void)props;
	Value statement = parse_statement(value, value, child);
	return lexer_node(NUM(token_subroutine), NUM(token_enviroment), value, arr1(statement));
}

static Value parse_operation (Value value, Value props, Value child) {
	(void)value;
	return lexer_node(NUM(token_expression), NUM(token_operator), props, child);
}

static Value parse_expression (Value value, Value props, Value child) {
	return lexer_node(NUM(token_expression), value, props, child);
}

static Value parse_substrings (Value value, Value props, Value child) {
	(void)props;
	Value first = parse_node();
	Value second = parse_scan(value, child);
	Value operation = parse_operation(value, NUM(token_addition), arr2(first, second));
	return lexer_node(NUM(token_expression), NUM(token_operator), NUM(token_addition), arr2(child, operation));
}

static Value parse_subroutine (Value value, Value props, Value child) {
	return lexer_node(NUM(token_subroutine), value, props, child);
}

/* Reads children up to a closing bracket, then wraps them in a node whose token is the bracket. */
static Value parse_collection (Value value, Value props, Value child) {
	Arr *children = arr_of(child);
	while (truthy(value = parse_next())) {
		value = parse_dispatch(props, value, value, props);
		if (truthy(value)) {
			arr_push(children, value);
		}
	}
	return lexer_node(props, props, props, child);
}

/* ------------------------------------------------------------------ parse */

Value parse_program (double value, Value child) {
	(void)child;
	Value collection = parse_collection(V_num(0), NUM(token_subroutine), arr0());
	Node *root = node_of(collection);
	parse_verify(value, root, root, arr_of(arr0()), 0, 0, 0, root, arr_of(arr0()));
	return collection;
}

static Value parse_literal (Value value, Value child) {
	Node *node = node_of(child);
	if (sw(node->token) == token_literal) {
		value = node->value;
	}
	node->types = value;
	return child;
}

static Value parse_typings (Value value, Value child, Value right, Value props) {
	/* a type keyword used as a binding name i.e str str = '' */
	if (leq(OPT(right, token), NUM(token_typings)) && !veq_num(value, (double)token_function) && !veq_num(value, (double)token_definite) && !leq(OPT(parse_peek(), token), NUM(token_expression))) {
		Node *target = node_of(right);
		target->token = NUM(token_identifier);
		target->value = NUM(token_identifier);
	}

	/* anonymous functions i.e fun (var a) {}, fun var a, var b {} or fun {} */
	if (veq_num(value, (double)token_function)) {
		switch (sw(OPT(right, token))) {
			case token_expression: {
				Value peek = parse_peek();
				long long kind = sw(OPT(peek, token));
				if (kind == token_subroutine) {
					Value next = parse_peek();
					return parse_identifier(props, right, next, props);
				}
				if (kind == token_operator) {
					Value next = parse_peek();
					if (leq(GET(next)->props, NUM(token_direction))) {
						Value again = parse_peek();
						return parse_identifier(props, right, again, props);
					}
				}
				break;
			}
			case token_typings:
			case token_subroutine:
				parse_prev(right);
				return parse_bare_function(props);
			default:
				break;
		}
	}

	switch (sw(OPT(right, token))) {
		case token_literal:
		case token_expression:
			return parse_operation(value, value, arr2(child, right));
		case token_identifier: {
			GET(right)->types = value;
			switch (sw(value)) {
				case token_function:
				case token_definite: {
					Value superclass = V_null();
					if (veq_num(value, (double)token_definite) && leq(OPT(parse_peek(), props), NUM(token_extends))) {
						parse_next();
						superclass = parse_next();
					}
					child = parse_peek();
					if (truthy(child)) {
						switch (sw(GET(child)->token)) {
							case token_expression: {
								Value next = parse_next();
								child = parse_dispatch(props, next, child, NUM(token_properties));
								break;
							}
							case token_subroutine: {
								Value expression = parse_expression(NUM(token_expression), props, arr0());
								child = parse_identifier(props, expression, child, props);
								break;
							}
							/* parameters without parentheses, i.e fun name var a, var b { ... } */
							case token_typings:
							case token_identifier:
								child = parse_bare_function(props);
								break;
							/* no parameters i.e fun name => expr */
							case token_operator:
								if (leq(GET(child)->props, NUM(token_direction))) {
									child = parse_bare_function(props);
								}
								break;
							default:
								break;
						}

						switch (sw(GET(child)->value)) {
							case token_function: {
								if (truthy(superclass)) {
									Node *fn = node_of(child);
									fn->superclass = superclass;
									/* bind `super` to the parent instance (set in rax before the subclass body runs) */
									Value supId = lexer_node(NUM(token_identifier), NUM(token_identifier), NUM(TOKEN_SUPER), V_str(text_ascii("super")));
									node_of(supId)->types = NUM(token_variable);
									Node *body = node_of(arr_get(arr_of(fn->child), 1));
									arr_unshift(arr_of(body->child), supId);
								}
								return parse_operation(value, NUM(token_assignment), arr2(right, child));
							}
							default:
								parse_prev(child);
						}
					}
					break;
				}
				/* array annotation i.e int arr[] = [1, 2] */
				default: {
					Value peek = parse_peek();
					if (leq(OPT(peek, token), NUM(token_membership))) {
						Value length = opt_length(GET(parse_peek())->child);
						if (!truthy(length)) {
							parse_next();
						}
					}
					break;
				}
			}
			break;
		}
		case token_operator:
			if (leq(GET(right)->props, NUM(token_iterable))) {
				Value id = parse_next();
				if (leq(OPT(id, token), NUM(token_identifier))) {
					GET(id)->types = value;
					return parse_operation(value, NUM(token_iterable), arr2(right, id));
				}
			}
			report("invalid variable");
			break;
		case token_membership:
		case token_subroutine:
			parse_identifiee(value, right, right, props);
			break;
		default:
			report("invalid variable");
			break;
	}

	return right;
}

/* function literal from parameters that have no parentheses, the parameters are read up to the body */
static Value parse_bare_function (Value props) {
	Value params = lexer_node(NUM(token_expression), NUM(token_expression), NUM(token_expression), arr0());
	for (;;) {
		Value peek = parse_peek();
		if (!(truthy(peek) && !leq(GET(peek)->token, NUM(token_subroutine)) && !leq(GET(peek)->props, NUM(token_direction)))) {
			break;
		}
		Value next = parse_next();
		Value entry = parse_dispatch(NUM(token_expression), next, V_null(), NUM(token_expression));
		if (truthy(entry)) {
			push(GET(params)->child, entry);
		}
	}

	Value body;
	Value peek = parse_peek();
	if (leq(OPT(peek, props), NUM(token_direction))) {
		/* expression body i.e fun name var a => a */
		Value first = parse_next();
		if (truthy(first)) {
			Value next = parse_next();
			first = parse_dispatch(NUM(token_expression), next, V_null(), NUM(token_expression));
		}
		body = parse_subroutine(props, props, arr1(first));
	} else {
		body = parse_next();
	}

	/* same shape as the parenthesized form, see parse_identifier */
	GET(params)->props = NUM(token_parameters);
	parse_parameters(NUM(token_parameters), params, body, props);
	Node *bodyNode = node_of(body);
	bodyNode->token = NUM(token_expression);
	bodyNode->props = NUM(token_expression);
	bodyNode->value = NUM(token_expression);
	return parse_function(V_undef(), NUM(token_expression), arr2(params, body));
}

/* a default parameter without parentheses i.e var f = a = 1 => a is var f = (a = 1) => a */
static Value parse_lambda (Value value, Value child, Value right, Value props) {
	Value parent = V_null();
	Value node = child;
	for (;;) {
		Value second = V_undef();
		Value nodeChild = OPT(node, child);
		if (nodeChild.kind == K_ARR && nodeChild.as.a->length > 1) {
			second = nodeChild.as.a->items[1];
		}
		if (!leq(OPT(second, value), NUM(token_operator))) {
			break;
		}
		Node *current = node_of(node);
		Node *pair = node_of(arr_get(arr_of(current->child), 1));
		if (!leq(pair->props, NUM(token_assignment))) {
			break;
		}
		parent = node;
		node = arr_get(arr_of(current->child), 1);
	}

	Node *candidate = node_of(node);
	if (!leq(candidate->value, NUM(token_operator)) || !leq(candidate->props, NUM(token_assignment)) || !leq(node_of(arr_get(arr_of(candidate->child), 0))->token, NUM(token_identifier))) {
		return V_undef();
	}

	Value params = parse_expression(NUM(token_expression), value, arr1(node));
	Value first = parse_next();
	Value bodyArg = first;
	if (truthy(first)) {
		bodyArg = parse_next();
	}
	Value body = parse_dispatch(value, bodyArg, right, props);
	Value after = parse_peek();
	Value prev = parse_prev(body);
	Value subroutine = parse_subroutine(value, value, arr1(prev));
	Value lambda = parse_identifier(value, params, subroutine, props);
	parse_prev(after);
	if (truthy(parent)) {
		arr_set(arr_of(node_of(parent)->child), 1, lambda);
		return child;
	}
	return lambda;
}

/* keywords are plain names after . i.e o.str */
static Value parse_property (Value value, Value child) {
	if (is_property(value) && OPT(child, child).kind == K_STR) {
		GET(child)->token = NUM(token_identifier);
		GET(child)->value = NUM(token_identifier);
	}
	return child;
}

static Value parse_dispatch (Value value, Value child, Value right, Value props) {
	(void)right;
	Value children = parse_children(value, child, child, props);
	Value peek = parse_peek();
	return parse_priority(value, children, peek, props);
}

static Value parse_children (Value value, Value child, Value right, Value props) {
	(void)right;
	switch (sw(OPT(child, token))) {
		case token_literal:
			return parse_literal(value, child);
		case token_typings: {
			Value childProps = GET(child)->props;
			Value next = parse_next();
			return parse_typings(childProps, child, next, props);
		}
		case token_keyword:
			return parse_keywords(GET(child)->props, child, child, value);
		case token_operator:
			return parse_priority(value, child, child, props);
		case token_expression:
		case token_identifier: {
			Value peek = parse_peek();
			return parse_identifier(value, child, peek, props);
		}
		case token_membership:
		case token_subroutine:
			switch (sw(props)) {
				case token_membership:
				case token_expression:
					GET(child)->types = GET(child)->token;
					/* index into a literal i.e [5, 6][1] */
					if (leq(OPT(parse_peek(), token), NUM(token_membership))) {
						Value peek = parse_peek();
						return parse_identifier(value, child, peek, props);
					}
					break;
				default:
					break;
			}
			return child;
		default:
			return child;
	}
}

static Value parse_priority (Value value, Value child, Value right, Value props) {
	int enter = 0;
	long long rightValue = sw(OPT(right, value));
	if (rightValue == token_identifier) {
		if (leq(GET(right)->token, NUM(token_operator))) {
			if (is_property(value)) {
				GET(child)->token = NUM(token_identifier);
				return parse_children(value, child, child, props);
			}
			enter = 1;
		}
	} else if (rightValue == token_operator) {
		enter = 1;
	}
	if (!enter) {
		return child;
	}

	/* the keyword prefix of an operator is the operator's context */
	if (sw(props) == token_keyword) {
		value = props;
	}
	props = GET(right)->props;

	switch (sw(props)) {
		case token_terminate:
		case token_separator:
			if (!same(child, right)) {
				if (!leq(value, props)) {
					switch (sw(value)) {
						case token_keyword: {
							child = parse_expression(NUM(token_expression), props, arr1(child));
							parse_separate(value, child, right, props);
							break;
						}
						/* only consume ,/; at collection level so operators inside a `for` header leave `,` for parse_separate */
						case token_expression:
						case token_membership:
						case token_subroutine:
							parse_next();
							break;
						default:
							break;
					}
				}
			} else {
				Value prev = parse_prev(right);
				value = NUM(token_expression);
				return parse_expression(value, value, arr1(prev));
			}
			break;
		default:
			if (same(child, right)) {
				/* spread and => take the whole operand i.e ...4..6 is ...(4..6) and => a.b() is => (a.b()) */
				if (leq(props, NUM(token_iterable)) || leq(props, NUM(token_direction))) {
					Value next = parse_next();
					Value operand = parse_dispatch(props, next, child, NUM(token_expression));
					return parse_operation(value, props, arr2(child, operand));
				}
				/* the operand keeps operators that bind tighter i.e sizeof a.b is sizeof (a.b), -a.b is -(a.b) */
				Value next = parse_next();
				Value operandProps = token_priority(dbl(props)) < 28 ? NUM(token_logical_not) : props;
				Value operand = parse_dispatch(operandProps, next, child, NUM(token_expression));
				return parse_operation(value, props, arr2(child, operand));
			}
			switch ((long long)token_argument(dbl(props))) {
				/* infix ... is a range that spreads into arrays i.e [0, 4...6] is [0, 4, 5, 6] */
				case 0:
					if (leq(props, NUM(token_direction))) {
						Value lambda = parse_lambda(value, child, right, props);
						if (truthy(lambda)) {
							Value peek = parse_peek();
							return parse_priority(value, lambda, peek, props);
						}
					}
					if (leq(props, NUM(token_iterable)) && token_priority((double)token_generate) > token_priority(dbl(value))) {
						Value spread = parse_next();
						Value next = parse_next();
						Value rangeEnd = parse_dispatch(NUM(token_generate), next, child, NUM(token_expression));
						Value range = parse_operation(value, NUM(token_generate), arr2(child, rangeEnd));
						Value operand = leq(value, NUM(token_membership)) ? parse_operation(value, props, arr2(spread, range)) : range;
						return parse_dispatch(value, operand, child, props);
					}
					break;
				case 1:
					switch ((long long)lexer_look(-3)) {
						/* \t \n \s */
						case 9: case 10: case 32:
							return child;
						default:
							break;
					}
					{
						Value next = parse_next();
						Value operation = parse_operation(value, props, arr2(child, next));
						return parse_dispatch(value, operation, child, props);
					}
				case 2:
					if (token_priority(dbl(props)) > token_priority(dbl(value)) || (token_priority(dbl(props)) == token_priority(dbl(value)) && token_rightward(dbl(props)))) {
						Value first = parse_next();
						Value operandRight = first;
						if (truthy(first)) {
							Value property = parse_property(props, parse_next());
							operandRight = parse_dispatch(props, property, child, NUM(token_expression));
						}
						Value operation = parse_operation(value, props, arr2(child, operandRight));
						return parse_dispatch(value, operation, child, props);
					}
					break;
				default:
					break;
			}
			break;
	}

	return child;
}

static void parse_separate (Value value, Value child, Value right, Value props) {
	(void)right;
	do {
		value = parse_next();
		if (truthy(value)) {
			Value next = parse_next();
			value = parse_dispatch(props, next, child, NUM(token_expression));
			if (truthy(value)) {
				push(GET(child)->child, value);
			}
		}
	} while (leq(props, OPT(parse_peek(), props)));
}

/* parse_dispatch(value, parse_next(), child, token_keyword), the common keyword continuation */
static Value dispatch_keyword (Value value, Value child) {
	Value next = parse_next();
	return parse_dispatch(value, next, child, NUM(token_keyword));
}

static Value parse_keywords (Value value, Value child, Value right, Value props) {
	switch (sw(value)) {
		case token_do: {
			child = dispatch_keyword(value, child);
			if (truthy(child)) {
				right = parse_next();
				if (truthy(right)) {
					switch (sw(GET(right)->props)) {
						case token_while: {
							right = dispatch_keyword(value, child);
							if (truthy(right)) {
								Value peek = parse_peek();
								if (sw(OPT(peek, props)) == token_else) {
									Value third = dispatch_keyword(value, child);
									return parse_procedure(value, value, arr3(child, right, third));
								}
								return parse_procedure(value, value, arr2(child, right));
							}
							break;
						}
						default:
							break;
					}
				}
			}
			break;
		}

		case token_if:
		case token_for:
		case token_while:
		case token_switch: {
			child = dispatch_keyword(value, child);
			if (truthy(child)) {
				long long childKind = sw(GET(child)->token);
				if (childKind == token_statement || childKind == token_subroutine) {
					right = child;
					child = parse_variable(NUM(token_true));
				}
				/* the default branch, reached by both paths above */
				Value condition = right;
				if (leq(GET(right)->token, NUM(token_keyword))) {
					right = dispatch_keyword(value, child);
					condition = right;
				}
				if (truthy(condition)) {
					Value peek = parse_peek();
					if (sw(OPT(peek, props)) == token_else) {
						Value third = dispatch_keyword(value, child);
						return parse_procedure(value, value, arr3(child, right, third));
					}
					return parse_procedure(value, value, arr2(child, right));
				}
			}
			break;
		}

		case token_case: {
			child = dispatch_keyword(value, child);
			if (truthy(child)) {
				right = dispatch_keyword(value, child);
				if (truthy(right)) {
					if (sw(GET(child)->props) == token_separator) {
						Arr *items = arr_of(GET(child)->child);
						Value mapped = arr0();
						for (size_t i = 0; i < items->length; i++) {
							Value statement = parse_statement(value, value, arr1(items->items[i]));
							push(mapped, statement);
						}
						child = parse_expression(NUM(token_expression), value, mapped);
					}
					Value peek = parse_peek();
					long long peekKind = sw(OPT(peek, props));
					if (peekKind == token_case || peekKind == token_else) {
						Value third = dispatch_keyword(value, child);
						return parse_statement(value, value, arr3(child, right, third));
					}
					return parse_statement(value, value, arr2(child, right));
				}
			}
			break;
		}

		case token_else:
			child = dispatch_keyword(value, child);
			if (truthy(child)) {
				return parse_statement(value, value, arr1(child));
			}
			break;

		case token_try: {
			child = dispatch_keyword(value, child);
			if (truthy(child)) {
				long long childProps = sw(GET(child)->props);
				if (childProps != token_catch && childProps != token_finally) {
					right = dispatch_keyword(value, child);
					if (truthy(right)) {
						switch (sw(GET(right)->props)) {
							case token_catch: {
								Value peek = parse_peek();
								if (sw(OPT(peek, props)) == token_finally) {
									Value third = dispatch_keyword(value, child);
									return parse_procedure(value, value, arr3(child, right, third));
								}
								return parse_procedure(value, value, arr2(child, right));
							}
							case token_finally:
								return parse_procedure(value, value, arr2(child, right));
							default:
								break;
						}
					}
				}
			}
			break;
		}

		case token_catch: {
			long long context = sw(props);
			if (context == token_try || context == token_catch) {
				child = dispatch_keyword(value, child);
				if (truthy(child)) {
					/* a bare catch binding declares it, i.e catch a {} is catch var a {}, catch b = 1 {} is catch var b = 1 {} */
					Value bound = child;
					if (leq(GET(child)->token, NUM(token_expression)) && leq(GET(child)->props, NUM(token_assignment))) {
						bound = arr_get(arr_of(GET(child)->child), 0);
					}
					if (leq(GET(bound)->token, NUM(token_identifier)) && !truthy(GET(bound)->types)) {
						GET(bound)->types = NUM(token_variable);
					}
					long long childKind = sw(GET(child)->token);
					if (childKind == token_statement || childKind == token_subroutine) {
						right = child;
						child = parse_expression(NUM(token_expression), value, arr0());
					}
					Value condition = right;
					if (leq(GET(right)->token, NUM(token_keyword))) {
						right = dispatch_keyword(value, child);
						condition = right;
					}
					if (truthy(condition)) {
						Value peek = parse_peek();
						if (sw(OPT(peek, props)) == token_catch) {
							Value third = dispatch_keyword(value, child);
							return parse_statement(value, value, arr3(child, right, third));
						}
						return parse_statement(value, value, arr2(child, right));
					}
				}
			}
			break;
		}

		case token_finally: {
			child = dispatch_keyword(value, child);
			if (truthy(child)) {
				long long context = sw(props);
				if (context == token_try || context == token_finally) {
					Value peek = parse_peek();
					if (leq(OPT(peek, props), NUM(token_finally))) {
						Value next = dispatch_keyword(value, child);
						return parse_statement(value, value, arr2(child, next));
					}
					return parse_statement(value, value, arr1(child));
				}
			}
			break;
		}

		case token_export: {
			child = parse_next();
			if (truthy(child)) {
				long long childKind = sw(GET(child)->token);
				if (childKind == token_identifier) {
					Value next = dispatch_keyword(value, child);
					child = parse_subroutine(value, value, arr1(next));
					childKind = token_subroutine;
				}
				if (childKind == token_subroutine) {
					GET(child)->types = NUM(token_subroutine);
					Value peek = parse_peek();
					if (leq(OPT(peek, props), NUM(token_from))) {
						parse_next();
						right = parse_next();
						if (truthy(right)) {
							long long rightKind = sw(GET(right)->token);
							if (rightKind == token_literal || rightKind == token_identifier) {
								Value identifiee = parse_identifiee(value, child, right, props);
								Value importStatement = parse_statement(NUM(token_import), NUM(token_import), arr2(right, identifiee));
								/* {...child, child: child.child.filter(...).map(copy)} */
								Node *original = node_of(child);
								Arr *items = arr_of(original->child);
								Value kept = arr0();
								for (size_t i = 0; i < items->length; i++) {
									Node *entry = node_of(items->items[i]);
									if (leq(entry->token, NUM(token_identifier))) {
										push(kept, V_node(node_copy(entry)));
									}
								}
								Node *copy = node_copy(original);
								copy->child = kept;
								return parse_statement(value, value, arr2(importStatement, V_node(copy)));
							}
						}
					} else {
						Value expression = parse_expression(NUM(token_expression), value, arr0());
						return parse_statement(value, value, arr2(expression, child));
					}
				}
			}
			break;
		}

		/* import sys as {console}, import sys as sys, import './file' as {name}, import './file' as name */
		case token_import: {
			child = parse_next();
			if (truthy(child)) {
				long long childKind = sw(GET(child)->token);
				if (childKind == token_literal || childKind == token_identifier) {
					Value next = parse_next();
					if (leq(OPT(next, props), NUM(token_as))) {
						right = parse_next();
						if (truthy(right)) {
							long long rightKind = sw(GET(right)->token);
							if (rightKind == token_identifier || rightKind == token_subroutine) {
								parse_identifiee(value, right, right, props);
								Value specifier = parse_specifier(child);
								return parse_statement(value, value, arr2(specifier, right));
							}
						}
					}
				}
			}
			break;
		}

		case token_throw:
		case token_break:
		case token_return:
		case token_continue: {
			if (veq_num(value, lexer_whitespace(dbl(value)))) {
				child = parse_peek();
				if (truthy(child)) {
					switch (sw(GET(child)->token)) {
						case token_keyword:
							switch (sw(GET(child)->props)) {
								case token_else:
								case token_case:
								case token_catch:
								case token_finally:
									child = right;
									break;
								default:
									break;
							}
							break;
						case token_operator:
							switch (sw(GET(child)->props)) {
								case token_terminate:
								case token_separator:
									child = right;
									parse_next();
									break;
								case token_properties:
									parse_next();
									break;
								default:
									break;
							}
							break;
						default:
							break;
					}
				} else {
					child = right;
				}
			}

			/* the operand is an expression, so its operators bind to it (a keyword would bind nothing) */
			if (same(child, right)) {
				return parse_statement(value, value, arr0());
			}
			Value next = parse_next();
			Value operand = parse_dispatch(NUM(token_expression), next, child, NUM(token_expression));
			return parse_statement(value, value, arr1(operand));
		}

		default:
			break;
	}

	report("keyword syntax");
	return V_undef();
}

static Value parse_indexation (Value value, Value child, Value right, Value props) {
	(void)props;
	/* operands are [container, index], the same order as other operators */
	Arr *indexes = arr_of(GET(right)->child);
	Value accumulated = child;
	for (size_t i = 0; i < indexes->length; i++) {
		Value index = indexes->items[i];
		accumulated = parse_operation(value, NUM(token_membership), arr2(accumulated, index));
	}
	return accumulated;
}

static Value parse_invocation (Value value, Value child, Value right, Value props) {
	(void)value;
	(void)props;
	GET(right)->props = NUM(token_membership);
	return parse_operation(NUM(token_membership), NUM(token_expression), arr2(child, right));
}

static Value parse_identifier (Value value, Value child, Value right, Value props) {
	switch (sw(OPT(right, token))) {
		case token_operator:
			if (sw(props) == token_keyword) {
				break;
			}
			/* parse arrow functions i.e a => ... */
			if (leq(GET(right)->props, NUM(token_direction)) && !leq(value, NUM(token_iterable))) {
				long long childValue = sw(GET(child)->value);
				if (childValue == token_identifier) {
					child = parse_expression(NUM(token_expression), value, arr1(child));
					childValue = token_expression;
				}
				if (childValue == token_expression) {
					/* the body is handed to the function literal as its next token, which displaces the lookahead, so keep the lookahead and restore it after */
					Value skipped = parse_next();
					Value bodyTarget = parse_next();
					(void)skipped;
					Value body = parse_dispatch(value, bodyTarget, right, props);
					Value after = parse_peek();
					Value prev = parse_prev(body);
					Value subroutine = parse_subroutine(value, value, arr1(prev));
					child = parse_identifier(value, child, subroutine, props);
					parse_prev(after);
				}
			}
			break;

		case token_subroutine:
			/* parse functions i.e () {} or (a) {} but avoid keyword prefixed i.e if (a) {} */
			if (leq(GET(child)->value, NUM(token_expression))) {
				if (sw(props) == token_keyword) {
					return child;
				}
				GET(child)->props = NUM(token_parameters);
				parse_parameters(NUM(token_parameters), child, right, props);
				GET(right)->token = NUM(token_expression);
				GET(right)->props = NUM(token_expression);
				GET(right)->value = NUM(token_expression);
				Value next = parse_next();
				return parse_function(V_undef(), NUM(token_expression), arr2(child, next));
			}
			break;

		/* either single access or multiplex access i.e a[0] or a[0,1,2] which is unrolled to a[0][1][2] */
		case token_membership:
			if (is_property(value)) {
				break;
			} else {
				Value next = parse_next();
				Value indexed = parse_indexation(value, child, next, props);
				Value peek = parse_peek();
				return parse_identifier(value, indexed, peek, props);
			}

		/* either method invocation or something else i.e a.b vs a.b() */
		case token_expression:
			if (is_property(value)) {
				break;
			} else {
				Value next = parse_next();
				Value invoked = parse_invocation(value, child, next, props);
				Value peek = parse_peek();
				return parse_identifier(value, invoked, peek, props);
			}

		default:
			break;
	}

	return child;
}

static Value parse_identifiee (Value value, Value child, Value right, Value props) {
	switch (sw(GET(child)->token)) {
		case token_membership:
		case token_subroutine:
			/* a pattern i.e ({a, b = 1}) => a, not an object or array literal */
			GET(child)->token = NUM(token_expression);
			GET(child)->types = V_num(0);
			parse_parameters(value, child, NUM(token_expression), props);
			break;

		case token_identifier:
			if (truthy(value) && !truthy(GET(child)->types)) {
				GET(child)->types = NUM(token_variable);
			}
			break;

		case token_expression:
			switch (sw(GET(child)->props)) {
				/* rest parameter i.e (...args) */
				case token_iterable: {
					Value second = arr_get(arr_of(GET(child)->child), 1);
					parse_identifiee(value, second, right, props);
					break;
				}
				case token_as: {
					Arr *items = arr_of(GET(child)->child);
					for (size_t i = 0; i < items->length; i++) {
						Value entry = items->items[i];
						if (leq(GET(entry)->token, NUM(token_identifier))) {
							right = entry;
						} else {
							return V_undef();
						}
					}
					/* the JavaScript reads `index` here, which is not defined in this function: a ReferenceError */
					js_throw("ally: ReferenceError: index is not defined");
					break;
				}
				case token_initialize:
				case token_assignment:
					GET(child)->props = NUM(token_assignment_optional);
					/* falls through to the assignee check, as the JavaScript does */
					if (token_assignee(GET(child)->props)) {
						Value item = arr_get(arr_of(GET(child)->child), dbl(value) - dbl(value));
						parse_identifiee(value, item, right, props);
					}
					break;
				default:
					if (token_assignee(GET(child)->props)) {
						Value item = arr_get(arr_of(GET(child)->child), dbl(value) - dbl(value));
						parse_identifiee(value, item, right, props);
					}
					break;
			}
			break;

		default:
			break;
	}

	return child;
}

static void parse_parameters (Value value, Value child, Value right, Value props) {
	Arr *items = arr_of(GET(child)->child);
	for (size_t i = 0; i < items->length; i++) {
		parse_identifiee(value, items->items[i], right, props);
	}
}

/* ------------------------------------------------------------------ verify */

static Node *parse_verify (double value, Node *child, Node *frame, Arr *stack, double index, double count, double state, Node *scope, Arr *queue) {
	Arr *items = arr_of(child->child);
	for (size_t i = 0; i < items->length; i++) {
		Node *entry = node_of(items->items[i]);
		entry->frame = V_node(frame);
		entry->scope = V_node(scope);
		entry->state = V_num(state);
		entry->stack = V_num(count);
		entry->index = V_num(count - dbl(frame->stack));

		switch (sw(entry->token)) {
			/* the type keyword of a cast i.e int(x) */
			case token_typings:
				break;

			case token_literal:
				if (sw(entry->value) == token_function) {
					push(V_arr(queue), V_node(entry));
					if (truthy(entry->superclass)) {
						Node *superclass = node_of(entry->superclass);
						superclass->frame = V_node(frame);
						superclass->scope = V_node(scope);
						superclass->state = V_num(state);
						if (!parse_lookup(value, superclass, frame, stack, 0, count, state, scope)) {
							report_name("unknown superclass ", superclass->child.kind == K_STR ? superclass->child.as.s : text_ascii(""));
						}
					}
					if (index) {
						switch (sw(child->props)) {
							case token_initialize:
							case token_assignment: {
								Node *first = node_of(arr_get(arr_of(child->child), 0));
								Value declared = first->declared;
								if (!truthy(declared)) {
									declared = first->types;
								}
								/* convert classes to functions that return an object i.e def bar (a) { var b = a } is converted to fun bar (a) return {a, b: a} */
								if (sw(declared) == token_definite) {
									Node *target = node_of(arr_get(arr_of(entry->child), index));
									target->types = NUM(token_subroutine);
									entry->types = NUM(token_subroutine);
								}
								break;
							}
							default:
								break;
						}
					}
				}
				break;

			case token_operator:
				break;

			case token_identifier: {
				int skip = 0;
				if (!truthy(entry->types)) {
					/* ignore if a property access i.e access.property */
					if (index && (is_property(child->props) || is_property(V_num(-dbl(child->props))))) {
						skip = 1;
					} else if (parse_lookup(value, entry, frame, stack, 0, count, state, scope)) {
						/* found variable, if object namespace convert i.e {a, b, c} to {a: a, b: b, c: c} */
						if (leq(child->types, NUM(token_subroutine))) {
							Node *copy = node_copy(entry);
							copy->index = V_num(index);
							copy->state = V_num(state);
							copy->global = V_bool(0);
							entry = copy;
							Value existing = arr_get(arr_of(child->child), index);
							Value operation = parse_operation(V_node(entry), NUM(token_assignment), arr2(V_node(entry), existing));
							arr_set(arr_of(child->child), index, operation);
						} else {
							skip = 1;
						}
					} else if (entry->child.kind == K_STR && text_eq(entry->child.as.s, "super") && truthy(parse_super(entry, frame))) {
						skip = 1;
					} else {
						/* only error if not implicit assignment, i.e a = 1 is valid if a is not in any scope; a is created within scope i.e a = 1 converted to var a = 1 */
						switch (sw(child->props)) {
							/* for step of children {} assigns step each iteration */
							case token_for_in:
							case token_for_of:
							case token_initialize:
							case token_assignment:
								if (!index) {
									entry->value = V_num(value + dbl(entry->index));
									break;
								}
								report("undefined variable");
								break;
							default:
								report("undefined variable");
								break;
						}
					}
				} else if (parse_lookup(value, entry, frame, stack, leq(child->types, NUM(token_subroutine)) ? dbl(frame->stack) : count, count, state, scope)) {
					skip = 1;
				} else {
					/* value is the stack reference offset of the current module */
					entry->value = V_num(value + dbl(entry->index));
				}

				if (!skip) {
					entry->declared = entry->types;
					/* stack[count++] = entry.types = entry */
					entry->types = V_node(entry);
					arr_set(stack, count, V_node(entry));
					count += 1;
				}
				break;
			}

			case token_subroutine:
				parse_verify(value, entry, entry, stack, 0, count, state + 1, scope, arr_of(arr0()));
				break;

			default: {
				switch (sw(entry->props)) {
					/* upgrade reference identifier to declaration */
					case token_as:
						parse_identifiee(V_num(value), V_node(entry), V_node(child), V_num(value));
						break;
					case token_in:
					case token_of:
						/* upgrade to special in/of operator used in for statements i.e for var a in b {} */
						if (leq(child->props, NUM(token_for))) {
							entry->props = V_num(-dbl(entry->props));
						}
						/* falls through */
					case token_initialize:
					case token_assignment:
					case token_assignment_optional: {
						Node *first = node_of(arr_get(arr_of(entry->child), 0));
						switch (sw(first->value)) {
							/* update destructuring syntax i.e {a, b} = c */
							case token_membership:
							case token_subroutine:
								entry->value = entry->props;
								parse_identifiee(V_num(0), V_node(first), V_node(child), entry->value);
								break;
							/* a = 1 */
							case token_identifier:
								switch (sw(child->types)) {
									/* upgrade assignment identifier to declaration if not already */
									case token_subroutine:
										if (!truthy(first->types)) {
											first->types = NUM(token_variable);
										}
										break;
									default:
										break;
								}
								break;
							default:
								break;
						}
						break;
					}
					case token_export:
						parse_export(frame);
						break;
					case token_import:
						parse_import(value, entry, frame);
						break;
					case token_membership:
					case token_properties:
					case token_properties_optional:
						/* if the left hand side of an assigment variant */
						if (token_assignee(child->props) && index == 0) {
							entry->props = V_num(-dbl(entry->props));
						}
						break;
					default:
						break;
				}

				/* recurse on subexpressions, updating the count after in case where there are more declaration */
				count = dbl(parse_verify(value, entry, frame, stack, 0, count, state, scope, queue)->count);
				break;
			}
		}

		/* mostly 0 or 1 for expressions, where 0 denotes the left hand side of an expression and 1 is the right */
		index += 1;
	}

	if (child == frame) {
		/* traverse into function scopes */
		for (size_t i = 0; i < queue->length; i++) {
			Node *fn = node_of(queue->items[i]);
			/* parameters start at the current count, declarations after the function were counted since it was queued */
			fn->stack = V_num(count);
			parse_verify(value, fn, fn, stack, 0, count, state + 1, fn, arr_of(arr0()));
		}
		child->count = V_num(count - dbl(child->stack));
	} else {
		child->count = V_num(count);
	}
	return child;
}

static Node *parse_lookup (double value, Node *child, Node *frame, Arr *stack, double index, double count, double state, Node *scope) {
	(void)state;
	(void)scope;
	while (count > index) {
		count -= 1;
		Value found = arr_get(stack, count);
		if (!truthy(found)) {
			continue;
		}
		Node *entry = node_of(found);
		if (!leq(child->props, entry->props)) {
			continue;
		}

		/* found reference */
		child->types = V_num(0);
		child->index = entry->index;
		child->state = V_num(dbl(frame->state) - dbl(entry->state));

		/* not a global variable or stack variable i.e is closure/object variable */
		if (truthy(entry->state)) {
			/* if entry is in an outer scope, upgrade its defining frame (and any intermediate frames) to heap-allocated */
			if (!same(entry->frame, V_node(frame))) {
				Value s = V_node(frame);
				while (truthy(s) && !same(s, entry->frame)) {
					s = node_of(s)->frame;
					if (truthy(s)) {
						Node *holder = node_of(s);
						if (!truthy(holder->types)) {
							holder->types = NUM(token_enviroment);
						}
					}
				}
			}
			child->target = entry->frame;
		} else {
			/* offset by the current modules offset */
			child->value = V_num(value + dbl(entry->index));
			child->global = V_bool(1);
		}

		return entry;
	}
	return NULL;
}

/* super in a plain object refers to the enclosing object i.e {fun get var key => super[key]} */
static Value parse_super (Node *child, Node *frame) {
	Value target = frame->frame;
	while (truthy(target) && !leq(node_of(target)->types, NUM(token_subroutine))) {
		target = node_of(target)->frame;
	}
	if (truthy(target)) {
		Value s = V_node(frame);
		while (truthy(s) && !same(s, target)) {
			s = node_of(s)->frame;
			if (truthy(s)) {
				Node *holder = node_of(s);
				if (!truthy(holder->types)) {
					holder->types = NUM(token_enviroment);
				}
			}
		}
		child->target = target;
		child->self = V_bool(1);
	}
	return target;
}

/* top-level export only */
static void parse_export (Node *frame) {
	if (truthy(frame->frame)) {
		report("invalid export");
	}
}

/* top-level import only. Builtin modules are bound by the compiler, nothing is loaded. */
static void parse_import (double value, Node *child, Node *frame) {
	(void)value;
	if (truthy(frame->frame)) {
		report("invalid import");
	}

	Node *spec = node_of(arr_get(arr_of(child->child), 0));
	if (leq(spec->types, NUM(token_builtin))) {
		Text *name = join_text(arr_of(spec->child));
		Node *members = node_of(arr_get(arr_of(child->child), 1));
		Arr *entries = NULL;
		if (!leq(members->token, NUM(token_identifier))) {
			entries = arr_of(members->child);
		}
		const char **known = module_members(name);
		if (!known) {
			js_throw("ally: TypeError: unknown builtin module");
		}
		for (size_t i = 0; entries && i < entries->length; i++) {
			Node *entry = node_of(entries->items[i]);
			if (!(entry->child.kind == K_STR && text_in_list(known, entry->child.as.s))) {
				js_throw("ally: unknown builtin member");
			}
		}
		return;
	}

	Text *path = join_text(arr_of(spec->child));
	if (starts_with(path, "http://") || starts_with(path, "https://")) {
		report("URL imports are not supported");
	}
	if (!state_loader) {
		report("file imports require a loader");
	}
	Loaded loaded = state_loader(path, state_path);

	long idx = -1;
	for (size_t i = 0; i < state_files->length; i++) {
		Value file = state_files->items[i];
		if (file.kind == K_STR && text_equal(file.as.s, loaded.path)) {
			idx = (long)i;
			break;
		}
	}

	if (idx == -1) {
		idx = (long)state_files->length;
		arr_push(state_files, V_str(loaded.path));
		Text savedValue = state_value;
		Value savedChild = state_child;
		double savedToken = state_token;
		long savedIndex = state_index;
		Text *savedPath = state_path;

		state_path = loaded.path;
		lexer_open(loaded.source);
		Node *module = node_of(parse_program(state_count, V_null()));
		state_count += dbl(module->count);

		state_value = savedValue;
		state_child = savedChild;
		state_token = savedToken;
		state_index = savedIndex;
		state_path = savedPath;

		child->module = V_node(module);
		child->first_load = V_bool(1);
	} else {
		child->first_load = V_bool(0);
	}
	child->module_index = V_num((double)idx);
}

/* a builtin module is an identifier, i.e sys. It becomes a literal marked as builtin. */
static Value parse_specifier (Value child) {
	Node *node = node_of(child);
	if (leq(node->token, NUM(token_identifier))) {
		if (node->child.kind != K_STR || !module_members(node->child.as.s)) {
			report_name("unknown module ", node->child.kind == K_STR ? node->child.as.s : text_ascii(""));
		}
		Value name = node->child;
		node->token = NUM(token_literal);
		node->value = NUM(token_string);
		node->types = NUM(token_builtin);
		node->child = arr1(name);
	}
	return child;
}
