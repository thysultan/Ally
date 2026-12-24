/* Port of src/Compiler.js. Each compile_* function returns the C text for one node.
 * The JavaScript builds text with `+`, and several calls have side effects (state_stack,
 * state_count, state_after, frame.props, child.types). Each call here appends to a builder in
 * the order the JavaScript evaluates it, so the side effects happen in the same sequence.
 * Parameters are Values because the JavaScript passes arrays, nodes, undefined, and numbers
 * through the same slots. */
#include <math.h>
#include <stdint.h>
#include <string.h>

#include "js.h"

#define UNUSED __attribute__((unused))
#define CF(name) static Text *name (UNUSED Value value, UNUSED Value child, UNUSED Value frame, UNUSED Value stack, UNUSED Value index)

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

static void put_room (Buf *buf, size_t extra) {
	if (buf->length + extra <= buf->capacity) return;
	size_t next = buf->capacity ? buf->capacity : 256;
	while (next < buf->length + extra) next *= 2;
	uint16_t *units = arena_alloc(js_arena, next * sizeof(uint16_t));
	if (buf->length) memcpy(units, buf->units, buf->length * sizeof(uint16_t));
	buf->units = units;
	buf->capacity = next;
}

/* append an ASCII literal from the JavaScript source */
static void put (Buf *buf, const char *s) {
	size_t count = strlen(s);
	put_room(buf, count);
	for (size_t i = 0; i < count; i++) buf->units[buf->length++] = (unsigned char)s[i];
}

static void put_text (Buf *buf, Text *text) {
	put_room(buf, text->length);
	if (text->length) memcpy(buf->units + buf->length, text->units, text->length * sizeof(uint16_t));
	buf->length += text->length;
}

/* append a value the way a JavaScript string + converts it */
static void put_val (Buf *buf, Value value) {
	put_text(buf, to_str(value));
}

static Text *finish (Buf *buf) {
	Text *text = arena_alloc(js_arena, sizeof(Text));
	text->units = buf->units ? buf->units : arena_alloc(js_arena, sizeof(uint16_t));
	text->length = buf->length;
	return text;
}

/* ------------------------------------------------------------------ JavaScript helpers */

static Value str (const char *s) {
	return V_str(text_ascii(s));
}

/* value === 'literal' */
static int is_text (Value v, const char *s) {
	return v.kind == K_STR && text_eq(v.as.s, s);
}

/* a || b */
static Value or_else (Value a, Value b) {
	return truthy(a) ? a : b;
}

/* x?.length: undefined for a base that is not an array or string */
static Value opt_length (Value v) {
	if (v.kind == K_ARR) return V_num((double)v.as.a->length);
	if (v.kind == K_STR) return V_num((double)v.as.s->length);
	return V_undef();
}

/* Math.max(a, b): NaN when either side is NaN */
static double max2 (double a, double b) {
	if (isnan(a) || isnan(b)) return NAN;
	return a > b ? a : b;
}

/* array.join('') */
static Text *join_empty (Arr *items) {
	Buf buf = buf_new();
	for (size_t i = 0; i < items->length; i++) {
		Value item = items->items[i];
		if (item.kind != K_UNDEF && item.kind != K_NULL) put_val(&buf, item);
	}
	return finish(&buf);
}

/* the JavaScript state_stack: one C function body per function literal, in the order they are reserved */
static Arr *state_stack = NULL;

/* this.state_after: undefined until a parameter list sets it */
static Value state_after;

/* ------------------------------------------------------------------ forward declarations */

CF(compile_dispatch);
CF(compile_statement);
CF(compile_expression);
CF(compile_subroutine);
CF(compile_membership);
CF(compile_identifier);
CF(compile_identifier_prologue);
CF(compile_identifier_epilogue);
CF(compile_identifier_iterator);
CF(compile_identifier_iterable);
CF(compile_identifier_property);
CF(compile_literal);
CF(compile_literal_number);
CF(compile_literal_string);
CF(compile_literal_string_object);
CF(compile_function);
CF(compile_function_prologue);
CF(compile_function_epilogue);
CF(compile_children);
CF(compile_children_prologue);
CF(compile_children_epilogue);
CF(compile_children_iterator);
CF(compile_children_dispatch);
CF(compile_children_allocate);
CF(compile_children_relocate);
CF(compile_destruct);
CF(compile_destruct_iterator);
CF(compile_destruct_dispatch);
CF(compile_operator);
CF(compile_operator_prologue);
CF(compile_operator_epilogue);
CF(compile_operator_dispatch);
CF(compile_operator_iterable);
CF(compile_operator_generate);
CF(compile_operator_property);
CF(compile_else);
CF(compile_if);
CF(compile_if_prologue);
CF(compile_if_epilogue);
CF(compile_switch);
CF(compile_switch_prologue);
CF(compile_switch_epilogue);
CF(compile_case);
CF(compile_case_prologue);
CF(compile_case_epilogue);
CF(compile_range);
CF(compile_range_prologue);
CF(compile_range_epilogue);
CF(compile_do);
CF(compile_do_prologue);
CF(compile_do_epilogue);
CF(compile_while);
CF(compile_while_prologue);
CF(compile_while_epilogue);
CF(compile_for);
CF(compile_for_prologue);
CF(compile_for_epilogue);
CF(compile_for_condition);
CF(compile_for_iteration);
CF(compile_break);
CF(compile_continue);
CF(compile_return);
CF(compile_throw);
CF(compile_try);
CF(compile_try_prologue);
CF(compile_try_epilogue);
CF(compile_catch);
CF(compile_catch_binding);
CF(compile_catch_body);
CF(compile_finally);
CF(compile_imports);
CF(compile_imports_binding);
CF(compile_export);
CF(compile_export_prologue);
CF(compile_export_epilogue);
CF(compile_assemble);
CF(compile_assemble_prologue);
CF(compile_assemble_epilogue);

static Text *compile_function_iterator (Value value, Value child, Value frame, Value stack, Value index, Value name);
static Text *compile_key (Value name);
/* ------------------------------------------------------------------ program and dispatch */

/* compile_program: the entry point, called as compile_program(0, program, null, [], 0) */
Text *compile_program (Value value, Value child, Value frame, Value stack, Value index) {
	if (!state_stack) state_stack = arr_new();
	Text *body = compile_dispatch(value, child, V_null(), stack, index);
	/* top-level variables occupy the first slots of the global stack, the frame for calls starts after them */
	state_count += to_num(NFIELD(child, count));
	return compile_assemble(str("main"), V_str(body), frame, stack, index);
}

CF(compile_dispatch) {
	switch (js_key(FIELD(child, token))) {
		case token_literal:
			return compile_literal(NFIELD(child, value), child, frame, stack, index);
		/* an operator node keeps its operator in props, i.e a unary - is compiled as a literal placeholder */
		case token_operator:
			return compile_literal(NFIELD(child, props), child, frame, stack, index);
		case token_statement:
			return compile_statement(NFIELD(child, value), NFIELD(child, child), child, stack, index);
		case token_subroutine:
			return compile_subroutine(NFIELD(child, token), child, frame, stack, index);
		case token_membership:
			return compile_membership(NFIELD(child, token), child, frame, stack, index);
		case token_expression:
			return compile_expression(NFIELD(child, value), child, frame, stack, index);
		case token_identifier:
			return compile_identifier(value, child, frame, stack, NFIELD(child, index));
		default:
			return text_ascii("");
	}
}

