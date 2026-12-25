/* Code generator: walks the parsed AST and emits C source text. */
#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "shared.h"

/* ------------------------------------------------------------------ text builder */

typedef struct Buf {
	uint16_t *units;
	size_t length;
	size_t capacity;
} Buf;

static Buf buf_new (void) {
	Buf buf = {NULL, 0, 0};
	return buf;
}

/* Buffers grow on the heap rather than the arena, so outgrown storage is returned instead of kept
 * for the whole compile. A finished Text keeps its storage; nothing appends to a Buf after finish. */
static void put_room (Buf *buf, size_t extra) {
	if (buf->length + extra <= buf->capacity) return;
	size_t next = buf->capacity ? buf->capacity : 64;
	while (next < buf->length + extra) next *= 2;
	uint16_t *units = realloc(buf->units, next * sizeof(uint16_t));
	if (!units) ally_fatal("ally: out of memory");
	buf->units = units;
	buf->capacity = next;
}

static void put (Buf *buf, const char *s) {
	size_t count = strlen(s);
	put_room(buf, count);
	for (size_t i = 0; i < count; i++) buf->units[buf->length++] = (unsigned char)s[i];
}

static void put_text (Buf *buf, Text *text) {
	if (!text || !text->length) return;
	put_room(buf, text->length);
	memcpy(buf->units + buf->length, text->units, text->length * sizeof(uint16_t));
	buf->length += text->length;
}

static void put_i64 (Buf *buf, int64_t n) {
	char s[32];
	snprintf(s, sizeof s, "%" PRId64, n);
	put(buf, s);
}

static Text *finish (Buf *buf) {
	Text *text = arena_alloc(ally_arena, sizeof(Text));
	if (!buf->units) {
		text->units = arena_alloc(ally_arena, sizeof(uint16_t));
	} else if (buf->length < buf->capacity) {
		uint16_t *fitted = realloc(buf->units, (buf->length ? buf->length : 1) * sizeof(uint16_t));
		text->units = fitted ? fitted : buf->units;
	} else {
		text->units = buf->units;
	}
	text->length = buf->length;
	return text;
}

static int64_t max_i64 (int64_t a, int64_t b) {
	return a > b ? a : b;
}

/* ------------------------------------------------------------------ compiler state */

/* Compiled C function bodies, one per function literal, in reservation order. */
static TextList *state_stack = NULL;

/* Number of parameters following a rest parameter in the current parameter list. */
static int64_t state_after = 0;

/* ------------------------------------------------------------------ forward declarations */