CF(compile_statement) {
	switch (js_key(value)) {
		case token_else: return compile_else(value, child, frame, stack, index);
		case token_if: return compile_if(value, child, frame, stack, index);
		case token_switch: return compile_switch(value, child, frame, stack, index);
		case token_case: return compile_case(value, child, frame, stack, index);
		case token_do: return compile_do(value, child, frame, stack, index);
		case token_while: return compile_while(value, child, frame, stack, index);
		case token_for: return compile_for(value, child, frame, stack, index);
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

CF(compile_expression) {
	switch (js_key(value)) {
		case token_operator:
			return compile_operator(NFIELD(child, props), NFIELD(child, child), frame, stack, index);
		case token_expression: {
			/* a call's arguments or an array's elements are counted by their children, declarations do not add to the count */
			Value count;
			if (leq(NFIELD(child, props), NUM(token_membership))) {
				count = js_length(NFIELD(child, child));
			} else {
				count = V_num(to_num(NFIELD(child, count)) - to_num(NFIELD(child, stack)));
			}
			return compile_children(NFIELD(child, props), child, frame, stack, count);
		}
		default:
			return compile_destruct(value, child, frame, stack, index);
	}
}

CF(compile_subroutine) {
	return compile_children(value, child, frame, stack, NFIELD(child, count));
}

CF(compile_membership) {
	/* child.count = child.child.length, and the new count is the index argument */
	Value length = js_length(NFIELD(child, child));
	NFIELD(child, count) = length;
	return compile_children(value, child, frame, stack, length);
}

/* ------------------------------------------------------------------ identifier */

CF(compile_identifier) {
	if (truthy(NFIELD(child, self))) {
		Buf buf = buf_new();
		put_text(&buf, compile_identifier_iterator(value, child, frame, stack, index));
		put(&buf, "rax=sub_to_any(pax);");
		return finish(&buf);
	}
	Buf buf = buf_new();
	put_text(&buf, compile_identifier_prologue(value, child, frame, stack, index));
	put_text(&buf, compile_identifier_epilogue(value, child, frame, stack, index));
	return finish(&buf);
}

CF(compile_identifier_prologue) {
	/* global variable reference from any scope */
	if (truthy(NFIELD(child, global))) {
		Buf buf = buf_new();
		put(&buf, "pax=&ars[");
		put_val(&buf, NFIELD(child, value));
		put(&buf, "];");
		return finish(&buf);
	}
	Value scope = or_else(FIELD(child, frame), frame);
	/* closure/object scope: either the defining frame (target) is heap-allocated, or the current scope is */
	Value target = or_else(FIELD(child, target), scope);
	if (truthy(FIELD(target, types))) {
		if (truthy(NFIELD(child, types))) {
			if (leq(FIELD(scope, types), NUM(token_subroutine))) {
				if (leq(FIELD(scope, props), NUM(token_iterable))) {
					Buf buf = buf_new();
					put_text(&buf, compile_identifier_iterator(value, child, scope, stack, index));
					put_text(&buf, compile_identifier_iterable(value, child, scope, stack, index));
					return finish(&buf);
				}
			}
		}
		Buf buf = buf_new();
		put_text(&buf, compile_identifier_iterator(value, child, scope, stack, index));
		put(&buf, "pax=&mem_to_get(pax,p64)[");
		put_val(&buf, index);
		put(&buf, "];");
		return finish(&buf);
	}
	if (truthy(FIELD(scope, state)) || truthy(NFIELD(child, state))) {
		/* non closure function scope */
		Buf buf = buf_new();
		put(&buf, "pax=&arv[");
		put_val(&buf, index);
		put(&buf, "];");
		return finish(&buf);
	}
	/* global scope */
	Buf buf = buf_new();
	put(&buf, "pax=&ars[");
	put_val(&buf, NFIELD(child, value));
	put(&buf, "];");
	return finish(&buf);
}

CF(compile_identifier_epilogue) {
	if (truthy(NFIELD(child, types))) {
		if (leq(NFIELD(frame, types), NUM(token_subroutine)) || (leq(value, NUM(token_parameters)) && leq(FIELD(FIELD(child, frame), types), NUM(token_subroutine)))) {
			if (leq(NFIELD(frame, props), NUM(token_iterable))) {
				return compile_identifier_iterable(value, child, frame, stack, index);
			}
			return compile_identifier_property(value, child, frame, stack, index);
		}
		return text_ascii("*pax=rax;");
	}
	return text_ascii("rax=*pax;");
}

CF(compile_identifier_iterator) {
	/* count heap-allocated frames between child.frame and child.target (0 for declarations or the same frame) */
	double hops = 0;
	if (!truthy(NFIELD(child, types)) && truthy(NFIELD(child, target))) {
		Value s = NFIELD(child, frame);
		while (truthy(s) && !same(s, NFIELD(child, target))) {
			if (truthy(FIELD(s, types))) hops++;
			s = FIELD(s, frame);
		}
	}
	Buf buf = buf_new();
	put(&buf, "pax=art;eax=");
	put_val(&buf, V_num(hops));
	put(&buf, ";while(eax--)pax=env_to_get(pax,p64);");
	return finish(&buf);
}

CF(compile_identifier_iterable) {
	Buf buf = buf_new();
	put(&buf, "any_to_key(rax,IS_SUB,&pax,pax,&nop,0,rdi-rsi-");
	put_val(&buf, index);
	put(&buf, ");");
	put_text(&buf, compile_identifier_property(value, child, frame, stack, index));
	return finish(&buf);
}

CF(compile_identifier_property) {
	Buf buf = buf_new();
	if (is_text(NFIELD(child, child), "super")) put(&buf, "rax=_sup;");
	put(&buf, "*pax=rax;");
	put_text(&buf, compile_key(NFIELD(child, child)));
	put(&buf, "pax[rdi]=rax;");
	return finish(&buf);
}

/* ------------------------------------------------------------------ literal */

CF(compile_literal) {
	/* true, false and null are identifiers the parser marks as literals, the keyword is in props */
	Value kind = value;
	if (leq(value, NUM(token_identifier)) || leq(value, NUM(token_variable))) {
		kind = NFIELD(child, props);
	}
	switch (js_key(kind)) {
		case token_number:
			return compile_literal_number(NFIELD(child, props), NFIELD(child, child), frame, stack, index);
		case token_string: {
			Text *text = join_empty(arr_of(NFIELD(child, child)));
			Text *head = compile_literal_string(kind, V_str(text), frame, stack, index);
			Text *tail = compile_literal_string_object(NFIELD(child, props), child, frame, stack, index);
			Buf buf = buf_new();
			put_text(&buf, head);
			put_text(&buf, tail);
			return finish(&buf);
		}
		case token_function: {
			/* reserve the function's name before compiling its body, so nested functions get their own names */
			double name = (double)state_stack->length;
			arr_push(state_stack, V_str(text_ascii("")));
			Text *body = compile_function_iterator(NFIELD(child, types), child, frame, V_num(0), index, V_num(name));
			arr_set(state_stack, name, V_str(body));
			return compile_function(NFIELD(child, props), child, frame, stack, V_num(name));
		}
		default:
			switch (js_key(kind)) {
				case token_null:
					return text_ascii("rax=null;");
				case token_true:
					return text_ascii("rax=true;");
				case token_false:
					return text_ascii("rax=false;");
				/* unary operators take a placeholder for the left operand, the operand is the right child */
				case token_subtract:
				case token_addition:
				case token_bitwise_not:
				case token_logical_not:
					return text_ascii("rax=0;");
				default:
					return text_ascii("");
			}
	}
}

CF(compile_literal_number) {
	Buf buf = buf_new();
	put(&buf, "rax=any_to_dec(");
	put_val(&buf, child);
	put(&buf, ",");
	put_val(&buf, value);
	put(&buf, ");");
	return finish(&buf);
}

/* a property name as a string value, so that keys compare by content */
static Text *compile_key (Value name) {
	Text *head = compile_literal_string(V_num(token_string), name, V_null(), V_null(), V_num(0));
	Text *tail = compile_literal_string_object(js_length(name), V_null(), V_null(), V_null(), V_num(0));
	Buf buf = buf_new();
	put_text(&buf, head);
	put_text(&buf, tail);
	return finish(&buf);
}

CF(compile_literal_string) {
	Buf buf = buf_new();
	put(&buf, "{static s32 rbp=U\"");
	put_val(&buf, child);
	put(&buf, "\";rax=any_to_i64(rbp);}");
	return finish(&buf);
}

CF(compile_literal_string_object) {
	Buf buf = buf_new();
	put(&buf, "{static i64 rbp[4];fun_to_set(rbp,&fun_of_str);len_to_set(rbp,");
	put_val(&buf, value);
	put(&buf, ");env_to_set(rbp,art);mem_to_set(rbp,rax);rax=str_to_any(rbp);}");
	return finish(&buf);
}

/* ------------------------------------------------------------------ function */

CF(compile_function) {
	Buf buf = buf_new();
	put(&buf, "{");
	put_text(&buf, compile_function_prologue(value, child, frame, stack, index));
	put_text(&buf, compile_function_epilogue(value, child, frame, stack, index));
	put(&buf, "}");
	return finish(&buf);
}

CF(compile_function_prologue) {
	/* heap-allocate the function object when it may capture a dynamic environment */
	if (truthy(NFIELD(child, types)) || truthy(NFIELD(child, state))) {
		return text_ascii("p64 rbp=new_to_get(0,8);");
	}
	return text_ascii("static i64 rbp[4];");
}

CF(compile_function_epilogue) {
	/* the length of a function is its parameter count i.e sizeof fun var a, var b {} is 2 */
	Value first = js_index(NFIELD(child, child), 0);
	Value length = opt_length(FIELD(first, child));
	Buf buf = buf_new();
	put(&buf, "fun_to_set(rbp,&fun");
	put_val(&buf, index);
	put(&buf, ");len_to_set(rbp,");
	put_val(&buf, or_else(length, V_num(0)));
	put(&buf, ");env_to_set(rbp,art);rax=fun_to_any(rbp);");
	return finish(&buf);
}

static Text *compile_function_iterator (Value value, Value child, Value frame, Value stack, Value index, Value name) {
	switch (js_key(value)) {
		case token_subroutine:
			if (truthy(NFIELD(child, superclass))) {
				Buf buf = buf_new();
				put(&buf, "static i64 fun");
				put_val(&buf, name);
				put(&buf, "(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);do{{");
				put_text(&buf, compile_dispatch(value, NFIELD(child, superclass), frame, stack, index));
				put(&buf, "p64 _sp=any_to_obj(rax,1);i64 _sup=fun_to_get(_sp,x64)(arc,arv,_sp);");
				put_text(&buf, compile_children_prologue(value, child, frame, stack, NFIELD(child, count)));
				put(&buf, "{rax=_sup;");
				put_text(&buf, compile_children_iterator(value, child, frame, stack, NFIELD(child, count)));
				put(&buf, "fun_to_set(rbp,&fun");
				put_val(&buf, name);
				put(&buf, ");any_to_ext(rbp,_sup);rax=sub_to_any(rbp);}}}while(0);return rax;}");
				return finish(&buf);
			} else {
				Buf buf = buf_new();
				put(&buf, "static i64 fun");
				put_val(&buf, name);
				put(&buf, "(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);do{");
				put_text(&buf, compile_children(value, child, frame, stack, NFIELD(child, count)));
				put(&buf, "fun_to_set(rbp,&fun");
				put_val(&buf, name);
				put(&buf, ");}while(0);return rax;}");
				return finish(&buf);
			}
		default: {
			Buf buf = buf_new();
			put(&buf, "static i64 fun");
			put_val(&buf, name);
			put(&buf, "(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);do{");
			put_text(&buf, compile_children(value, child, frame, stack, NFIELD(child, count)));
			put(&buf, "}while(0);return rax;}");
			return finish(&buf);
		}
	}
}

/* ------------------------------------------------------------------ children */

CF(compile_children) {
	/* membership entries number from the parent's stack, so the next stack depends on the index */
	Value next = stack;
	if (leq(value, NUM(token_membership)) && !truthy(NFIELD(child, types))) {
		double base = max2(to_num(NFIELD(child, index)), to_num(or_else(stack, V_num(0))));
		next = js_add(V_num(base), index);
	}
	Buf buf = buf_new();
	put_text(&buf, compile_children_prologue(value, child, frame, stack, index));
	put(&buf, "{");
	put_text(&buf, compile_children_iterator(value, child, frame, next, index));
	put_text(&buf, compile_children_epilogue(value, child, frame, stack, index));
	put(&buf, "}");
	return finish(&buf);
}

CF(compile_children_prologue) {
	switch (js_key(value)) {
		case token_enviroment:
			if (truthy(NFIELD(child, types))) {
				return compile_children_allocate(value, child, frame, stack, index);
			}
			return compile_children_relocate(value, child, frame, NFIELD(child, index), index);
		case token_subroutine:
			/* a block whose variables are captured is a heap environment, not an object */
			if (truthy(NFIELD(child, types))) {
				Value kind = leq(NFIELD(child, types), NUM(token_enviroment)) ? NFIELD(child, types) : value;
				return compile_children_allocate(kind, child, frame, stack, index);
			}
			return compile_children_relocate(value, child, frame, NFIELD(child, index), index);
		case token_membership:
			if (truthy(NFIELD(child, types))) {
				return compile_children_allocate(value, child, frame, stack, index);
			}
			return compile_children_relocate(value, child, frame, V_num(max2(to_num(NFIELD(child, index)), to_num(or_else(stack, V_num(0))))), index);
		case token_parameters: {
			Buf buf = buf_new();
			put(&buf, "i64 agn=arc>");
			put_val(&buf, js_length(NFIELD(child, child)));
			put(&buf, "?arc:");
			put_val(&buf, js_length(NFIELD(child, child)));
			put(&buf, ";i64 ags[agn+1];for(i64 i=0;i<agn;i++)ags[i]=i<arc?arv[i]:null;");
			return finish(&buf);
		}
		default:
			return text_ascii("");
	}
}

CF(compile_children_epilogue) {
	switch (js_key(value)) {
		case token_subroutine:
			if (truthy(NFIELD(child, types)) && !leq(NFIELD(child, types), NUM(token_enviroment))) {
				return text_ascii("rax=sub_to_any(rbp);");
			}
			return text_ascii("");
		case token_membership:
			if (truthy(NFIELD(child, types))) {
				return text_ascii("rax=mem_to_any(rbp);");
			}
			return text_ascii("");
		default:
			return text_ascii("");
	}
}

/* child.child.reduce(...): the entries are dispatched with child as their frame */
CF(compile_children_iterator) {
	Buf buf = buf_new();
	put(&buf, "{");
	Arr *entries = arr_of(NFIELD(child, child));
	for (size_t i = 0; i < entries->length; i++) {
		put(&buf, "{");
		put_text(&buf, compile_children_dispatch(value, entries->items[i], child, stack, V_num((double)i)));
		put(&buf, "}");
	}
	put(&buf, "}");
	return finish(&buf);
}

CF(compile_children_dispatch) {
	switch (js_key(value)) {
		/* arguments are read from a copy, a pattern binds locals that overlap the argument slots */
		/* parameters after a rest parameter take the last arguments i.e (var ...args, var a) */
		case token_parameters: {
			Arr *siblings = arr_of(NFIELD(frame, child));
			double rest = -1;
			for (size_t i = 0; i < siblings->length; i++) {
				if (leq(FIELD(siblings->items[i], props), NUM(token_iterable))) {
					rest = (double)i;
					break;
				}
			}
			double after = (double)siblings->length - to_num(index);
			state_after = V_num(after - 1);
			Buf buf = buf_new();
			if (rest > -1 && to_num(index) > rest) {
				put(&buf, "rax=arc-");
				put_val(&buf, V_num(after));
				put(&buf, ">=");
				put_val(&buf, V_num(rest));
				put(&buf, "?ags[arc-");
				put_val(&buf, V_num(after));
				put(&buf, "]:null;");
			} else {
				put(&buf, "rax=ags[");
				put_val(&buf, index);
				put(&buf, "];");
			}
			put_text(&buf, compile_dispatch(value, child, frame, stack, index));
			return finish(&buf);
		}
		case token_membership: {
			Buf buf = buf_new();
			put(&buf, "{");
			put_text(&buf, compile_dispatch(value, child, frame, stack, index));
			put(&buf, "}");
			if (!(leq(NFIELD(child, value), NUM(token_operator)) && leq(NFIELD(child, props), NUM(token_iterable)))) {
				put(&buf, "rsp[");
				put_val(&buf, index);
				if (leq(NFIELD(frame, props), NUM(token_iterable))) put(&buf, "+rsi");
				put(&buf, "]=rax;");
			}
			return finish(&buf);
		}
		/* dictionary entry i.e {[key, value]} */
		case token_subroutine:
			if (leq(NFIELD(frame, types), NUM(token_subroutine)) && leq(NFIELD(child, token), NUM(token_membership))) {
				NFIELD(child, types) = NUM(token_membership);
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

CF(compile_children_allocate) {
	switch (js_key(value)) {
		case token_enviroment:
		case token_subroutine: {
			Buf buf = buf_new();
			put(&buf, "i64 rsi=0;i64 rdi=");
			put_val(&buf, index);
			put(&buf, ";p64 rbp=new_to_get(0,8);");
			if (truthy(index)) {
				put(&buf, js_key(value) == token_subroutine ? "p64 rsp=new_to_get(rdi*2,8);mem_to_set(rbp,rsp);" : "p64 rsp=new_to_get(rdi*1,8);mem_to_set(rbp,rsp);");
			}
			put(&buf, "len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;");
			return finish(&buf);
		}
		case token_membership: {
			Buf buf = buf_new();
			put(&buf, "i64 rsi=0;i64 rdi=");
			put_val(&buf, index);
			put(&buf, ";p64 rbp=new_to_get(0,8);");
			if (truthy(index)) {
				put(&buf, "p64 rsp=new_to_get(rdi*1,8);mem_to_set(rbp,rsp);");
			}
			put(&buf, "len_to_set(rbp,rdi);");
			return finish(&buf);
		}
		default:
			return text_ascii("");
	}
}

CF(compile_children_relocate) {
	switch (js_key(value)) {
		case token_membership: {
			Buf buf = buf_new();
			put(&buf, "i64 rsi=0;i64 rdi=");
			put_val(&buf, index);
			put(&buf, ";p64 rbp=0;p64 rsp=arv+");
			put_val(&buf, stack);
			put(&buf, ";");
			return finish(&buf);
		}
		default:
			return text_ascii("");
	}
}

/* ------------------------------------------------------------------ destructure */

CF(compile_destruct) {
	switch (js_key(value)) {
		case token_for_in:
		case token_for_of:
		case token_initialize:
		case token_assignment: {
			Buf buf = buf_new();
			put(&buf, "{");
			put_text(&buf, compile_dispatch(value, js_index(NFIELD(child, child), 1), frame, stack, index));
			put_text(&buf, compile_dispatch(value, js_index(NFIELD(child, child), 0), frame, stack, index));
			put(&buf, "}");
			return finish(&buf);
		}
		case token_assignment_optional:
			/* the JavaScript calls this.compile_destruct_prologue, which the class does not define, so it throws here */
			js_fail();
			return text_ascii("");
		case token_subroutine:
		case token_membership:
			return compile_destruct_iterator(value, child, frame, stack, index);
		default:
			return text_ascii("");
	}
}

CF(compile_destruct_iterator) {
	Buf buf = buf_new();
	put(&buf, "{p64 dsv=any_to_obj(rax,1);i64 dsc=len_to_get(dsv,i64);i64 rbx=rax;p64 pbx=dsv;");
	Arr *entries = arr_of(NFIELD(child, child));
	for (size_t i = 0; i < entries->length; i++) {
		put(&buf, "{");
		put_text(&buf, compile_destruct_dispatch(value, entries->items[i], child, stack, V_num((double)i)));
		put(&buf, "}");
	}
	put(&buf, "}");
	return finish(&buf);
}

CF(compile_destruct_dispatch) {
	Value kind = (leq(NFIELD(child, token), NUM(token_expression)) && leq(NFIELD(child, value), NUM(token_operator))) ? NFIELD(child, value) : NFIELD(child, token);
	switch (js_key(kind)) {
		case token_identifier:
			switch (js_key(value)) {
				case token_subroutine: {
					Buf buf = buf_new();
					put_text(&buf, compile_operator_epilogue(value, child, frame, stack, index));
					put_text(&buf, compile_dispatch(value, child, frame, stack, index));
					return finish(&buf);
				}
				case token_membership: {
					Buf buf = buf_new();
					put_text(&buf, compile_literal_number(V_num(0), index, frame, stack, index));
					put_text(&buf, compile_operator_dispatch(value, child, frame, stack, index));
					put_text(&buf, compile_dispatch(value, child, frame, stack, index));
					return finish(&buf);
				}
				default:
					/* the JavaScript breaks out of the switch here, so the function returns undefined, which concatenates as "undefined" */
					return text_ascii("undefined");
			}
		case token_operator:
			if (js_key(NFIELD(child, props)) == token_iterable) {
				switch (js_key(value)) {
					/* the rest of an object without the keys named in the pattern i.e {a, ...rest} = o */
					case token_subroutine: {
						Arr *siblings = arr_of(NFIELD(frame, child));
						Arr *keys = arr_new();
						for (size_t i = 0; i < siblings->length; i++) {
							Value entry = siblings->items[i];
							if (leq(entry, child)) continue;
							Value key;
							if (leq(NFIELD(entry, token), NUM(token_identifier))) {
								key = NFIELD(entry, child);
							} else {
								Value inner = FIELD(entry, child);
								key = (inner.kind == K_UNDEF || inner.kind == K_NULL) ? V_undef() : FIELD(js_index(inner, 0), child);
							}
							if (key.kind == K_STR) arr_push(keys, key);
						}
						Buf buf = buf_new();
						put_text(&buf, compile_dispatch(value, child, frame, stack, index));
						put(&buf, "{i64 kys[");
						put_val(&buf, V_num((double)keys->length + 1));
						put(&buf, "];");
						for (size_t i = 0; i < keys->length; i++) {
							put_text(&buf, compile_key(keys->items[i]));
							put(&buf, "kys[");
							put_val(&buf, V_num((double)i));
							put(&buf, "]=rax;");
						}
						put(&buf, "rax=*pax=any_to_rst(rbx,kys,");
						put_val(&buf, V_num((double)keys->length));
						put(&buf, ");}");
						return finish(&buf);
					}
					case token_membership: {
						Buf buf = buf_new();
						put_text(&buf, compile_dispatch(value, child, frame, stack, index));
						put(&buf, "rbx=any_to_pat(");
						put_val(&buf, index);
						put(&buf, ",dsc,dsv);rax=*pax=rbx;");
						return finish(&buf);
					}
					default:
						break;
				}
			} else {
				Arr *entries = arr_of(NFIELD(child, child));
				for (size_t i = 0; i < entries->length; i++) {
					Value entry = entries->items[i];
					if (js_key(FIELD(entry, token)) == token_identifier) {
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

CF(compile_operator) {
	/* the right operand gets its own block, both operands may declare locals i.e [1] === [1] */
	Buf buf = buf_new();
	put(&buf, "{");
	put_text(&buf, compile_operator_prologue(value, js_index(child, 0), frame, stack, index));
	put(&buf, "i64 rbx=rax;p64 pbx=pax;{");
	put_text(&buf, compile_operator_epilogue(value, js_index(child, 1), frame, stack, index));
	put(&buf, "}}");
	return finish(&buf);
}

CF(compile_operator_prologue) {
	return compile_dispatch(value, child, frame, stack, index);
}

CF(compile_operator_epilogue) {
	switch (js_key(value)) {
		case token_for_in:
		case token_for_of: {
			Buf buf = buf_new();
			put(&buf, "if(rbp==0){{");
			put_text(&buf, compile_dispatch(value, child, frame, stack, index));
			put(&buf, js_key(value) == token_for_in
				? "}rsi=rax;rbp=any_to_obj(rax,1);}if(rdi<len_to_get(rbp,i64)){rax=*pbx=key_in_obj(rbp,rdi++,rsi);}else{break;}"
				: "}rsi=rax;rbp=any_to_obj(rax,1);}if(rdi<len_to_get(rbp,i64)){rax=*pbx=key_of_obj(rbp,rdi++,rsi);}else{break;}");
			return finish(&buf);
		}
		case token_logical_if: {
			/* [, ...child.child] when the declaration is an initializer, otherwise [, child] */
			Arr *parts = arr_new();
			arr_push(parts, V_undef());
			if (leq(NFIELD(child, props), NUM(token_initialize))) {
				Arr *items = arr_of(NFIELD(child, child));
				for (size_t i = 0; i < items->length; i++) arr_push(parts, items->items[i]);
			} else {
				arr_push(parts, child);
			}
			return compile_if(value, V_arr(parts), frame, stack, index);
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
			put_text(&buf, compile_operator_dispatch(V_num(token_assignment), child, frame, stack, index));
			put(&buf, "}");
			return finish(&buf);
		}
		case token_properties:
		case token_properties_optional:
		case token_assignment_properties:
		case token_assignment_properties_optional:
		case token_subroutine: {
			Buf buf = buf_new();
			put_text(&buf, compile_operator_property(value, child, frame, stack, index));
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

/* a compound assignment i.e += is the operator, then the assignment */
static Text *compound (double operator_token, Value child, Value frame, Value stack, Value index) {
	Buf buf = buf_new();
	put_text(&buf, compile_operator_dispatch(V_num(operator_token), child, frame, stack, index));
	put_text(&buf, compile_operator_dispatch(V_num(token_assignment), child, frame, stack, index));
	return finish(&buf);
}

CF(compile_operator_dispatch) {
	switch (js_key(value)) {
		/* int(x) chr(x) dec(x) flt(x) str(x) obj(x) var(x) */
		case token_integer: return text_ascii("rax=any_to_cast(rax,1);");
		case token_character: return text_ascii("rax=any_to_cast(rax,2);");
		case token_decimal: return text_ascii("rax=any_to_cast(rax,3);");
		case token_float: return text_ascii("rax=any_to_cast(rax,4);");
		case token_string: return text_ascii("rax=any_to_cast(rax,5);");
		case token_object: return text_ascii("rax=any_to_cast(rax,6);");
		case token_variable: return text_ascii("rax=any_to_cast(rax,7);");
		/* () [] */
		case token_expression: return text_ascii("pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);");
		case token_membership: return text_ascii("pax=&pbx;rax=any_to_idx(rax,rbx,&pax,0);");
		case token_assignment_membership: return text_ascii("pax=&pbx;rax=any_to_idx(rax,rbx,&pax,pbx);");
		/* => */
		case token_direction: return text_ascii("break;");
		/* .. ... */
		case token_generate:
			return compile_operator_generate(value, child, frame, stack, index);
		/* call arguments are not heap allocated, they spread like an array i.e f(...a) */
		case token_iterable: {
			/* object spread inserts the entries, the declared slots keep their positions */
			if (leq(NFIELD(frame, types), NUM(token_subroutine))) {
				return compile_operator_iterable(NUM(token_subroutine), child, frame, stack, index);
			}
			Value kind;
			if (leq(NFIELD(frame, props), NUM(token_parameters))) {
				kind = NUM(token_parameters);
			} else {
				Value fallback = (leq(NFIELD(frame, props), NUM(token_membership)) || leq(NFIELD(frame, props), NUM(token_iterable))) ? NUM(token_membership) : NUM(0);
				kind = truthy(NFIELD(frame, types)) ? NFIELD(frame, types) : fallback;
			}
			if (!leq(NFIELD(frame, props), NUM(token_parameters))) {
				NFIELD(frame, props) = value;
			}
			return compile_operator_iterable(kind, child, frame, stack, index);
		}
		/* : */
		case token_initialize:
		/* = */
		case token_assignment:
			return text_ascii("*pbx=rax;");
		/* ?= */
		case token_assignment_optional:
			return text_ascii("if(rax==null)");
		/* += -= /= %= */
		case token_assignment_addition: return compound(token_addition, child, frame, stack, index);
		case token_assignment_subtract: return compound(token_subtract, child, frame, stack, index);
		case token_assignment_division: return compound(token_division, child, frame, stack, index);
		case token_assignment_modulous: return compound(token_modulous, child, frame, stack, index);
		/* &= ^= |= */
		case token_assignment_bitwise_and: return compound(token_bitwise_and, child, frame, stack, index);
		case token_assignment_bitwise_xor: return compound(token_bitwise_xor, child, frame, stack, index);
		case token_assignment_bitwise_or: return compound(token_bitwise_or, child, frame, stack, index);
		/* *= **= */
		case token_assignment_multiply: return compound(token_multiply, child, frame, stack, index);
		case token_assignment_exponent: return compound(token_exponent, child, frame, stack, index);
		/* <<= >>= <<<= >>>= */
		case token_assignment_shift_arithmetic_left: return compound(token_shift_arithmetic_left, child, frame, stack, index);
		case token_assignment_shift_arithmetic_right: return compound(token_shift_arithmetic_right, child, frame, stack, index);
		case token_assignment_shift_logical_left: return compound(token_shift_logical_left, child, frame, stack, index);
		case token_assignment_shift_logical_right: return compound(token_shift_logical_right, child, frame, stack, index);
		/* || */
		case token_logical_or: return text_ascii("if(!any_to_bit(rax,i64))");
		/* && */
		case token_logical_and: return text_ascii("if(any_to_bit(rax,i64))");
		/* ?? */
		case token_logical_null: return text_ascii("if(rax==null)");
		/* == != === !== */
		case token_compare: return text_ascii("rax=any_to_cmp(rbx,rax);");
		case token_uncompare: return text_ascii("rax=any_to_ump(rbx,rax);");
		case token_deep_compare: return text_ascii("rax=any_to_cmq(rbx,rax);");
		case token_deep_uncompare: return text_ascii("rax=any_to_umq(rbx,rax);");
		/* < > <= >= */
		case token_less_than: return text_ascii("rax=any_to_ltn(rbx,rax);");
		case token_greater_than: return text_ascii("rax=any_to_gtn(rbx,rax);");
		case token_equal_less_than: return text_ascii("rax=any_to_lte(rbx,rax);");
		case token_equal_greater_than: return text_ascii("rax=any_to_gte(rbx,rax);");
		/* in of instanceof */
		case token_in: return text_ascii("{i64 rsi;pax=&nop;any_to_key(rbx,rax,&pax,0,&rsi,0,0);rax=var_to_any(rsi!=-1);}");
		case token_of: return text_ascii("rax=any_to_has(rbx,rax);");
		case token_instanceof: return text_ascii("rax=any_to_iof(rbx,rax);");
		/* + - */
		case token_addition: return text_ascii("rax=any_to_add(rbx,rax);");
		case token_subtract: return text_ascii("rax=any_to_sub(rbx,rax);");
		/* % / * */
		case token_modulous: return text_ascii("rax=any_to_mod(rbx,rax);");
		case token_division: return text_ascii("rax=any_to_div(rbx,rax);");
		case token_multiply: return text_ascii("rax=any_to_mul(rbx,rax);");
		/* ** */
		case token_exponent: return text_ascii("rax=any_to_pow(rbx,rax);");
		/* | */
		case token_bitwise_or: return text_ascii("rax=any_to_nor(rbx,rax);");
		/* ^ */
		case token_bitwise_xor: return text_ascii("rax=any_to_xor(rbx,rax);");
		/* & */
		case token_bitwise_and: return text_ascii("rax=any_to_and(rbx,rax);");
		/* << >> <<< >>> */
		case token_shift_arithmetic_left: return text_ascii("rax=any_to_sal(rbx,rax);");
		case token_shift_arithmetic_right: return text_ascii("rax=any_to_sar(rbx,rax);");
		case token_shift_logical_left: return text_ascii("rax=any_to_sll(rbx,rax);");
		case token_shift_logical_right: return text_ascii("rax=any_to_slr(rbx,rax);");
		/* keyword operators */
		case token_void: return text_ascii("rax=null;");
		case token_yield: return text_ascii("rax=any_to_jmp(rax,1);");
		case token_await: return text_ascii("rax=any_to_jmp(rax,0);");
		case token_keyof: return text_ascii("rax=any_to_map(rax,0);");
		case token_typeof: return text_ascii("rax=any_to_tof(rax,0);");
		case token_sizeof: return text_ascii("rax=any_to_len(rbx,rax);");
		/* ! ~ ++ -- */
		case token_logical_not: return text_ascii("rax=var_to_any(!any_to_bit(rax,i64));");
		case token_bitwise_not: return text_ascii("rax=any_to_not(rbx,rax);");
		case token_increment:
			return leq(NFIELD(child, token), NUM(token_operator))
				? text_ascii("rbx=*pax=any_to_add(rbx,any_to_dec(1,0));")
				: text_ascii("rax=*pbx=any_to_add(rax,any_to_dec(1,0));");
		case token_decrement:
			return leq(NFIELD(child, token), NUM(token_operator))
				? text_ascii("rbx=*pax=any_to_sub(rbx,any_to_dec(1,0));")
				: text_ascii("rax=*pbx=any_to_sub(rax,any_to_dec(1,0));");
		/* . ?. */
		case token_properties:
		case token_properties_optional:
		case token_assignment_properties:
		case token_assignment_properties_optional: {
			Buf buf = buf_new();
			put(&buf, "pbx=any_to_obj(rbx,1);");
			put_text(&buf, compile_operator_dispatch(V_num(token_subroutine), child, frame, stack, index));
			return finish(&buf);
		}
		/* {} */
		case token_subroutine:
			return text_ascii("static i64 rsi;pax=&nop;rax=any_to_key(rax,rbx,&pax,pbx,&rsi,rsi,0);");
		default:
			return text_ascii("");
	}
}

CF(compile_operator_iterable) {
	switch (js_key(value)) {
		case token_parameters: {
			Buf buf = buf_new();
			put(&buf, "rbx=any_to_pat(");
			put_val(&buf, index);
			put(&buf, ",arc-");
			put_val(&buf, state_after);
			put(&buf, ",ags);rax=*pax=rbx;");
			return finish(&buf);
		}
		case token_subroutine:
			return text_ascii("rdi=any_to_sat(rax,rbp);rsp=mem_to_get(rbp,p64);");
		case token_membership: {
			Buf buf = buf_new();
			put(&buf, "rbx=any_to_mat(rax,rax,rbp,rsp,rsi+");
			put_val(&buf, index);
			put(&buf, ",rdi);if(rbx){rsi+=rbx-1;rdi+=rbx-1;if(rbp)rsp=mem_to_get(rbp,p64);}");
			return finish(&buf);
		}
		default:
			return text_ascii("");
	}
}

CF(compile_operator_generate) {
	switch (js_key(NFIELD(frame, props))) {
		case token_case: {
			Buf buf = buf_new();
			put(&buf, "rax=any_to_gen(rbx,rax);");
			put_text(&buf, compile_range(value, child, frame, stack, index));
			return finish(&buf);
		}
		default:
			return text_ascii("rax=any_to_gen(rbx,rax);");
	}
}

CF(compile_operator_property) {
	switch (js_key(NFIELD(child, token))) {
		case token_identifier:
			return compile_key(NFIELD(child, child));
		default:
			return text_ascii("");
	}
}

/* ------------------------------------------------------------------ statement */

CF(compile_else) {
	if (!truthy(child)) return text_ascii("");
	Buf buf = buf_new();
	put(&buf, "if(!zfg){");
	put_text(&buf, compile_dispatch(value, or_else(js_index(child, 0), child), frame, stack, index));
	put(&buf, "zfg=1;}");
	return finish(&buf);
}

CF(compile_if) {
	Buf buf = buf_new();
	put_text(&buf, compile_if_prologue(value, js_index(child, 0), frame, stack, index));
	put_text(&buf, compile_if_epilogue(value, js_index(child, 1), frame, stack, index));
	put_text(&buf, compile_else(value, js_index(child, 2), frame, stack, index));
	return finish(&buf);
}

CF(compile_if_prologue) {
	Buf buf = buf_new();
	put_text(&buf, compile_dispatch(value, child, frame, stack, index));
	put(&buf, "i64 zfg=any_to_bit(rax,i64);");
	return finish(&buf);
}

CF(compile_if_epilogue) {
	Buf buf = buf_new();
	put(&buf, "if(zfg){");
	put_text(&buf, compile_dispatch(value, child, frame, stack, index));
	put(&buf, "}");
	return finish(&buf);
}

CF(compile_switch) {
	Buf buf = buf_new();
	put(&buf, "switch(0){default:");
	put_text(&buf, compile_switch_prologue(value, js_index(child, 0), frame, stack, index));
	put_text(&buf, compile_switch_epilogue(value, js_index(child, 1), frame, stack, index));
	put(&buf, "if(!zfg)rax=null;");
	put_text(&buf, compile_dispatch(value, js_index(child, 2), frame, stack, index));
	put(&buf, "}");
	return finish(&buf);
}

CF(compile_switch_prologue) {
	Buf buf = buf_new();
	put_text(&buf, compile_dispatch(value, child, frame, stack, index));
	put(&buf, "i64 zfg=0;i64 cfg=0;i64 sfg=rax;");
	return finish(&buf);
}

CF(compile_switch_epilogue) {
	return compile_dispatch(value, child, frame, stack, index);
}

CF(compile_case) {
	Buf buf = buf_new();
	put_text(&buf, compile_case_prologue(value, js_index(child, 0), frame, stack, index));
	put_text(&buf, compile_case_epilogue(value, js_index(child, 1), frame, stack, index));
	put_text(&buf, compile_dispatch(value, js_index(child, 2), frame, stack, index));
	return finish(&buf);
}

CF(compile_case_prologue) {
	Buf buf = buf_new();
	put(&buf, "if(!cfg){");
	put_text(&buf, compile_dispatch(value, child, frame, stack, index));
	put(&buf, "i64 rbx=sfg;");
	put_text(&buf, compile_operator_dispatch(V_num(token_compare), child, frame, stack, index));
	put(&buf, "if(rax==true)zfg=cfg=1;");
	put(&buf, "}");
	return finish(&buf);
}

/* cases do not fall through, a block case leaves the switch with the value of its last statement */
CF(compile_case_epilogue) {
	/* each value of case a, b {} is a case without a body before the shared body */
	if (!truthy(child)) return text_ascii("");
	Buf buf = buf_new();
	put(&buf, "if(cfg){");
	put_text(&buf, compile_dispatch(value, child, frame, stack, index));
	put(&buf, "break;}");
	return finish(&buf);
}

CF(compile_range) {
	Buf buf = buf_new();
	put(&buf, "if(!cfg){");
	put_text(&buf, compile_range_prologue(value, child, frame, stack, index));
	put_text(&buf, compile_range_epilogue(value, child, frame, stack, index));
	put(&buf, "}");
	return finish(&buf);
}

CF(compile_range_prologue) {
	return text_ascii("i64 rbp=any_to_obj(rax,1);p64 rsp=mem_to_get(rbp,p64);i64 rdi=len_to_get(rbp,i64);i64 rbx=sfg;");
}

CF(compile_range_epilogue) {
	Buf buf = buf_new();
	put(&buf, "for(i64 rsi=0;rsi<rdi;rsi++){if(cfg)break;rax=rsp[rsi];");
	put_text(&buf, compile_operator_dispatch(V_num(token_compare), child, frame, stack, index));
	put(&buf, "if(rax==true)zfg=cfg=1;");
	put(&buf, "}");
	return finish(&buf);
}

CF(compile_do) {
	Buf buf = buf_new();
	put(&buf, "while(1){");
	put_text(&buf, compile_do_prologue(value, js_index(child, 0), frame, stack, index));
	put_text(&buf, compile_do_epilogue(value, js_index(child, 1), frame, stack, index));
	put_text(&buf, compile_dispatch(value, js_index(child, 2), frame, stack, index));
	put(&buf, "}");
	return finish(&buf);
}

CF(compile_do_prologue) {
	return compile_dispatch(value, child, frame, stack, index);
}

CF(compile_do_epilogue) {
	Buf buf = buf_new();
	put_text(&buf, compile_dispatch(value, child, frame, stack, index));
	put(&buf, "i64 zfg=any_to_bit(rax,i64);if(!zfg)break;");
	return finish(&buf);
}

CF(compile_while) {
	Buf buf = buf_new();
	put(&buf, "while(1){");
	put_text(&buf, compile_while_prologue(value, js_index(child, 0), frame, stack, index));
	put_text(&buf, compile_while_epilogue(value, js_index(child, 1), frame, stack, index));
	put_text(&buf, compile_dispatch(value, js_index(child, 2), frame, stack, index));
	put(&buf, "}");
	return finish(&buf);
}

CF(compile_while_prologue) {
	Buf buf = buf_new();
	put_text(&buf, compile_dispatch(value, child, frame, stack, index));
	put(&buf, "i64 zfg=any_to_bit(rax,i64);if(!zfg)break;");
	return finish(&buf);
}

CF(compile_while_epilogue) {
	return compile_dispatch(value, child, frame, stack, index);
}

CF(compile_for) {
	Buf buf = buf_new();
	put(&buf, "{");
	put_text(&buf, compile_for_prologue(value, js_index(child, 0), frame, stack, V_num(0)));
	put(&buf, "while(1){");
	put_text(&buf, compile_for_epilogue(value, child, frame, stack, V_num(0)));
	put_text(&buf, compile_dispatch(value, js_index(child, 2), frame, stack, index));
	put(&buf, "}}");
	return finish(&buf);
}

CF(compile_for_prologue) {
	if (leq(NFIELD(child, props), NUM(token_for_in)) || leq(NFIELD(child, props), NUM(token_for_of))) {
		return text_ascii("i64 rsi=0;i64 rdi=0;p64 rbp=0;");
	}
	/* a single condition i.e for step < 100 {} is a while loop */
	if (!leq(NFIELD(child, props), NUM(token_separator))) {
		return text_ascii("i64 rsi=0;i64 rdi=0;p64 rbp=0;");
	}
	Buf buf = buf_new();
	put(&buf, "i64 rsi=0;i64 rdi=0;p64 rbp=0;");
	Arr *entries = arr_of(NFIELD(child, child));
	for (size_t i = 0; i < entries->length; i++) {
		if ((double)i < (double)entries->length - 2) {
			put_text(&buf, compile_dispatch(value, entries->items[i], frame, stack, V_num((double)i)));
		}
	}
	return finish(&buf);
}

CF(compile_for_epilogue) {
	Value first = js_index(child, 0);
	if (leq(NFIELD(first, props), NUM(token_for_in)) || leq(NFIELD(first, props), NUM(token_for_of))) {
		Buf buf = buf_new();
		put_text(&buf, compile_dispatch(value, js_index(child, 0), frame, stack, index));
		put_text(&buf, compile_dispatch(value, js_index(child, 1), frame, stack, index));
		return finish(&buf);
	}
	Buf buf = buf_new();
	put_text(&buf, compile_for_condition(value, js_index(child, 0), frame, stack, index));
	put_text(&buf, compile_dispatch(value, js_index(child, 1), frame, stack, index));
	put_text(&buf, compile_for_iteration(value, js_index(child, 0), frame, stack, index));
	return finish(&buf);
}

CF(compile_for_condition) {
	Value target = child;
	if (!leq(NFIELD(child, props), NUM(token_separator))) {
		target = child;
	} else {
		Value entries = NFIELD(child, child);
		target = js_index(entries, to_num(js_length(entries)) - 2);
	}
	Buf buf = buf_new();
	put_text(&buf, compile_dispatch(value, target, frame, stack, index));
	put(&buf, "i64 zfg=any_to_bit(rax,i64);if(!zfg)break;");
	return finish(&buf);
}

CF(compile_for_iteration) {
	if (!leq(NFIELD(child, props), NUM(token_separator))) {
		return text_ascii("");
	}
	Value entries = NFIELD(child, child);
	return compile_dispatch(value, js_index(entries, to_num(js_length(entries)) - 1), frame, stack, index);
}

CF(compile_break) {
	Buf buf = buf_new();
	put_text(&buf, compile_dispatch(value, js_index(child, 0), frame, stack, index));
	put(&buf, "break;");
	return finish(&buf);
}

CF(compile_continue) {
	Buf buf = buf_new();
	put_text(&buf, compile_dispatch(value, js_index(child, 0), frame, stack, index));
	put(&buf, "continue;");
	return finish(&buf);
}

CF(compile_return) {
	Buf buf = buf_new();
	put_text(&buf, compile_dispatch(value, js_index(child, 0), frame, stack, index));
	put(&buf, "return rax;");
	return finish(&buf);
}

CF(compile_throw) {
	Buf buf = buf_new();
	put_text(&buf, compile_dispatch(value, js_index(child, 0), frame, stack, index));
	put(&buf, "ally_throw(rax);");
	return finish(&buf);
}

CF(compile_try) {
	Buf buf = buf_new();
	put(&buf, "{i64 tfg;j64 rsi;j64 *rdi=ally_jmp;ally_jmp=&rsi;");
	put_text(&buf, compile_try_prologue(value, child, frame, stack, index));
	put_text(&buf, compile_try_epilogue(value, child, frame, stack, index));
	put(&buf, "}");
	return finish(&buf);
}

CF(compile_try_prologue) {
	Buf buf = buf_new();
	put(&buf, "\n#undef return\n#define return rcx=rax;longjmp(rsi,-1);\nswitch(setjmp(rsi)){case -1:tfg=-1;break;case 0:tfg=0;break;case 1:tfg=1;}if(!tfg){");
	put_text(&buf, compile_dispatch(value, js_index(child, 0), frame, stack, index));
	put(&buf, "}\n#undef return\n");
	put(&buf, "ally_jmp=rdi;");
	return finish(&buf);
}

CF(compile_try_epilogue) {
	Buf buf = buf_new();
	put_text(&buf, compile_dispatch(value, js_index(child, 1), frame, stack, index));
	put_text(&buf, compile_dispatch(value, js_index(child, 2), frame, stack, index));
	put(&buf, "if(tfg>0)ally_throw(ally_err);");
	return finish(&buf);
}

CF(compile_catch) {
	Buf buf = buf_new();
	put(&buf, "if(tfg>0){");
	put_text(&buf, compile_catch_binding(value, js_index(child, 0), frame, stack, index));
	put_text(&buf, compile_catch_body(value, js_index(child, 1), frame, stack, index));
	put(&buf, "}");
	put_text(&buf, compile_dispatch(value, js_index(child, 2), frame, stack, index));
	return finish(&buf);
}

/* catch b = 1 {} binds 1 when the thrown value is null */
CF(compile_catch_binding) {
	if (leq(FIELD(child, token), NUM(token_expression)) && leq(FIELD(child, props), NUM(token_assignment))) {
		Buf buf = buf_new();
		put(&buf, "if(ally_err==null){");
		put_text(&buf, compile_dispatch(value, child, frame, stack, index));
		put(&buf, "}else{rax=ally_err;");
		put_text(&buf, compile_dispatch(value, js_index(NFIELD(child, child), 0), frame, stack, index));
		put(&buf, "}");
		return finish(&buf);
	}
	Buf buf = buf_new();
	put(&buf, "rax=ally_err;");
	put_text(&buf, compile_dispatch(value, child, frame, stack, index));
	return finish(&buf);
}

/* catch c if c > 1 {} only handles the error when the guard holds, otherwise the next catch is tried */
CF(compile_catch_body) {
	Value guard = V_null();
	if (leq(FIELD(child, props), NUM(token_if)) && leq(opt_length(FIELD(child, child)), NUM(1))) {
		guard = js_index(NFIELD(child, child), 0);
	}
	if (truthy(guard) && truthy(FIELD(guard, child)) && !truthy(js_index(FIELD(guard, child), 2))) {
		Buf buf = buf_new();
		put(&buf, "{");
		put_text(&buf, compile_children_prologue(NFIELD(child, value), child, frame, stack, NFIELD(child, count)));
		put_text(&buf, compile_dispatch(value, js_index(FIELD(guard, child), 0), frame, stack, index));
		put(&buf, "if(any_to_bit(rax,i64)){tfg=0;");
		put_text(&buf, compile_dispatch(value, js_index(FIELD(guard, child), 1), frame, stack, index));
		put(&buf, "}}");
		return finish(&buf);
	}
	Buf buf = buf_new();
	put(&buf, "tfg=0;");
	put_text(&buf, compile_dispatch(value, child, frame, stack, index));
	return finish(&buf);
}

CF(compile_finally) {
	Buf buf = buf_new();
	put_text(&buf, compile_dispatch(value, js_index(child, 0), frame, stack, index));
	put_text(&buf, compile_dispatch(value, js_index(child, 1), frame, stack, index));
	put(&buf, "if(tfg<0)return rcx;");
	return finish(&buf);
}

/* *pbx holds the module object: a builtin module X comes from mod_X(), a file module runs on first load and its export sets *pbx */
CF(compile_imports) {
	Value first = js_index(child, 0);
	Buf load = buf_new();
	if (leq(NFIELD(first, types), NUM(token_builtin))) {
		put(&load, "i64 mod_v=mod_");
		put_text(&load, join_empty(arr_of(NFIELD(first, child))));
		put(&load, "();p64 pbx=&mod_v;");
	} else {
		put(&load, "p64 pbx=&are[");
		put_val(&load, NFIELD(frame, module_index));
		put(&load, "];");
		if (truthy(NFIELD(frame, first_load))) {
			put_text(&load, compile_dispatch(value, NFIELD(frame, module), frame, stack, index));
		}
	}
	Buf buf = buf_new();
	put(&buf, "{");
	put_text(&buf, finish(&load));
	put_text(&buf, compile_imports_binding(value, js_index(child, 1), frame, stack, index));
	put(&buf, "}");
	return finish(&buf);
}

/* import x as name binds the module object, import x as {a, b} binds each member by name */
CF(compile_imports_binding) {
	if (leq(NFIELD(child, token), NUM(token_identifier))) {
		Buf buf = buf_new();
		put(&buf, "rax=*pbx;");
		put_text(&buf, compile_identifier(value, child, frame, stack, NFIELD(child, index)));
		return finish(&buf);
	}
	Buf buf = buf_new();
	Arr *entries = arr_of(NFIELD(child, child));
	for (size_t i = 0; i < entries->length; i++) {
		Value entry = entries->items[i];
		put(&buf, "{p64 mod=any_to_obj(*pbx,1);");
		put_text(&buf, compile_key(NFIELD(entry, child)));
		put(&buf, "static i64 rsi;pax=&nop;rax=any_to_key(rax,*pbx,&pax,mod,&rsi,rsi,0);");
		put_text(&buf, compile_identifier(value, entry, frame, stack, NFIELD(entry, index)));
		put(&buf, "}");
	}
	return finish(&buf);
}

CF(compile_export) {
	Buf buf = buf_new();
	put(&buf, "{");
	put_text(&buf, compile_export_prologue(value, child, frame, stack, index));
	put_text(&buf, compile_export_epilogue(value, child, frame, stack, index));
	put(&buf, "}");
	return finish(&buf);
}

CF(compile_export_prologue) {
	Buf buf = buf_new();
	put_text(&buf, compile_dispatch(value, js_index(child, 0), frame, stack, index));
	put_text(&buf, compile_dispatch(value, js_index(child, 1), frame, stack, index));
	return finish(&buf);
}

CF(compile_export_epilogue) {
	return text_ascii("if(pbx)*pbx=rax;");
}

/* ------------------------------------------------------------------ assemble */

CF(compile_assemble) {
	Buf buf = buf_new();
	put_text(&buf, compile_assemble_prologue(value, child, frame, stack, index));
	put_text(&buf, compile_assemble_epilogue(value, child, frame, stack, index));
	return finish(&buf);
}

CF(compile_assemble_prologue) {
	Buf protos = buf_new();
	for (size_t i = 0; i < state_stack->length; i++) {
		put(&protos, "static i64 fun");
		put_val(&protos, V_num((double)i));
		put(&protos, "(i64,p64,p64);");
	}
	Buf buf = buf_new();
	put(&buf, "#include \"lib.c\"\nstatic i64 _re[");
	put_val(&buf, or_else(V_num((double)state_files->length), V_num(1)));
	put(&buf, "];\nstatic i64 _rs[8388608];\n");
	put_text(&buf, finish(&protos));
	for (size_t i = 0; i < state_stack->length; i++) {
		put_val(&buf, state_stack->items[i]);
	}
	return finish(&buf);
}

CF(compile_assemble_epilogue) {
	Buf buf = buf_new();
	put(&buf, "int main(int argc, char** argv){art=(p64)_re;ars=(p64)_rs;are=(p64)_re;arv=ars+");
	put_val(&buf, V_num(state_count));
	put(&buf, ";do{");
	put_val(&buf, child);
	put(&buf, "}while(0);return 0;}");
	return finish(&buf);
}