static Text *compile_dispatch (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
static Text *compile_statement (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);
static Text *compile_expression (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
static Text *compile_subroutine (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
static Text *compile_membership (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
static Text *compile_identifier (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
static Text *compile_identifier_prologue (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
static Text *compile_identifier_epilogue (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
static Text *compile_identifier_iterator (Node *child);
static Text *compile_identifier_iterable (Node *child, int64_t index);
static Text *compile_identifier_property (Node *child, Node *target);
static Text *compile_literal (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
static Text *compile_literal_number (int64_t value, double child);
static Text *compile_literal_string (Text *child);
static Text *compile_key (Text *name);
static Text *compile_function (Node *child, int64_t index);
static Text *compile_function_iterator (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index, int64_t name);
static Text *compile_children (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
static Text *compile_children_prologue (int64_t value, Node *child, int64_t stack, int64_t index);
static Text *compile_children_epilogue (int64_t value, Node *child);
static Text *compile_children_iterator (int64_t value, Node *child, int64_t stack);
static Text *compile_children_dispatch (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
static int frame_escapes (Node *node);
static int frame_on_stack (int64_t kind, Node *child);
static Text *compile_children_allocate (int64_t value, Node *child, int64_t index, int on_stack);
static Text *compile_children_relocate (int64_t value, int64_t stack, int64_t index);
static Text *compile_destruct (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
static Text *compile_destruct_iterator (int64_t value, Node *child, int64_t stack);
static Text *compile_destruct_dispatch (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
static Text *compile_operator (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);
static Text *compile_operator_epilogue (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
static Text *compile_operator_dispatch (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
static Text *compile_operator_iterable (int64_t value, int64_t index);
static Text *compile_operator_generate (Node *frame);
static Text *compile_operator_property (Node *child);
static Text *compile_else (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
static Text *compile_if (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);
static Text *compile_switch (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);
static Text *compile_case (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);
static Text *compile_range (void);
static Text *compile_do (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);
static Text *compile_while (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);
static Text *compile_for (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);
static Text *compile_for_prologue (int64_t value, Node *child, Node *frame, int64_t stack);
static Text *compile_for_epilogue (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);
static Text *compile_for_condition (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
static Text *compile_for_iteration (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
static Text *compile_break (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);
static Text *compile_continue (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);
static Text *compile_return (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);
static Text *compile_throw (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);
static Text *compile_try (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);
static Text *compile_catch (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);
static Text *compile_catch_binding (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
static Text *compile_catch_body (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
static Text *compile_finally (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);
static Text *compile_imports (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);
static Text *compile_imports_binding (int64_t value, Node *child, Node *frame, int64_t stack);
static Text *compile_export (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);
static Text *compile_assemble (Text *body);

/* ------------------------------------------------------------------ program and dispatch */

/* The body of main, kept for compile_part */
static Text *state_body;

Text *compile_program (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	(void)frame;
	if (!state_stack) state_stack = texts_new();
	Text *body = compile_dispatch(value, child, NULL, stack, index);
	state_count += node_req(child)->count;
	state_body = body;
	return compile_assemble(body);
}

static Text *compile_dispatch (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	if (!child) return text_ascii("");
	switch (child->token) {
		case token_literal:
			return compile_literal(child->value, child, frame, stack, index);
		case token_operator:
			return compile_literal(child->props, child, frame, stack, index);
		case token_statement:
			return compile_statement(child->value, nodes_req(child), child, stack, index);
		case token_subroutine:
			return compile_subroutine(child->token, child, frame, stack, index);
		case token_membership:
			return compile_membership(child->token, child, frame, stack, index);
		case token_expression:
			return compile_expression(child->value, child, frame, stack, index);
		case token_identifier:
			return compile_identifier(value, child, frame, stack, child->index);
		default:
			return text_ascii("");
	}
}

/* How many function bodies and loops enclose the code being compiled. Code outside both is the top
   level of the program, which runs once, so main compiles it with the fast paths as calls (cold.h). */
static int64_t state_function_depth;
static int64_t state_loop_depth;

typedef Text *(*LoopCompiler) (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);

/* A loop at the top level runs many times, so it switches back to the inlined fast paths (hot.h) */
static Text *compile_loop (LoopCompiler loop, int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	int top = !state_function_depth && !state_loop_depth;
	state_loop_depth++;
	Text *text = loop(value, child, frame, stack, index);
	state_loop_depth--;
	if (!top) return text;
	Buf buf = buf_new();
	put(&buf, "\n#include \"hot.h\"\n");
	put_text(&buf, text);
	put(&buf, "\n#include \"cold.h\"\n");
	return finish(&buf);
}

static Text *compile_statement (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	switch (value) {
		case token_else: return compile_else(value, nodes_get(child, 0), frame, stack, index);
		case token_if: return compile_if(value, child, frame, stack, index);
		case token_switch: return compile_switch(value, child, frame, stack, index);
		case token_case: return compile_case(value, child, frame, stack, index);
		case token_do: return compile_loop(compile_do, value, child, frame, stack, index);
		case token_while: return compile_loop(compile_while, value, child, frame, stack, index);
		case token_for: return compile_loop(compile_for, value, child, frame, stack, index);
		case token_break: return compile_break(value, child, frame, stack, index);
		case token_continue: return compile_continue(value, child, frame, stack, index);
		case token_return: return compile_return(value, child, frame, stack, index);
		case token_throw: return compile_throw(value, child, frame, stack, index);
		case token_try: return compile_try(value, child, frame, stack, index);
		case token_catch: return compile_catch(value, child, frame, stack, index);
		case token_finally: return compile_finally(value, child, frame, stack, index);
		case token_import: return compile_imports(value, child, frame, stack, index);
		case token_export: return compile_export(value, child, frame, stack, index);
		default: return text_ascii("");
	}
}

static Text *compile_expression (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	switch (value) {
		case token_operator:
			return compile_operator(child->props, nodes_req(child), frame, stack, index);
		case token_expression: {
			int64_t count = child->props == token_membership
				? (int64_t)nodes_req(child)->length
				: child->count - child->stack;
			return compile_children(child->props, child, frame, stack, count);
		}
		default:
			return compile_destruct(value, child, frame, stack, index);
	}
}

static Text *compile_subroutine (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	(void)index;
	return compile_children(value, child, frame, stack, child->count);
}

static Text *compile_membership (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	(void)index;
	int64_t length = (int64_t)nodes_req(child)->length;
	child->count = length;
	return compile_children(value, child, frame, stack, length);
}

/* ------------------------------------------------------------------ identifier */

static Text *compile_identifier (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	if (child->self) {
		Buf buf = buf_new();
		put_text(&buf, compile_identifier_iterator(child));
		put(&buf, "rax=sub_to_any(pax);");
		return finish(&buf);
	}
	Buf buf = buf_new();
	put_text(&buf, compile_identifier_prologue(value, child, frame, stack, index));
	put_text(&buf, compile_identifier_epilogue(value, child, frame, stack, index));
	return finish(&buf);
}

static Text *compile_identifier_prologue (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	(void)value; (void)stack;
	if (child->global) {
		Buf buf = buf_new();
		put(&buf, "pax=&ars[");
		put_i64(&buf, child->value);
		put(&buf, "];");
		return finish(&buf);
	}
	Node *scope = child->frame ? child->frame : frame;
	Node *target = child->target ? child->target : scope;
	if (target && target->types) {
		if (child->types && scope && scope->types == token_subroutine && scope->props == token_iterable) {
			Buf buf = buf_new();
			put_text(&buf, compile_identifier_iterator(child));
			put_text(&buf, compile_identifier_iterable(child, index));
			return finish(&buf);
		}
		Buf buf = buf_new();
		if (target->frame_name) {
			put(&buf, "pax=&f");
			put_i64(&buf, target->frame_name);
			put(&buf, "[");
			put_i64(&buf, 6 + index);
			put(&buf, "];");
			return finish(&buf);
		}
		put_text(&buf, compile_identifier_iterator(child));
		put(&buf, "pax=&mem_to_get(pax,p64)[");
		put_i64(&buf, index);
		put(&buf, "];");
		return finish(&buf);
	}
	if ((scope && scope->state) || child->state) {
		Buf buf = buf_new();
		put(&buf, "pax=&arv[");
		put_i64(&buf, index);
		put(&buf, "];");
		return finish(&buf);
	}
	Buf buf = buf_new();
	put(&buf, "pax=&ars[");
	put_i64(&buf, child->value);
	put(&buf, "];");
	return finish(&buf);
}

static Text *compile_identifier_epilogue (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	(void)stack;
	if (child->types) {
		int is_sub = (node_req(frame)->types == token_subroutine)
			|| (value == token_parameters && child->frame && child->frame->types == token_subroutine);
		if (is_sub) {
			if (frame->props == token_iterable) {
				return compile_identifier_iterable(child, index);
			}
			Node *scope = child->frame ? child->frame : frame;
			return compile_identifier_property(child, child->target ? child->target : scope);
		}
		return text_ascii("*pax=rax;");
	}
	return text_ascii("rax=*pax;");
}

static Text *compile_identifier_iterator (Node *child) {
	int64_t hops = 0;
	if (!child->types && child->target) {
		Node *s = child->frame;
		while (s && s != child->target) {
			if (s->types && !s->frame_name) hops++;
			s = s->frame;
		}
	}
	Buf buf = buf_new();
	put(&buf, "pax=art;eax=");
	put_i64(&buf, hops);
	put(&buf, ";while(eax--)pax=env_to_get(pax,p64);");
	return finish(&buf);
}

static Text *compile_identifier_iterable (Node *child, int64_t index) {
	Buf buf = buf_new();
	put(&buf, "any_to_key(rax,IS_SUB,&pax,pax,&nop,0,rdi-rsi-");
	put_i64(&buf, index);
	put(&buf, ");");
	put_text(&buf, compile_identifier_property(child, NULL));
	return finish(&buf);
}

static Text *compile_identifier_property (Node *child, Node *target) {
	Text *name = child->child_kind == CHILD_STR ? child->child.str : text_ascii("");
	Buf buf = buf_new();
	if (text_eq(name, "super")) put(&buf, "rax=_sup;");
	put(&buf, "*pax=rax;");
	put_text(&buf, compile_key(name));
	if (target && target->frame_name) {
		put(&buf, "pax[");
		put_i64(&buf, target->frame_keys);
		put(&buf, "]=rax;");
	} else {
		put(&buf, "pax[sub_cap(art)]=rax;");
	}
	return finish(&buf);
}

/* ------------------------------------------------------------------ literal */

static Text *compile_literal (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	(void)stack;
	int64_t kind = value;
	if (value == token_identifier || value == token_variable) {
		kind = child->props;
	}
	switch (kind) {
		case token_number:
			if (child->literal_exact == 2) return text_ascii("rax=null;");
			if (child->literal_exact) {
				Buf buf = buf_new();
				put(&buf, "rax=any_to_dec(");
				put_i64(&buf, child->literal_coef);
				put(&buf, ",");
				put_i64(&buf, child->props);
				put(&buf, ");");
				return finish(&buf);
			}
			return compile_literal_number(child->props, child->child.num);
		case token_string:
			return compile_literal_string(texts_join(strs_req(child)));
		case token_function: {
			int64_t name = (int64_t)state_stack->length;
			texts_push(state_stack, text_ascii(""));
			Text *body = compile_function_iterator(child->types, child, frame, 0, index, name);
			state_stack->items[name] = body;
			return compile_function(child, name);
		}
		case token_null: return text_ascii("rax=null;");
		case token_true: return text_ascii("rax=true;");
		case token_false: return text_ascii("rax=false;");
		case token_subtract:
		case token_addition:
		case token_bitwise_not:
		case token_logical_not:
			return text_ascii("rax=0;");
		default:
			return text_ascii("");
	}
}

static Text *compile_literal_number (int64_t value, double child) {
	int64_t coef, exponent;
	if (dec_double_pack(child, value, &coef, &exponent) == 2) return text_ascii("rax=null;");
	Buf buf = buf_new();
	put(&buf, "rax=any_to_dec(");
	put_i64(&buf, coef);
	put(&buf, ",");
	put_i64(&buf, exponent);
	put(&buf, ");");
	return finish(&buf);
}

static Text *compile_key (Text *name) {
	return compile_literal_string(name);
}

static int hex_digit (uint16_t unit) {
	if (unit >= '0' && unit <= '9') return unit - '0';
	if (unit >= 'a' && unit <= 'f') return unit - 'a' + 10;
	if (unit >= 'A' && unit <= 'F') return unit - 'A' + 10;
	return -1;
}

/* Writes the literal as a C array initializer of its code units, ending in 0. Its text keeps the
   escapes as written, which are decoded as a C U"..." literal decodes them: \x takes every hex digit
   that follows, \u and \U one code point, up to three octal digits, and an unknown escape is the
   character itself. Each UTF-16 unit, a surrogate too, is its own element. An array rather than a
   U"..." literal, since tcc has no U"..." literals. */
static void put_literal_units (Buf *buf, Text *text) {
	put(buf, "{");
	size_t length = text ? text->length : 0;
	for (size_t i = 0; i < length;) {
		uint32_t value = text->units[i++];
		if (value == '\\' && i < length) {
			uint16_t escape = text->units[i++];
			value = escape;
			switch (escape) {
				case 'n': value = '\n'; break;
				case 't': value = '\t'; break;
				case 'r': value = '\r'; break;
				case 'a': value = '\a'; break;
				case 'b': value = '\b'; break;
				case 'f': value = '\f'; break;
				case 'v': value = '\v'; break;
				case 'x':
					value = 0;
					while (i < length && hex_digit(text->units[i]) >= 0) value = value * 16 + (uint32_t)hex_digit(text->units[i++]);
					break;
				case 'u':
				case 'U': {
					size_t digits = escape == 'u' ? 4 : 8;
					value = 0;
					for (size_t d = 0; d < digits && i < length && hex_digit(text->units[i]) >= 0; d++) value = value * 16 + (uint32_t)hex_digit(text->units[i++]);
					break;
				}
				default:
					if (escape >= '0' && escape <= '7') {
						value = escape - '0';
						for (int d = 1; d < 3 && i < length && text->units[i] >= '0' && text->units[i] <= '7'; d++) value = value * 8 + (text->units[i++] - '0');
					}
			}
		}
		put_i64(buf, (int64_t)value);
		put(buf, ",");
	}
	put(buf, "0}");
}

/* String literals, each emitted once as a static string object _sN, so equal literals share one object
   (property keys then match by identity) and using one is a single assignment. */
static TextList *state_strings;

static Text *compile_literal_string (Text *child) {
	if (!state_strings) state_strings = texts_new();
	size_t index = 0;
	for (; index < state_strings->length; index++) {
		Text *seen = state_strings->items[index];
		if (seen->length == child->length && (!child->length || memcmp(seen->units, child->units, child->length * sizeof(uint16_t)) == 0)) break;
	}
	if (index == state_strings->length) texts_push(state_strings, child);
	Buf buf = buf_new();
	put(&buf, "rax=str_to_any(_s");
	put_i64(&buf, (int64_t)index);
	put(&buf, ");");
	return finish(&buf);
}

/* ------------------------------------------------------------------ function */

static Text *compile_function (Node *child, int64_t index) {
	Node *first = node_at(child, 0);
	int64_t param_count = (first && first->child_kind == CHILD_NODES && first->child.nodes)
		? (int64_t)first->child.nodes->length
		: 0;
	Buf buf = buf_new();
	put(&buf, "{");
	put(&buf, (child->types || child->state) ? "p64 rbp=new_to_get(0,8);" : "static i64 rbp[4];");
	put(&buf, "fun_to_set(rbp,&fun");
	put_i64(&buf, index);
	put(&buf, ");len_to_set(rbp,");
	put_i64(&buf, param_count);
	put(&buf, ");env_to_set(rbp,art);rax=fun_to_any(rbp);}");
	return finish(&buf);
}

/* Set while compiling a try. A C function without one keeps rax, pax and eax as locals, which the C
   compiler can hold in registers; across setjmp only memory keeps its value, so with a try they stay
   the shared globals. */
static int state_try;

/* Depth of the try bodies being compiled within one C function. Each level names its jump buffer tjN,
   since blocks inside the body declare their own rsi, and a return in a try body longjmps to it so the
   finally still runs. */
static int64_t state_try_depth;
static const char *const local_registers = "i64 rax=0;p64 pax=0;i08 eax=0;";

static Text *compile_function_iterator (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index, int64_t name) {
	int outer_try = state_try;
	int64_t outer_depth = state_try_depth;
	state_try = 0;
	state_try_depth = 0;
	state_function_depth++;
	Buf buf = buf_new();
	if (value == token_subroutine && child->superclass) {
		put(&buf, "{");
		put_text(&buf, compile_dispatch(value, child->superclass, frame, stack, index));
		put(&buf, "p64 _sp=any_to_obj(rax,1);i64 _sup=fun_to_get(_sp,x64)(arc,arv,_sp);");
		put_text(&buf, compile_children_prologue(value, child, stack, child->count));
		put(&buf, "{rax=_sup;");
		put_text(&buf, compile_children_iterator(value, child, stack));
		put(&buf, "fun_to_set(rbp,&fun");
		put_i64(&buf, name);
		put(&buf, ");any_to_ext(rbp,_sup);rax=sub_to_any(rbp);}}");
	} else {
		put_text(&buf, compile_children(value, child, frame, stack, child->count));
		if (value == token_subroutine) {
			put(&buf, "fun_to_set(rbp,&fun");
			put_i64(&buf, name);
			put(&buf, ");");
		}
	}
	put(&buf, "}while(0);return rax;}");
	state_function_depth--;
	Buf head = buf_new();
	put(&head, "static i64 fun");
	put_i64(&head, name);
	put(&head, "(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);");
	if (!state_try) put(&head, local_registers);
	put(&head, "do{");
	put_text(&head, finish(&buf));
	state_try |= outer_try;
	state_try_depth = outer_depth;
	return finish(&head);
}

/* ------------------------------------------------------------------ children */

static Text *compile_children (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	(void)frame;
	int64_t next = (value == token_membership && !child->types)
		? max_i64(child->index, stack) + index
		: stack;
	Buf buf = buf_new();
	put_text(&buf, compile_children_prologue(value, child, stack, index));
	put(&buf, "{");
	put_text(&buf, compile_children_iterator(value, child, next));
	put_text(&buf, compile_children_epilogue(value, child));
	put(&buf, "}");
	return finish(&buf);
}

/* whether a parameter list destructures an argument into several names */
static int frame_destructures (Node *node) {
	if (!node) return 0;
	if (node->token == token_expression && (node->value == token_subroutine || node->value == token_membership)) return 1;
	if (node->child_kind == CHILD_NODES && node->child.nodes) {
		for (size_t i = 0; i < node->child.nodes->length; i++) {
			if (frame_destructures(node->child.nodes->items[i])) return 1;
		}
	}
	return 0;
}

static Text *compile_children_prologue (int64_t value, Node *child, int64_t stack, int64_t index) {
	switch (value) {
		case token_enviroment:
			return child->types
				? compile_children_allocate(value, child, index, frame_on_stack(value, child))
				: compile_children_relocate(value, child->index, index);
		case token_subroutine:
			if (child->types) {
				int64_t kind = child->types == token_enviroment ? child->types : value;
				return compile_children_allocate(kind, child, index, frame_on_stack(kind, child));
			}
			return compile_children_relocate(value, child->index, index);
		case token_membership:
			return child->types
				? compile_children_allocate(value, child, index, 0)
				: compile_children_relocate(value, max_i64(child->index, stack), index);
		case token_parameters:
			/* a function without a frame keeps its variables in its argument area, where a destructured
			   parameter's names could overwrite later arguments, so those are read from a copy */
			if ((child->state || (child->frame && child->frame->state)) && frame_destructures(child)) {
				int64_t length = (int64_t)nodes_req(child)->length;
				Buf buf = buf_new();
				put(&buf, "i64 agn=arc>");
				put_i64(&buf, length);
				put(&buf, "?arc:");
				put_i64(&buf, length);
				put(&buf, ";i64 ags[agn+1];for(i64 i=0;i<agn;i++)ags[i]=i<arc?arv[i]:null;p64 agv=ags;");
				return finish(&buf);
			}
			return text_ascii("p64 agv=arv;");
		default:
			return text_ascii("");
	}
}

static Text *compile_children_epilogue (int64_t value, Node *child) {
	switch (value) {
		case token_subroutine:
			if (!child->types || child->types == token_enviroment) return text_ascii("");
			if (child->frame_name) {
				Buf buf = buf_new();
				if (child->frame_keys) {
					put(&buf, "rbp[4]=");
					put_i64(&buf, child->frame_keys * 16);
					put(&buf, ";mem_to_set(rbp,rbp+6);");
				}
				put(&buf, "len_to_set(rbp,");
				put_i64(&buf, child->frame_keys);
				put(&buf, ");env_to_set(rbp,art);rbp=frame_to_heap(rbp);rax=sub_to_any(rbp);");
				return finish(&buf);
			}
			return frame_on_stack(token_subroutine, child) ? text_ascii("rbp=frame_to_heap(rbp);rax=sub_to_any(rbp);") : text_ascii("rax=sub_to_any(rbp);");
		case token_membership:
			return child->types ? text_ascii("rax=mem_to_any(rbp);") : text_ascii("");
		default:
			return text_ascii("");
	}
}

static Text *compile_children_iterator (int64_t value, Node *child, int64_t stack) {
	Buf buf = buf_new();
	put(&buf, "{");
	NodeList *entries = nodes_req(child);
	for (size_t i = 0; i < entries->length; i++) {
		put(&buf, "{");
		put_text(&buf, compile_children_dispatch(value, entries->items[i], child, stack, (int64_t)i));
		put(&buf, "}");
	}
	put(&buf, "}");
	return finish(&buf);
}

static Text *compile_children_dispatch (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	switch (value) {
		case token_parameters: {
			NodeList *siblings = nodes_req(frame);
			int64_t rest = -1;
			for (size_t i = 0; i < siblings->length; i++) {
				if (siblings->items[i] && siblings->items[i]->props == token_iterable) {
					rest = (int64_t)i;
					break;
				}
			}
			int64_t after = (int64_t)siblings->length - index;
			state_after = after - 1;
			Buf buf = buf_new();
			if (rest > -1 && index > rest) {
				put(&buf, "rax=arc-");
				put_i64(&buf, after);
				put(&buf, ">=");
				put_i64(&buf, rest);
				put(&buf, "?agv[arc-");
				put_i64(&buf, after);
				put(&buf, "]:null;");
			} else {
				put(&buf, "rax=");
				put_i64(&buf, index);
				put(&buf, "<arc?agv[");
				put_i64(&buf, index);
				put(&buf, "]:null;");
			}
			put_text(&buf, compile_dispatch(value, child, frame, stack, index));
			return finish(&buf);
		}
		case token_membership: {
			Buf buf = buf_new();
			put(&buf, "{");
			put_text(&buf, compile_dispatch(value, child, frame, stack, index));
			put(&buf, "}");
			if (!(node_req(child)->value == token_operator && child->props == token_iterable)) {
				put(&buf, "rsp[");
				put_i64(&buf, index);
				if (frame->props == token_iterable) put(&buf, "+rsi");
				put(&buf, "]=rax;");
			}
			return finish(&buf);
		}
		case token_subroutine:
			if (frame->types == token_subroutine && node_req(child)->token == token_membership) {
				child->types = token_membership;
				Buf buf = buf_new();
				put(&buf, "{");
				put_text(&buf, compile_dispatch(value, child, frame, stack, index));
				put(&buf, "}rdi=any_to_dic(rbp,rax);");
				return finish(&buf);
			}
			return compile_dispatch(value, child, frame, stack, index);
		default:
			return compile_dispatch(value, child, frame, stack, index);
	}
}

/* Whether something inside a scope may keep a pointer to its frame after the scope ends: functions and
   object literals capture the frame they are created in, `self` makes a frame a value, and imports,
   yield and await run code that may do either. A frame nothing can keep lives on the C stack. */
static int frame_escapes (Node *node);
static int frame_direct (Node *child);

/* cleared to ask whether a frame escapes other than through object literals */
static int objects_escape = 1;

static int frame_escapes_inside (Node *node) {
	if (node->child_kind == CHILD_NODES && node->child.nodes) {
		for (size_t i = 0; i < node->child.nodes->length; i++) {
			if (frame_escapes(node->child.nodes->items[i])) return 1;
		}
	}
	return 0;
}

static int frame_escapes (Node *node) {
	if (!node) return 0;
	if (node->self) return 1;
	if (node->token == token_literal && node->value == token_function) return 1;
	if (objects_escape && node->token == token_subroutine && node->types && node->types != token_enviroment) return 1;
	if (node->value == token_import || node->value == token_yield || node->value == token_await) return 1;
	if (node->token == token_import || node->token == token_yield || node->token == token_await) return 1;
	if (node->superclass || node->module) return 1;
	return frame_escapes_inside(node);
}

/* A block's or function's frame goes on the C stack when nothing inside can keep it. A function frame
   that ends up returned as an object is copied to the heap then (frame_to_heap). An object literal links
   to the nearest frame on the frame chain, which a direct frame is not, so it only keeps a frame that
   would not be direct. */
static int frame_on_stack (int64_t kind, Node *child) {
	int function = child->token == token_literal && child->value == token_function;
	if (function ? child->superclass != NULL : !(kind == token_enviroment && child->token == token_subroutine)) return 0;
	if (!(function ? frame_escapes_inside(child) : frame_escapes(child))) return 1;
	objects_escape = 0;
	int escapes = function ? frame_escapes_inside(child) : frame_escapes(child);
	objects_escape = 1;
	return !escapes && frame_direct(child);
}

/* A frame on the C stack is direct when nothing needs it on the frame chain: it is an array with its own
   name, fN, which code in the same C function indexes as fN[6 + index], so the C compiler can keep its
   variables in registers. A rest-parameter frame is looked up by key, a constructor body that adds
   object-literal entries grows its frame, and setjmp in a try may not keep variables in registers, so
   those frames stay on the chain. */
static int64_t state_frames;

static int frame_has (Node *node, int64_t token) {
	if (!node) return 0;
	if (node->token == token || node->value == token || node->props == token) return 1;
	if (node->child_kind == CHILD_NODES && node->child.nodes) {
		for (size_t i = 0; i < node->child.nodes->length; i++) {
			if (frame_has(node->child.nodes->items[i], token)) return 1;
		}
	}
	return 0;
}

static int frame_direct (Node *child) {
	if (child->props == token_iterable || frame_has(child, token_try)) return 0;
	if (child->types == token_subroutine && child->child_kind == CHILD_NODES && child->child.nodes) {
		for (size_t i = 0; i < child->child.nodes->length; i++) {
			Node *entry = child->child.nodes->items[i];
			if (entry && entry->token == token_membership) return 0;
		}
	}
	return 1;
}

static Text *compile_children_allocate (int64_t value, Node *child, int64_t index, int on_stack) {
	switch (value) {
		case token_enviroment:
		case token_subroutine: {
			Buf buf = buf_new();
			put(&buf, "i64 rsi=0;i64 rdi=");
			put_i64(&buf, index);
			if (on_stack) {
				int64_t slots = value == token_subroutine ? index * 2 : index;
				int64_t name = ++state_frames;
				put(&buf, ";i64 f");
				put_i64(&buf, name);
				put(&buf, "[");
				put_i64(&buf, 6 + slots);
				put(&buf, "]={0};p64 rbp=f");
				put_i64(&buf, name);
				put(&buf, ";");
				if (frame_direct(child)) {
					child->frame_name = name;
					child->frame_keys = slots / 2;
					put(&buf, "p64 rsp=rbp+6;");
					return finish(&buf);
				}
				if (index) {
					put(&buf, "rbp[4]=");
					put_i64(&buf, slots * 8);
					put(&buf, ";p64 rsp=rbp+6;mem_to_set(rbp,rsp);");
				}
			} else {
				put(&buf, ";p64 rbp=new_to_get(0,8);");
				if (index) {
					put(&buf, value == token_subroutine
						? "p64 rsp=new_to_get(rdi*2,8);mem_to_set(rbp,rsp);"
						: "p64 rsp=new_to_get(rdi*1,8);mem_to_set(rbp,rsp);");
				}
			}
			put(&buf, "len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;");
			return finish(&buf);
		}
		case token_membership: {
			Buf buf = buf_new();
			put(&buf, "i64 rsi=0;i64 rdi=");
			put_i64(&buf, index);
			put(&buf, ";p64 rbp=new_to_get(0,8);");
			if (index) put(&buf, "p64 rsp=new_to_get(rdi*1,8);mem_to_set(rbp,rsp);");
			put(&buf, "len_to_set(rbp,rdi);");
			return finish(&buf);
		}
		default:
			return text_ascii("");
	}
}

static Text *compile_children_relocate (int64_t value, int64_t stack, int64_t index) {
	if (value != token_membership) return text_ascii("");
	Buf buf = buf_new();
	put(&buf, "i64 rsi=0;i64 rdi=");
	put_i64(&buf, index);
	put(&buf, ";p64 rbp=0;p64 rsp=arv+");
	put_i64(&buf, stack);
	put(&buf, ";");
	return finish(&buf);
}

/* ------------------------------------------------------------------ destructure */

static Text *compile_destruct (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	switch (value) {
		case token_for_in:
		case token_for_of:
		case token_initialize:
		case token_assignment: {
			Buf buf = buf_new();
			put(&buf, "{");
			put_text(&buf, compile_dispatch(value, node_at(child, 1), frame, stack, index));
			put_text(&buf, compile_dispatch(value, node_at(child, 0), frame, stack, index));
			put(&buf, "}");
			return finish(&buf);
		}
		case token_assignment_optional:
			ally_fail();
			return text_ascii("");
		case token_subroutine:
		case token_membership:
			return compile_destruct_iterator(value, child, stack);
		default:
			return text_ascii("");
	}
}

static Text *compile_destruct_iterator (int64_t value, Node *child, int64_t stack) {
	Buf buf = buf_new();
	put(&buf, "{p64 dsv=any_to_obj(rax,1);i64 dsc=len_to_get(dsv,i64);i64 rbx=rax;p64 pbx=dsv;");
	NodeList *entries = nodes_req(child);
	for (size_t i = 0; i < entries->length; i++) {
		put(&buf, "{");
		put_text(&buf, compile_destruct_dispatch(value, entries->items[i], child, stack, (int64_t)i));
		put(&buf, "}");
	}
	put(&buf, "}");
	return finish(&buf);
}

static Text *compile_destruct_dispatch (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	node_req(child);
	int64_t kind = (child->token == token_expression && child->value == token_operator) ? child->value : child->token;
	switch (kind) {
		case token_identifier:
			if (value == token_subroutine) {
				Buf buf = buf_new();
				put_text(&buf, compile_operator_epilogue(value, child, frame, stack, index));
				put_text(&buf, compile_dispatch(value, child, frame, stack, index));
				return finish(&buf);
			}
			if (value == token_membership) {
				Buf buf = buf_new();
				put_text(&buf, compile_literal_number(0, (double)index));
				put_text(&buf, compile_operator_dispatch(value, child, frame, stack, index));
				put_text(&buf, compile_dispatch(value, child, frame, stack, index));
				return finish(&buf);
			}
			return text_ascii("undefined");
		case token_operator:
			if (child->props == token_iterable) {
				if (value == token_subroutine) {
					NodeList *siblings = nodes_req(frame);
					TextList *keys = texts_new();
					for (size_t i = 0; i < siblings->length; i++) {
						Node *entry = siblings->items[i];
						if (!entry || entry == child) continue;
						Text *key = NULL;
						if (entry->token == token_identifier && entry->child_kind == CHILD_STR) {
							key = entry->child.str;
						} else if (entry->child_kind == CHILD_NODES) {
							Node *first = nodes_get(entry->child.nodes, 0);
							if (first && first->child_kind == CHILD_STR) key = first->child.str;
						}
						if (key) texts_push(keys, key);
					}
					Buf buf = buf_new();
					put_text(&buf, compile_dispatch(value, child, frame, stack, index));
					put(&buf, "{i64 kys[");
					put_i64(&buf, (int64_t)keys->length + 1);
					put(&buf, "];");
					for (size_t i = 0; i < keys->length; i++) {
						put_text(&buf, compile_key(keys->items[i]));
						put(&buf, "kys[");
						put_i64(&buf, (int64_t)i);
						put(&buf, "]=rax;");
					}
					put(&buf, "rax=*pax=any_to_rst(rbx,kys,");
					put_i64(&buf, (int64_t)keys->length);
					put(&buf, ");}");
					return finish(&buf);
				}
				if (value == token_membership) {
					Buf buf = buf_new();
					put_text(&buf, compile_dispatch(value, child, frame, stack, index));
					put(&buf, "rbx=any_to_pat(");
					put_i64(&buf, index);
					put(&buf, ",dsc,dsv);rax=*pax=rbx;");
					return finish(&buf);
				}
			} else {
				NodeList *entries = nodes_req(child);
				for (size_t i = 0; i < entries->length; i++) {
					Node *entry = entries->items[i];
					if (entry && entry->token == token_identifier) {
						Buf buf = buf_new();
						put_text(&buf, compile_destruct_dispatch(value, entry, frame, stack, index));
						put_text(&buf, compile_dispatch(value, child, frame, stack, index));
						return finish(&buf);
					}
				}
			}
			return compile_dispatch(value, child, frame, stack, index);
		default:
			return compile_dispatch(value, child, frame, stack, index);
	}
}

/* ------------------------------------------------------------------ operator */

/* ------------------------------------------------------------------ type methods */

typedef struct TypeMethod {
	int64_t type;
	const char *name;
	const char *function;
} TypeMethod;

static const TypeMethod type_methods[] = {
	{token_string, "charCodeAt", "typ_str_charCodeAt"},
	{token_string, "fromCharCode", "typ_str_fromCharCode"},
	{token_string, "slice", "typ_str_slice"},
	{token_string, "indexOf", "typ_str_indexOf"},
	{token_string, "join", "typ_str_join"},
	{token_string, "trim", "typ_str_trim"},
	{token_string, "at", "typ_str_at"},
	{token_string, "charAt", "typ_str_charAt"},
	{token_string, "codePointAt", "typ_str_codePointAt"},
	{token_string, "fromCodePoint", "typ_str_fromCodePoint"},
	{token_string, "includes", "typ_str_includes"},
	{token_string, "lastIndexOf", "typ_str_lastIndexOf"},
	{token_string, "startsWith", "typ_str_startsWith"},
	{token_string, "endsWith", "typ_str_endsWith"},
	{token_string, "split", "typ_str_split"},
	{token_string, "replace", "typ_str_replace"},
	{token_string, "replaceAll", "typ_str_replaceAll"},
	{token_string, "substring", "typ_str_substring"},
	{token_string, "substr", "typ_str_substr"},
	{token_string, "toLowerCase", "typ_str_toLowerCase"},
	{token_string, "toUpperCase", "typ_str_toUpperCase"},
	{token_string, "toLocaleLowerCase", "typ_str_toLocaleLowerCase"},
	{token_string, "toLocaleUpperCase", "typ_str_toLocaleUpperCase"},
	{token_string, "trimStart", "typ_str_trimStart"},
	{token_string, "trimEnd", "typ_str_trimEnd"},
	{token_string, "padStart", "typ_str_padStart"},
	{token_string, "padEnd", "typ_str_padEnd"},
	{token_string, "repeat", "typ_str_repeat"},
	{token_string, "concat", "typ_str_concat"},
	{token_string, "localeCompare", "typ_str_localeCompare"},
	{token_string, "normalize", "typ_str_normalize"},
	{token_string, "toString", "typ_str_toString"},
	{token_string, "valueOf", "typ_str_valueOf"},
	{token_string, "isWellFormed", "typ_str_isWellFormed"},
	{token_string, "toWellFormed", "typ_str_toWellFormed"},
	{token_decimal, "isNaN", "typ_num_isNaN"},
	{token_decimal, "isFinite", "typ_num_isFinite"},
	{token_decimal, "isInteger", "typ_num_isInteger"},
	{token_decimal, "isSafeInteger", "typ_num_isSafeInteger"},
	{token_decimal, "parseFloat", "typ_num_parseFloat"},
	{token_decimal, "parseInt", "typ_num_parseInt"},
	{token_decimal, "valueOf", "typ_num_valueOf"},
	{token_decimal, "toString", "typ_num_toString"},
	{token_decimal, "toFixed", "typ_num_toFixed"},
	{token_decimal, "toPrecision", "typ_num_toPrecision"},
	{token_decimal, "toExponential", "typ_num_toExponential"},
	{token_decimal, "toLocaleString", "typ_num_toLocaleString"},
	{token_decimal, "toScientific", "typ_num_toScientific"},
	{token_decimal, "toEngineering", "typ_num_toEngineering"},
	{token_decimal, "format", "typ_num_format"},
	{token_decimal, "fromString", "typ_num_fromString"},
};

static const TypeMethod type_properties[] = {
	{token_decimal, "EPSILON", "typ_num_EPSILON"},
	{token_decimal, "MAX_SAFE_INTEGER", "typ_num_MAX_SAFE_INTEGER"},
	{token_decimal, "MIN_SAFE_INTEGER", "typ_num_MIN_SAFE_INTEGER"},
	{token_decimal, "MAX_VALUE", "typ_num_MAX_VALUE"},
	{token_decimal, "MIN_VALUE", "typ_num_MIN_VALUE"},
	{token_decimal, "NaN", "typ_num_NaN"},
	{token_decimal, "POSITIVE_INFINITY", "typ_num_POSITIVE_INFINITY"},
	{token_decimal, "NEGATIVE_INFINITY", "typ_num_NEGATIVE_INFINITY"},
};

const char *type_method (int64_t type, Text *name) {
	for (size_t i = 0; i < sizeof type_methods / sizeof type_methods[0]; i++) {
		if (type_methods[i].type == type && text_eq(name, type_methods[i].name)) return type_methods[i].function;
	}
	return NULL;
}

const char *type_property (int64_t type, Text *name) {
	for (size_t i = 0; i < sizeof type_properties / sizeof type_properties[0]; i++) {
		if (type_properties[i].type == type && text_eq(name, type_properties[i].name)) return type_properties[i].function;
	}
	return NULL;
}

const char *type_name (int64_t type) {
	switch (type) {
		case token_decimal: return "dec";
		case token_nil: return "nil";
		case token_string: return "str";
		case token_object: return "obj";
		case token_definite: return "def";
		case token_function: return "fun";
		case token_variable: return "var";
		default: return "type";
	}
}

/* str.name(args) calls the runtime function directly: no lookup of the callee at runtime */
static Text *compile_method (Node *method, Node *args, Node *frame, int64_t stack, int64_t index) {
	Buf buf = buf_new();
	put(&buf, "{{");
	put_text(&buf, compile_dispatch(token_expression, args, frame, stack, index));
	put(&buf, "rax=");
	const char *function = type_method(method->props, method->child.str);
	if (!function) function = type_property(method->props, method->child.str);
	put(&buf, function);
	put(&buf, "(rdi,rsp);}}");
	return finish(&buf);
}

static Text *compile_operator (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	Node *callee = nodes_get(child, 0);
	if (value == token_expression && callee && callee->token == token_method) {
		return compile_method(callee, nodes_get(child, 1), frame, stack, index);
	}
	Buf buf = buf_new();
	put(&buf, "{");
	put_text(&buf, compile_dispatch(value, nodes_get(child, 0), frame, stack, index));
	put(&buf, "i64 rbx=rax;p64 pbx=pax;{");
	put_text(&buf, compile_operator_epilogue(value, nodes_get(child, 1), frame, stack, index));
	put(&buf, "}}");
	return finish(&buf);
}

static Text *compile_operator_epilogue (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	switch (value) {
		case token_for_in:
		case token_for_of: {
			Buf buf = buf_new();
			put(&buf, "if(rbp==0){{");
			put_text(&buf, compile_dispatch(value, child, frame, stack, index));
			put(&buf, value == token_for_in
				? "}rsi=rax;rbp=any_to_obj(rax,1);}if(rdi<len_to_get(rbp,i64)){rax=*pbx=key_in_obj(rbp,rdi++,rsi);}else{break;}"
				: "}rsi=rax;rbp=any_to_obj(rax,1);}if(rdi<len_to_get(rbp,i64)){rax=*pbx=key_of_obj(rbp,rdi++,rsi);}else{break;}");
			return finish(&buf);
		}
		case token_logical_if: {
			NodeList *parts = nodes_new();
			nodes_push(parts, NULL);
			if (node_req(child)->props == token_initialize) {
				NodeList *items = nodes_req(child);
				for (size_t i = 0; i < items->length; i++) nodes_push(parts, items->items[i]);
			} else {
				nodes_push(parts, child);
			}
			return compile_if(value, parts, frame, stack, index);
		}
		case token_logical_or:
		case token_logical_and:
		case token_logical_null: {
			Buf buf = buf_new();
			put_text(&buf, compile_operator_dispatch(value, child, frame, stack, index));
			put_text(&buf, compile_dispatch(value, child, frame, stack, index));
			return finish(&buf);
		}
		case token_assignment_optional: {
			Buf buf = buf_new();
			put_text(&buf, compile_operator_dispatch(value, child, frame, stack, index));
			put(&buf, "{");
			put_text(&buf, compile_dispatch(value, child, frame, stack, index));
			put_text(&buf, compile_operator_dispatch(token_assignment, child, frame, stack, index));
			put(&buf, "}");
			return finish(&buf);
		}
		case token_properties:
		case token_properties_optional:
		case token_assignment_properties:
		case token_assignment_properties_optional:
		case token_subroutine: {
			Buf buf = buf_new();
			put_text(&buf, compile_operator_property(child));
			put_text(&buf, compile_operator_dispatch(value, child, frame, stack, index));
			return finish(&buf);
		}
		case token_iterable: {
			Buf buf = buf_new();
			put(&buf, "{");
			put_text(&buf, compile_dispatch(value, child, frame, stack, index));
			put(&buf, "}");
			put_text(&buf, compile_operator_dispatch(value, child, frame, stack, index));
			return finish(&buf);
		}
		default: {
			Buf buf = buf_new();
			put_text(&buf, compile_dispatch(value, child, frame, stack, index));
			put_text(&buf, compile_operator_dispatch(value, child, frame, stack, index));
			return finish(&buf);
		}
	}
}

static Text *compound (int64_t op, Node *child, Node *frame, int64_t stack, int64_t index) {
	Buf buf = buf_new();
	put_text(&buf, compile_operator_dispatch(op, child, frame, stack, index));
	put_text(&buf, compile_operator_dispatch(token_assignment, child, frame, stack, index));
	return finish(&buf);
}

static Text *compile_operator_dispatch (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	switch (value) {
		case token_decimal: return text_ascii("rax=any_to_cast(rax,3);");
		case token_nil: return text_ascii("rax=any_to_cast(rax,8);");
		case token_string: return text_ascii("rax=any_to_cast(rax,5);");
		case token_object: return text_ascii("rax=any_to_cast(rax,6);");
		case token_variable: return text_ascii("rax=any_to_cast(rax,7);");
		case token_expression: return text_ascii("pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);");
		case token_membership: return text_ascii("{p64 slt;rax=any_to_idx(rax,rbx,&slt,0);pax=slt;}");
		case token_assignment_membership: return text_ascii("{p64 slt;rax=any_to_idx(rax,rbx,&slt,pbx);pax=slt;}");
		case token_direction: return text_ascii("break;");
		case token_generate: return compile_operator_generate(frame);
		case token_iterable: {
			node_req(frame);
			if (frame->types == token_subroutine) {
				return compile_operator_iterable(token_subroutine, index);
			}
			int64_t kind;
			if (frame->props == token_parameters) {
				kind = token_parameters;
			} else {
				int64_t fallback = (frame->props == token_membership || frame->props == token_iterable) ? token_membership : 0;
				kind = frame->types ? frame->types : fallback;
				frame->props = value;
			}
			return compile_operator_iterable(kind, index);
		}
		case token_initialize:
		case token_assignment: return text_ascii("*pbx=rax;");
		case token_assignment_optional: return text_ascii("if(rax==null)");
		case token_assignment_addition: return compound(token_addition, child, frame, stack, index);
		case token_assignment_subtract: return compound(token_subtract, child, frame, stack, index);
		case token_assignment_division: return compound(token_division, child, frame, stack, index);
		case token_assignment_modulous: return compound(token_modulous, child, frame, stack, index);
		case token_assignment_bitwise_and: return compound(token_bitwise_and, child, frame, stack, index);
		case token_assignment_bitwise_xor: return compound(token_bitwise_xor, child, frame, stack, index);
		case token_assignment_bitwise_or: return compound(token_bitwise_or, child, frame, stack, index);
		case token_assignment_multiply: return compound(token_multiply, child, frame, stack, index);
		case token_assignment_exponent: return compound(token_exponent, child, frame, stack, index);
		case token_assignment_shift_arithmetic_left: return compound(token_shift_arithmetic_left, child, frame, stack, index);
		case token_assignment_shift_arithmetic_right: return compound(token_shift_arithmetic_right, child, frame, stack, index);
		case token_assignment_shift_logical_left: return compound(token_shift_logical_left, child, frame, stack, index);
		case token_assignment_shift_logical_right: return compound(token_shift_logical_right, child, frame, stack, index);
		case token_logical_or: return text_ascii("if(!any_to_bit(rax,i64))");
		case token_logical_and: return text_ascii("if(any_to_bit(rax,i64))");
		case token_logical_null: return text_ascii("if(rax==null)");
		case token_compare: return text_ascii("rax=any_to_cmp(rbx,rax);");
		case token_uncompare: return text_ascii("rax=any_to_ump(rbx,rax);");
		case token_deep_compare: return text_ascii("rax=any_to_cmq(rbx,rax);");
		case token_deep_uncompare: return text_ascii("rax=any_to_umq(rbx,rax);");
		case token_less_than: return text_ascii("rax=any_to_ltn(rbx,rax);");
		case token_greater_than: return text_ascii("rax=any_to_gtn(rbx,rax);");
		case token_equal_less_than: return text_ascii("rax=any_to_lte(rbx,rax);");
		case token_equal_greater_than: return text_ascii("rax=any_to_gte(rbx,rax);");
		case token_in: return text_ascii("{i64 rsi;p64 slt;any_to_key(rbx,rax,&slt,0,&rsi,0,0);pax=slt;rax=var_to_any(rsi!=-1);}");
		case token_of: return text_ascii("rax=any_to_has(rbx,rax);");
		case token_instanceof: return text_ascii("rax=any_to_iof(rbx,rax);");
		case token_addition: return text_ascii("rax=any_to_add(rbx,rax);");
		case token_subtract: return text_ascii("rax=any_to_sub(rbx,rax);");
		case token_modulous: return text_ascii("rax=any_to_mod(rbx,rax);");
		case token_division: return text_ascii("rax=any_to_div(rbx,rax);");
		case token_multiply: return text_ascii("rax=any_to_mul(rbx,rax);");
		case token_exponent: return text_ascii("rax=any_to_pow(rbx,rax);");
		case token_bitwise_or: return text_ascii("rax=any_to_nor(rbx,rax);");
		case token_bitwise_xor: return text_ascii("rax=any_to_xor(rbx,rax);");
		case token_bitwise_and: return text_ascii("rax=any_to_and(rbx,rax);");
		case token_shift_arithmetic_left: return text_ascii("rax=any_to_sal(rbx,rax);");
		case token_shift_arithmetic_right: return text_ascii("rax=any_to_sar(rbx,rax);");
		case token_shift_logical_left: return text_ascii("rax=any_to_sll(rbx,rax);");
		case token_shift_logical_right: return text_ascii("rax=any_to_slr(rbx,rax);");
		case token_void: return text_ascii("rax=null;");
		case token_yield: return text_ascii("rax=any_to_jmp(rax,1);");
		case token_await: return text_ascii("rax=any_to_jmp(rax,0);");
		case token_keyof: return text_ascii("rax=any_to_map(rax,0);");
		case token_typeof: return text_ascii("rax=any_to_tof(rax,0);");
		case token_sizeof: return text_ascii("rax=any_to_len(rbx,rax);");
		case token_logical_not: return text_ascii("rax=var_to_any(!any_to_bit(rax,i64));");
		case token_bitwise_not: return text_ascii("rax=any_to_not(rbx,rax);");
		case token_increment:
			return node_req(child)->token == token_operator
				? text_ascii("rbx=*pax=any_to_add(rbx,any_to_dec(1,0));")
				: text_ascii("rax=*pbx=any_to_add(rax,any_to_dec(1,0));");
		case token_decrement:
			return node_req(child)->token == token_operator
				? text_ascii("rbx=*pax=any_to_sub(rbx,any_to_dec(1,0));")
				: text_ascii("rax=*pbx=any_to_sub(rax,any_to_dec(1,0));");
		case token_properties:
		case token_properties_optional: {
			Buf buf = buf_new();
			put(&buf, "pbx=any_to_obj(rbx,1);");
			put_text(&buf, compile_operator_dispatch(token_subroutine, child, frame, stack, index));
			return finish(&buf);
		}
		case token_assignment_properties:
		case token_assignment_properties_optional:
			return text_ascii("pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,1);pax=slt;");
		case token_subroutine:
			return text_ascii("static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;");
		default:
			return text_ascii("");
	}
}

static Text *compile_operator_iterable (int64_t value, int64_t index) {
	switch (value) {
		case token_parameters: {
			Buf buf = buf_new();
			put(&buf, "rbx=any_to_pat(");
			put_i64(&buf, index);
			put(&buf, ",arc-");
			put_i64(&buf, state_after);
			put(&buf, ",agv);rax=*pax=rbx;");
			return finish(&buf);
		}
		case token_subroutine:
			return text_ascii("rdi=any_to_sat(rax,rbp);rsp=mem_to_get(rbp,p64);");
		case token_membership: {
			Buf buf = buf_new();
			put(&buf, "rbx=any_to_mat(rax,rax,rbp,rsp,rsi+");
			put_i64(&buf, index);
			put(&buf, ",rdi);rsi+=rbx-1;rdi+=rbx-1;if(rbp)rsp=mem_to_get(rbp,p64);");
			return finish(&buf);
		}
		default:
			return text_ascii("");
	}
}

static Text *compile_operator_generate (Node *frame) {
	if (node_req(frame)->props == token_case) {
		Buf buf = buf_new();
		put(&buf, "rax=any_to_gen(rbx,rax);");
		put_text(&buf, compile_range());
		return finish(&buf);
	}
	return text_ascii("rax=any_to_gen(rbx,rax);");
}

static Text *compile_operator_property (Node *child) {
	if (node_req(child)->token == token_identifier && child->child_kind == CHILD_STR) {
		return compile_key(child->child.str);
	}
	return text_ascii("");
}

/* ------------------------------------------------------------------ statement */

static Text *compile_else (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	if (!child) return text_ascii("");
	Buf buf = buf_new();
	put(&buf, "if(!zfg){");
	put_text(&buf, compile_dispatch(value, child, frame, stack, index));
	put(&buf, "zfg=1;}");
	return finish(&buf);
}

static Text *compile_if (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	Buf buf = buf_new();
	put_text(&buf, compile_dispatch(value, nodes_get(child, 0), frame, stack, index));
	put(&buf, "i64 zfg=any_to_bit(rax,i64);if(zfg){");
	put_text(&buf, compile_dispatch(value, nodes_get(child, 1), frame, stack, index));
	put(&buf, "}");
	put_text(&buf, compile_else(value, nodes_get(child, 2), frame, stack, index));
	return finish(&buf);
}

static Text *compile_switch (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	Buf buf = buf_new();
	put(&buf, "switch(0){default:");
	put_text(&buf, compile_dispatch(value, nodes_get(child, 0), frame, stack, index));
	put(&buf, "i64 zfg=0;i64 cfg=0;i64 sfg=rax;");
	put_text(&buf, compile_dispatch(value, nodes_get(child, 1), frame, stack, index));
	put(&buf, "if(!zfg)rax=null;");
	put_text(&buf, compile_dispatch(value, nodes_get(child, 2), frame, stack, index));
	put(&buf, "}");
	return finish(&buf);
}

static Text *compile_case (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	Buf buf = buf_new();
	put(&buf, "if(!cfg){");
	put_text(&buf, compile_dispatch(value, nodes_get(child, 0), frame, stack, index));
	put(&buf, "i64 rbx=sfg;rax=any_to_cmp(rbx,rax);if(rax==true)zfg=cfg=1;}");
	Node *body = nodes_get(child, 1);
	if (body) {
		put(&buf, "if(cfg){");
		put_text(&buf, compile_dispatch(value, body, frame, stack, index));
		put(&buf, "break;}");
	}
	put_text(&buf, compile_dispatch(value, nodes_get(child, 2), frame, stack, index));
	return finish(&buf);
}

static Text *compile_range (void) {
	return text_ascii("if(!cfg){i64 rbp=any_to_obj(rax,1);p64 rsp=mem_to_get(rbp,p64);i64 rdi=len_to_get(rbp,i64);i64 rbx=sfg;for(i64 rsi=0;rsi<rdi;rsi++){if(cfg)break;rax=rsp[rsi];rax=any_to_cmp(rbx,rax);if(rax==true)zfg=cfg=1;}}");
}

/* A loop body sits in its own block, since a body frame on the chain rebinds art for the rest of its
   block. When the body has a continue, the do-while condition and the for step run at the top of the
   next pass, behind lfg, so that continue reaches them. */
static Text *compile_do (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	Buf buf = buf_new();
	if (!frame_has(nodes_get(child, 0), token_continue)) {
		put(&buf, "while(1){{");
		put_text(&buf, compile_dispatch(value, nodes_get(child, 0), frame, stack, index));
		put(&buf, "}");
		put_text(&buf, compile_dispatch(value, nodes_get(child, 1), frame, stack, index));
		put(&buf, "i64 zfg=any_to_bit(rax,i64);if(!zfg)break;");
		put_text(&buf, compile_dispatch(value, nodes_get(child, 2), frame, stack, index));
		put(&buf, "}");
		return finish(&buf);
	}
	put(&buf, "{i64 lfg=0;while(1){if(lfg){");
	put_text(&buf, compile_dispatch(value, nodes_get(child, 1), frame, stack, index));
	put(&buf, "i64 zfg=any_to_bit(rax,i64);if(!zfg)break;");
	put_text(&buf, compile_dispatch(value, nodes_get(child, 2), frame, stack, index));
	put(&buf, "}lfg=1;{");
	put_text(&buf, compile_dispatch(value, nodes_get(child, 0), frame, stack, index));
	put(&buf, "}}}");
	return finish(&buf);
}

static Text *compile_while (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	Buf buf = buf_new();
	put(&buf, "while(1){");
	put_text(&buf, compile_dispatch(value, nodes_get(child, 0), frame, stack, index));
	put(&buf, "i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{");
	put_text(&buf, compile_dispatch(value, nodes_get(child, 1), frame, stack, index));
	put(&buf, "}");
	put_text(&buf, compile_dispatch(value, nodes_get(child, 2), frame, stack, index));
	put(&buf, "}");
	return finish(&buf);
}

static Text *compile_for (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	Buf buf = buf_new();
	put(&buf, "{");
	put_text(&buf, compile_for_prologue(value, nodes_get(child, 0), frame, stack));
	if (frame_has(nodes_get(child, 1), token_continue)) put(&buf, "i64 lfg=0;");
	put(&buf, "while(1){");
	put_text(&buf, compile_for_epilogue(value, child, frame, stack, 0));
	put_text(&buf, compile_dispatch(value, nodes_get(child, 2), frame, stack, index));
	put(&buf, "}}");
	return finish(&buf);
}

static Text *compile_for_prologue (int64_t value, Node *child, Node *frame, int64_t stack) {
	node_req(child);
	if (child->props == token_for_in || child->props == token_for_of || child->props != token_separator) {
		return text_ascii("i64 rsi=0;i64 rdi=0;p64 rbp=0;");
	}
	Buf buf = buf_new();
	put(&buf, "i64 rsi=0;i64 rdi=0;p64 rbp=0;");
	NodeList *entries = nodes_req(child);
	for (size_t i = 0; i + 2 < entries->length; i++) {
		put_text(&buf, compile_dispatch(value, entries->items[i], frame, stack, (int64_t)i));
	}
	return finish(&buf);
}

static Text *compile_for_epilogue (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	Node *first = node_req(nodes_get(child, 0));
	if (first->props == token_for_in || first->props == token_for_of) {
		Buf buf = buf_new();
		put_text(&buf, compile_dispatch(value, first, frame, stack, index));
		put(&buf, "{");
		put_text(&buf, compile_dispatch(value, nodes_get(child, 1), frame, stack, index));
		put(&buf, "}");
		return finish(&buf);
	}
	Buf buf = buf_new();
	int resumes = frame_has(nodes_get(child, 1), token_continue);
	if (resumes) {
		put(&buf, "if(lfg){");
		put_text(&buf, compile_for_iteration(value, first, frame, stack, index));
		put(&buf, "}lfg=1;");
	}
	put_text(&buf, compile_for_condition(value, first, frame, stack, index));
	put(&buf, "{");
	put_text(&buf, compile_dispatch(value, nodes_get(child, 1), frame, stack, index));
	put(&buf, "}");
	if (!resumes) put_text(&buf, compile_for_iteration(value, first, frame, stack, index));
	return finish(&buf);
}

static Text *compile_for_condition (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	Node *target = child;
	if (child->props == token_separator) {
		NodeList *entries = nodes_req(child);
		target = nodes_get(entries, (long)entries->length - 2);
	}
	Buf buf = buf_new();
	put_text(&buf, compile_dispatch(value, target, frame, stack, index));
	put(&buf, "i64 zfg=any_to_bit(rax,i64);if(!zfg)break;");
	return finish(&buf);
}

static Text *compile_for_iteration (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	if (child->props != token_separator) return text_ascii("");
	NodeList *entries = nodes_req(child);
	return compile_dispatch(value, nodes_get(entries, (long)entries->length - 1), frame, stack, index);
}

static Text *compile_break (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	Buf buf = buf_new();
	put_text(&buf, compile_dispatch(value, nodes_get(child, 0), frame, stack, index));
	put(&buf, "break;");
	return finish(&buf);
}

static Text *compile_continue (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	Buf buf = buf_new();
	put_text(&buf, compile_dispatch(value, nodes_get(child, 0), frame, stack, index));
	put(&buf, "continue;");
	return finish(&buf);
}

static Text *compile_return (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	Buf buf = buf_new();
	put_text(&buf, compile_dispatch(value, nodes_get(child, 0), frame, stack, index));
	put(&buf, "return rax;");
	return finish(&buf);
}

static Text *compile_throw (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	Buf buf = buf_new();
	put_text(&buf, compile_dispatch(value, nodes_get(child, 0), frame, stack, index));
	put(&buf, "ally_throw(rax);");
	return finish(&buf);
}

static void put_try_return (Buf *buf, int64_t depth) {
	put(buf, "\n#undef return\n");
	if (depth) {
		put(buf, "#define return rcx=rax;longjmp(tj");
		put_i64(buf, depth);
		put(buf, ",-1);\n");
	}
}

static Text *compile_try (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	state_try = 1;
	int64_t depth = ++state_try_depth;
	Buf buf = buf_new();
	Node *handler = nodes_get(child, 1);
	int catches = handler && handler->props == token_catch;
	put(&buf, "{i64 tfg;volatile i64 tst=0;j64 tj");
	put_i64(&buf, depth);
	put(&buf, ";j64 *tjp=ally_jmp;ally_jmp=&tj");
	put_i64(&buf, depth);
	put(&buf, ";");
	put_try_return(&buf, depth);
	put(&buf, "switch(setjmp(tj");
	put_i64(&buf, depth);
	put(&buf, ")){case -1:tfg=-1;break;case 0:tfg=0;break;case 1:tfg=1;}if(!tst){tst=1;if(!tfg){");
	put_text(&buf, compile_dispatch(value, nodes_get(child, 0), frame, stack, index));
	put(&buf, "}}");
	if (catches) {
		put(&buf, "if(tst==1){tst=2;");
		put_text(&buf, compile_dispatch(value, handler, frame, stack, index));
		put(&buf, "}");
	}
	state_try_depth--;
	put_try_return(&buf, depth - 1);
	put(&buf, "ally_jmp=tjp;");
	if (!catches) put_text(&buf, compile_dispatch(value, handler, frame, stack, index));
	put_text(&buf, compile_dispatch(value, nodes_get(child, 2), frame, stack, index));
	put(&buf, "if(tfg>0)ally_throw(ally_err);if(tfg<0){rax=rcx;return rax;}}");
	return finish(&buf);
}

static Text *compile_catch (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	Buf buf = buf_new();
	put(&buf, "if(tfg>0){");
	put_text(&buf, compile_catch_binding(value, nodes_get(child, 0), frame, stack, index));
	put_text(&buf, compile_catch_body(value, nodes_get(child, 1), frame, stack, index));
	put(&buf, "}");
	put_text(&buf, compile_dispatch(value, nodes_get(child, 2), frame, stack, index));
	return finish(&buf);
}

static Text *compile_catch_binding (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	if (child && child->token == token_expression && child->props == token_assignment) {
		Buf buf = buf_new();
		put(&buf, "if(ally_err==null){");
		put_text(&buf, compile_dispatch(value, child, frame, stack, index));
		put(&buf, "}else{rax=ally_err;");
		put_text(&buf, compile_dispatch(value, node_at(child, 0), frame, stack, index));
		put(&buf, "}");
		return finish(&buf);
	}
	Buf buf = buf_new();
	put(&buf, "rax=ally_err;");
	put_text(&buf, compile_dispatch(value, child, frame, stack, index));
	return finish(&buf);
}

static Text *compile_catch_body (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	Node *guard = NULL;
	if (child && child->props == token_if && child->child_kind == CHILD_NODES && child->child.nodes && child->child.nodes->length == 1) {
		guard = child->child.nodes->items[0];
	}
	if (guard && guard->child_kind == CHILD_NODES && guard->child.nodes && !nodes_get(guard->child.nodes, 2)) {
		Buf buf = buf_new();
		put(&buf, "{");
		put_text(&buf, compile_children_prologue(child->value, child, stack, child->count));
		put_text(&buf, compile_dispatch(value, nodes_get(guard->child.nodes, 0), frame, stack, index));
		put(&buf, "if(any_to_bit(rax,i64)){tfg=0;");
		put_text(&buf, compile_dispatch(value, nodes_get(guard->child.nodes, 1), frame, stack, index));
		put(&buf, "}}");
		return finish(&buf);
	}
	Buf buf = buf_new();
	put(&buf, "tfg=0;");
	put_text(&buf, compile_dispatch(value, child, frame, stack, index));
	return finish(&buf);
}

static Text *compile_finally (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	Buf buf = buf_new();
	put_text(&buf, compile_dispatch(value, nodes_get(child, 0), frame, stack, index));
	put_text(&buf, compile_dispatch(value, nodes_get(child, 1), frame, stack, index));
	return finish(&buf);
}

static Text *compile_imports (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	Node *first = node_req(nodes_get(child, 0));
	Buf load = buf_new();
	if (first->types == token_builtin) {
		put(&load, "i64 mod_v=mod_");
		put_text(&load, texts_join(strs_req(first)));
		put(&load, "();p64 pbx=&mod_v;");
	} else {
		put(&load, "p64 pbx=&are[");
		put_i64(&load, (int64_t)node_req(frame)->module_index);
		put(&load, "];");
		if (frame->first_load) {
			put_text(&load, compile_dispatch(value, frame->module, frame, stack, index));
		}
	}
	Buf buf = buf_new();
	put(&buf, "{");
	put_text(&buf, finish(&load));
	put_text(&buf, compile_imports_binding(value, nodes_get(child, 1), frame, stack));
	put(&buf, "}");
	return finish(&buf);
}

static Text *compile_imports_binding (int64_t value, Node *child, Node *frame, int64_t stack) {
	if (node_req(child)->token == token_identifier) {
		Buf buf = buf_new();
		put(&buf, "rax=*pbx;");
		put_text(&buf, compile_identifier(value, child, frame, stack, child->index));
		return finish(&buf);
	}
	Buf buf = buf_new();
	NodeList *entries = nodes_req(child);
	for (size_t i = 0; i < entries->length; i++) {
		Node *entry = node_req(entries->items[i]);
		put(&buf, "{p64 mod=any_to_obj(*pbx,1);");
		put_text(&buf, compile_key(entry->child_kind == CHILD_STR ? entry->child.str : text_ascii("")));
		put(&buf, "static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;");
		put_text(&buf, compile_identifier(value, entry, frame, stack, entry->index));
		put(&buf, "}");
	}
	return finish(&buf);
}

static Text *compile_export (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	Buf buf = buf_new();
	put(&buf, "{");
	put_text(&buf, compile_dispatch(value, nodes_get(child, 0), frame, stack, index));
	put_text(&buf, compile_dispatch(value, nodes_get(child, 1), frame, stack, index));
	put(&buf, "if(pbx)*pbx=rax;}");
	return finish(&buf);
}

/* ------------------------------------------------------------------ assemble */

/* The globals and string objects, then main. linkage is "static " for one file, or "" when the
 * program is split into parts and other parts refer to them. */
static void put_strings (Buf *buf, const char *linkage) {
	for (size_t i = 0; state_strings && i < state_strings->length; i++) {
		put(buf, linkage);
		put(buf, "c32 _c");
		put_i64(buf, (int64_t)i);
		put(buf, "[]=");
		put_literal_units(buf, state_strings->items[i]);
		put(buf, ";");
		put(buf, linkage);
		put(buf, "i64 _s");
		put_i64(buf, (int64_t)i);
		put(buf, "[4]={0,(i64)_c");
		put_i64(buf, (int64_t)i);
		put(buf, ",(i64)(sizeof(_c");
		put_i64(buf, (int64_t)i);
		put(buf, ")/sizeof(c32)-1),(i64)&fun_of_str};\n");
	}
}

static void put_main (Buf *buf, Text *body) {
	put(buf, "\n#include \"cold.h\"\nint main(int argc, char** argv){");
	if (!state_try) put(buf, local_registers);
	put(buf, "_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;are=(p64)_re;arv=ars+");
	put_i64(buf, state_count);
	put(buf, ";do{");
	put_text(buf, body);
	put(buf, "}while(0);return 0;}");
}

/* Which part compiles function i when the program is split into parts. Part 0 holds main; each
 * function goes to the part with the least code so far, so the parts take about as long to compile. */
static size_t part_of_function (size_t i, size_t parts) {
	static size_t assigned_parts = 0;
	static size_t *assignment = NULL;
	if (assigned_parts != parts) {
		size_t *load = arena_alloc(ally_arena, parts * sizeof(size_t));
		assignment = arena_alloc(ally_arena, (state_stack->length ? state_stack->length : 1) * sizeof(size_t));
		load[0] = state_body ? state_body->length : 0;
		for (size_t f = 0; f < state_stack->length; f++) {
			size_t least = 0;
			for (size_t p = 1; p < parts; p++) {
				if (load[p] < load[least]) least = p;
			}
			assignment[f] = least;
			load[least] += state_stack->items[f]->length;
		}
		assigned_parts = parts;
	}
	return assignment[i];
}

/* Part `part` of the program as `parts` C files compiled separately and linked together. Part 0
 * defines the globals, the string objects and main; every part declares them and all functions. */
Text *compile_part (size_t part, size_t parts) {
	Buf buf = buf_new();
	put(&buf, "#include \"runtime.h\"\n");
	if (part == 0) {
		put(&buf, "static i64 _re[");
		put_i64(&buf, state_files->length ? (int64_t)state_files->length : 1);
		put(&buf, "];\nstatic i64 _rs[8388608];\n");
		put_strings(&buf, "");
	} else {
		for (size_t i = 0; state_strings && i < state_strings->length; i++) {
			put(&buf, "extern i64 _s");
			put_i64(&buf, (int64_t)i);
			put(&buf, "[4];");
		}
		put(&buf, "\n");
	}
	for (size_t i = 0; i < state_stack->length; i++) {
		put(&buf, "i64 fun");
		put_i64(&buf, (int64_t)i);
		put(&buf, "(i64,p64,p64);");
	}
	put(&buf, "\n");
	for (size_t i = 0; i < state_stack->length; i++) {
		if (part_of_function(i, parts) != part) continue;
		Text *body = state_stack->items[i];
		/* each body starts "static i64 funN(", which becomes external so other parts can call it */
		put_text(&buf, &(Text){body->units + 7, body->length - 7});
	}
	if (part == 0) put_main(&buf, state_body);
	return finish(&buf);
}

static Text *compile_assemble (Text *body) {
	Buf buf = buf_new();
	put(&buf, "#include \"runtime.h\"\nstatic i64 _re[");
	put_i64(&buf, state_files->length ? (int64_t)state_files->length : 1);
	put(&buf, "];\nstatic i64 _rs[8388608];\n");
	put_strings(&buf, "static ");
	for (size_t i = 0; i < state_stack->length; i++) {
		put(&buf, "static i64 fun");
		put_i64(&buf, (int64_t)i);
		put(&buf, "(i64,p64,p64);");
	}
	for (size_t i = 0; i < state_stack->length; i++) {
		put_text(&buf, state_stack->items[i]);
	}
	put_main(&buf, body);
	return finish(&buf);
}
