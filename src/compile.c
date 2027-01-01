/* Code generator: walks the parsed AST and emits C source text. */
#include <ctype.h>
#include <stdarg.h>
#include <stdlib.h>
#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "shared.h"

static uint32_t idx_mix_ptr (const void *p);
static uint32_t idx_mix_slot (const void *frame, int64_t slot);
static uint32_t idx_mix_text (Text *text);
static void idx_tab_fit (int **tab, int *cap, int need);
static int idx_tab_get (int *tab, int cap, uint32_t hash, int (*same) (int, void *), void *key);
static void idx_tab_put (int *tab, int cap, uint32_t hash, int at);

/* ------------------------------------------------------------------ text builder */

typedef struct Buf {
	unsigned char *bytes;
	size_t length;
	size_t capacity;
} Buf;

/* Byte at i of generated C or source text. Generated fragments keep bytes; source keeps UTF-16. */
static unsigned text_ch (Text *t, size_t i) {
	if (!t || i >= t->length) return 0;
	if (t->bytes) return t->bytes[i];
	return t->units ? t->units[i] : 0;
}

/* Slice of generated C or source text, sharing the parent's storage. */
static Text text_slice (Text *t, size_t at, size_t len) {
	Text piece = {0};
	if (!t || at > t->length) return piece;
	if (at + len > t->length) len = t->length - at;
	piece.length = len;
	if (t->bytes) piece.bytes = t->bytes + at;
	else if (t->units) piece.units = t->units + at;
	return piece;
}

/* Empty growable text buffer. */
static Buf buf_new (void) {
	Buf buf = {NULL, 0, 0};
	return buf;
}

/* Recycle the two small arena sizes once a fragment has been copied.
   A fragment returned as Text keeps its storage for the whole compile. */
enum { BUF_INITIAL = 64, BUF_ARENA_LIMIT = 128 };
typedef struct BufFree {
	struct BufFree *next;
} BufFree;
static BufFree *buf_free[2];

static unsigned char *buf_small (size_t capacity) {
	BufFree **list = &buf_free[capacity == BUF_ARENA_LIMIT];
	BufFree *block = *list;
	if (!block) return arena_alloc(ally_arena, capacity);
	*list = block->next;
	return (unsigned char *)block;
}

static void buf_recycle (Buf *buf) {
	if (!buf->capacity) return;
	BufFree **list = &buf_free[buf->capacity == BUF_ARENA_LIMIT];
	BufFree *block = (BufFree *)buf->bytes;
	block->next = *list;
	*list = block;
}

static void put_room (Buf *buf, size_t extra) {
	if (buf->length + extra <= buf->capacity) return;
	size_t next = buf->capacity ? buf->capacity : BUF_INITIAL;
	while (next < buf->length + extra) next *= 2;
	unsigned char *bytes = next <= BUF_ARENA_LIMIT
		? buf_small(next)
		: realloc(buf->capacity > BUF_ARENA_LIMIT ? buf->bytes : NULL, next);
	if (!bytes) ally_fatal("ally: out of memory");
	if (buf->capacity && buf->capacity <= BUF_ARENA_LIMIT) {
		memcpy(bytes, buf->bytes, buf->length);
		buf_recycle(buf);
	}
	buf->bytes = bytes;
	buf->capacity = next;
}

/* Append ASCII C source to a buffer. */
static void put (Buf *buf, const char *s) {
	size_t count = strlen(s);
	put_room(buf, count);
	memcpy(buf->bytes + buf->length, s, count);
	buf->length += count;
}

/* Append one Unicode scalar as UTF-8. */
static void put_utf8_bytes (Buf *buf, uint32_t code) {
	if (code >= 0xD800 && code <= 0xDFFF) code = 0xFFFD;
	if (code > 0x10FFFF) code = 0xFFFD;
	if (code < 0x80) {
		put_room(buf, 1);
		buf->bytes[buf->length++] = (unsigned char)code;
	} else if (code < 0x800) {
		put_room(buf, 2);
		buf->bytes[buf->length++] = (unsigned char)(0xC0 | (code >> 6));
		buf->bytes[buf->length++] = (unsigned char)(0x80 | (code & 0x3F));
	} else if (code < 0x10000) {
		put_room(buf, 3);
		buf->bytes[buf->length++] = (unsigned char)(0xE0 | (code >> 12));
		buf->bytes[buf->length++] = (unsigned char)(0x80 | ((code >> 6) & 0x3F));
		buf->bytes[buf->length++] = (unsigned char)(0x80 | (code & 0x3F));
	} else {
		put_room(buf, 4);
		buf->bytes[buf->length++] = (unsigned char)(0xF0 | (code >> 18));
		buf->bytes[buf->length++] = (unsigned char)(0x80 | ((code >> 12) & 0x3F));
		buf->bytes[buf->length++] = (unsigned char)(0x80 | ((code >> 6) & 0x3F));
		buf->bytes[buf->length++] = (unsigned char)(0x80 | (code & 0x3F));
	}
}

/* Append generated C bytes, or source text encoded as UTF-8. */
static void put_text (Buf *buf, Text *text) {
	if (!text || !text->length) return;
	if (text->bytes) {
		put_room(buf, text->length);
		memcpy(buf->bytes + buf->length, text->bytes, text->length);
		buf->length += text->length;
		return;
	}
	if (!text->units) return;
	int ascii = 1;
	for (size_t i = 0; i < text->length; i++) if (text->units[i] > 127) { ascii = 0; break; }
	if (ascii) {
		put_room(buf, text->length);
		for (size_t i = 0; i < text->length; i++) buf->bytes[buf->length++] = (unsigned char)text->units[i];
		return;
	}
	for (size_t i = 0; i < text->length; i++) {
		uint32_t code = text->units[i];
		if (code >= 0xD800 && code <= 0xDBFF && i + 1 < text->length && text->units[i + 1] >= 0xDC00 && text->units[i + 1] <= 0xDFFF) {
			code = 0x10000 + ((code - 0xD800) << 10) + (text->units[++i] - 0xDC00);
		}
		put_utf8_bytes(buf, code);
	}
}

/* Append a signed 64-bit integer in decimal. */
static void put_i64 (Buf *buf, int64_t n) {
	char s[32];
	char *p = s + sizeof s;
	uint64_t v = n < 0 ? (uint64_t)(-(n + 1)) + 1 : (uint64_t)n;
	do {
		*--p = (char)('0' + (v % 10));
		v /= 10;
	} while (v);
	if (n < 0) *--p = '-';
	put_room(buf, (size_t)(s + sizeof s - p));
	memcpy(buf->bytes + buf->length, p, (size_t)(s + sizeof s - p));
	buf->length += (size_t)(s + sizeof s - p);
}

/* Buffer that nested compiles append to, or NULL when the caller needs the finished Text. */
static Buf *emit_sink;
static Text emit_empty;

/* Append a compiled fragment when a parent buffer is collecting output. */
static Text *emit_done (Text *text) {
	if (emit_sink && text) put_text(emit_sink, text);
	return text;
}

/* Restore the parent buffer and hand the finished text to it. */
static Text *emit_leave (Buf *saved, Text *text) {
	emit_sink = saved;
	return emit_done(text);
}

/* Turn a finished buffer into a Text. A collecting parent receives the bytes directly. */
static Text *finish (Buf *buf) {
	if (emit_sink && emit_sink != buf) {
		if (buf->bytes && buf->length) {
			put_room(emit_sink, buf->length);
			memcpy(emit_sink->bytes + emit_sink->length, buf->bytes, buf->length);
			emit_sink->length += buf->length;
		}
		if (buf->capacity > BUF_ARENA_LIMIT) free(buf->bytes);
		else buf_recycle(buf);
		buf->bytes = NULL;
		buf->length = 0;
		buf->capacity = 0;
		return &emit_empty;
	}
	Text *text = arena_alloc(ally_arena, sizeof(Text));
	if (!buf->bytes) {
		text->bytes = arena_alloc(ally_arena, 1);
	} else {
		text->bytes = buf->bytes;
	}
	text->length = buf->length;
	return text;
}

/* The larger of two 64-bit integers. */
static int64_t max_i64 (int64_t a, int64_t b) {
	return a > b ? a : b;
}

/* ------------------------------------------------------------------ compiler state */

/* Compiled C function bodies, one per function literal, in reservation order. */
static TextList *state_stack = NULL;

/* Number of parameters following a rest parameter in the current parameter list. */
static int64_t state_after = 0;

/* ------------------------------------------------------------------ forward declarations */

/* Compile one AST node by its token, or empty text when the node is missing. */
static Text *compile_dispatch (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
/* Compile a statement by its kind: branches, loops, jumps, try, import and export. */
static Text *compile_statement (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);
/* Compile an expression: fold a constant, compile an operator, children, or a destructure. */
static Text *compile_expression (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
/* Compile a subroutine node as its children. */
static Text *compile_subroutine (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
/* Compile a membership node as its children, using the child count as the length. */
static Text *compile_membership (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
/* Drop expression wrappers that only hold one child. */
static Node *bind_unwrap (Node *n);
/* Child node at index, unwrapped. */
static Node *method_arg_node (Node *args, size_t index);
/* Compile an identifier: load it, store it, or close a `self` value. */
static Text *compile_identifier (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
/* Leave in pax the address of an identifier's slot. */
static Text *compile_identifier_prologue (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
/* Store rax into that slot, or load the slot into rax. */
static Text *compile_identifier_epilogue (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
/* Walk the frame chain until pax is the frame that holds the identifier. */
static Text *compile_identifier_iterator (Node *child);
/* Store rax into an iterable or rest slot of the identifier. */
static Text *compile_identifier_iterable (Node *child, int64_t index);
/* Write rax into the object field named by the identifier. */
static Text *compile_identifier_property (Node *child, Node *target);
/* Emit a number, string, regex, function, or constant into rax. */
static Text *compile_literal (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
/* Pack a double as a decimal value in rax, or null when it cannot be packed. */
static Text *compile_literal_number (int64_t value, double child);
/* Load an interned string object into rax. */
static Text *compile_literal_string (Text *child);
/* Load an interned regex object into rax, with its source and flags. */
static Text *compile_literal_regex (Node *child);
/* Remember the compiled slots of a static regex site. */
static void static_note_regex (Node *child, int64_t slot, int64_t source, int64_t flags, int64_t source_key, int64_t flags_key);
/* Remember the field count of a static object site. */
static void static_note_object (Node *child, int64_t n);
/* Drop static-site tables from the previous compile. */
static void static_reset (void);
/* Emit a property-key string into rax. */
static Text *compile_key (Text *name);
/* Build a function object for a compiled body and leave it in rax. */
static Text *compile_function (Node *child, int64_t index);
/* Emit the C body of a function, wrapping generators, async functions and raw entries. */
static Text *compile_function_iterator (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index, int64_t name);
/* Compile a block, object, array or environment, sealing a fixed-shape literal when it can. */
static Text *compile_children (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
/* Allocate or reuse a frame before compiling a node's children. */
static Text *compile_children_prologue (int64_t value, Node *child, int64_t stack, int64_t index);
/* Close a frame and leave its value in rax. */
static Text *compile_children_epilogue (int64_t value, Node *child);
/* Compile each child, taking a fast suffix when the block is a loop body. */
static Text *compile_children_iterator (int64_t value, Node *child, int64_t stack);
/* Compile one child as a parameter, array element, object entry, or ordinary node. */
static Text *compile_children_dispatch (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
/* Whether a value cannot be a promise, so an await of it need not suspend. */
static int never_promise (Node *node);
/* Whether the tree awaits a value that may be a promise. Nested functions are skipped when asked. */
static int suspends_in (Node *node, int skip_functions);
/* Whether this function, or this tree, can suspend at an await. */
static int node_suspends (Node *node);
/* Record which functions suspend and which bindings may hold a promise. */
static void await_analyze (Node *program);
/* Whether the tree yields. Nested functions are skipped when asked. */
static int yields_in (Node *node, int skip_functions);
/* Whether this function yields. */
static int node_yields (Node *node);
/* Whether something in the tree may keep a pointer to an enclosing frame. */
static int frame_escapes (Node *node);
/* Whether this block or function can keep its frame on the C stack. */
static int frame_on_stack (int64_t kind, Node *child);
/* Allocate a frame on the C stack or the heap and point rbp and art at it. */
static Text *compile_children_allocate (int64_t value, Node *child, int64_t index, int on_stack);
/* Point rsp at an existing membership argument area instead of allocating one. */
static Text *compile_children_relocate (int64_t value, int64_t stack, int64_t index);
/* Compile an assignment or loop binding, including a destructuring pattern. */
static Text *compile_destruct (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
/* Bind each name of a destructuring pattern from the object in rax. */
static Text *compile_destruct_iterator (int64_t value, Node *child, int64_t stack);
/* Bind one destructuring entry, including a rest name. */
static Text *compile_destruct_dispatch (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
/* A nested object or array pattern, or a rename / default inside one. */
static int compile_destruct_pattern (Node *child);
/* Store rax into a destructuring target. */
static Text *compile_destruct_bind (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
/* Compile an operator expression, taking a typed path when it fits. */
static Text *compile_operator (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);
/* Finish an operator: compile a remaining operand or property key when needed, then apply it. */
static Text *compile_operator_epilogue (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
/* Apply an operator to the values already in rbx and rax, or leave a store address in pax. */
static Text *compile_operator_dispatch (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
/* Spread a rest argument, object entries, or array elements into the current frame. */
static Text *compile_operator_iterable (int64_t value, int64_t index);
/* Build a range value, and in a case also test that range against the switch value. */
static Text *compile_operator_generate (Node *frame);
/* Emit the property name of an access into rax, or empty text when the key is computed. */
static Text *compile_operator_property (Node *child);
/* Run an else branch when the matching if did not run. */
static Text *compile_else (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
/* Compile an if, setting zfg from the condition and running the else when it is false. */
static Text *compile_if (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);
/* Compile a switch: evaluate the value, then the cases, and leave null if none matched. */
static Text *compile_switch (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);
/* Match one case, run its body when it matches, then the following case. */
static Text *compile_case (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);
/* Walk a generated range and mark the switch matched when an element equals the switch value. */
static Text *compile_range (void);
/* Compile a do loop, nesting it so an outer versioned loop does not jump back into its fast copy. */
static Text *compile_do (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);
/* Compile a while loop, with a fast copy and a versioned copy when each fits. */
static Text *compile_while (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);
/* Compile a for loop, with a fast copy and a versioned copy when each fits. */
static Text *compile_for (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);
/* Declare loop registers and run a C-style for header's initializers. */
static Text *compile_for_prologue (int64_t value, Node *child, Node *frame, int64_t stack);
/* Run one for iteration: the condition, the body, and the step. */
static Text *compile_for_epilogue (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);
/* Evaluate a for condition and break when it is false. */
static Text *compile_for_condition (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
/* Compile the step of a C-style for, if the head has one. */
static Text *compile_for_iteration (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
/* Compile an optional break value, then break. */
static Text *compile_break (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);
/* Compile an optional continue value, then continue. */
static Text *compile_continue (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);
/* Compile a labeled statement and place its break label after the body. */
static Text *compile_label (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);
static int take_loop_pending (int64_t *out);
static void put_loop_continues (Buf *buf, int64_t *ids, int n, const char *suffix);
/* Compile a return value and return it, or jump to the inline-call exit. */
static Text *compile_return (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);
/* Compile a throw value and raise it. */
static Text *compile_throw (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);
/* Compile a try with setjmp, then its catch or finally, and rethrow or return as needed. */
static Text *compile_try (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);
/* Bind the thrown value when the try failed, then run the catch body. */
static Text *compile_catch (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);
/* Store the thrown value in the catch binding, using a default when the throw is null. */
static Text *compile_catch_binding (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
/* Run a catch body, or only when its guard is true, and clear the throw flag. */
static Text *compile_catch_body (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index);
/* Compile the two parts of a finally clause. */
static Text *compile_finally (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);
/* Load a module and bind the imported names. */
static Text *compile_imports (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);
/* Bind one imported name, or each named import, from the module in pbx. */
static Text *compile_imports_binding (int64_t value, Node *child, Node *frame, int64_t stack);
/* Evaluate an export and store it when pbx names a slot. */
static Text *compile_export (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);
/* Assemble one C file: runtime, strings, regexes, functions and main. */
static Text *compile_assemble (Text *body);
/* Whether token appears anywhere in the tree. */
static int frame_has (Node *node, int64_t token);
/* Whether a flt variable is a field of an object frame, so it holds a boxed value. */
static int flt_in_object (Node *child, Node *frame);
/* Whether an expression is a flt value: a flt name, a cast, sqrt, or arithmetic that includes one. */
static int is_flt_expr (Node *n);
/* Whether an expression is a string: a string literal, a str name, a str cast, or a concatenation. */
static int is_str_expr (Node *n);
/* Compile the trailing statements of a block as a guarded fast copy in front of the general copy. */
static Text *compile_fast_block (int64_t value, NodeList *entries, size_t start, Node *frame, int64_t stack);
/* The first of the trailing statements a fast block takes, or the count when none are worth it. */
static size_t fast_suffix (NodeList *entries, Node *frame);
/* Whether a statement is x = a[i] with x a local, a another variable, and i an int. */
static int vl_prefix (Node *n);
/* while generating the fast copy of a versioned loop where its iteration has written nothing yet, the
   label number that restarts the iteration in the general copy; else -1 */
static int64_t vl_exit = -1;
static int vl_pin_direct;
/* the loads a fast copy's blocks take once before it runs: nothing in it learns, so they hold */
static Buf vl_loads;
static Node *vl_body, *vl_loop;
static int64_t vl_body_exit = -1;
/* Whether the loop being versioned never assigns this variable. */
static int vl_invariant (Node *n);
/* while generating the copy of a versioned loop that takes every cached shape */
static int vl_poly, vl_poly_arrays, vl_npoly_arrays;
static Text *vl_poly_array[16];
static Buf vl_poly_ready;

/* functions whose parameters are all flt and whose body is one return of arithmetic on them get a typed
   C twin, funN_f, taking and returning double; calls to the global they are bound to use it directly */
#define TYPED_MAX 256
static Node *typed_node[TYPED_MAX];
static int64_t typed_name[TYPED_MAX], typed_params[TYPED_MAX], typed_slot[TYPED_MAX];
static int typed_count;
static int64_t flt_tmp;
/* named calls keep the function and slot they resolved, one static pair per site */
static int64_t call_tmp;
/* sealed-literal shapes, declared at file scope and built once at the start of main */
static Buf shape_setup;
static int64_t shape_id[4096];
static int shape_count;

/* the object literal whose entries are being compiled when it is sealed (lit_sealable), else NULL */
static Node *lit_seal;
/* that literal's field capacity: its keys start at this position of its memory */
static int64_t lit_cap;
/* how many loops of the function being compiled enclose the code being compiled */
static int loop_nest;
/* dictionary entry whose temporary pair array can live on the C stack */
static Node *dict_pair_node;
/* Whether an object literal always has the same keys, so its shape can be interned once. */
static int lit_sealable (Node *lit);
/* The name of an object-literal entry `name: value`, or NULL for any other entry. */
static Text *lit_entry_name (Node *e);
/* Whether a sealed literal's entry holds its value as raw f64 bits. */
static int lit_raw_entry (NodeList *operands);
/* Whether this block or function can keep its frame on the C stack. */
static int frame_on_stack (int64_t kind, Node *child);

/* A function whose parameters are plain names, some of them flt or int, gets a second entry, funN_r,
   taking those raw in its argument area. A call to the global it is bound to checks that the global still
   holds it, then passes them raw, converted at the call as the function would convert them. */
static Node *direct_node[TYPED_MAX];
static int64_t direct_name[TYPED_MAX], direct_slot[TYPED_MAX];
static int direct_count;
/* the parameters of the function compiling with a raw entry, and the arguments of the call compiling to
   one with the kind of each parameter (token_float, token_integer or 0) */
static Node *direct_params, *direct_args;
static int64_t direct_kind[8];
static int direct_pending, direct_hits;
/* Set while a pure stable function is compiled into its caller. Locals of that
   function live in _ilN, returns jump to _ieN, and a recursive call stays a call. */
static Node *inline_fn;
static int64_t inline_slot, inline_label = -1;
/* Set while an assignment compiles its left operand, so a constant name still yields its slot. */
static int identifier_target;
static Node *inline_active[16];
static int inline_depth;
/* Tail-call compilation. tail_fn is the function whose body is being emitted, tail_label is the
   restart point after its parameters are bound, and tail_here means the current node is in tail
   position. tail_done means that node already returned or restarted. */
static Node *tail_fn;
static int64_t tail_label = -1, tail_serial;
static int tail_here, tail_done, tail_self_ok, tail_direct;
/* 1 when a tail call from one function to another sits on a call cycle, so the chain can grow without bound. */
static int fun_tail_cycle (int64_t from, int64_t to);
static int tail_position_node (Node *child);
static int tail_self_restart (Node *fn);
static Text *compile_tail_call (Node *callee, Node *args, Node *frame, int64_t stack, int64_t index);
/* Whether a function can take a raw entry: plain parameters, some of them flt or int. */
static int direct_ok (Node *fn);
/* Convert an argument to the raw bits or integer a parameter of that kind would store. */
static Text *direct_arg (int64_t value, Node *arg, int64_t kind, Node *frame, int64_t stack, int64_t index);
/* Analyze bindings, shapes and which functions can be inlined. */
static void bind_analyze (Node *program);
/* Prove which regex and object literal sites can live in static memory. */
static void static_analyze (Node *program);
/* Prove which object literals can live as scalar field slots. */
static void scalar_analyze (Node *program);
/* Site index of a scalar-replaced object, or -1. */
static int scar_site (Node *n);
/* Field index of a constant key on a scalar site, or -1. */
static int scar_field (int s, Node *key);
/* Fill a scalar literal's slots and leave null in rax. */
static Text *scar_fill (Node *lit, Node *frame, int64_t stack, int64_t index);
/* Fill scalar slots from a literal, leaving each field value in its slot. */
static void scar_fill_into (Buf *buf, Node *lit, Node *frame, int64_t stack, int64_t index);
/* Write one scalar slot name. */
static void put_scar_slot (Buf *buf, int s, int f);
/* The C expression of a scalar slot, or null. */
static Text *scar_slot (int s, int f);
/* Constant property key, or NULL. */
static Node *scar_key_node (Node *key);
/* Read a scalar field into rax. */
static Text *scar_read (Node *obj, Node *key, Node *frame, int64_t stack, int64_t index);
/* Leave a scalar field address in pax, or NULL. */
static Text *scar_place (Node *obj, Node *key, Node *frame, int64_t stack, int64_t index);
/* Declare scalar field slots. */
static void put_scalars (Buf *buf, const char *linkage);
/* Declare scalar field slots in a part that does not define them. */
static void put_scalar_externs (Buf *buf);
/* Remove unused literals and summarize syntax in the same traversal. */
enum {
	HAS_LABEL = 1, HAS_TRY = 2, HAS_LOOP_EXIT = 4, HAS_RETURN = 8,
	HAS_OBJECT = 16, HAS_FUNCTION = 32, HAS_REGEX = 64, HAS_AWAIT = 128,
	HAS_ARRAY = 256, HAS_ADD_ASSIGN = 512, HAS_METHOD = 1024, HAS_CALL = 2048
};
static unsigned dead_analyze (Node *n);
/* The reserved index of a function literal, or -1 when it has none. */
static int64_t fun_lookup (Node *fn);
/* Whether an identifier is a local of the function currently being inlined. */
static int inline_local (Node *id);
/* The function a stable name holds, or NULL. */
static Node *stable_callee (Node *callee);
/* The function this call holds: a stable name, or a top-level name before its next store. */
static Node *known_callee (Node *callee);
/* Whether this call site is known to run after the callee's store. */
static int call_ready (Node *id);
/* Whether a method read on this receiver still holds the function from its object literal. */
static int method_fixed (Node *recv, Node *key);
/* The regex literal behind a proven `.test` receiver, or NULL. */
static Node *rex_test_literal (Node *recv);
/* Whether a `.test` call can skip the property lookup and call the regex matcher. */
static int rex_test_direct (Node *recv, Node *key, Node *args);
/* Fold a constant expression to C text, or NULL when it is not constant. */
static Text *prim_fold (Node *n);
/* The field index of a key on an object of known shape, or -1. */
static int shape_index (Node *obj, Text *key);
/* Mark a binding as already stored, so later reads of a constant can fold. */
static void prim_mark (Node *id);
/* Record the object shape each binding and array element still holds. */
static void shape_analyze (Node *program);
/* Whether a call of this function with these arguments can be inlined. */
static int inline_call_ok (Node *fn, Node *args);
/* The object or regex literal a factory call returns, or NULL. */
static Node *factory_call_lit (Node *n);
/* Whether this literal is the value an inlined factory returns. */
static int factory_ret_lit (Node *lit);
/* The factory function that returns this literal, or NULL. */
static Node *factory_lit_fn (Node *lit);
/* Prove which inlinable functions return one fresh object or regex literal. */
static void factory_analyze (Node *program);
/* Fail factory static sites whose callers overlap or keep two results live. */
static void factory_stat_check (Node *program);
/* Fail factory scalar sites whose callers overlap. */
static void factory_scar_check (Node *program);
/* Whether this literal should fill scalar slots at the current compile site. */
static int scar_fill_here (Node *lit);
/* Whether this node is a factory call whose returned literal is scalar-replaced. */
static int scar_call_fill (Node *n);
/* Drop one scalar site. */
static void scar_fail (int s);
/* Analysis index of a scalar site, or -1. */
static int scar_index (Node *n);
/* Whether a node is a sealable object literal. */
static int stat_is_object (Node *n);
/* Whether a node is a regex literal. */
static int stat_is_regex (Node *n);
/* Whether an argument list has this length and no rest argument. */
static int args_plain (Node *args, size_t count);
/* How many argument-area slots the inlined body needs. */
static int64_t inline_stack_need (Node *n, int64_t need);
/* Slots an inlined body needs for its parameters and locals. */
static int64_t inline_slot_count (Node *fn);
/* the operands of an operator whose value is discarded (a statement other than the last of its block,
   or any statement of a loop body, whose value the loop does not produce), and the loop body compiling */
static NodeList *discarded_op;
static Node *loop_body;

/* Remember an operator whose value is discarded, so its assignment need not produce rax. */
static void discard (Node *n) {
	if (n && n->token == token_expression && n->value == token_operator && n->child_kind == CHILD_NODES) discarded_op = n->child.nodes;
}
/* The returned expression when a function qualifies for a typed twin, else NULL. */
static Node *typed_body (Node *fn);
/* Emit funN_f, the double twin of a typed function. */
static Text *compile_typed (Node *fn, Node *expr, int64_t name);

/* ------------------------------------------------------------------ program and dispatch */

/* The body of main, kept for compile_part */
static Text *state_body;
/* Set when the program body itself returns. Main then jumps to _mx so drain still runs and the
   process exits 0, instead of returning a boxed Ally value as the status. */
static int state_main_return;

/* the position object literals give each key, when they all give it the same one, which fast copies
   take as a constant once a check before them finds it learned */
#define PREDICT_KEYS 512
static Text *predict_name[PREDICT_KEYS];
static int64_t predict_pos[PREDICT_KEYS];
static int predict_n;

static int predict_same (int at, void *key);
static int *predict_tab, predict_tab_cap;

/* Record each object-literal key's field index, or -1 when literals disagree. */
static void predict_collect (Node *n) {
	if (!n || !(n->subtree_flags & HAS_OBJECT)) return;
	if (n->token == token_subroutine && n->types == token_subroutine && !n->frame_name && n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) {
			Node *e = n->child.nodes->items[i];
			Node *x = e && e->token == token_expression && e->child_kind == CHILD_NODES && e->child.nodes ? nodes_get(e->child.nodes, 0) : NULL;
			if (!x || x->token != token_identifier || !x->types || x->child_kind != CHILD_STR) continue;
			Text *name = x->child.str;
			int k = predict_tab ? idx_tab_get(predict_tab, predict_tab_cap, idx_mix_text(name), predict_same, &name) : -1;
			if (k < 0) {
				if (predict_n == PREDICT_KEYS) continue;
				predict_name[predict_n] = name;
				predict_pos[predict_n] = x->index;
				if ((predict_n + 1) * 2 > predict_tab_cap) {
					predict_n++;
					idx_tab_fit(&predict_tab, &predict_tab_cap, predict_n);
					for (int i = 0; i < predict_tab_cap; i++) predict_tab[i] = -1;
					for (int i = 0; i < predict_n; i++)
						idx_tab_put(predict_tab, predict_tab_cap, idx_mix_text(predict_name[i]), i);
				} else {
					idx_tab_put(predict_tab, predict_tab_cap, idx_mix_text(name), predict_n);
					predict_n++;
				}
			} else if (predict_pos[k] != x->index) {
				predict_pos[k] = -1;
			}
		}
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) for (size_t i = 0; i < n->child.nodes->length; i++) predict_collect(n->child.nodes->items[i]);
}

/* The predicted field index of a key, or -1 when there is none. */
static int predict_same (int at, void *key) {
	return text_equal(predict_name[at], *(Text **)key);
}
static int64_t predict_key (Text *name) {
	if (!name || !predict_tab) return -1;
	int at = idx_tab_get(predict_tab, predict_tab_cap, idx_mix_text(name), predict_same, &name);
	return at >= 0 ? predict_pos[at] : -1;
}

static int cf_plain_fallback;
static Node *cp_partial_program;
static size_t cp_partial_start, cp_partial_end;
/* 1 when the whole program can take the certified float path. A partial region may still be recorded. */
static int cf_program_ready (Node *program);
/* If a certified while starts here, emit it and the ifs that consume its results, and return how many entries were taken, or 0. */
static size_t cf_region (Buf *buf, NodeList *entries, size_t at, Node *block, int64_t value, int64_t stack, int in_loop);
/* Whether a while uses ordered number comparisons and only updates decimal locals. */
static int cf_while_ok (Node *n);
/* Whether a counted fast loop can run two certified regions side by side. */
static int cf_pair_for_ok (Node *n);
/* Emit a counted fast loop that interleaves two certified regions. */
static Text *cf_pair_for (Node *n);

/* Nonzero while a labeled statement is being compiled, so loop copies stay single. */
static int label_depth;
typedef struct {
	Text *name;
	int64_t id;
	int64_t try_depth;
	int loop;
} LabelOpen;
static LabelOpen label_open[64];
static int label_open_n;
static int64_t label_serial;
static int64_t loop_pending[32];
static int loop_pending_n;
static int64_t loop_here[32];
static int loop_here_n;
/* Labels and loop exits through try need jump state in the generated C. */
static int label_live;

static int needs_jump_state (Node *n) {
	unsigned flags = n->subtree_flags;
	return (flags & HAS_LABEL) || ((flags & HAS_TRY) && (flags & HAS_LOOP_EXIT));
}

/* Analyze the program, compile its body, wrap it when the certified path fits, and assemble the C file. */
Text *compile_program (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	(void)frame;
	state_main_return = (dead_analyze(child) & HAS_RETURN) != 0;
	predict_n = 0;
	if (predict_tab) {
		for (int i = 0; i < predict_tab_cap; i++) predict_tab[i] = -1;
	}
	predict_collect(child);
	await_analyze(child);
	bind_analyze(child);
	call_tmp = 0;
	label_open_n = 0;
	label_serial = 0;
	loop_pending_n = 0;
	loop_here_n = 0;
	label_depth = 0;
	label_live = needs_jump_state(child);
	shape_setup = buf_new();
	shape_count = 0;
	if (!state_stack) state_stack = texts_new();
	int twin = cf_program_ready(child);
	Text *body = compile_dispatch(value, child, NULL, stack, index);
	if (twin) {
		Buf wrap = buf_new();
		put(&wrap, "if(!cf_try()){");
		put_text(&wrap, body);
		put(&wrap, "}");
		body = finish(&wrap);
	}
	state_count += node_req(child)->count;
	state_body = body;
	return compile_assemble(body);
}

/* Whether a node can stay in tail position, so a call under it may replace the current call. */
static int tail_position_node (Node *child) {
	if (!child || inline_label >= 0 || !tail_fn) return 0;
	if (child->token == token_subroutine) return 1;
	if (child->token == token_statement && (child->value == token_if || child->value == token_else || child->value == token_return)) return 1;
	if (child->token == token_expression && child->value == token_operator && child->props == token_expression) return 1;
	if (child->token == token_expression && child->value == token_operator && child->props == token_logical_if) return 1;
	return 0;
}

/* Compile one AST node by its token, or empty text when the node is missing. */
static Node *optional_lhs_node;
static int64_t optional_lhs_id;

static Text *compile_dispatch (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	if (!child) return emit_done(text_ascii(""));
	if (child == optional_lhs_node) {
		Buf buf = buf_new();
		put(&buf, "rax=_oc");
		put_i64(&buf, optional_lhs_id);
		put(&buf, ";");
		return finish(&buf);
	}
	int saved_tail = tail_here;
	if (tail_here && !tail_position_node(child)) tail_here = 0;
	Text *out = NULL;
	switch (child->token) {
		case token_literal:
			out = compile_literal(child->value, child, frame, stack, index);
			break;
		case token_operator:
			out = compile_literal(child->props, child, frame, stack, index);
			break;
		case token_statement:
			out = compile_statement(child->value, nodes_req(child), child, stack, index);
			break;
		case token_subroutine:
			out = compile_subroutine(child->token, child, frame, stack, index);
			break;
		case token_membership:
			out = compile_membership(child->token, child, frame, stack, index);
			break;
		case token_expression:
			out = compile_expression(child->value, child, frame, stack, index);
			break;
		case token_identifier:
			out = compile_identifier(value, child, frame, stack, child->index);
			break;
		default:
			out = emit_done(text_ascii(""));
			break;
	}
	tail_here = saved_tail;
	return out;
}

/* How many function bodies and loops enclose the code being compiled. Code outside both is the top
   level of the program, which runs once, so main compiles it with the fast paths as calls (runtime-noinline.h). */
static int64_t state_function_depth;
static int64_t state_loop_depth;

typedef Text *(*LoopCompiler) (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);

/* A loop at the top level runs many times, so it switches back to the inlined fast paths (runtime-inline.h) */
static Text *compile_loop (LoopCompiler loop, int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	int top = !state_function_depth && !state_loop_depth;
	state_loop_depth++;
	Text *text = loop(value, child, frame, stack, index);
	state_loop_depth--;
	if (!top) return text;
	Buf buf = buf_new();
	put(&buf, "\n#include \"runtime-inline.h\"\n");
	put_text(&buf, text);
	put(&buf, "\n#include \"runtime-noinline.h\"\n");
	return finish(&buf);
}

/* Compile a statement by its kind: branches, loops, jumps, try, import and export. */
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
		case token_label: return compile_label(value, child, frame, stack, index);
		case token_return: return compile_return(value, child, frame, stack, index);
		case token_throw: return compile_throw(value, child, frame, stack, index);
		case token_try: return compile_try(value, child, frame, stack, index);
		case token_catch: return compile_catch(value, child, frame, stack, index);
		case token_finally: return compile_finally(value, child, frame, stack, index);
		case token_import: return compile_imports(value, child, frame, stack, index);
		case token_export: return compile_export(value, child, frame, stack, index);
		default: return emit_done(text_ascii(""));
	}
}

/* Compile an expression: fold a constant, compile an operator, children, or a destructure. */
static Text *compile_expression (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	switch (value) {
		case token_operator: {
			Text *folded = prim_fold(child);
			if (folded) {
				Buf buf = buf_new();
				put(&buf, "rax=");
				put_text(&buf, folded);
				put(&buf, ";");
				return finish(&buf);
			}
			return compile_operator(child->props, nodes_req(child), frame, stack, index);
		}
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

/* Compile a subroutine node as its children. */
static Text *compile_subroutine (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	(void)index;
	return compile_children(value, child, frame, stack, child->count);
}

/* Compile a membership node as its children, using the child count as the length. */
static Text *compile_membership (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	(void)index;
	int64_t length = (int64_t)nodes_req(child)->length;
	child->count = length;
	return compile_children(value, child, frame, stack, length);
}

/* ------------------------------------------------------------------ identifier */

/* Compile an identifier: load it, store it, or close a `self` value. */
static Text *compile_identifier (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	if (child->self) {
		Buf buf = buf_new();
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_identifier_iterator(child);emit_sink=emit_inner;}
		put(&buf, "sub_close(pax);rax=sub_to_any(pax);");
		return finish(&buf);
	}
	if (!child->self && !identifier_target) {
		Node *scope = child->frame ? child->frame : frame;
		Node *target = child->target ? child->target : scope;
		int field = child->types && target && target->types == token_subroutine;
		Text *folded = field ? NULL : prim_fold(child);
		if (folded) {
			Buf buf = buf_new();
			put(&buf, "rax=");
			put_text(&buf, folded);
			put(&buf, ";");
			return finish(&buf);
		}
	}
	Buf buf = buf_new();
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_identifier_prologue(value, child, frame, stack, index);emit_sink=emit_inner;}
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_identifier_epilogue(value, child, frame, stack, index);emit_sink=emit_inner;}
	return finish(&buf);
}

/* Leave in pax the address of an identifier's slot. */
static Text *compile_identifier_prologue (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	(void)value; (void)stack;
	if (inline_local(child)) {
		Buf buf = buf_new();
		put(&buf, "pax=&_il");
		put_i64(&buf, inline_slot);
		put(&buf, "[");
		put_i64(&buf, child->index);
		put(&buf, "];");
		return finish(&buf);
	}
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
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_identifier_iterator(child);emit_sink=emit_inner;}
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_identifier_iterable(child, index);emit_sink=emit_inner;}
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
		if (target == lit_seal) {
			put(&buf, "pax=&rsp[");
			put_i64(&buf, index);
			put(&buf, "];");
			return finish(&buf);
		}
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_identifier_iterator(child);emit_sink=emit_inner;}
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

/* a flt variable that is a field of an object frame (a def or a literal) holds a value like any field,
   since the object is read by key from outside; other flt variables hold raw f64 bits */
static int flt_in_object (Node *child, Node *frame) {
	if (child->global) return 0;
	Node *scope = child->frame ? child->frame : frame;
	Node *target = child->target ? child->target : scope;
	return target && target->types == token_subroutine;
}

/* the global slot ars[N] an identifier lives in, as compile_identifier_prologue addresses it, or -1 */
static int64_t ident_global_slot (Node *child, Node *frame) {
	if (child->global) return child->value;
	Node *scope = child->frame ? child->frame : frame;
	Node *target = child->target ? child->target : scope;
	if (target && target->types) return -1;
	if ((scope && scope->state) || child->state) return -1;
	return child->value;
}

/* Store rax into that slot, or load the slot into rax. */
static Text *compile_identifier_epilogue (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	Buf *emit_saved = emit_sink;
	emit_sink = NULL;
	(void)stack;
	if (child->types) {
		int is_sub = (node_req(frame)->types == token_subroutine)
			|| (value == token_parameters && child->frame && child->frame->types == token_subroutine);
		if (is_sub) {
			if (frame->props == token_iterable) {
				return emit_leave(emit_saved, compile_identifier_iterable(child, index));
			}
			Node *scope = child->frame ? child->frame : frame;
			Text *store = compile_identifier_property(child, child->target ? child->target : scope);
			if (child->declared != token_float && child->declared != token_integer) return emit_leave(emit_saved, store);
			Buf buf = buf_new();
			put(&buf, child->declared == token_float ? "rax=any_to_cast(rax,4);" : "rax=any_to_cast(rax,9);");
			put_text(&buf, store);
			return emit_leave(emit_saved, finish(&buf));
		}
		if (child->declared == token_float) return emit_leave(emit_saved, emit_done(text_ascii("*pax=f64_to_bits(any_to_f64(rax));")));
		if (child->declared == token_integer) return emit_leave(emit_saved, emit_done(text_ascii("*pax=any_to_int(rax);")));
		return emit_leave(emit_saved, emit_done(text_ascii("*pax=rax;")));
	}
	if (child->declared == token_float && !flt_in_object(child, frame)) return emit_leave(emit_saved, emit_done(text_ascii("rax=flt_to_any(bits_to_f64(*pax));")));
	if (child->declared == token_integer && !flt_in_object(child, frame)) return emit_leave(emit_saved, emit_done(text_ascii("rax=int_to_any(*pax);")));
	return emit_leave(emit_saved, emit_done(text_ascii("rax=*pax;")));
}

/* Walk the frame chain until pax is the frame that holds the identifier. */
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

/* Store rax into an iterable or rest slot of the identifier. */
static Text *compile_identifier_iterable (Node *child, int64_t index) {
	Buf buf = buf_new();
	put(&buf, "any_to_key(rax,IS_SUB,&pax,pax,&nop,0,rdi-rsi-");
	put_i64(&buf, index);
	put(&buf, ");");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_identifier_property(child, NULL);emit_sink=emit_inner;}
	return finish(&buf);
}

/* Write rax into the object field named by the identifier. */
static Text *compile_identifier_property (Node *child, Node *target) {
	Text *name = child->child_kind == CHILD_STR ? child->child.str : text_ascii("");
	Buf buf = buf_new();
	if (text_eq(name, "super")) put(&buf, "rax=_sup;");
	put(&buf, "*pax=rax;");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_key(name);emit_sink=emit_inner;}
	if (target && (target->frame_name || target == lit_seal)) {
		put(&buf, "pax[");
		put_i64(&buf, target->frame_name ? target->frame_keys : lit_cap);
		put(&buf, "]=rax;");
	} else {
		put(&buf, "pax[sub_cap(art)]=rax;");
	}
	return finish(&buf);
}

/* ------------------------------------------------------------------ literal */

/* Emit a number, string, regex, function, or constant into rax. */
static Text *compile_literal (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	Buf *emit_saved = emit_sink;
	emit_sink = NULL;
	(void)stack;
	int64_t kind = value;
	if (value == token_identifier || value == token_variable) {
		kind = child->props;
	}
	switch (kind) {
		case token_number:
			if (child->literal_exact == 2) return emit_leave(emit_saved, emit_done(text_ascii("rax=null;")));
			if (child->literal_exact) {
				Buf buf = buf_new();
				put(&buf, "rax=any_to_dec(");
				put_i64(&buf, child->literal_coef);
				put(&buf, ",");
				put_i64(&buf, child->props);
				put(&buf, ");");
				return emit_leave(emit_saved, finish(&buf));
			}
			return emit_leave(emit_saved, compile_literal_number(child->props, child->child.num));
		case token_string:
			return emit_leave(emit_saved, compile_literal_string(texts_join(strs_req(child))));
		case token_regex:
			return emit_leave(emit_saved, compile_literal_regex(child));
		case token_function: {
			int64_t name = fun_lookup(child);
			if (name < 0 || name != (int64_t)state_stack->length) name = (int64_t)state_stack->length;
			texts_push(state_stack, text_ascii(""));
			int direct = direct_count < TYPED_MAX && direct_ok(child);
			direct_pending = direct;
			if (direct) {
				direct_node[direct_count] = child;
				direct_name[direct_count] = name;
				direct_slot[direct_count] = -1;
				direct_count++;
			}
			Text *body = compile_function_iterator(child->types, child, frame, 0, index, name);
			Node *typed = typed_count < TYPED_MAX ? typed_body(child) : NULL;
			if (typed) {
				Buf both = buf_new();
				put_text(&both, body);
				{Buf *emit_inner=emit_sink;emit_sink=&both;compile_typed(child, typed, name);emit_sink=emit_inner;}
				body = finish(&both);
				typed_node[typed_count] = child;
				typed_name[typed_count] = name;
				typed_params[typed_count] = (int64_t)child->child.nodes->items[0]->child.nodes->length;
				typed_slot[typed_count] = -1;
				typed_count++;
			}
			state_stack->items[name] = body;
			return emit_leave(emit_saved, compile_function(child, name));
		}
		case token_null: return emit_leave(emit_saved, emit_done(text_ascii("rax=null;")));
		case token_true: return emit_leave(emit_saved, emit_done(text_ascii("rax=true;")));
		case token_false: return emit_leave(emit_saved, emit_done(text_ascii("rax=false;")));
		case token_subtract:
		case token_addition:
		case token_bitwise_not:
		case token_logical_not:
			return emit_leave(emit_saved, emit_done(text_ascii("rax=0;")));
		default:
			return emit_leave(emit_saved, emit_done(text_ascii("")));
	}
}

/* Pack a double as a decimal value in rax, or null when it cannot be packed. */
static Text *compile_literal_number (int64_t value, double child) {
	int64_t coef, exponent;
	if (dec_double_pack(child, value, &coef, &exponent) == 2) return emit_done(text_ascii("rax=null;"));
	Buf buf = buf_new();
	put(&buf, "rax=any_to_dec(");
	put_i64(&buf, coef);
	put(&buf, ",");
	put_i64(&buf, exponent);
	put(&buf, ");");
	return finish(&buf);
}

/* Emit a property-key string into rax. */
static Text *compile_key (Text *name) {
	return compile_literal_string(name);
}

/* The value of a hex digit, or -1 when the unit is not one. */
static int hex_digit (uint16_t unit) {
	if (unit >= '0' && unit <= '9') return unit - '0';
	if (unit >= 'a' && unit <= 'f') return unit - 'a' + 10;
	if (unit >= 'A' && unit <= 'F') return unit - 'A' + 10;
	return -1;
}

/* Append one Unicode scalar as UTF-8 bytes in a C array initializer. */
static void put_utf8_scalar (Buf *buf, uint32_t value) {
	if (value >= 0xD800 && value <= 0xDFFF) value = 0xFFFD;
	if (value > 0x10FFFF) value = 0xFFFD;
	if (value < 0x80) {
		put_i64(buf, (int64_t)value);
		put(buf, ",");
	} else if (value < 0x800) {
		put_i64(buf, (int64_t)(0xC0 | (value >> 6)));
		put(buf, ",");
		put_i64(buf, (int64_t)(0x80 | (value & 0x3F)));
		put(buf, ",");
	} else if (value < 0x10000) {
		put_i64(buf, (int64_t)(0xE0 | (value >> 12)));
		put(buf, ",");
		put_i64(buf, (int64_t)(0x80 | ((value >> 6) & 0x3F)));
		put(buf, ",");
		put_i64(buf, (int64_t)(0x80 | (value & 0x3F)));
		put(buf, ",");
	} else {
		put_i64(buf, (int64_t)(0xF0 | (value >> 18)));
		put(buf, ",");
		put_i64(buf, (int64_t)(0x80 | ((value >> 12) & 0x3F)));
		put(buf, ",");
		put_i64(buf, (int64_t)(0x80 | ((value >> 6) & 0x3F)));
		put(buf, ",");
		put_i64(buf, (int64_t)(0x80 | (value & 0x3F)));
		put(buf, ",");
	}
}

/* Writes the literal as a C array of UTF-8 bytes, ending in 0. Its text keeps the
   escapes as written, which are decoded as a C U"..." literal decodes them: \x takes every hex digit
   that follows, \u and \U one code point, up to three octal digits, and an unknown escape is the
   character itself. A surrogate pair becomes one scalar. A lone surrogate becomes U+FFFD. */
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
					if (escape == 'u' && i < length && text->units[i] == '{') {
						i++;
						value = 0;
						size_t digits = 0;
						while (i < length && hex_digit(text->units[i]) >= 0) {
							if (digits == 6) ally_error("ally: invalid unicode escape");
							value = value * 16 + (uint32_t)hex_digit(text->units[i++]);
							digits++;
						}
						if (digits < 1 || i >= length || text->units[i] != '}' || value > 0x10FFFF) ally_error("ally: invalid unicode escape");
						i++;
						break;
					}
					size_t digits = escape == 'u' ? 4 : 8;
					value = 0;
					for (size_t d = 0; d < digits && i < length && hex_digit(text->units[i]) >= 0; d++) value = value * 16 + (uint32_t)hex_digit(text->units[i++]);
					if (escape == 'u' && value >= 0xD800 && value <= 0xDBFF && i + 6 <= length && text->units[i] == '\\' && text->units[i + 1] == 'u') {
						uint32_t lo = 0;
						int ok = 1;
						for (size_t d = 0; d < 4; d++) {
							int h = hex_digit(text->units[i + 2 + d]);
							if (h < 0) { ok = 0; break; }
							lo = lo * 16 + (uint32_t)h;
						}
						if (ok && lo >= 0xDC00 && lo <= 0xDFFF) {
							value = 0x10000 + ((value - 0xD800) << 10) + (lo - 0xDC00);
							i += 6;
						}
					}
					break;
				}
				default:
					if (escape >= '0' && escape <= '7') {
						value = escape - '0';
						for (int d = 1; d < 3 && i < length && text->units[i] >= '0' && text->units[i] <= '7'; d++) value = value * 8 + (text->units[i++] - '0');
					}
			}
		} else if (value >= 0xD800 && value <= 0xDBFF && i < length && text->units[i] >= 0xDC00 && text->units[i] <= 0xDFFF) {
			value = 0x10000 + ((value - 0xD800) << 10) + (text->units[i++] - 0xDC00);
		}
		put_utf8_scalar(buf, value);
	}
	put(buf, "0}");
}

/* Writes UTF-8 bytes as they stand, ending in 0. Regex source keeps `\/` and other escapes. */
static void put_raw_units (Buf *buf, Text *text) {
	put(buf, "{");
	size_t length = text ? text->length : 0;
	for (size_t i = 0; i < length; i++) {
		uint32_t value = text->units[i];
		if (value >= 0xD800 && value <= 0xDBFF && i + 1 < length && text->units[i + 1] >= 0xDC00 && text->units[i + 1] <= 0xDFFF) {
			value = 0x10000 + ((value - 0xD800) << 10) + (text->units[++i] - 0xDC00);
		}
		put_utf8_scalar(buf, value);
	}
	put(buf, "0}");
}

/* String literals, each emitted once as a static string object _sN, so equal literals share one object
   (property keys then match by identity) and using one is a single assignment. */
static TextList *state_strings;

/* Intern a string literal and return its slot. Equal texts share one object. */
static int *string_tab, string_tab_cap;
static int string_same (int at, void *key) {
	Text *seen = state_strings->items[at], *child = *(Text **)key;
	return seen->length == child->length && (!child->length || memcmp(seen->units, child->units, child->length * sizeof(uint16_t)) == 0);
}
static int64_t string_slot (Text *child) {
	if (!state_strings) state_strings = texts_new();
	if (!string_tab) {
		string_tab_cap = 0;
		idx_tab_fit(&string_tab, &string_tab_cap, 1);
	}
	int found = idx_tab_get(string_tab, string_tab_cap, idx_mix_text(child), string_same, &child);
	if (found >= 0) return found;
	int index = (int)state_strings->length;
	texts_push(state_strings, child);
	if ((index + 1) * 2 > string_tab_cap) {
		int cap = 0;
		free(string_tab);
		string_tab = NULL;
		idx_tab_fit(&string_tab, &cap, index + 1);
		string_tab_cap = cap;
		for (int i = 0; i < index + 1; i++)
			idx_tab_put(string_tab, string_tab_cap, idx_mix_text(state_strings->items[i]), i);
	} else idx_tab_put(string_tab, string_tab_cap, idx_mix_text(child), index);
	return index;
}

/* Load an interned string object into rax. */
static Text *compile_literal_string (Text *child) {
	Buf buf = buf_new();
	put(&buf, "rax=str_to_any(_s");
	put_i64(&buf, string_slot(child));
	put(&buf, ");");
	return finish(&buf);
}

/* Regex literals, each emitted once as a static regex object _rN. Equal spellings share one slot.
   Source is kept as written, so escapes are not decoded the way string literals are. */
static TextList *state_regex_source;
static TextList *state_regex_flags;
static int64_t **state_regex_code;
static size_t *state_regex_code_len;
static int64_t *state_regex_ncap;
static int64_t *state_regex_nquant;
static int64_t *state_regex_bits;
static int64_t **state_regex_meta;
static size_t *state_regex_meta_len;
static size_t state_regex_cap;

/* Compile or reuse a regex and return its slot. A bad pattern is a compile error. */
static int64_t regex_slot (Node *child, Text *source, Text *flags) {
	if (!state_regex_source) {
		state_regex_source = texts_new();
		state_regex_flags = texts_new();
	}
	size_t index = 0;
	for (; index < state_regex_source->length; index++) {
		if (text_equal(state_regex_source->items[index], source) && text_equal(state_regex_flags->items[index], flags)) break;
	}
	if (index == state_regex_source->length) {
		int64_t *code = NULL;
		size_t code_len = 0;
		int64_t ncaptures = 0, nquant = 0, flag_bits = 0;
		const char *error = NULL;
		if (!rex_compile(source ? source->units : NULL, source ? source->length : 0, flags ? flags->units : NULL, flags ? flags->length : 0, &code, &code_len, &ncaptures, &nquant, &flag_bits, &error)) {
			char buffer[128];
			snprintf(buffer, sizeof buffer, "ally: %s", error ? error : "invalid regular expression");
			ally_error_at(buffer, child ? child->line : 1, child ? child->column : 1);
		}
		texts_push(state_regex_source, source);
		texts_push(state_regex_flags, flags);
		if (state_regex_source->length > state_regex_cap) {
			size_t next = state_regex_cap ? state_regex_cap * 2 : 8;
			state_regex_code = realloc(state_regex_code, next * sizeof(int64_t *));
			state_regex_code_len = realloc(state_regex_code_len, next * sizeof(size_t));
			state_regex_ncap = realloc(state_regex_ncap, next * sizeof(int64_t));
			state_regex_nquant = realloc(state_regex_nquant, next * sizeof(int64_t));
			state_regex_bits = realloc(state_regex_bits, next * sizeof(int64_t));
			state_regex_meta = realloc(state_regex_meta, next * sizeof(int64_t *));
			state_regex_meta_len = realloc(state_regex_meta_len, next * sizeof(size_t));
			state_regex_cap = next;
		}
		state_regex_meta[index] = rex_prepare(&code, &code_len, ncaptures, nquant, flag_bits, &state_regex_meta_len[index]);
		state_regex_code[index] = code;
		state_regex_code_len[index] = code_len;
		state_regex_ncap[index] = ncaptures;
		state_regex_nquant[index] = nquant;
		state_regex_bits[index] = flag_bits;
	}
	return (int64_t)index;
}

/* The slot of a regex literal node. */
static int64_t regex_literal_slot (Node *child) {
	TextList *parts = strs_req(child);
	Text *source = parts->length ? parts->items[0] : text_ascii("");
	Text *flags = parts->length > 1 && parts->items[1] ? parts->items[1] : text_ascii("");
	return regex_slot(child, source, flags);
}

/* Intern regex source or flags as a string, doubling backslashes so the text keeps them. */
static int64_t regex_string_slot (Text *text) {
	size_t length = text ? text->length : 0, n = 0;
	for (size_t i = 0; i < length; i++) n += text->units[i] == '\\' ? 2 : 1;
	if (n == length) return string_slot(text ? text : text_ascii(""));
	uint16_t *units = malloc(n * sizeof(uint16_t));
	if (!units) ally_fail();
	size_t at = 0;
	for (size_t i = 0; i < length; i++) {
		units[at++] = text->units[i];
		if (text->units[i] == '\\') units[at++] = '\\';
	}
	Text *escaped = text_make(units, n);
	free(units);
	return string_slot(escaped);
}

/* Load an interned regex object into rax, with its source and flags. */
static Text *compile_literal_regex (Node *child) {
	Buf buf = buf_new();
	int64_t slot = regex_literal_slot(child);
	int64_t source = regex_string_slot(state_regex_source->items[slot]);
	int64_t flags = regex_string_slot(state_regex_flags->items[slot]);
	int64_t source_key = string_slot(text_ascii("source"));
	int64_t flags_key = string_slot(text_ascii("flags"));
	if (scar_fill_here(child)) return scar_fill(child, NULL, 0, 0);
	if (child->statik) {
		static_note_regex(child, slot, source, flags, source_key, flags_key);
		put(&buf, "rax=sub_to_any(_st");
		put_i64(&buf, child->static_id);
		put(&buf, "+2);");
		return finish(&buf);
	}
	if (child->extra_cap) {
		put(&buf, "rax=rex_new(_r");
		put_i64(&buf, slot);
		int64_t strings[] = {source, flags, source_key, flags_key};
		for (size_t i = 0; i < 4; i++) {
			put(&buf, ",str_to_any(_s");
			put_i64(&buf, strings[i]);
			put(&buf, ")");
		}
		put(&buf, ",");
		put_i64(&buf, 3 + child->extra_cap);
		put(&buf, ");");
		return finish(&buf);
	}
	put(&buf, child->literal_exact ? "rax=rex_lit_hold(_r" : "rax=rex_lit(_r");
	put_i64(&buf, slot);
	int64_t strings[] = {source, flags, source_key, flags_key};
	for (size_t i = 0; i < 4; i++) {
		put(&buf, ",str_to_any(_s");
		put_i64(&buf, strings[i]);
		put(&buf, ")");
	}
	if (child->literal_exact) {
		put(&buf, ",&_ri");
		put_i64(&buf, slot);
	}
	put(&buf, ");");
	return finish(&buf);
}

/* ------------------------------------------------------------------ function */

/* Build a function object for a compiled body and leave it in rax. */
static Text *compile_function (Node *child, int64_t index) {
	Node *first = node_at(child, 0);
	int64_t param_count = (first && first->child_kind == CHILD_NODES && first->child.nodes)
		? (int64_t)first->child.nodes->length
		: 0;
	Buf buf = buf_new();
	put(&buf, "{");
	put(&buf, (child->types || child->state) ? "p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);" : "static i64 rbp[4];");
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
typedef struct {
	int64_t try_depth;
	int loop;
} JumpTarget;
static JumpTarget jump_target[32];
static int jump_target_n;

static void jump_target_push (int loop) {
	if (jump_target_n < 32) {
		jump_target[jump_target_n].try_depth = state_try_depth;
		jump_target[jump_target_n].loop = loop;
		jump_target_n++;
	}
}

static JumpTarget *jump_target_find (int cont) {
	for (int i = jump_target_n - 1; i >= 0; i--) {
		if (!cont || jump_target[i].loop) return &jump_target[i];
	}
	return NULL;
}

/* Emit the C body of a function, wrapping generators, async functions and raw entries. */
static Text *compile_function_iterator (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index, int64_t name) {
	Buf *emit_saved = emit_sink;
	emit_sink = NULL;
	int direct = direct_pending;
	direct_pending = 0;
	Node *outer_params = direct_params;
	direct_params = direct ? child->child.nodes->items[0] : NULL;
	int outer_try = state_try;
	int64_t outer_depth = state_try_depth;
	int outer_nest = loop_nest;
	int outer_label_n = label_open_n, outer_pending_n = loop_pending_n, outer_here_n = loop_here_n, outer_label_depth = label_depth, outer_label_live = label_live;
	int outer_jump_n = jump_target_n;
	int64_t outer_serial = label_serial;
	LabelOpen outer_labels[64];
	JumpTarget outer_jumps[32];
	int64_t outer_pending[32], outer_here[32];
	for (int i = 0; i < label_open_n; i++) outer_labels[i] = label_open[i];
	for (int i = 0; i < loop_pending_n; i++) outer_pending[i] = loop_pending[i];
	for (int i = 0; i < loop_here_n; i++) outer_here[i] = loop_here[i];
	for (int i = 0; i < jump_target_n; i++) outer_jumps[i] = jump_target[i];
	state_try = 0;
	state_try_depth = 0;
	state_function_depth++;
	loop_nest = 0;
	jump_target_n = 0;
	label_open_n = 0;
	loop_pending_n = 0;
	loop_here_n = 0;
	label_depth = 0;
	label_serial = 0;
	label_live = needs_jump_state(child);
	Node *outer_tail_fn = tail_fn;
	int64_t outer_tail_label = tail_label;
	int outer_tail_here = tail_here, outer_tail_done = tail_done, outer_tail_self = tail_self_ok, outer_tail_direct = tail_direct;
	tail_fn = child;
	tail_here = 0;
	tail_done = 0;
	tail_self_ok = tail_self_restart(child);
	tail_direct = direct;
	tail_label = tail_self_ok ? ++tail_serial : -1;
	Buf buf = buf_new();
	if (value == token_subroutine && child->superclass) {
		put(&buf, "{");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, child->superclass, frame, stack, index);emit_sink=emit_inner;}
		put(&buf, "p64 _sp=any_to_obj(rax,1);i64 _sup=fun_to_get(_sp,x64)(arc,arv,_sp);");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_children_prologue(value, child, stack, child->count);emit_sink=emit_inner;}
		put(&buf, "{rax=_sup;");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_children_iterator(value, child, stack);emit_sink=emit_inner;}
		put(&buf, "fun_to_set(rbp,&fun");
		put_i64(&buf, name);
		put(&buf, ");any_to_ext(rbp,_sup);sub_close(rbp);rax=sub_to_any(rbp);}}");
	} else {
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_children(value, child, frame, stack, child->count);emit_sink=emit_inner;}
		if (value == token_subroutine) {
			put(&buf, "fun_to_set(rbp,&fun");
			put_i64(&buf, name);
			put(&buf, ");");
		}
	}
	/* clang turns a recursive tail call into a jump, so the body returns its own value.
	   tcc leaves the next call pending, and the body finishes that chain before it returns. */
	if (node_yields(child) || node_suspends(child)) put(&buf, "}while(0);return rax;}");
	else put(&buf, "}while(0);\n#if defined(__clang__) && !defined(__TINYC__)\nreturn rax;\n#else\nreturn ally_tail_finish(rax);\n#endif\n}");
	state_function_depth--;
	Buf head = buf_new();
	if (direct) {
		put(&head, "static inline __attribute__((always_inline)) i64 fun");
		put_i64(&head, name);
		put(&head, "_b(i64 arc,p64 arv,p64 art,i64 _raw){art=env_to_get(art,p64);");
	} else {
		put(&head, "static i64 fun");
		put_i64(&head, name);
		put(&head, "_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);");
	}
	if (!state_try) put(&head, local_registers);
	if (label_live) put(&head, "i64 ljc=0;i64 ljt=0;");
	put(&head, "do{");
	put_text(&head, finish(&buf));
	if (node_yields(child) || node_suspends(child)) {
		int yields = node_yields(child);
		Buf wrap = buf_new();
		put(&wrap, "static i64 fun");
		put_i64(&wrap, name);
		put(&wrap, yields ? "_g(i64,p64,p64);\nstatic i64 fun" : "_a(i64,p64,p64);\nstatic i64 fun");
		put_i64(&wrap, name);
		put(&wrap, yields ? "(i64 arc,p64 arv,p64 art){return ally_gen(fun" : "(i64 arc,p64 arv,p64 art){return ally_async(fun");
		put_i64(&wrap, name);
		put(&wrap, yields ? "_g,arc,arv,art);}\nstatic i64 fun" : "_a,arc,arv,art);}\nstatic i64 fun");
		put_i64(&wrap, name);
		put(&wrap, yields ? "_g" : "_a");
		Text *inner = finish(&head);
		size_t i = 0;
		while (i < inner->length && text_ch(inner, i) != '(') i++;
		for (; i < inner->length; i++) {
			char one[2] = {(char)text_ch(inner, i), 0};
			put(&wrap, one);
		}
		head = wrap;
	} else {
		put(&head, "static i64 fun");
		put_i64(&head, name);
		put(&head, "_i(i64,p64,p64);\n");
		if (direct) {
			put(&head, "static i64 fun");
			put_i64(&head, name);
			put(&head, "_i(i64 arc,p64 arv,p64 art){return fun");
			put_i64(&head, name);
			put(&head, "_b(arc,arv,art,0);}\nstatic i64 fun");
			put_i64(&head, name);
			put(&head, "_ri(i64 arc,p64 arv,p64 art){return fun");
			put_i64(&head, name);
			put(&head, "_b(arc,arv,art,1);}\n");
		}
		put(&head, "static i64 fun");
		put_i64(&head, name);
		put(&head, "(i64 arc,p64 arv,p64 art){if(ally_tail_body()){");
		put(&head, "\n#if defined(__clang__) && !defined(__TINYC__)\nally_musttail ");
		put(&head, "return fun");
		put_i64(&head, name);
		put(&head, "_i(arc,arv,art);\n#else\nreturn fun");
		put_i64(&head, name);
		put(&head, "_i(arc,arv,art);\n#endif\n}return ally_enter(fun");
		put_i64(&head, name);
		put(&head, "_i,arc,arv,art);}\n");
		if (direct) {
			put(&head, "static i64 fun");
			put_i64(&head, name);
			put(&head, "_r(i64 arc,p64 arv,p64 art){if(ally_tail_body()){");
			put(&head, "\n#if defined(__clang__) && !defined(__TINYC__)\nally_musttail ");
			put(&head, "return fun");
			put_i64(&head, name);
			put(&head, "_ri(arc,arv,art);\n#else\nreturn fun");
			put_i64(&head, name);
			put(&head, "_ri(arc,arv,art);\n#endif\n}return ally_enter(fun");
			put_i64(&head, name);
			put(&head, "_ri,arc,arv,art);}\n");
		}
	}
	direct_params = outer_params;
	state_try |= outer_try;
	state_try_depth = outer_depth;
	loop_nest = outer_nest;
	jump_target_n = outer_jump_n;
	label_open_n = outer_label_n;
	loop_pending_n = outer_pending_n;
	loop_here_n = outer_here_n;
	label_depth = outer_label_depth;
	label_serial = outer_serial;
	label_live = outer_label_live;
	for (int i = 0; i < label_open_n; i++) label_open[i] = outer_labels[i];
	for (int i = 0; i < loop_pending_n; i++) loop_pending[i] = outer_pending[i];
	for (int i = 0; i < loop_here_n; i++) loop_here[i] = outer_here[i];
	for (int i = 0; i < jump_target_n; i++) jump_target[i] = outer_jumps[i];
	tail_fn = outer_tail_fn;
	tail_label = outer_tail_label;
	tail_here = outer_tail_here;
	tail_done = outer_tail_done;
	tail_self_ok = outer_tail_self;
	tail_direct = outer_tail_direct;
	return emit_leave(emit_saved, finish(&head));
}

/* ------------------------------------------------------------------ children */

/* Compile a block, object, array or environment, sealing a fixed-shape literal when it can. */
static Text *compile_children (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	(void)frame;
	int64_t next = (value == token_membership && !child->types)
		? max_i64(child->index, stack) + index
		: stack;
	Buf buf = buf_new();
	Node *outer_seal = lit_seal;
	Node *seal = value == token_subroutine && lit_sealable(child) ? child : NULL;
	if (scar_fill_here(child) && child->token == token_subroutine) return scar_fill(child, child, stack, index);
	if (seal && child->statik && !child->extra_cap) {
		static_note_object(child, index);
		put(&buf, "i64 rsi=0;i64 rdi=");
		put_i64(&buf, index);
		put(&buf, ";p64 rbp=_st");
		put_i64(&buf, child->static_id);
		put(&buf, "+2;p64 rsp=rbp+6;len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;");
	} else if (seal) {
		put(&buf, "i64 rsi=0;i64 rdi=");
		put_i64(&buf, index);
		if (child->extra_cap) {
			put(&buf, ";p64 rsp;p64 rbp=sub_cap_new(rdi,");
			put_i64(&buf, index + child->extra_cap);
			put(&buf, ",&rsp);env_to_set(rbp,art);p64 art=rbp;");
		} else {
			put(&buf, ";p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);env_to_set(rbp,art);p64 art=rbp;");
		}
	} else {
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_children_prologue(value, child, stack, index);emit_sink=emit_inner;}
	}
	int64_t outer_cap = lit_cap;
	lit_seal = seal;
	lit_cap = index < 2 ? 2 : index;
	if (seal && child->extra_cap) lit_cap = index + child->extra_cap;
	put(&buf, "{");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_children_iterator(value, child, next);emit_sink=emit_inner;}
	if (lit_seal) {
		int64_t k = flt_tmp++;
		NodeList *entries = lit_seal->child.nodes;
		if (shape_count < 4096) shape_id[shape_count++] = k;
		put(&shape_setup, "{i64 rdi=");
		put_i64(&shape_setup, (int64_t)entries->length);
		if (lit_seal->extra_cap) {
			put(&shape_setup, ";p64 rsp;p64 rbp=sub_cap_new(rdi,");
			put_i64(&shape_setup, lit_cap);
			put(&shape_setup, ",&rsp);");
		} else {
			put(&shape_setup, ";p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);");
		}
		for (size_t i = 0; i < entries->length; i++) {
			Text *name = lit_entry_name(entries->items[i]);
			int raw = lit_raw_entry(entries->items[i]->child.nodes);
			put(&shape_setup, "rsp[");
			put_i64(&shape_setup, lit_cap + (int64_t)i);
			put(&shape_setup, "]=");
			if (raw) put(&shape_setup, "key_to_flt(");
			put(&shape_setup, "str_to_any(_s");
			put_i64(&shape_setup, string_slot(name));
			put(&shape_setup, raw ? "));" : ");");
		}
		put(&shape_setup, "_ls");
		put_i64(&shape_setup, k);
		put(&shape_setup, "=sub_shape_new(rbp);}");
		put(&buf, "env_to_set(rbp,0);rbp[0]=_ls");
		put_i64(&buf, k);
		put(&buf, ";rax=sub_to_any(rbp);");
	} else {
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_children_epilogue(value, child);emit_sink=emit_inner;}
	}
	lit_seal = outer_seal;
	lit_cap = outer_cap;
	put(&buf, "}");
	return finish(&buf);
}

/* the name of an object literal entry `name: value`, or NULL for any other entry */
static Text *lit_entry_name (Node *e) {
	if (!e || e->token != token_expression || e->value != token_operator || e->props != token_initialize) return NULL;
	if (e->child_kind != CHILD_NODES || !e->child.nodes || e->child.nodes->length != 2) return NULL;
	Node *l = e->child.nodes->items[0];
	if (l && l->token == token_literal && l->value == token_string && l->child_kind == CHILD_STRS && l->child.strs && l->child.strs->length == 1) {
		Text *piece = l->child.strs->items[0];
		if (piece) {
			for (size_t i = 0; i < piece->length; i++) if (piece->units[i] == '\\') return NULL;
			return piece;
		}
		return NULL;
	}
	if (!l || l->token != token_identifier || l->child_kind != CHILD_STR || !l->types) return NULL;
	if (l->declared == token_float || l->declared == token_integer) return NULL;
	return l->child.str;
}

/* Whether the tree mentions an identifier with this name. */
static int node_mentions (Node *n, Text *name) {
	if (!n) return 0;
	if (n->child_kind == CHILD_STR) return n->token == token_identifier && text_equal(n->child.str, name);
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) if (node_mentions(n->child.nodes->items[i], name)) return 1;
	}
	return 0;
}

/* An object literal built on the heap from only distinct `name: value` entries and no inner functions
   always has the same keys, so its shape is interned once and set as it is built */
static int lit_sealable (Node *lit) {
	if (lit->types != token_subroutine || lit->frame_name || lit->child_kind != CHILD_NODES || !lit->child.nodes) return 0;
	if (frame_on_stack(token_subroutine, lit) || frame_has(lit, token_function)) return 0;
	NodeList *entries = lit->child.nodes;
	if (!entries->length) return 0;
	for (size_t i = 0; i < entries->length; i++) {
		Text *name = lit_entry_name(entries->items[i]);
		if (!name) return 0;
		for (size_t j = 0; j < i; j++) if (text_equal(lit_entry_name(entries->items[j]), name)) return 0;
	}
	return 1;
}

/* whether a sealed literal's entry holds its value as raw f64 bits: a flt value no other entry reads by name */
static int lit_raw_entry (NodeList *operands) {
	NodeList *entries = lit_seal->child.nodes;
	Node *e = NULL;
	for (size_t i = 0; i < entries->length; i++) if (entries->items[i]->child.nodes == operands) e = entries->items[i];
	Text *name = lit_entry_name(e);
	if (!name || !is_flt_expr(operands->items[1])) return 0;
	for (size_t i = 0; i < entries->length; i++) {
		if (entries->items[i] != e && node_mentions(entries->items[i]->child.nodes->items[1], name)) return 0;
	}
	return 1;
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

/* Allocate or reuse a frame before compiling a node's children. */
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
			return emit_done(text_ascii("p64 agv=arv;"));
		default:
			return emit_done(text_ascii(""));
	}
}

/* Close a frame and leave its value in rax. */
static Text *compile_children_epilogue (int64_t value, Node *child) {
	switch (value) {
		case token_subroutine:
			if (!child->types || child->types == token_enviroment) return emit_done(text_ascii(""));
			if (child->heap_frame) {
				if (child->frame_name) {
					Buf buf = buf_new();
					put(&buf, "len_to_set(rbp,");
					put_i64(&buf, child->count);
					put(&buf, ");env_to_set(rbp,art);rax=sub_to_any(rbp);");
					return finish(&buf);
				}
				return emit_done(text_ascii("sub_close(rbp);rax=sub_to_any(rbp);"));
			}
			if (child->frame_name) {
				Buf buf = buf_new();
				if (child->frame_keys) {
					put(&buf, "rbp[4]=");
					put_i64(&buf, child->frame_keys * 16);
					put(&buf, ";mem_to_set(rbp,rbp+6);");
				}
				put(&buf, "len_to_set(rbp,");
				put_i64(&buf, child->count);
				put(&buf, ");env_to_set(rbp,art);rbp=frame_to_heap(rbp);rax=sub_to_any(rbp);");
				return finish(&buf);
			}
			if (frame_on_stack(token_subroutine, child)) return emit_done(text_ascii("rbp=frame_to_heap(rbp);rax=sub_to_any(rbp);"));
			/* inner functions address its fields by position, so they never hold a raw f64 */
			/* without them its environment is not needed once built, and header word 0 holds its shape */
			return emit_done(frame_has(child, token_function) ? text_ascii("sub_close(rbp);rax=sub_to_any(rbp);") : text_ascii("env_to_set(rbp,0);rax=sub_to_any(rbp);"));
		case token_membership:
			return emit_done(child->types ? text_ascii("rax=mem_to_any(rbp);") : text_ascii(""));
		default:
			return emit_done(text_ascii(""));
	}
}

/* properties written to an object after it is created, collected to size its first allocation */
#define CAP_KEYS 32
typedef struct {
	Node *var;
	Node *obj;
	Text *keys[CAP_KEYS];
	int64_t count;
	int stopped;
} CapScan;

/* Whether a node is an operator expression with at least two operands. */
static int cap_is_op (Node *n) {
	return n && n->token == token_expression && n->value == token_operator && n->child_kind == CHILD_NODES
		&& n->child.nodes && n->child.nodes->length >= 2;
}

/* Whether two identifiers name the same variable, including the same global slot. */
static int cap_same_var (Node *a, Node *b) {
	if (!a || !b || a->token != token_identifier || b->token != token_identifier) return 0;
	if (a->child_kind != CHILD_STR || b->child_kind != CHILD_STR || !text_equal(a->child.str, b->child.str)) return 0;
	if (a->index != b->index) return 0;
	Node *af = a->target ? a->target : a->frame;
	Node *bf = b->target ? b->target : b->frame;
	if (af == bf) return 1;
	/* top-level variables live in global slots */
	return (a->global || b->global) && a->value == b->value;
}

/* Live object and empty-array hash used when a block still has many of them. */
static int *cap_obj_head, *cap_obj_next, cap_obj_mask;
static int *cap_arr_head, *cap_arr_next, cap_arr_mask;

static uint32_t cap_var_mix (Node *v) {
	/* cap_same_var requires equal indexes, so the index is enough to bucket a lookup. */
	return v ? (uint32_t)v->index * 16777619u : 0;
}

static void cap_hash_clear (void) {
	free(cap_obj_head);
	free(cap_obj_next);
	free(cap_arr_head);
	free(cap_arr_next);
	cap_obj_head = cap_obj_next = cap_arr_head = cap_arr_next = NULL;
	cap_obj_mask = cap_arr_mask = 0;
}

/* Return the first entry needing insertion. Only a larger bucket array
   changes the mask and requires rebuilding previously indexed chains. */
static size_t cap_hash_room (int **head, int **next, int *mask, size_t indexed, size_t count) {
	if (count * 2 <= (size_t)*mask + 1) return indexed;
	size_t buckets = 16;
	while (buckets < count * 2) buckets *= 2;
	*head = realloc(*head, buckets * sizeof(int));
	*next = realloc(*next, (buckets / 2) * sizeof(int));
	if (!*head || !*next) ally_fatal("ally: out of memory");
	memset(*head, -1, buckets * sizeof(int));
	*mask = (int)buckets - 1;
	return 0;
}

static void cap_hash_extend (CapScan *objs, size_t cap, size_t hashed_cap, Node **arr_vars, size_t arr_n, size_t hashed_arr) {
	size_t start = cap_hash_room(&cap_obj_head, &cap_obj_next, &cap_obj_mask, hashed_cap, cap);
	for (size_t t = start; t < cap; t++) {
		uint32_t slot = cap_var_mix(objs[t].var) & (uint32_t)cap_obj_mask;
		cap_obj_next[t] = cap_obj_head[slot];
		cap_obj_head[slot] = (int)t;
	}
	start = cap_hash_room(&cap_arr_head, &cap_arr_next, &cap_arr_mask, hashed_arr, arr_n);
	for (size_t t = start; t < arr_n; t++) {
		uint32_t slot = cap_var_mix(arr_vars[t]) & (uint32_t)cap_arr_mask;
		cap_arr_next[t] = cap_arr_head[slot];
		cap_arr_head[slot] = (int)t;
	}
}

/* The text of a string-literal key, or NULL. */
static Text *cap_literal_key (Node *k) {
	if (!k) return NULL;
	if (k->token == token_literal && k->value == token_string && k->child_kind == CHILD_STRS && k->child.strs && k->child.strs->length == 1)
		return k->child.strs->items[0];
	return NULL;
}

/* Record a property key for extra capacity, skipping a key already recorded. */
static void cap_add (CapScan *c, Text *key) {
	if (c->count >= CAP_KEYS) return;
	if (key) {
		for (int64_t i = 0; i < c->count; i++)
			if (c->keys[i] && text_equal(c->keys[i], key)) return;
	}
	c->keys[c->count++] = key;
}

/* Whether an object literal already has this key. */
static int cap_existing (Node *obj, Text *key) {
	if (obj && key && obj->token == token_literal && obj->value == token_regex)
		return text_eq(key, "source") || text_eq(key, "flags") || text_eq(key, "test");
	if (!obj || !key || obj->child_kind != CHILD_NODES || !obj->child.nodes) return 0;
	for (size_t i = 0; i < obj->child.nodes->length; i++) {
		Node *e = obj->child.nodes->items[i];
		if (!e) continue;
		if (e->token == token_identifier && e->child_kind == CHILD_STR && text_equal(e->child.str, key)) return 1;
		if (e->child_kind != CHILD_NODES || !e->child.nodes || !e->child.nodes->length) continue;
		Node *first = e->child.nodes->items[0];
		if (e->token == token_membership) {
			Text *k = cap_literal_key(first);
			if (k && text_equal(k, key)) return 1;
		} else if (e->token == token_expression && e->value == token_operator && e->props == token_initialize) {
			if (first && first->token == token_identifier && first->child_kind == CHILD_STR && text_equal(first->child.str, key)) return 1;
			if (first && first->token == token_literal && first->value == token_string && first->child_kind == CHILD_STRS && first->child.strs && first->child.strs->length == 1 && first->child.strs->items[0] && text_equal(first->child.strs->items[0], key)) return 1;
		} else if (e->token == token_expression && e->props == token_parameters) {
			for (size_t j = 0; j < e->child.nodes->length; j++) {
				Node *p = e->child.nodes->items[j];
				if (p && p->token == token_identifier && p->child_kind == CHILD_STR && text_equal(p->child.str, key)) return 1;
			}
		}
	}
	return 0;
}

/* Collect later writes of new keys on the tracked object, stopping if its variable is reassigned. */
static void cap_scan (CapScan *c, Node *n) {
	if (!n || c->stopped || c->count >= CAP_KEYS) return;
	if (cap_is_op(n)) {
		Node *lhs = n->child.nodes->items[0];
		if ((n->props == token_initialize || n->props == token_assignment || n->props == token_assignment_optional) && c->var) {
			if (cap_same_var(lhs, c->var)) {
				c->stopped = 1;
				return;
			}
			if (lhs && lhs->token == token_expression && lhs->child_kind == CHILD_NODES && lhs->child.nodes && lhs->child.nodes->length == 2
				&& (lhs->props == token_assignment_properties || lhs->props == token_assignment_properties_optional || lhs->props == token_assignment_membership)) {
				Node *base = lhs->child.nodes->items[0];
				int match = c->var == c->obj ? base && base->self && base->target == c->obj : cap_same_var(base, c->var);
				if (match) {
					Node *k = lhs->child.nodes->items[1];
					Text *key = NULL;
					if (lhs->props == token_assignment_membership) key = cap_literal_key(k);
					else if (k && k->token == token_identifier && k->child_kind == CHILD_STR) key = k->child.str;
					if (!cap_existing(c->obj, key)) cap_add(c, key);
				}
			}
		}
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length && !c->stopped; i++) cap_scan(c, n->child.nodes->items[i]);
	}
}

/* Size every object assignment in the block from later property writes, scanning each later statement once per live object. */
static void block_cap_analyze (NodeList *entries);

/* Slot capacity given to an empty array once a later index write is proven. Matches the first grow. */
#define ARR_EMPTY_CAP 8

/* Whether an assignment or increment writes through its left side. */
static int arr_write_op (int64_t props) {
	return props == token_assignment || props == token_initialize || props == token_assignment_optional
		|| props == token_assignment_addition || props == token_assignment_subtract
		|| props == token_assignment_multiply || props == token_assignment_division
		|| props == token_assignment_modulous || props == token_assignment_bitwise_or
		|| props == token_assignment_bitwise_xor || props == token_assignment_bitwise_and
		|| props == token_assignment_exponent
		|| props == token_assignment_shift_arithmetic_left || props == token_assignment_shift_arithmetic_right
		|| props == token_assignment_shift_logical_left || props == token_assignment_shift_logical_right
		|| props == token_increment || props == token_decrement;
}

/* Find a later index write on var, stopping if that name is rebound first. */
static void arr_write_scan (Node *var, Node *n, int *found, int *stopped) {
	if (!n || *found || *stopped) return;
	if (n->token == token_expression && n->value == token_operator && n->child_kind == CHILD_NODES
			&& n->child.nodes && n->child.nodes->length >= 1) {
		Node *lhs = method_arg_node(n, 0);
		if ((n->props == token_initialize || n->props == token_assignment || n->props == token_assignment_optional)
				&& lhs && lhs->token == token_identifier && cap_same_var(lhs, var)) {
			*stopped = 1;
			return;
		}
		if (arr_write_op(n->props) && lhs && lhs->token == token_expression
				&& (lhs->props == token_membership || lhs->props == token_assignment_membership)
				&& lhs->child_kind == CHILD_NODES && lhs->child.nodes && lhs->child.nodes->length) {
			Node *base = bind_unwrap(lhs->child.nodes->items[0]);
			if (cap_same_var(base, var)) {
				*found = 1;
				return;
			}
		}
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length && !*found && !*stopped; i++)
			arr_write_scan(var, n->child.nodes->items[i], found, stopped);
	}
}

/* Apply later writes in one statement to every live object and empty array. */
static void cap_apply (Node *n, CapScan *objs, size_t cap, Node **arr_vars, int *arr_found, int *arr_stopped, size_t arr_n) {
	if (!n) return;
	if (cap_is_op(n)) {
		Node *lhs = n->child.nodes->items[0];
		if ((n->props == token_initialize || n->props == token_assignment || n->props == token_assignment_optional) && lhs && lhs->token == token_identifier) {
			if (cap_obj_mask) {
				for (int t = cap_obj_head[cap_var_mix(lhs) & (uint32_t)cap_obj_mask]; t >= 0; t = cap_obj_next[t]) {
					if (!objs[t].stopped && cap_same_var(lhs, objs[t].var)) objs[t].stopped = 1;
				}
			} else {
				for (size_t t = 0; t < cap; t++) {
					if (!objs[t].stopped && cap_same_var(lhs, objs[t].var)) objs[t].stopped = 1;
				}
			}
			if (cap_arr_mask) {
				for (int t = cap_arr_head[cap_var_mix(lhs) & (uint32_t)cap_arr_mask]; t >= 0; t = cap_arr_next[t]) {
					if (!arr_found[t] && !arr_stopped[t] && cap_same_var(lhs, arr_vars[t])) arr_stopped[t] = 1;
				}
			} else {
				for (size_t t = 0; t < arr_n; t++) {
					if (!arr_found[t] && !arr_stopped[t] && cap_same_var(lhs, arr_vars[t])) arr_stopped[t] = 1;
				}
			}
		}
		if (arr_write_op(n->props) && lhs && lhs->token == token_expression
				&& (lhs->props == token_membership || lhs->props == token_assignment_membership)
				&& lhs->child_kind == CHILD_NODES && lhs->child.nodes && lhs->child.nodes->length) {
			Node *base = bind_unwrap(lhs->child.nodes->items[0]);
			if (base && cap_arr_mask) {
				for (int t = cap_arr_head[cap_var_mix(base) & (uint32_t)cap_arr_mask]; t >= 0; t = cap_arr_next[t]) {
					if (!arr_found[t] && !arr_stopped[t] && cap_same_var(base, arr_vars[t])) arr_found[t] = 1;
				}
			} else {
				for (size_t t = 0; t < arr_n; t++) {
					if (!arr_found[t] && !arr_stopped[t] && cap_same_var(base, arr_vars[t])) arr_found[t] = 1;
				}
			}
		}
		if ((n->props == token_initialize || n->props == token_assignment || n->props == token_assignment_optional)
				&& lhs && lhs->token == token_expression && lhs->child_kind == CHILD_NODES && lhs->child.nodes && lhs->child.nodes->length == 2
				&& (lhs->props == token_assignment_properties || lhs->props == token_assignment_properties_optional || lhs->props == token_assignment_membership)) {
			Node *base = lhs->child.nodes->items[0];
			Node *k = lhs->child.nodes->items[1];
			Text *key = NULL;
			if (lhs->props == token_assignment_membership) key = cap_literal_key(k);
			else if (k && k->token == token_identifier && k->child_kind == CHILD_STR) key = k->child.str;
			if (base && cap_obj_mask) {
				for (int t = cap_obj_head[cap_var_mix(base) & (uint32_t)cap_obj_mask]; t >= 0; t = cap_obj_next[t]) {
					if (objs[t].stopped || objs[t].count >= CAP_KEYS || !objs[t].var) continue;
					int match = objs[t].var == objs[t].obj ? base && base->self && base->target == objs[t].obj : cap_same_var(base, objs[t].var);
					if (match && !cap_existing(objs[t].obj, key)) cap_add(&objs[t], key);
				}
				/* Only self writes can refer directly to an object rather than its variable. */
				if (base && base->self) {
					for (size_t t = 0; t < cap; t++) {
						if (objs[t].var != objs[t].obj || objs[t].stopped || objs[t].count >= CAP_KEYS) continue;
						if (base->target == objs[t].obj && !cap_existing(objs[t].obj, key)) cap_add(&objs[t], key);
					}
				}
			} else {
				for (size_t t = 0; t < cap; t++) {
					if (objs[t].stopped || objs[t].count >= CAP_KEYS || !objs[t].var) continue;
					int match = objs[t].var == objs[t].obj ? base && base->self && base->target == objs[t].obj : cap_same_var(base, objs[t].var);
					if (match && !cap_existing(objs[t].obj, key)) cap_add(&objs[t], key);
				}
			}
		}
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++)
			cap_apply(n->child.nodes->items[i], objs, cap, arr_vars, arr_found, arr_stopped, arr_n);
	}
}

/* One forward pass sizes object capacity and empty-array preallocation for the whole block. */
static void block_cap_analyze (NodeList *entries) {
	size_t cap = 0, obj_cap = 0, arr_n = 0, arr_cap = 0, hashed_cap = 0, hashed_arr = 0;
	CapScan *objs = NULL;
	Node **arr_vars = NULL;
	Node **arr_nodes = NULL;
	int *arr_found = NULL, *arr_stopped = NULL;
	for (size_t i = 0; i < entries->length; i++) {
		if (cap || arr_n) {
			if (cap + arr_n >= 8 && (cap != hashed_cap || arr_n != hashed_arr)) {
				cap_hash_extend(objs, cap, hashed_cap, arr_vars, arr_n, hashed_arr);
				hashed_cap = cap;
				hashed_arr = arr_n;
			}
			cap_apply(entries->items[i], objs, cap, arr_vars, arr_found, arr_stopped, arr_n);
		}
		Node *e = entries->items[i];
		if (!cap_is_op(e) || (e->props != token_initialize && e->props != token_assignment)) continue;
		Node *var = e->child.nodes->items[0], *rhs = e->child.nodes->items[1];
		Node *held = bind_unwrap(rhs);
		if (var && var->token == token_identifier && held && ((held->token == token_subroutine && held->types == token_subroutine)
				|| (held->token == token_literal && held->value == token_regex))) {
			if (cap == obj_cap) {
				obj_cap = obj_cap ? obj_cap * 2 : 4;
				objs = realloc(objs, obj_cap * sizeof(CapScan));
				if (!objs) ally_fatal("ally: out of memory");
			}
			objs[cap++] = (CapScan){.var = var, .obj = held};
		}
		Node *avar = bind_unwrap(var), *arr = bind_unwrap(rhs);
		if (avar && avar->token == token_identifier && arr && arr->token == token_membership && !(arr->child.nodes && arr->child.nodes->length)) {
			if (arr_n == arr_cap) {
				arr_cap = arr_cap ? arr_cap * 2 : 4;
				arr_vars = realloc(arr_vars, arr_cap * sizeof(Node *));
				arr_nodes = realloc(arr_nodes, arr_cap * sizeof(Node *));
				arr_found = realloc(arr_found, arr_cap * sizeof(int));
				arr_stopped = realloc(arr_stopped, arr_cap * sizeof(int));
				if (!arr_vars || !arr_nodes || !arr_found || !arr_stopped) ally_fatal("ally: out of memory");
			}
			arr_vars[arr_n] = avar;
			arr_nodes[arr_n] = arr;
			arr_found[arr_n] = 0;
			arr_stopped[arr_n] = 0;
			arr_n++;
		}
	}
	for (size_t t = 0; t < cap; t++) objs[t].obj->extra_cap = objs[t].count;
	for (size_t t = 0; t < arr_n; t++) if (arr_found[t]) arr_nodes[t]->extra_cap = ARR_EMPTY_CAP;
	free(objs);
	free(arr_vars);
	free(arr_nodes);
	free(arr_found);
	free(arr_stopped);
	cap_hash_clear();
}

/* Emit an empty array, with a separate slot block when extra_cap was proven. */
static void put_empty_array (Buf *buf, Node *child) {
	if (child && child->extra_cap) {
		put(buf, ";p64 rsp;p64 rbp=arr_empty_new(");
		put_i64(buf, child->extra_cap);
		put(buf, ",&rsp);");
	} else put(buf, ";p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_ARR);p64 rsp=0;");
}

/* An array or object literal stored in a variable its block declares. */
typedef struct {
	Node *var;
	Node *block; /* the statement list holding the declaration */
	size_t at; /* the declaration's position in that list */
	int64_t length; /* what sizeof gives for the literal, or -1 when that is not known */
} DeadLit;

/* Whether a value is made of constants and names alone, so nothing can tell when it is never built. */
static int dead_literal (Node *n) {
	n = bind_unwrap(n);
	if (!n) return 0;
	if (n->token == token_identifier) return !n->self;
	if (n->token == token_literal) return n->value != token_function && n->value != token_regex;
	int object = n->token == token_subroutine && n->types == token_subroutine;
	if ((!object && n->token != token_membership) || n->child_kind != CHILD_NODES || !n->child.nodes) return 0;
	for (size_t i = 0; i < n->child.nodes->length; i++) {
		Node *e = n->child.nodes->items[i];
		if (object && !lit_entry_name(e)) return 0;
		if (!dead_literal(object ? e->child.nodes->items[1] : e)) return 0;
	}
	return 1;
}

/* What sizeof gives for such a literal, or -1 for an object that repeats a name. */
static int64_t dead_length (Node *lit) {
	NodeList *entries = lit->child.nodes;
	for (size_t i = 0; lit->token == token_subroutine && i < entries->length; i++) {
		for (size_t j = 0; j < i; j++) if (text_equal(lit_entry_name(entries->items[i]), lit_entry_name(entries->items[j]))) return -1;
	}
	return (int64_t)entries->length;
}

/* Whether a node is sizeof of this variable. Names match by hash, as the parser resolves them. */
static int dead_sizeof (Node *n, Node *var) {
	if (n->token != token_expression || n->value != token_operator || n->props != token_sizeof || n->child_kind != CHILD_NODES) return 0;
	Node *arg = bind_unwrap(nodes_get(n->child.nodes, 1));
	return arg && arg->token == token_identifier && arg->props == var->props;
}

/* One identifier occurrence collected for dead-literal checks. */
typedef struct {
	Node *node;
	int64_t props;
	int in_fn;
	int sizeof_in_fn;
	size_t sizeof_stmt; /* statement of the block whose sizeof can hide this use, or SIZE_MAX */
	size_t stmt;
} DeadRef;

static DeadRef *dead_refs;
static size_t dead_ref_n, dead_ref_cap;
static int *dead_ref_tab, dead_ref_tab_cap;
static int *dead_ref_next;
static unsigned char *dead_gone;

/* Hash identifier uses by name so a dead-literal check does not scan every ref. */
static void dead_ref_rehash (void) {
	int need = (int)dead_ref_n + 1;
	int next = 16;
	while (next < need * 2) next *= 2;
	free(dead_ref_tab);
	dead_ref_tab = malloc((size_t)next * sizeof(int));
	dead_ref_next = realloc(dead_ref_next, (dead_ref_n > 64 ? dead_ref_n : 64) * sizeof(int));
	if (!dead_ref_tab || !dead_ref_next) ally_fatal("ally: out of memory");
	dead_ref_tab_cap = next;
	for (int i = 0; i < next; i++) dead_ref_tab[i] = -1;
	for (size_t i = 0; i < dead_ref_n; i++) {
		uint32_t slot = (uint32_t)dead_refs[i].props * 16777619u & (uint32_t)(next - 1);
		dead_ref_next[i] = dead_ref_tab[slot];
		dead_ref_tab[slot] = (int)i;
	}
}

static void dead_ref_add (DeadRef ref) {
	if (dead_ref_n == dead_ref_cap) {
		size_t next = dead_ref_cap ? dead_ref_cap * 2 : 64;
		DeadRef *grown = realloc(dead_refs, next * sizeof(DeadRef));
		if (!grown) ally_fatal("ally: out of memory");
		dead_refs = grown;
		dead_ref_cap = next;
	}
	dead_refs[dead_ref_n++] = ref;
}

/* Collect identifier uses once, recording the block statement and whether a later sizeof can hide them.
   Nested functions are uses even through sizeof; the function whose block is being scanned is not nested. */
static void dead_gather (Node *n, Node *frame, Node *block, size_t stmt, int in_fn, size_t sizeof_stmt, int sizeof_in_fn) {
	if (!n) return;
	if (n->token == token_identifier) {
		dead_ref_add((DeadRef){n, n->props, in_fn, sizeof_in_fn, sizeof_stmt, stmt});
		return;
	}
	if (n->token == token_literal && n->value == token_function && n != frame) in_fn = 1;
	if (n->token == token_expression && n->value == token_operator && n->props == token_sizeof && n->child_kind == CHILD_NODES && n->child.nodes) {
		Node *arg = bind_unwrap(nodes_get(n->child.nodes, 1));
		if (arg && arg->token == token_identifier) {
			dead_ref_add((DeadRef){arg, arg->props, in_fn, in_fn, stmt, stmt});
			for (size_t i = 0; i < n->child.nodes->length; i++) {
				if (i == 1) continue;
				dead_gather(n->child.nodes->items[i], frame, block, stmt, in_fn, sizeof_stmt, sizeof_in_fn);
			}
			dead_gather(n->superclass, frame, block, stmt, 0, sizeof_stmt, sizeof_in_fn);
			return;
		}
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		int keyed = n->token == token_expression && n->value == token_operator && (token_property(n->props) || token_property(-n->props));
		for (size_t i = 0; i < n->child.nodes->length; i++) {
			if (keyed && i == 1) continue;
			dead_gather(n->child.nodes->items[i], frame, block, n == block ? i : stmt, in_fn, sizeof_stmt, sizeof_in_fn);
		}
	}
	dead_gather(n->superclass, frame, block, stmt, 0, sizeof_stmt, sizeof_in_fn);
}

/* Whether anything but a sizeof after the declaration can see the variable. */
static int dead_used (DeadLit *d) {
	if (!dead_ref_tab || !dead_ref_tab_cap) return 0;
	uint32_t slot = (uint32_t)d->var->props * 16777619u & (uint32_t)(dead_ref_tab_cap - 1);
	for (int i = dead_ref_tab[slot]; i >= 0; i = dead_ref_next[i]) {
		DeadRef *r = &dead_refs[i];
		if (r->node == d->var || r->props != d->var->props) continue;
		if (dead_gone && r->stmt != SIZE_MAX && dead_gone[r->stmt]) continue;
		if (d->length >= 0 && r->sizeof_stmt != SIZE_MAX && !r->sizeof_in_fn && r->sizeof_stmt > d->at) continue;
		return 1;
	}
	return 0;
}

/* Replace each sizeof of the variable with the number it always gives. */
static void dead_fold (Node *n, DeadLit *d) {
	if (!n || n->child_kind != CHILD_NODES || !n->child.nodes) return;
	if (!dead_sizeof(n, d->var)) {
		for (size_t i = 0; i < n->child.nodes->length; i++) dead_fold(n->child.nodes->items[i], d);
		return;
	}
	n->token = token_literal;
	n->value = n->types = token_number;
	n->props = 0;
	n->child_kind = CHILD_NUM;
	n->child.num = (double)d->length;
	n->literal_exact = n->literal_integer = 1;
	n->literal_coef = n->literal_int = d->length;
}

/* Whether a statement can leave the value of the one before it as the result: a jump without a value,
   an empty block, or a block that starts with either. */
static int dead_passes (Node *n) {
	if (!n || n->child_kind != CHILD_NODES || !n->child.nodes) return 0;
	int block = n->token == token_subroutine && n->types != token_subroutine;
	int jump = n->token == token_statement && (n->value == token_return || n->value == token_break || n->value == token_continue);
	if (!n->child.nodes->length) return block || jump;
	return block && dead_passes(n->child.nodes->items[0]);
}

/* Remove the declarations in a statement list whose literal nothing uses. The last statement stays, because
   its value can be the value of the block, the loop or the function. */
static void dead_block (Node *frame, Node *block) {
	NodeList *entries = block->child.nodes;
	dead_ref_n = 0;
	dead_gather(frame, frame, block, SIZE_MAX, 0, SIZE_MAX, 0);
	dead_ref_rehash();
	free(dead_gone);
	dead_gone = calloc(entries->length ? entries->length : 1, 1);
	if (!dead_gone) ally_fatal("ally: out of memory");
	int dropped = 0;
	for (size_t i = entries->length; i-- > 0; ) {
		Node *e = entries->items[i];
		size_t next = i + 1;
		while (next < entries->length && dead_gone[next]) next++;
		if (next == entries->length || dead_passes(entries->items[next])) continue;
		if (!cap_is_op(e) || (e->props != token_initialize && e->props != token_assignment)) continue;
		Node *var = e->child.nodes->items[0], *lit = bind_unwrap(e->child.nodes->items[1]);
		if (!var || var->token != token_identifier || var->types != TYPE_DECLARED || var->frame != frame) continue;
		/* an int or flt variable holds the literal converted to a number */
		if (var->declared == token_integer || var->declared == token_float) continue;
		if (!lit || (lit->token != token_membership && lit->token != token_subroutine) || !dead_literal(lit)) continue;
		DeadLit d = {var, block, i, dead_length(lit)};
		if (dead_used(&d)) continue;
		for (size_t j = i + 1; j < entries->length; j++) if (!dead_gone[j]) dead_fold(entries->items[j], &d);
		dead_gone[i] = 1;
		dropped = 1;
	}
	if (dropped) {
		size_t kept = 0;
		for (size_t i = 0; i < entries->length; i++) if (!dead_gone[i]) entries->items[kept++] = entries->items[i];
		entries->length = kept;
	}
	free(dead_gone);
	dead_gone = NULL;
}

/* Summarize syntax bottom up while removing unused literals. A removed literal
   can leave a flag set, which only costs an unnecessary analysis. */
static unsigned dead_analyze (Node *n) {
	if (!n) return 0;
	unsigned flags = 0;
	if (n->token == token_statement) {
		if (n->value == token_label) flags |= HAS_LABEL;
		if (n->value == token_try) flags |= HAS_TRY;
		if (n->value == token_break || n->value == token_continue) flags |= HAS_LOOP_EXIT;
		if (n->value == token_return) flags |= HAS_RETURN;
	} else if (n->token == token_literal) {
		if (n->value == token_function) flags |= HAS_FUNCTION;
		if (n->value == token_regex) flags |= HAS_REGEX;
	} else if (n->token == token_subroutine && n->types == token_subroutine) {
		flags |= HAS_OBJECT;
	} else if (n->token == token_membership) {
		flags |= HAS_ARRAY;
	} else if (n->token == token_method) {
		flags |= HAS_METHOD;
	} else if (n->token == token_expression && n->value == token_operator) {
		if (n->props == token_assignment_addition) flags |= HAS_ADD_ASSIGN;
		if (n->props == token_expression) flags |= HAS_CALL;
	}
	if (n->props == token_await || n->value == token_await || n->token == token_await) flags |= HAS_AWAIT;
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) flags |= dead_analyze(n->child.nodes->items[i]);
	}
	/* Main's return check excludes imported modules and nested functions.
	   Await and literal analyses also inspect superclass expressions. */
	if (n->module) flags |= dead_analyze(n->module) & ~HAS_RETURN;
	if (n->superclass) flags |= dead_analyze(n->superclass) & ~HAS_RETURN;
	if (n->token == token_literal && n->value == token_function) flags &= ~HAS_RETURN;
	n->subtree_flags = flags;
	if (!(flags & (HAS_ARRAY | HAS_OBJECT))) return flags;
	/* the variables of a def body are fields of its instance, so those blocks are left alone */
	if (n->types == token_subroutine || n->child_kind != CHILD_NODES || !n->child.nodes) return flags;
	if (n->token == token_subroutine) dead_block(n, n);
	else if (n->token == token_literal && n->value == token_function) {
		Node *body = nodes_get(n->child.nodes, 1);
		if (body && body->types != token_subroutine && body->child_kind == CHILD_NODES && body->child.nodes) dead_block(n, body);
	}
	return flags;
}

/* Compile each child, taking a fast suffix when the block is a loop body. */
static Text *compile_children_iterator (int64_t value, Node *child, int64_t stack) {
	Buf buf = buf_new();
	put(&buf, "{");
	NodeList *entries = nodes_req(child);
	int in_loop = child == loop_body;
	size_t fast = in_loop && value != token_parameters && value != token_membership && child->types != token_subroutine
		? fast_suffix(entries, child) : entries->length;
	int64_t exit = in_loop && child == vl_body ? vl_body_exit : -1;
	if (value != token_membership && value != token_parameters && (child->subtree_flags & (HAS_ARRAY | HAS_OBJECT | HAS_REGEX))) {
		block_cap_analyze(entries);
	}
	for (size_t i = 0; i < entries->length; i++) {
		Node *entry = entries->items[i];
		if (i == fast) {
			vl_exit = exit;
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_fast_block(value, entries, i, child, stack);emit_sink=emit_inner;}
			vl_exit = -1;
			break;
		}
		int partial = child == cp_partial_program;
		if (partial && i == cp_partial_start) put(&buf, "{if(!cf_try()){");
		int saved_tail = tail_here;
		int last = i + 1 == entries->length;
		/* the body of the function being compiled, and the last statement of a tail block, stay in tail position */
		if (tail_fn && child == tail_fn && tail_fn->child.nodes && i + 1 == tail_fn->child.nodes->length
				&& inline_label < 0 && !state_try_depth) {
			if (tail_label >= 0) {
				put(&buf, "_ts");
				put_i64(&buf, tail_label);
				put(&buf, ":;");
			}
			tail_here = 1;
		} else if (saved_tail && last) tail_here = 1;
		else tail_here = 0;
		if (value == token_subroutine) {
			size_t span = cf_region(&buf, entries, i, child, value, stack, in_loop);
			if (span) {
				i += span - 1;
				if (partial && i == cp_partial_end) put(&buf, "}}");
				tail_here = saved_tail;
				continue;
			}
		}
		if (in_loop || i + 1 < entries->length) discard(entry);
		if (exit >= 0 && !vl_prefix(entry)) exit = -1;
		vl_exit = exit;
		if (!(vl_pin_direct && exit >= 0 && vl_prefix(entry))) {
			put(&buf, "{");
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_children_dispatch(value, entry, child, stack, (int64_t)i);emit_sink=emit_inner;}
			put(&buf, "}");
		}
		vl_exit = -1;
		tail_here = saved_tail;
		if (partial && i == cp_partial_end) put(&buf, "}}");
	}
	put(&buf, "}");
	return finish(&buf);
}

/* Compile one child as a parameter, array element, object entry, or ordinary node. */
static Text *compile_children_dispatch (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	Buf *emit_saved = emit_sink;
	emit_sink = NULL;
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
			if (frame == direct_params && (child->declared == token_float || child->declared == token_integer)) {
				put(&buf, "if(_raw){");
				{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_identifier_prologue(0, child, frame, stack, child->index);emit_sink=emit_inner;}
				put(&buf, "*pax=agv[");
				put_i64(&buf, index);
				put(&buf, "];}else{");
				{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, child, frame, stack, index);emit_sink=emit_inner;}
				put(&buf, "}");
				return emit_leave(emit_saved, finish(&buf));
			}
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, child, frame, stack, index);emit_sink=emit_inner;}
			return emit_leave(emit_saved, finish(&buf));
		}
		case token_membership: {
			Buf buf = buf_new();
			if (frame == direct_args && index < 8 && direct_kind[index]) {
				Node *outer_args = direct_args;
				direct_args = NULL;
				put(&buf, "{rsp[");
				put_i64(&buf, index);
				put(&buf, "]=");
				put_text(&buf, direct_arg(value, child, direct_kind[index], frame, stack, index));
				put(&buf, ";}");
				direct_args = outer_args;
				direct_hits++;
				return emit_leave(emit_saved, finish(&buf));
			}
			put(&buf, "{");
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, child, frame, stack, index);emit_sink=emit_inner;}
			put(&buf, "}");
			if (!(node_req(child)->value == token_operator && child->props == token_iterable)) {
				put(&buf, "rsp[");
				put_i64(&buf, index);
				if (frame->props == token_iterable) put(&buf, "+rsi");
				put(&buf, "]=rax;");
			}
			return emit_leave(emit_saved, finish(&buf));
		}
		case token_subroutine:
			if (frame->types == token_subroutine && node_req(child)->token == token_membership) {
				child->types = token_membership;
				Buf buf = buf_new();
				Node *pair = node_req(child);
				Node *outer = dict_pair_node;
				dict_pair_node = pair;
				Text *code = compile_dispatch(value, child, frame, stack, index);
				int on_stack = dict_pair_node == NULL;
				dict_pair_node = outer;
				if (on_stack) {
					int64_t id = ++flt_tmp;
					put(&buf, "{i64 _dr");
					put_i64(&buf, id);
					put(&buf, ";{p64 _dp");
					put_i64(&buf, id);
					put(&buf, "=rbp;");
					put_text(&buf, code);
					put(&buf, "_dr");
					put_i64(&buf, id);
					put(&buf, "=any_to_dic(_dp");
					put_i64(&buf, id);
					put(&buf, ",rax);}rdi=_dr");
					put_i64(&buf, id);
					put(&buf, ";}");
				} else {
					put(&buf, "{");
					put_text(&buf, code);
					put(&buf, "}rdi=any_to_dic(rbp,rax);");
				}
				return emit_leave(emit_saved, finish(&buf));
			}
			return emit_leave(emit_saved, compile_dispatch(value, child, frame, stack, index));
		default:
			return emit_leave(emit_saved, compile_dispatch(value, child, frame, stack, index));
	}
}

/* Whether something inside a scope may keep a pointer to its frame after the scope ends: functions and
   object literals capture the frame they are created in, `self` makes a frame a value, and imports,
   yield and await run code that may do either. A frame nothing can keep lives on the C stack. */
static int frame_escapes (Node *node);
/* Whether a stack frame can be a named array indexed by constants. */
static int frame_direct (Node *child);

/* cleared to ask whether a frame escapes other than through object literals */
static int objects_escape = 1;

/* Whether any child may keep a pointer to this frame. */
static int frame_escapes_inside (Node *node) {
	if (node->child_kind == CHILD_NODES && node->child.nodes) {
		for (size_t i = 0; i < node->child.nodes->length; i++) {
			if (frame_escapes(node->child.nodes->items[i])) return 1;
		}
	}
	return 0;
}

/* A call suspends only when an await operand may be a promise. Await of a value
   that cannot be a promise returns that value, and the function returns normally. */
static int suspends_in (Node *node, int skip_functions) {
	if (!node) return 0;
	if (skip_functions && node->token == token_literal && node->value == token_function) return 0;
	if (node->token == token_expression && node->props == token_await) {
		Node *operand = node->child_kind == CHILD_NODES && node->child.nodes && node->child.nodes->length > 1
			? node->child.nodes->items[1] : NULL;
		if (!never_promise(operand)) return 1;
	}
	if (node->child_kind == CHILD_NODES && node->child.nodes) {
		for (size_t i = 0; i < node->child.nodes->length; i++) {
			if (suspends_in(node->child.nodes->items[i], 1)) return 1;
		}
	}
	return 0;
}

/* Whether the tree yields. Nested functions are skipped when asked. */
static int yields_in (Node *node, int skip_functions) {
	if (!node) return 0;
	if (skip_functions && node->token == token_literal && node->value == token_function) return 0;
	if (node->token == token_yield || node->value == token_yield || node->props == token_yield) return 1;
	if (node->child_kind == CHILD_NODES && node->child.nodes) {
		for (size_t i = 0; i < node->child.nodes->length; i++) {
			if (yields_in(node->child.nodes->items[i], 1)) return 1;
		}
	}
	return 0;
}

/* Whether this function yields. */
static int node_yields (Node *node) {
	return yields_in(node, 0);
}

/* Whether something in the tree may keep a pointer to an enclosing frame. */
static int frame_escapes (Node *node) {
	if (!node) return 0;
	if (node->self) return 1;
	if (node->token == token_literal && node->value == token_function) return 1;
	if (objects_escape && node->token == token_subroutine && node->types && node->types != token_enviroment) return 1;
	if (node->value == token_import || node->value == token_yield) return 1;
	if (node->token == token_import || node->token == token_yield) return 1;
	if (node->token == token_expression && node->props == token_await) {
		Node *operand = node->child_kind == CHILD_NODES && node->child.nodes && node->child.nodes->length > 1
			? node->child.nodes->items[1] : NULL;
		if (!never_promise(operand)) return 1;
	}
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

/* Whether a property read or property assignment appears in the tree. */
static int frame_has_property (Node *node) {
	if (!node) return 0;
	if (node->token == token_properties || node->value == token_properties || node->props == token_properties) return 1;
	if (node->token == token_assignment_properties || node->value == token_assignment_properties || node->props == token_assignment_properties) return 1;
	if (node->child_kind == CHILD_NODES && node->child.nodes) {
		for (size_t i = 0; i < node->child.nodes->length; i++) {
			if (frame_has_property(node->child.nodes->items[i])) return 1;
		}
	}
	return 0;
}

/* Whether token appears anywhere in the tree. */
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

/* Whether a stack frame can be a named array indexed by constants. */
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

/* Allocate a frame on the C stack or the heap and point rbp and art at it. */
static Text *compile_children_allocate (int64_t value, Node *child, int64_t index, int on_stack) {
	switch (value) {
		case token_enviroment:
		case token_subroutine: {
			Buf buf = buf_new();
			put(&buf, "i64 rsi=0;i64 rdi=");
			put_i64(&buf, index);
			int64_t cap = index;
			if (value == token_subroutine) {
				cap += child->extra_cap;
				if (child->child_kind == CHILD_NODES && child->child.nodes) {
					for (size_t i = 0; i < child->child.nodes->length; i++) {
						Node *entry = child->child.nodes->items[i];
						if (entry && entry->token == token_membership) cap++;
					}
				}
				if (child->token == token_literal && child->value == token_function) {
					CapScan c = {0};
					c.var = child;
					c.obj = child;
					/* constructors that write properties through self */
					cap_scan(&c, child);
					cap += c.count;
				}
			}
			if (on_stack && value == token_subroutine) {
				/* a constructor frame that nothing keeps stays on the C stack; a call that returns
				   the instance copies it to the heap in the epilogue (frame_to_heap) */
				int64_t keys = cap < 2 ? 2 : cap;
				int64_t slots = keys * 2;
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
					child->frame_keys = keys;
					put(&buf, "p64 rsp=rbp+6;");
					return finish(&buf);
				}
				put(&buf, "rbp[4]=");
				put_i64(&buf, slots * 8);
				put(&buf, ";p64 rsp=rbp+6;mem_to_set(rbp,rsp);len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;");
				return finish(&buf);
			}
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
				/* a literal of only spreads still sets its own rsp, which must not be an enclosing call's */
				if (value == token_subroutine && cap) {
					put(&buf, ";p64 rsp;p64 rbp=sub_cap_new(rdi,");
					put_i64(&buf, cap);
					put(&buf, ",&rsp);");
				} else {
					if (index) put(&buf, ";p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);");
					else put_empty_array(&buf, child);
				}
			}
			put(&buf, "len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;");
			return finish(&buf);
		}
		case token_membership: {
			Buf buf = buf_new();
			put(&buf, "i64 rsi=0;i64 rdi=");
			put_i64(&buf, index);
			if (child == dict_pair_node && index > 0 && child->props != token_iterable) {
				dict_pair_node = NULL;
				put(&buf, ";i64 _dpo[4]={0};i64 _dpm[");
				put_i64(&buf, index);
				put(&buf, "]={0};p64 rbp=_dpo;p64 rsp=_dpm;mem_to_set(rbp,rsp);");
			} else {
				if (index) put(&buf, ";p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);");
				else put_empty_array(&buf, child);
			}
			put(&buf, "len_to_set(rbp,rdi);");
			return finish(&buf);
		}
		default:
			return emit_done(text_ascii(""));
	}
}

/* Point rsp at an existing membership argument area instead of allocating one. */
static Text *compile_children_relocate (int64_t value, int64_t stack, int64_t index) {
	if (value != token_membership) return emit_done(text_ascii(""));
	Buf buf = buf_new();
	put(&buf, "i64 rsi=0;i64 rdi=");
	put_i64(&buf, index);
	put(&buf, ";p64 rbp=0;p64 rsp=arv+");
	put_i64(&buf, stack);
	put(&buf, ";");
	return finish(&buf);
}

/* ------------------------------------------------------------------ destructure */

/* Compile an assignment or loop binding, including a destructuring pattern. */
static Text *compile_destruct (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	switch (value) {
		case token_for_in:
		case token_for_of:
		case token_initialize:
		case token_assignment: {
			Buf buf = buf_new();
			put(&buf, "{");
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, node_at(child, 1), frame, stack, index);emit_sink=emit_inner;}
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, node_at(child, 0), frame, stack, index);emit_sink=emit_inner;}
			put(&buf, "}");
			return finish(&buf);
		}
		case token_assignment_optional:
			ally_fail_at(child ? child->line : 1, child ? child->column : 1);
			return emit_done(text_ascii(""));
		case token_subroutine:
		case token_membership:
			return compile_destruct_iterator(value, child, stack);
		default:
			return emit_done(text_ascii(""));
	}
}

/* Bind each name of a destructuring pattern from the object in rax. */
static Text *compile_destruct_iterator (int64_t value, Node *child, int64_t stack) {
	Buf buf = buf_new();
	put(&buf, "{p64 dsv=any_to_obj(rax,1);i64 dsc=len_to_get(dsv,i64);i64 rbx=rax;p64 pbx=dsv;");
	NodeList *entries = nodes_req(child);
	for (size_t i = 0; i < entries->length; i++) {
		put(&buf, "{");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_destruct_dispatch(value, entries->items[i], child, stack, (int64_t)i);emit_sink=emit_inner;}
		put(&buf, "}");
	}
	put(&buf, "}");
	return finish(&buf);
}

/* A nested object or array pattern, or a rename / default inside one. */
static int compile_destruct_pattern (Node *child) {
	if (!child) return 0;
	if (child->token == token_identifier || child->token == token_membership || child->token == token_subroutine) return 1;
	if (child->token == token_expression && (child->value == token_membership || child->value == token_subroutine)) return 1;
	if (child->token == token_expression && (child->props == token_iterable || child->props == token_initialize
			|| child->props == token_assignment || child->props == token_assignment_optional)) return 1;
	return 0;
}

/* Store rax into a destructuring target: name, nested pattern, or default. */
static Text *compile_destruct_bind (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	node_req(child);
	if (child->token == token_identifier) {
		return compile_dispatch(value, child, frame, stack, index);
	}
	if (child->token == token_expression && (child->value == token_membership || child->value == token_subroutine)) {
		return compile_destruct_iterator(child->value, child, stack);
	}
	if (child->token == token_expression && (child->props == token_assignment_optional || child->props == token_assignment)) {
		Buf buf = buf_new();
		put(&buf, "if(rax==null){");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(0, node_at(child, 1), frame, stack, index);emit_sink=emit_inner;}
		put(&buf, "}");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_destruct_bind(value, node_at(child, 0), frame, stack, index);emit_sink=emit_inner;}
		return finish(&buf);
	}
	if (child->token == token_expression && child->props == token_initialize && compile_destruct_pattern(node_at(child, 1))) {
		return compile_destruct_bind(value, node_at(child, 1), frame, stack, index);
	}
	return compile_dispatch(value, child, frame, stack, index);
}

/* Load the current object key or array index into rax. */
static Text *compile_destruct_slot (int64_t value, Node *key, Node *frame, int64_t stack, int64_t index) {
	Buf buf = buf_new();
	if (value == token_subroutine) {
		int computed = 0;
		if (key && (key->token == token_membership || key->value == token_membership) && key->child_kind == CHILD_NODES && key->child.nodes && key->child.nodes->length == 1) {
			key = key->child.nodes->items[0];
			computed = 1;
		}
		if (!computed && key && key->token == token_identifier && key->child_kind == CHILD_STR) {
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_key(key->child.str);emit_sink=emit_inner;}
		} else {
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(0, key, frame, stack, index);emit_sink=emit_inner;}
		}
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_operator_dispatch(token_subroutine, key, frame, stack, index);emit_sink=emit_inner;}
	} else {
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_literal_number(0, (double)index);emit_sink=emit_inner;}
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_operator_dispatch(token_membership, key, frame, stack, index);emit_sink=emit_inner;}
	}
	return finish(&buf);
}

/* Bind one destructuring entry, including a rest name. */
static Text *compile_destruct_dispatch (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	node_req(child);
	int64_t kind = (child->token == token_expression && child->value == token_operator) ? child->value : child->token;
	switch (kind) {
		case token_identifier:
			if (value == token_subroutine) {
				Buf buf = buf_new();
				{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_operator_epilogue(value, child, frame, stack, index);emit_sink=emit_inner;}
				{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, child, frame, stack, index);emit_sink=emit_inner;}
				return finish(&buf);
			}
			if (value == token_membership) {
				Buf buf = buf_new();
				{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_literal_number(0, (double)index);emit_sink=emit_inner;}
				{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_operator_dispatch(value, child, frame, stack, index);emit_sink=emit_inner;}
				{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, child, frame, stack, index);emit_sink=emit_inner;}
				return finish(&buf);
			}
			return emit_done(text_ascii("undefined"));
		case token_expression:
			if (child->value == token_membership || child->value == token_subroutine) {
				Buf buf = buf_new();
				{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_destruct_slot(value, child, frame, stack, index);emit_sink=emit_inner;}
				{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_destruct_iterator(child->value, child, stack);emit_sink=emit_inner;}
				return finish(&buf);
			}
			return compile_dispatch(value, child, frame, stack, index);
		case token_operator:
			if (child->props == token_iterable) {
				if (index != (int64_t)nodes_req(frame)->length - 1) {
					ally_error_at("ally: rest must be last", child->line, child->column);
				}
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
					{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, node_at(child, 1), frame, stack, index);emit_sink=emit_inner;}
					put(&buf, "{i64 kys[");
					put_i64(&buf, (int64_t)keys->length + 1);
					put(&buf, "];");
					for (size_t i = 0; i < keys->length; i++) {
						{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_key(keys->items[i]);emit_sink=emit_inner;}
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
					{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, node_at(child, 1), frame, stack, index);emit_sink=emit_inner;}
					put(&buf, "rbx=any_to_pat(");
					put_i64(&buf, index);
					put(&buf, ",dsc,mem_to_get(dsv,p64));rax=*pax=rbx;");
					return finish(&buf);
				}
			} else if (child->props == token_initialize && compile_destruct_pattern(node_at(child, 1))) {
				Buf buf = buf_new();
				{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_destruct_slot(value, node_at(child, 0), frame, stack, index);emit_sink=emit_inner;}
				{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_destruct_bind(value, node_at(child, 1), frame, stack, index);emit_sink=emit_inner;}
				return finish(&buf);
			} else {
				NodeList *entries = nodes_req(child);
				for (size_t i = 0; i < entries->length; i++) {
					Node *entry = entries->items[i];
					if (entry && entry->token == token_identifier) {
						Buf buf = buf_new();
						{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_destruct_dispatch(value, entry, frame, stack, index);emit_sink=emit_inner;}
						{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, child, frame, stack, index);emit_sink=emit_inner;}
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

/* Operator expressions compile through compile_operator and the fast-path sections above. */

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
	{token_string, "search", "typ_str_search"},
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
	{token_nil, "toString", "typ_nil_toString"},
	{token_object, "toString", "typ_obj_toString"},
	{token_variable, "toString", "typ_var_toString"},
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
	{token_decimal, "toString", "typ_dec_toString"},
	{token_integer, "toString", "typ_int_toString"},
	{token_decimal, "toFixed", "typ_num_toFixed"},
	{token_decimal, "toPrecision", "typ_num_toPrecision"},
	{token_decimal, "toExponential", "typ_num_toExponential"},
	{token_decimal, "toLocaleString", "typ_num_toLocaleString"},
	{token_decimal, "toScientific", "typ_num_toScientific"},
	{token_decimal, "toEngineering", "typ_num_toEngineering"},
	{token_decimal, "format", "typ_num_format"},
	{token_decimal, "fromString", "typ_num_fromString"},
	{token_float, "toFixed", "typ_num_toFixed"},
	{token_float, "toString", "typ_flt_toString"},
	{token_float, "isNaN", "typ_num_isNaN"},
	{token_float, "isFinite", "typ_num_isFinite"},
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

/* The runtime function for a type method, or NULL when there is none. */
const char *type_method (int64_t type, Text *name) {
	for (size_t i = 0; i < sizeof type_methods / sizeof type_methods[0]; i++) {
		if (type_methods[i].type == type && text_eq(name, type_methods[i].name)) return type_methods[i].function;
	}
	return NULL;
}

/* The runtime function for a type property, or NULL when there is none. */
const char *type_property (int64_t type, Text *name) {
	for (size_t i = 0; i < sizeof type_properties / sizeof type_properties[0]; i++) {
		if (type_properties[i].type == type && text_eq(name, type_properties[i].name)) return type_properties[i].function;
	}
	return NULL;
}

/* A short name for a declared type. */
const char *type_name (int64_t type) {
	switch (type) {
		case token_decimal: return "dec";
		case token_float: return "flt";
		case token_integer: return "int";
		case token_nil: return "nil";
		case token_string: return "str";
		case token_rex: return "rex";
		case token_object: return "obj";
		case token_definite: return "def";
		case token_function: return "fun";
		case token_variable: return "var";
		default: return "type";
	}
}

/* unwrap a one-child expression wrapper, such as parentheses, down to the inner node */
static Node *method_arg_node (Node *args, size_t index) {
	if (!args || args->child_kind != CHILD_NODES || !args->child.nodes || index >= args->child.nodes->length) return NULL;
	Node *n = args->child.nodes->items[index];
	while (n && n->token == token_expression && n->value != token_operator && n->child_kind == CHILD_NODES
			&& n->child.nodes && n->child.nodes->length == 1) n = n->child.nodes->items[0];
	return n;
}

/* Whether a node is a regex literal or a name declared obj, which can hold a regex. */
static int node_is_regex_needle (Node *n) {
	if (!n) return 0;
	if (n->token == token_literal && n->value == token_regex) return 1;
	if (n->token == token_identifier && n->declared == token_object) return 1;
	return 0;
}

/* Whether text contains a `$<...>` named replacement. */
static int text_has_named_replacement (Text *text) {
	if (!text) return 0;
	for (size_t i = 0; i + 1 < text->length; i++) {
		if (text->units[i] != '$') continue;
		if (text->units[i + 1] == '$') {
			i++;
			continue;
		}
		if (text->units[i + 1] != '<') continue;
		for (size_t j = i + 2; j < text->length; j++) {
			if (text->units[j] == '>') return 1;
		}
	}
	return 0;
}

/* a `$<...>` sequence in a string-literal regex replacement is a compile error in this slice */
static void check_named_replacement (Node *method, Node *args) {
	if (!method || method->props != token_string || !method->child.str) return;
	if (!text_eq(method->child.str, "replace") && !text_eq(method->child.str, "replaceAll")) return;
	Node *needle = method_arg_node(args, 1);
	Node *replacement = method_arg_node(args, 2);
	if (!node_is_regex_needle(needle) || !replacement) return;
	if (replacement->token != token_literal || replacement->value != token_string || replacement->child_kind != CHILD_STRS) return;
	if (!text_has_named_replacement(texts_join(strs_req(replacement)))) return;
	ally_error_at("ally: named replacements are not supported", replacement->line, replacement->column);
}

/* str.name(args) calls the runtime function directly: no lookup of the callee at runtime */
static Text *compile_method (Node *method, Node *args, Node *frame, int64_t stack, int64_t index) {
	check_named_replacement(method, args);
	int64_t argc = (args && args->child_kind == CHILD_NODES && args->child.nodes) ? (int64_t)args->child.nodes->length : 0;
	if (method->props == token_variable && method->child.str && text_eq(method->child.str, "toString") && argc <= 1) {
		Buf fast = buf_new();
		put(&fast, "{");
		if (argc < 1) put(&fast, "rax=null;");
		else {
			{Buf *emit_inner=emit_sink;emit_sink=&fast;compile_dispatch(0, method_arg_node(args, 0), frame, stack, index);emit_sink=emit_inner;}
			put(&fast, "rax=any_to_str(rax);");
		}
		put(&fast, "}");
		return finish(&fast);
	}
	Buf buf = buf_new();
	put(&buf, "{{");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(token_expression, args, frame, stack, index);emit_sink=emit_inner;}
	put(&buf, "rax=");
	const char *function = type_method(method->props, method->child.str);
	if (!function) function = type_property(method->props, method->child.str);
	put(&buf, function);
	put(&buf, "(rdi,rsp);}}");
	return finish(&buf);
}

/* Whether a node is an identifier declared flt. */
static int is_flt_id (Node *n) {
	return n && n->token == token_identifier && n->declared == token_float;
}

/* The operand of math.sqrt, or NULL when the node is not that call. */
static Node *flt_sqrt_arg (Node *n) {
	if (!n || n->token != token_expression || n->value != token_operator || n->props != token_expression) return NULL;
	Node *callee = nodes_get(n->child.nodes, 0);
	Node *args = nodes_get(n->child.nodes, 1);
	if (!callee || !args || !args->child.nodes || args->child.nodes->length != 1) return NULL;
	if (callee->token != token_expression || callee->value != token_operator || callee->props != token_properties) return NULL;
	Node *obj = nodes_get(callee->child.nodes, 0);
	Node *prop = nodes_get(callee->child.nodes, 1);
	if (!obj || !prop || obj->token != token_identifier || prop->token != token_identifier) return NULL;
	if (!obj->constant || obj->props != TOKEN_H4('m','a','t','h') || prop->props != TOKEN_H4('s','q','r','t')) return NULL;
	return nodes_get(args->child.nodes, 0);
}

/* Whether a node is a number literal. */
static int flt_is_number (Node *n) {
	if (!n || (n->token != token_literal && n->token != token_operator)) return 0;
	int64_t kind = n->token == token_operator ? n->props : n->value;
	if (kind == token_identifier || kind == token_variable) kind = n->props;
	return kind == token_number;
}

/* an expression without side effects, so a fast path's generic fallback may evaluate it again */
static int flt_pure (Node *n) {
	if (!n) return 0;
	if (n->token == token_identifier) return 1;
	if (flt_is_number(n)) return 1;
	if (n->token != token_expression || n->child_kind != CHILD_NODES || !n->child.nodes) return 0;
	if (n->value != token_operator) return n->child.nodes->length == 1 && flt_pure(n->child.nodes->items[0]);
	Node *lhs = nodes_get(n->child.nodes, 0), *rhs = nodes_get(n->child.nodes, 1);
	switch (n->props) {
		case token_addition:
		case token_subtract:
		case token_multiply:
		case token_division:
		case token_membership:
			return flt_pure(lhs) && flt_pure(rhs);
		case token_properties:
			return flt_pure(lhs) && rhs && rhs->token == token_identifier;
		default: {
			Node *sq = flt_sqrt_arg(n);
			return sq && flt_pure(sq);
		}
	}
}

/* functions whose parameters are all flt and whose body is one return of arithmetic on them get a typed
   C twin, funN_f, taking and returning double; calls to the global they are bound to use it directly */

/* The index of a typed function node, or -1. */
static int typed_find_node (Node *n) {
	for (int i = 0; i < typed_count; i++) if (typed_node[i] == n) return i;
	return -1;
}

/* The latest typed function bound to a global slot, or -1. */
static int typed_find_slot (int64_t slot) {
	for (int i = typed_count - 1; i >= 0; i--) if (typed_slot[i] == slot) return i;
	return -1;
}

/* Whether an identifier is a flt parameter of this function. */
static int typed_param_ref (Node *n, Node *params) {
	if (!n || n->token != token_identifier || n->global || n->declared != token_float) return 0;
	for (size_t i = 0; i < params->child.nodes->length; i++) {
		Node *p = params->child.nodes->items[i];
		if (p->props == n->props && p->index == n->index) return 1;
	}
	return 0;
}

/* Whether an expression is arithmetic on flt parameters and number literals. */
static int typed_expr_ok (Node *n, Node *params) {
	if (!n) return 0;
	if (n->token == token_identifier) return typed_param_ref(n, params);
	if (flt_is_number(n)) return n->literal_exact != 2;
	if (n->token != token_expression || n->child_kind != CHILD_NODES || !n->child.nodes) return 0;
	if (n->value != token_operator) return n->child.nodes->length == 1 && typed_expr_ok(n->child.nodes->items[0], params);
	switch (n->props) {
		case token_addition:
		case token_subtract:
		case token_multiply:
		case token_division:
			return typed_expr_ok(nodes_get(n->child.nodes, 0), params) && typed_expr_ok(nodes_get(n->child.nodes, 1), params);
		default:
			return 0;
	}
}

/* the returned expression when fn qualifies for a typed twin, else NULL */
static Node *typed_body (Node *fn) {
	if (!fn || fn->superclass || node_suspends(fn) || node_yields(fn) || fn->child_kind != CHILD_NODES || !fn->child.nodes || fn->child.nodes->length != 2) return NULL;
	Node *params = fn->child.nodes->items[0], *body = fn->child.nodes->items[1];
	if (!params || params->token != token_expression || params->props != token_parameters) return NULL;
	if (params->child_kind != CHILD_NODES || !params->child.nodes || params->child.nodes->length > 8) return NULL;
	for (size_t i = 0; i < params->child.nodes->length; i++) {
		Node *p = params->child.nodes->items[i];
		if (!p || p->token != token_identifier || p->declared != token_float) return NULL;
	}
	if (!body || body->child_kind != CHILD_NODES || !body->child.nodes || body->child.nodes->length != 1) return NULL;
	Node *ret = body->child.nodes->items[0];
	if (!ret || ret->token != token_statement || ret->value != token_return) return NULL;
	if (ret->child_kind != CHILD_NODES || !ret->child.nodes || ret->child.nodes->length != 1) return NULL;
	Node *expr = ret->child.nodes->items[0];
	return typed_expr_ok(expr, params) ? expr : NULL;
}

/* A C f64 expression for a flt value. */
static Text *compile_flt_expr (Node *n, Node *frame, int64_t stack, int64_t index);

/* Emit funN_f, the double twin of a typed function. */
static Text *compile_typed (Node *fn, Node *expr, int64_t name) {
	Node *params = fn->child.nodes->items[0];
	size_t count = params->child.nodes->length;
	Buf buf = buf_new();
	put(&buf, "static f64 fun");
	put_i64(&buf, name);
	put(&buf, "_f(");
	for (size_t i = 0; i < count; i++) {
		if (i) put(&buf, ",");
		put(&buf, "f64 a");
		put_i64(&buf, (int64_t)i);
	}
	if (!count) put(&buf, "void");
	put(&buf, "){i64 arv[");
	put_i64(&buf, count ? (int64_t)count : 1);
	put(&buf, "];p64 pax=0;(void)pax;");
	for (size_t i = 0; i < count; i++) {
		put(&buf, "arv[");
		put_i64(&buf, (int64_t)i);
		put(&buf, "]=f64_to_bits(a");
		put_i64(&buf, (int64_t)i);
		put(&buf, ");");
	}
	put(&buf, "return ");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_flt_expr(expr, fn, 0, 0);emit_sink=emit_inner;}
	put(&buf, ";}");
	return finish(&buf);
}

/* the key node of a plain property access obj.key (read or assignment target), else NULL */
static Node *flt_field_key (Node *n) {
	if (!n || n->token != token_expression || n->value != token_operator) return NULL;
	if (n->props != token_properties && n->props != token_assignment_properties) return NULL;
	if (n->child_kind != CHILD_NODES || !n->child.nodes || n->child.nodes->length != 2) return NULL;
	Node *key = n->child.nodes->items[1];
	if (!key || key->token != token_identifier || key->child_kind != CHILD_STR) return NULL;
	return key;
}

/* the index node of a single-index element access arr[i] (read or assignment target), else NULL */
static Node *flt_element_index (Node *n) {
	if (!n || n->token != token_expression || n->value != token_operator) return NULL;
	if (n->props != token_membership && n->props != token_assignment_membership) return NULL;
	if (n->child_kind != CHILD_NODES || !n->child.nodes || n->child.nodes->length != 2) return NULL;
	Node *idx = n->child.nodes->items[1];
	if (!idx) return NULL;
	if (idx->token == token_identifier || idx->token == token_literal) return idx;
	if (idx->token == token_expression && idx->value == token_operator && (idx->props == token_addition
			|| idx->props == token_subtract || idx->props == token_multiply)) return idx;
	return NULL;
}

/* ------------------------------------------------------------------ fast blocks

   The statements at the end of a loop body that only assign flt locals and object fields from flt
   arithmetic (field reads, typed calls, math.sqrt) are compiled twice. Before them, one check per object
   (its shape) and per guarded call (a reassignable lambda still holds its function) picks the copy that
   loads and stores each field directly at the position learned for that shape; otherwise the general
   copy runs and then learns the shapes and positions. The direct copy calls no user code, so no shape
   can change while it runs, and nothing else sees the flt locals it uses: it holds them in C locals,
   loaded before it and stored back after, so its field stores do not reload them. */

#define FAST_OBJS 8
#define FAST_KEYS 32
static int fast_on;
static int64_t fast_id, fast_counter;
/* each block's learned shapes and positions live at file level, so every copy of a block shares them */
#define FAST_BLOCKS 512
static NodeList *fast_block_list[FAST_BLOCKS];
static size_t fast_block_at[FAST_BLOCKS];
static int64_t fast_block_name[FAST_BLOCKS];
static int fast_nblocks;
static Buf fast_statics;
/* each chain link's last shape and position, shared by every copy of its block like the above: a link
   is its function, the code of the chain before it, and its key */
#define FAST_LINKS 1024
static Node *fast_link_frame[FAST_LINKS];
static Text *fast_link_prefix[FAST_LINKS], *fast_link_key[FAST_LINKS];
static int fast_nlinks;
/* the exit of the versioned loop whose fast copy is being built, where a link that misses goes; else -1 */
static int64_t fast_link_exit = -1;

static Text *fast_obj[FAST_OBJS];
static Node *fast_obj_node[FAST_OBJS];
static int fast_nobj;
static Text *fast_key[FAST_KEYS];
static int fast_key_obj[FAST_KEYS];
/* in a fast copy, the position a key is read at as a constant, else -1 */
static int64_t fast_key_const[FAST_KEYS];
static int fast_nkey;
static Text *fast_guard[FAST_KEYS];
static int fast_nguard;
static Text *fast_local[FAST_KEYS];
/* fast_local_store: assigned in the block and still visible after it, so stored back */
static int fast_local_store[FAST_KEYS], fast_local_declared[FAST_KEYS];
static int fast_nlocal;

/* Whether a fast block can evaluate this expression as f64. */
static int fast_expr (Node *n);

static int hoist_on, hoist_n;
static int64_t hoist_counter, hoist_name[FAST_KEYS];
static Text *hoist_guard[FAST_KEYS];
/* Whether an expression is made of int pieces and includes an int variable or cast. */
static int is_int_expr (Node *n);
/* Whether a node is an identifier declared int. */
static int is_int_id (Node *n);
/* Whether a number literal is an integer that fits an i64, stored to *out. */
static int int_literal (Node *n, int64_t *out);
/* Whether a string name is uniquely owned, so += can grow its object in place. */
static int str_acc_ok (Node *n);
/* Whether a flt array index can be compiled as a raw i64. */
static int flt_raw_index (Node *n);

/* whether running n stays inside the loop's own locals and named fields */
static int hoist_pure (Node *n) {
	int64_t v;
	if (!n) return 1;
	switch (n->token) {
		case token_literal: return n->value != token_function && n->props != token_function;
		case token_identifier:
		case token_operator: return 1;
		case token_subroutine: break;
		case token_statement:
			if (n->value != token_while && n->value != token_for && n->value != token_if && n->value != token_else) return 0;
			break;
		case token_expression:
			if (n->value != token_operator) break;
			if (flt_sqrt_arg(n)) {
				Node *math = nodes_get(nodes_get(n->child.nodes, 0)->child.nodes, 0);
				return math->global && hoist_pure(flt_sqrt_arg(n));
			}
			switch (n->props) {
				case token_initialize: case token_assignment: case token_assignment_addition:
				case token_assignment_subtract: case token_assignment_multiply: case token_assignment_division:
				case token_assignment_modulous: case token_assignment_bitwise_or: case token_assignment_bitwise_xor:
				case token_assignment_bitwise_and: case token_assignment_shift_arithmetic_left:
				case token_assignment_shift_arithmetic_right: case token_assignment_shift_logical_left:
				case token_assignment_shift_logical_right: case token_increment: case token_decrement: {
					Node *lhs = nodes_get(n->child.nodes, 0);
					if (!lhs) return 0;
					if (lhs->token == token_identifier) {
						if (lhs->global) return 0;
					} else if (lhs->token == token_expression && lhs->value == token_operator
							&& (lhs->props == token_membership || lhs->props == token_assignment_membership)) {
						Node *i = nodes_get(lhs->child.nodes, 1);
						if (!is_int_expr(i) && !int_literal(i, &v)) return 0;
					} else if (!flt_field_key(lhs)) {
						return 0;
					}
					break;
				}
				case token_separator: case token_addition: case token_subtract: case token_multiply:
				case token_division: case token_modulous: case token_bitwise_or: case token_bitwise_xor:
				case token_bitwise_and: case token_bitwise_not: case token_shift_arithmetic_left:
				case token_shift_arithmetic_right: case token_shift_logical_left: case token_shift_logical_right:
				case token_less_than: case token_greater_than: case token_equal_less_than: case token_equal_greater_than:
				case token_compare: case token_uncompare: case token_logical_not: case token_logical_and:
				case token_logical_or: case token_membership: case token_properties: case token_float:
				case token_integer:
				/* assignment targets, checked with their assignment */
				case token_assignment_membership: case token_assignment_properties:
					break;
				default: return 0;
			}
			break;
		default: return 0;
	}
	if (n->child_kind != CHILD_NODES || !n->child.nodes) return 1;
	for (size_t i = 0; i < n->child.nodes->length; i++) if (!hoist_pure(n->child.nodes->items[i])) return 0;
	return 1;
}

/* starts hoisting for loop when no enclosing loop does and it fits; 1 when it started */
static int hoist_begin (Node *loop) {
	if (hoist_on || !hoist_pure(loop)) return 0;
	hoist_on = 1;
	hoist_n = 0;
	return 1;
}

/* loop's code behind the checks its blocks hoisted */
static Text *hoist_end (Text *code) {
	hoist_on = 0;
	if (!hoist_n) return code;
	Buf buf = buf_new();
	put(&buf, "{");
	for (int h = 0; h < hoist_n; h++) {
		put(&buf, "i64 _hs");
		put_i64(&buf, hoist_name[h]);
		put(&buf, "=1;{i64 _fg=1;");
		put_text(&buf, hoist_guard[h]);
		put(&buf, "_hs");
		put_i64(&buf, hoist_name[h]);
		put(&buf, "=_fg;}");
	}
	put_text(&buf, code);
	put(&buf, "}");
	return finish(&buf);
}

/* a block's check, read from the hoisted copy while a loop hoists */
static void fast_add_guard (Text *code);
/* Record a block check, or reuse the hoisted copy while a loop hoists. */
static void fast_add_check (Text *code) {
	Buf *emit_saved = emit_sink;
	emit_sink = NULL;
	int h = 0;
	if (!hoist_on) {
		fast_add_guard(code);
		{emit_sink = emit_saved; return;}
	}
	while (h < hoist_n && !text_equal(hoist_guard[h], code)) h++;
	if (h == hoist_n) {
		if (hoist_n == FAST_KEYS) {
			fast_add_guard(code);
			{emit_sink = emit_saved; return;}
		}
		hoist_guard[hoist_n] = code;
		hoist_name[hoist_n++] = hoist_counter++;
	}
	Buf buf = buf_new();
	put(&buf, "if(!_hs");
	put_i64(&buf, hoist_name[h]);
	put(&buf, ")_fg=0;");
	fast_add_guard(finish(&buf));
	emit_sink = emit_saved;
}

/* a plain variable, or a chain of named fields from one, like o.a.b, up to 4 links */
static int fast_chain (Node *n, int links) {
	if (n && n->token == token_identifier) return 1;
	return links < 4 && flt_field_key(n) && fast_chain(nodes_get(n->child.nodes, 0), links + 1);
}

/* a field of a plain variable or of a chain from one */
static int fast_field (Node *n) {
	return flt_field_key(n) && fast_chain(nodes_get(n->child.nodes, 0), 0);
}

/* code leaving in rax the object of a fast field: a variable, or the end of a chain whose every link is
   read through fast_link, so a broken one leaves null */
static Text *fast_chain_code (Node *n, Node *frame, int64_t stack, int64_t index) {
	Buf *saved = emit_sink;
	emit_sink = NULL;
	Text *out = NULL;
	if (n->token == token_identifier) {
		out = compile_dispatch(0, n, frame, stack, index);
	} else {
		Text *prefix = fast_chain_code(nodes_get(n->child.nodes, 0), frame, stack, index);
		int64_t exit = fast_link_exit;
		fast_link_exit = -1;
		Text *same = exit < 0 ? prefix : fast_chain_code(nodes_get(n->child.nodes, 0), frame, stack, index);
		fast_link_exit = exit;
		Text *key = flt_field_key(n)->child.str;
		int link = 0;
		while (link < fast_nlinks && !(fast_link_frame[link] == frame && text_equal(fast_link_prefix[link], same)
				&& text_equal(fast_link_key[link], key))) link++;
		if (link == fast_nlinks) {
			if (fast_nlinks == FAST_LINKS) {
				emit_sink = saved;
				return text_ascii("rax=null;");
			}
			fast_link_frame[link] = frame;
			fast_link_prefix[link] = same;
			fast_link_key[link] = key;
			fast_nlinks++;
			put(&fast_statics, "static i64 _lk");
			put_i64(&fast_statics, link);
			put(&fast_statics, "[2]={-1,0};");
		}
		char name[32];
		snprintf(name, sizeof(name), "_lk%d", link);
		Buf buf = buf_new();
		put_text(&buf, prefix);
		put(&buf, "{i64 _cv=rax;p64 _cp;");
		if (fast_link_exit >= 0) {
			put(&buf, "if(!any_is_sub(_cv)||(_cp=any_to_val(_cv,p64))[0]!=");
			put(&buf, name);
			put(&buf, "[0])goto _vg");
			put_i64(&buf, fast_link_exit);
			put(&buf, ";rax=mem_to_get(_cp,p64)[");
			put(&buf, name);
			put(&buf, "[1]];}");
			out = finish(&buf);
		} else {
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_key(flt_field_key(n)->child.str);emit_sink=emit_inner;}
			put(&buf, "rax=fast_link_at(_cv,rax,");
			put(&buf, name);
			put(&buf, ");}");
			out = finish(&buf);
		}
	}
	emit_sink = saved;
	return out;
}

static Node *fast_block_frame;
static int64_t fast_block_stack, fast_cache_exit;
static void put_fast_name (Buf *buf, const char *prefix, int64_t i);
static Text *compile_int_expr (Node *n, Node *frame, int64_t stack, int64_t index);

/* The identifier a named-field chain starts from, or n itself. */
static Node *fast_chain_root (Node *n) {
	while (n && n->token == token_expression && n->value != token_operator && n->child_kind == CHILD_NODES
			&& n->child.nodes && n->child.nodes->length == 1) n = n->child.nodes->items[0];
	if (n && flt_field_key(n)) return fast_chain_root(nodes_get(n->child.nodes, 0));
	return n;
}

/* Whether n writes a property or an element, or calls, which can change a cached chain leaf. */
static int fast_chain_write (Node *n) {
	if (!n) return 0;
	if (n->token == token_expression && n->value == token_operator && n->child.nodes) {
		if (n->props == token_expression || n->props == token_assignment_properties
				|| n->props == token_assignment_properties_optional || n->props == token_assignment_membership) return 1;
		Node *lhs = nodes_get(n->child.nodes, 0);
		if (lhs && lhs->token == token_expression && lhs->value == token_operator
				&& (lhs->props == token_assignment_properties || lhs->props == token_assignment_properties_optional
					|| lhs->props == token_assignment_membership || lhs->props == token_properties
					|| lhs->props == token_membership)
				&& (n->props == token_assignment || n->props == token_initialize || n->props == token_assignment_addition
					|| n->props == token_increment || n->props == token_decrement)) return 1;
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) if (fast_chain_write(n->child.nodes->items[i])) return 1;
	}
	if (n->superclass && fast_chain_write(n->superclass)) return 1;
	return 0;
}

static int vl_pin;
static Node *vl_pin_arr, *vl_pin_idx;
static Text *vl_pin_local;

/* A versioned read-only chain whose root is loaded from a stable array can reuse the leaf of that slot. */
static int fast_chain_cache (int o) {
	if (vl_poly || !vl_pin || fast_cache_exit < 0 || o < 0 || o >= fast_nobj || !fast_obj_node[o] || !flt_field_key(fast_obj_node[o])) return 0;
	Node *root = fast_chain_root(fast_obj_node[o]);
	return root && root->token == token_identifier && root->child_kind == CHILD_STR && vl_pin_local
		&& text_equal(root->child.str, vl_pin_local);
}

/* The versioned-loop link of one named step, using the same prefix match as the fast chain walk. */
static int fast_step_link (Node *step) {
	if (!step || !flt_field_key(step)) return -1;
	Node *parent = nodes_get(step->child.nodes, 0);
	int64_t exit = fast_link_exit;
	fast_link_exit = -1;
	Text *same = fast_chain_code(parent, fast_block_frame, fast_block_stack, 0);
	fast_link_exit = exit;
	Text *key = flt_field_key(step)->child.str;
	int link = 0;
	while (link < fast_nlinks && !(fast_link_frame[link] == fast_block_frame && text_equal(fast_link_prefix[link], same)
			&& text_equal(fast_link_key[link], key))) link++;
	return link < fast_nlinks ? link : -1;
}

/* Walk named links from the object already in rax to the chain object. */
static void put_chain_from_rax (Buf *buf, Node *obj, int64_t exit) {
	Node *steps[4];
	int n = 0;
	Node *walk = obj;
	while (walk && flt_field_key(walk) && n < 4) {
		steps[n++] = walk;
		walk = nodes_get(walk->child.nodes, 0);
	}
	for (int i = n - 1; i >= 0; i--) {
		int link = fast_step_link(steps[i]);
		put(buf, "{i64 _cv=rax;p64 _cp;if(!any_is_sub(_cv)||(_cp=any_to_val(_cv,p64))[0]!=");
		if (link >= 0) {
			put(buf, "_lk");
			put_i64(buf, link);
			put(buf, "[0])goto _vg");
			put_i64(buf, exit);
			put(buf, ";rax=mem_to_get(_cp,p64)[_lk");
			put_i64(buf, link);
			put(buf, "[1]];}");
		} else {
			put(buf, "0)goto _vg");
			put_i64(buf, exit);
			put(buf, ";rax=null;}");
		}
	}
}

/* Load the object of a fast field, reusing a table of chain leaves when that is safe. */
static void put_fast_obj (Buf *buf, int o) {
	if (!fast_chain_cache(o)) {
		put_text(buf, fast_obj[o]);
		return;
	}
	Buf *saved = emit_sink;
	emit_sink = NULL;
	Text *idx = compile_int_expr(vl_pin_idx, fast_block_frame, fast_block_stack, 0);
	emit_sink = saved;
	put(buf, "{i64 _ci=");
	put_text(buf, idx);
	put(buf, ";if((u64)_ci>=_cln");
	put_i64(buf, fast_id);
	put(buf, ")goto _vg");
	put_i64(buf, fast_cache_exit);
	put(buf, ";");
	put_fast_name(buf, "_fm", o);
	put(buf, "=");
	put_fast_name(buf, "_clp", o);
	put(buf, "[_ci];}");
}

/* Whether a call is of a typed twin and every argument fits a fast block. */
static int fast_typed_call (Node *n) {
	if (!n || n->token != token_expression || n->value != token_operator || n->props != token_expression
			|| n->child_kind != CHILD_NODES || !n->child.nodes) return 0;
	Node *callee = nodes_get(n->child.nodes, 0), *args = nodes_get(n->child.nodes, 1);
	int t = callee && callee->token == token_identifier && callee->global ? typed_find_slot(callee->value) : -1;
	if (t < 0 || !args || args->child_kind != CHILD_NODES || !args->child.nodes
			|| (int64_t)args->child.nodes->length != typed_params[t]) return 0;
	for (size_t i = 0; i < args->child.nodes->length; i++) if (!fast_expr(args->child.nodes->items[i])) return 0;
	return 1;
}

/* Whether a fast block can evaluate this expression as f64. */
static int fast_expr (Node *n) {
	if (!n) return 0;
	if (n->token == token_identifier) return 1;
	if (flt_is_number(n)) return 1;
	if (flt_field_key(n)) return fast_field(n);
	Node *sq = flt_sqrt_arg(n);
	if (sq) {
		Node *math = nodes_get(nodes_get(n->child.nodes, 0)->child.nodes, 0);
		return math->global && is_flt_expr(sq) && fast_expr(sq);
	}
	if (fast_typed_call(n)) return 1;
	if (n->token != token_expression || n->child_kind != CHILD_NODES || !n->child.nodes) return 0;
	if (n->value != token_operator) return n->child.nodes->length == 1 && fast_expr(n->child.nodes->items[0]);
	Node *lhs = nodes_get(n->child.nodes, 0), *rhs = nodes_get(n->child.nodes, 1);
	switch (n->props) {
		case token_addition:
		case token_subtract:
		case token_multiply:
		case token_division:
			return fast_expr(lhs) && fast_expr(rhs);
		case token_float:
			return fast_expr(rhs);
		default:
			return 0;
	}
}

/* arithmetic over fields, number literals and typed values only; with a field among them it is a flt
   expression, since a raw f64 field makes the arithmetic flt */
static int fast_num_expr (Node *n, int *fields) {
	if (!n) return 0;
	if (flt_field_key(n)) {
		(*fields)++;
		return fast_field(n);
	}
	if (flt_is_number(n) || is_flt_id(n) || is_int_expr(n)) return 1;
	if (n->token != token_expression || n->child_kind != CHILD_NODES || !n->child.nodes) return 0;
	if (n->value != token_operator) return n->child.nodes->length == 1 && fast_num_expr(n->child.nodes->items[0], fields);
	switch (n->props) {
		case token_addition:
		case token_subtract:
		case token_multiply:
		case token_division:
			return fast_num_expr(nodes_get(n->child.nodes, 0), fields) && fast_num_expr(nodes_get(n->child.nodes, 1), fields);
		default:
			return 0;
	}
}

/* what a fast block may store in a field: a flt expression, or arithmetic that reads a field (a compound
   assignment reads the one it stores) */
static int fast_field_rhs (int64_t op, Node *rhs) {
	if (is_flt_expr(rhs)) return 1;
	int fields = op != token_assignment;
	return fast_num_expr(rhs, &fields) && fields > 0;
}

/* Whether a statement is an assignment a fast block can take. */
static int fast_stmt (Node *n, Node *frame) {
	if (!n || n->token != token_expression || n->value != token_operator || n->child_kind != CHILD_NODES || !n->child.nodes) return 0;
	Node *lhs = nodes_get(n->child.nodes, 0), *rhs = nodes_get(n->child.nodes, 1);
	switch (n->props) {
		case token_initialize:
		case token_assignment:
		case token_assignment_addition:
		case token_assignment_subtract:
		case token_assignment_multiply:
		case token_assignment_division:
			break;
		default:
			return 0;
	}
	if (!fast_expr(rhs)) return 0;
	if (is_flt_id(lhs) && !flt_in_object(lhs, frame) && (!lhs->types || node_req(frame)->types != token_subroutine)) return 1;
	return n->props != token_initialize && fast_field(lhs) && fast_field_rhs(n->props, rhs);
}

/* the first of the trailing statements a fast block takes, or the count when there are none worth it */
static size_t fast_suffix (NodeList *entries, Node *frame) {
	size_t start = entries->length;
	int fields = 0;
	while (start > 0 && fast_stmt(entries->items[start - 1], frame)) {
		start--;
		fields += frame_has_property(entries->items[start]);
	}
	return fields ? start : entries->length;
}

/* The index of an object expression in this block, registering it. -1 when there is no room. */
static int fast_find_obj (Text *code, Node *node) {
	for (int i = 0; i < fast_nobj; i++) if (text_equal(fast_obj[i], code)) return i;
	if (fast_nobj == FAST_OBJS) return -1;
	fast_obj[fast_nobj] = code;
	fast_obj_node[fast_nobj] = node;
	return fast_nobj++;
}

/* The index of a key on that object, registering it. -1 when there is no room. */
static int fast_find_key (int obj, Text *name) {
	for (int i = 0; i < fast_nkey; i++) {
		if (fast_key_obj[i] == obj && text_equal(fast_key[i], name)) return i;
	}
	if (fast_nkey == FAST_KEYS) return -1;
	fast_key[fast_nkey] = name;
	fast_key_obj[fast_nkey] = obj;
	fast_key_const[fast_nkey] = -1;
	return fast_nkey++;
}

/* Record a fast-block guard, skipping a duplicate. */
static void fast_add_guard (Text *code) {
	for (int i = 0; i < fast_nguard; i++) if (text_equal(fast_guard[i], code)) return;
	if (fast_nguard < FAST_KEYS) fast_guard[fast_nguard++] = code;
}

/* Whether text starts with this ASCII prefix. */
static int text_prefix (Text *t, const char *prefix) {
	size_t n = strlen(prefix);
	if (t->length < n) return 0;
	for (size_t i = 0; i < n; i++) if (text_ch(t, i) != (unsigned char)prefix[i]) return 0;
	return 1;
}

/* a flt local held raw in its slot, which the direct copy keeps in a C local */
static int fast_local_id (Node *n, Node *frame) {
	return is_flt_id(n) && !flt_in_object(n, frame) && (!n->types || node_req(frame)->types != token_subroutine);
}

/* the C local of a flt variable in the direct copy, registered when collecting; -1 when there is none */
static int fast_find_local (Node *n, Node *frame, int64_t stack, int add) {
	Buf *emit_saved = emit_sink;
	emit_sink = NULL;
	if (!fast_local_id(n, frame)) {emit_sink = emit_saved; return -1;}
	Text *place = compile_identifier_prologue(0, n, frame, stack, n->index);
	for (int i = 0; i < fast_nlocal; i++) if (text_equal(fast_local[i], place)) {emit_sink = emit_saved; return i;}
	if (!add || fast_nlocal == FAST_KEYS) {emit_sink = emit_saved; return -1;}
	fast_local[fast_nlocal] = place;
	fast_local_store[fast_nlocal] = fast_local_declared[fast_nlocal] = 0;
	{emit_sink = emit_saved; return fast_nlocal++;}
	emit_sink = emit_saved;
}

/* the key slot of a field access, registering its object and key; -1 when there is no room */
static int fast_slot (Node *n, Node *frame, int64_t stack, int64_t index, int written) {
	Node *o = nodes_get(n->child.nodes, 0);
	int obj = fast_find_obj(fast_chain_code(o, frame, stack, index), o);
	(void)written;
	return obj < 0 ? -1 : fast_find_key(obj, flt_field_key(n)->child.str);
}

/* registers what an expression or statement of a fast block needs; 0 when it does not fit */
static int fast_collect (Node *n, Node *frame, int64_t stack, int64_t index, int written) {
	Buf *emit_saved = emit_sink;
	emit_sink = NULL;
	if (n && n->token == token_identifier) {
		fast_find_local(n, frame, stack, 1);
		{emit_sink = emit_saved; return 1;}
	}
	if (!n || flt_is_number(n)) {emit_sink = emit_saved; return 1;}
	if (flt_field_key(n)) {emit_sink = emit_saved; return fast_slot(n, frame, stack, index, written) >= 0;}
	Node *sq = flt_sqrt_arg(n);
	if (sq) {emit_sink = emit_saved; return fast_collect(sq, frame, stack, index, 0);}
	if (fast_typed_call(n)) {
		Node *callee = nodes_get(n->child.nodes, 0), *args = nodes_get(n->child.nodes, 1);
		if (!callee->constant && !known_callee(callee)) {
			Buf buf = buf_new();
			put(&buf, "{");
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_identifier_prologue(0, callee, frame, stack, callee->index);emit_sink=emit_inner;}
			put(&buf, "if(!(any_is_fun(*pax)&&fun_to_get(any_to_val(*pax,p64),x64)==&fun");
			put_i64(&buf, typed_name[typed_find_slot(callee->value)]);
			put(&buf, "))_fg=0;}");
			fast_add_guard(finish(&buf));
		}
		for (size_t i = 0; i < args->child.nodes->length; i++) {
			if (!fast_collect(args->child.nodes->items[i], frame, stack, index, 0)) {emit_sink = emit_saved; return 0;}
		}
		{emit_sink = emit_saved; return 1;}
	}
	if (n->child_kind != CHILD_NODES || !n->child.nodes) {emit_sink = emit_saved; return 1;}
	if (n->token == token_expression && n->value == token_operator) {
		Node *lhs = nodes_get(n->child.nodes, 0), *rhs = nodes_get(n->child.nodes, 1);
		int assigns = n->props == token_assignment || n->props == token_assignment_addition || n->props == token_assignment_subtract
			|| n->props == token_assignment_multiply || n->props == token_assignment_division;
		if (assigns && fast_field(lhs)) {
			if (fast_slot(lhs, frame, stack, index, 1) < 0) {emit_sink = emit_saved; return 0;}
		} else if (!fast_collect(lhs, frame, stack, index, 0)) {emit_sink = emit_saved; return 0;}
		int local = lhs && lhs->token == token_identifier ? fast_find_local(lhs, frame, stack, 0) : -1;
		if (local >= 0 && lhs->types && (n->props == token_initialize || n->props == token_assignment)) {
			/* declared here in a stack slot, so dead after the block, which ends its body */
			fast_local_declared[local] = text_prefix(fast_local[local], "pax=&arv[") || text_prefix(fast_local[local], "pax=&f");
		}
		if (local >= 0 && (assigns || n->props == token_initialize)) fast_local_store[local] = 1;
		{emit_sink = emit_saved; return fast_collect(rhs, frame, stack, index, 0);}
	}
	for (size_t i = 0; i < n->child.nodes->length; i++) {
		if (!fast_collect(n->child.nodes->items[i], frame, stack, index, 0)) {emit_sink = emit_saved; return 0;}
	}
	{emit_sink = emit_saved; return 1;}
	emit_sink = emit_saved;
}

/* Write a generated name: prefix, the block id, an underscore, and an index. */
static void put_fast_name (Buf *buf, const char *prefix, int64_t i) {
	put(buf, prefix);
	put_i64(buf, fast_id);
	put(buf, "_");
	put_i64(buf, i);
}

/* Emit [position] for fast field key k, using a constant index when literals agree. */
static void put_fast_at (Buf *buf, int k) {
	put(buf, "[");
	if (fast_key_const[k] >= 0) put_i64(buf, fast_key_const[k]);
	else put_fast_name(buf, "_fp", k);
	put(buf, "]");
}

/* a field in the direct copy: its value as f64, or the place to store a raw f64 */
static Text *fast_field_read (Node *n, Node *frame, int64_t stack, int64_t index) {
	int k = fast_slot(n, frame, stack, index, 0);
	Buf buf = buf_new();
	put(&buf, "bits_to_f64(");
	put_fast_name(&buf, "_fm", fast_key_obj[k]);
	put_fast_at(&buf, k);
	put(&buf, ")");
	return finish(&buf);
}

/* The C place of a field in the direct copy, where a raw f64 is stored. */
static Text *fast_field_place (Node *n, Node *frame, int64_t stack, int64_t index) {
	int k = fast_slot(n, frame, stack, index, 1);
	Buf buf = buf_new();
	put_fast_name(&buf, "_fm", fast_key_obj[k]);
	put_fast_at(&buf, k);
	return finish(&buf);
}

/* The inner compiler of a fast block, after the versioned-loop exit is recorded. */
static Text *compile_fast_block_in (int64_t value, NodeList *entries, size_t start, Node *frame, int64_t stack);

/* emit formatted C; the generated names below are short */
static void put_fmt (Buf *buf, const char *fmt, ...) {
	char s[512];
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(s, sizeof s, fmt, ap);
	va_end(ap);
	put(buf, s);
}

/* the object of a polymorphic loop: compare its shape with every cached one */
static void put_poly_object (Buf *buf, int o, int fixed, int64_t exit) {
	long long id = (long long)fast_id;
	put_fmt(buf, "p64 _fm%lld_%d=0;poly_vec _pm%lld_%d;{", id, o, id, o);
	put_fast_obj(buf, o);
	put_fmt(buf, "if(any_is_sub(rax)){p64 _po=any_to_val(rax,p64);_pm%lld_%d=poly_match(_po[0],_ph%lld_%d);"
		"if(poly_any(_pm%lld_%d))_fm%lld_%d=mem_to_get(_po,p64);", id, o, id, o, id, o, id, o);
	if (fixed) {
		put_fmt(buf, "else goto _vg%lld;}else goto _vg%lld;}", (long long)exit, (long long)exit);
	} else {
		put_fmt(buf, "else _fg=0;}else{_fg=0;_pm%lld_%d=poly_none();}}", id, o);
	}
}

/* two field positions of one object, selected together by the masks of its shape */
static void put_poly_keys (Buf *buf, int o) {
	long long id = (long long)fast_id;
	int keys[FAST_KEYS], n = 0;
	for (int k = 0; k < fast_nkey; k++) if (fast_key_obj[k] == o) keys[n++] = k;
	for (int j = 0; j < n; j += 2) {
		int a = keys[j], b = j + 1 < n ? keys[j + 1] : -1;
		put_fmt(buf, "u64 _pz%lld_%d=poly_pick(_pm%lld_%d,_pp%lld_%d);i64 _fp%lld_%d=(i64)(_pz%lld_%d&0xffffffffULL);",
			id, a, id, o, id, a, id, a, id, a);
		if (b >= 0) put_fmt(buf, "i64 _fp%lld_%d=(i64)(_pz%lld_%d>>32);", id, b, id, a);
	}
}

/* Compile the trailing statements of a block as a guarded fast copy in front of the general copy. */
static Text *compile_fast_block (int64_t value, NodeList *entries, size_t start, Node *frame, int64_t stack) {
	Buf *emit_saved = emit_sink;
	emit_sink = NULL;
	int64_t outer = fast_link_exit;
	fast_link_exit = vl_exit;
	Text *code = compile_fast_block_in(value, entries, start, frame, stack);
	fast_link_exit = outer;
	return emit_leave(emit_saved, code);
}

/* Emit the guarded direct copy of a fast block and the general copy that learns shapes. */
static Text *compile_fast_block_in (int64_t value, NodeList *entries, size_t start, Node *frame, int64_t stack) {
	Buf *emit_saved = emit_sink;
	emit_sink = NULL;
	int64_t exit = vl_exit;
	vl_exit = -1;
	fast_block_frame = frame;
	fast_block_stack = stack;
	fast_cache_exit = exit;
	Buf general = buf_new();
	for (size_t i = start; i < entries->length; i++) {
		discard(entries->items[i]);
		put(&general, "{");
		{Buf *emit_inner=emit_sink;emit_sink=&general;compile_children_dispatch(value, entries->items[i], frame, stack, (int64_t)i);emit_sink=emit_inner;}
		put(&general, "}");
	}
	fast_nobj = fast_nkey = fast_nguard = fast_nlocal = 0;
	int fits = 1;
	for (size_t i = start; fits && i < entries->length; i++) {
		fits = fast_collect(entries->items[i], frame, stack, (int64_t)i, 0);
	}
	if (!fits || !fast_nobj) return emit_leave(emit_saved, finish(&general));
	int seen = -1;
	for (int b = 0; b < fast_nblocks && seen < 0; b++) {
		if (fast_block_list[b] == entries && fast_block_at[b] == start) seen = b;
	}
	if (seen >= 0) {
		fast_id = fast_block_name[seen];
	} else {
		fast_id = fast_counter++;
		if (fast_nblocks < FAST_BLOCKS) {
			fast_block_list[fast_nblocks] = entries;
			fast_block_at[fast_nblocks] = start;
			fast_block_name[fast_nblocks++] = fast_id;
		}
		for (int k = 0; k < fast_nkey; k++) {
			put_fast_name(&fast_statics, "static i64 _fq", k);
			put(&fast_statics, "[4];");
		}
		for (int o = 0; o < fast_nobj; o++) {
			put_fast_name(&fast_statics, "static i64 _fh", o);
			put_fast_name(&fast_statics, "[4]={-1,-1,-1,-1};static i64 _fk", o);
			put(&fast_statics, ";");
			if (fast_chain_cache(o)) {
				put_fast_name(&fast_statics, "static p64 _clp", o);
				put(&fast_statics, "[32];");
			}
		}
		if (vl_pin) {
			put(&fast_statics, "static u64 _cln");
			put_i64(&fast_statics, fast_id);
			put(&fast_statics, ";");
		}
	}
	Buf buf = buf_new();
	put(&buf, "{i64 _fg=1;");
	int poly = exit >= 0 && vl_poly;
	if (poly) {
		long long id = (long long)fast_id;
		put_fmt(&vl_loads, "i64 _pok%lld=1;", id);
		for (int o = 0; o < fast_nobj; o++) {
			put_fmt(&vl_loads, "poly_vec _ph%lld_%d=poly_shapes(_fh%lld_%d);", id, o, id, o);
			put_fmt(&vl_poly_ready, "||_fh%lld_%d[1]!=-1||(_fh%lld_%d[0]!=-1&&!_fk%lld_%d)", id, o, id, o, id, o);
			int keys[FAST_KEYS], n = 0;
			for (int k = 0; k < fast_nkey; k++) if (fast_key_obj[k] == o) keys[n++] = k;
			for (int j = 0; j < n; j += 2) {
				int a = keys[j];
				char second[48] = "0";
				if (j + 1 < n) snprintf(second, sizeof second, "_fq%lld_%d", id, keys[j + 1]);
				put_fmt(&vl_loads, "poly_vec _pp%lld_%d=poly_pack(_fq%lld_%d,%s,_fh%lld_%d,&_pok%lld);", id, a, id, a, second, id, o, id);
			}
		}
		put_fmt(&vl_loads, "if(!_pok%lld)goto _vg%lld;", id, (long long)exit);
	}
	int fixed[FAST_OBJS];
	for (int o = 0; o < fast_nobj; o++) {
		fixed[o] = exit >= 0 && vl_invariant(fast_obj_node[o]);
		if (poly) {
			if (!fixed[o]) put_poly_object(&buf, o, 0, exit);
			continue;
		}
		/* a fast copy of a versioned loop runs only on the first shape learned */
		if (exit >= 0) {
			put_fast_name(&vl_loads, "i64 _fc", o);
			put_fast_name(&vl_loads, "=_fh", o);
			put(&vl_loads, "[0];");
		}
		if (fixed[o]) continue;
		put(&buf, "p64 ");
		put_fast_name(&buf, "_fm", o);
		if (exit >= 0) {
			put(&buf, "=0;{");
			if (fast_chain_cache(o)) {
				put_fast_obj(&buf, o);
				put(&buf, "if(!");
				put_fast_name(&buf, "_fm", o);
				put(&buf, ")_fg=0;}");
			} else {
				put_fast_obj(&buf, o);
				put(&buf, "if(any_is_sub(rax)){p64 _po=any_to_val(rax,p64);if(_po[0]==");
				put_fast_name(&buf, "_fc", o);
				put(&buf, ")");
				put_fast_name(&buf, "_fm", o);
				put(&buf, "=mem_to_get(_po,p64);else _fg=0;}else _fg=0;}");
			}
			continue;
		}
		/* _fe: which of the shapes learned, up to 4, the object has, or -1 for another shape once all 4
		   are taken, _fs, whose positions come from the shared cache */
		put_fast_name(&buf, "=0;i64 _fe", o);
		put_fast_name(&buf, "=0,_fs", o);
		put(&buf, "=0;{");
		put_fast_obj(&buf, o);
		put(&buf, "if(any_is_sub(rax)){i64 _s=any_to_val(rax,p64)[0];p64 _h=");
		put_fast_name(&buf, "_fh", o);
		put(&buf, ";");
		put_fast_name(&buf, "_fe", o);
		put(&buf, "=_s==_h[0]?0:_s==_h[1]?1:_s==_h[2]?2:_s==_h[3]?3:-1;if(");
		put_fast_name(&buf, "_fe", o);
		put(&buf, "<0&&_h[3]!=-1&&(_s&1))");
		put_fast_name(&buf, "_fs", o);
		put(&buf, "=_s;if(");
		put_fast_name(&buf, "_fe", o);
		put(&buf, ">=0||");
		put_fast_name(&buf, "_fs", o);
		put(&buf, ")");
		put_fast_name(&buf, "_fm", o);
		put(&buf, "=mem_to_get(any_to_val(rax,p64),p64);else{");
		put_fast_name(&buf, "_fe", o);
		put(&buf, "=0;_fg=0;}}else _fg=0;}");
	}
	if (exit < 0) for (int g = 0; g < fast_nguard; g++) put_text(&buf, fast_guard[g]);
	if (poly) for (int k = 0; k < fast_nkey; k++) fast_key_const[k] = -1;
	for (int k = 0; !poly && k < fast_nkey; k++) {
		int64_t at = exit >= 0 ? predict_key(fast_key[k]) : -1;
		if (at >= 0) {
			fast_key_const[k] = at;
			continue;
		}
		Buf *to = exit >= 0 ? &vl_loads : &buf;
		put_fast_name(to, "i64 _fp", k);
		put_fast_name(to, "=_fq", k);
		if (exit >= 0) {
			put(to, "[0];");
		} else {
			int o = fast_key_obj[k];
			put_fast_name(to, "[_fe", o);
			put_fast_name(to, "<0?0:_fe", o);
			put_fast_name(to, "];if(_fe", o);
			put_fast_name(to, "<0&&(_fp", k);
			put_fast_name(to, "=pc_flt(_fs", o);
			put(to, ",({");
			put_text(to, compile_key(fast_key[k]));
			put(to, "rax;})))<0)_fg=0;");
		}
	}
	if (exit >= 0) {
		/* an object whose learned positions are not all the predicted ones fails its guard */
		for (int o = 0; !poly && o < fast_nobj; o++) {
			put_fast_name(&vl_loads, "if(!_fk", o);
			put_fast_name(&vl_loads, ")_fc", o);
			put(&vl_loads, "=-2;");
		}
		/* checks that hold for the whole loop, made once before it: its guards, and the objects of
		   variables it does not assign, whose shapes only blocks touch, and those keep them */
		put(&vl_loads, "{i64 _fg=1;");
		for (int g = 0; g < fast_nguard; g++) put_text(&vl_loads, fast_guard[g]);
		put(&vl_loads, "if(!_fg)goto _vg");
		put_i64(&vl_loads, exit);
		put(&vl_loads, ";}");
		for (int o = 0; o < fast_nobj; o++) {
			if (!fixed[o]) continue;
			if (poly) {
				put_poly_object(&vl_loads, o, 1, exit);
				put_poly_keys(&vl_loads, o);
				continue;
			}
			put_fast_name(&vl_loads, "p64 _fm", o);
			put(&vl_loads, ";{");
			put_fast_obj(&vl_loads, o);
			put(&vl_loads, "if(!any_is_sub(rax))goto _vg");
			put_i64(&vl_loads, exit);
			put(&vl_loads, ";{p64 _po=any_to_val(rax,p64);if(_po[0]!=");
			put_fast_name(&vl_loads, "_fc", o);
			put(&vl_loads, ")goto _vg");
			put_i64(&vl_loads, exit);
			put_fast_name(&vl_loads, ";_fm", o);
			put(&vl_loads, "=mem_to_get(_po,p64);}}");
		}
		if (vl_pin) {
			Buf *saved = emit_sink;
			emit_sink = NULL;
			Text *arr = compile_dispatch(0, vl_pin_arr, fast_block_frame, fast_block_stack, 0);
			emit_sink = saved;
			put(&vl_loads, "{");
			put_text(&vl_loads, arr);
			put(&vl_loads, "if(!any_is_mem(rax))goto _vg");
			put_i64(&vl_loads, exit);
			put(&vl_loads, ";p64 _clo=any_to_val(rax,p64);_cln");
			put_i64(&vl_loads, fast_id);
			put(&vl_loads, "=len_to_get(_clo,u64);if(!_cln");
			put_i64(&vl_loads, fast_id);
			put(&vl_loads, "||_cln");
			put_i64(&vl_loads, fast_id);
			put(&vl_loads, ">32)goto _vg");
			put_i64(&vl_loads, exit);
			put(&vl_loads, ";p64 _clm=mem_to_get(_clo,p64);for(u64 _cli=0;_cli<_cln");
			put_i64(&vl_loads, fast_id);
			put(&vl_loads, ";_cli++){rax=_clm[_cli];");
			for (int o = 0; o < fast_nobj; o++) {
				if (!fast_chain_cache(o)) continue;
				put_chain_from_rax(&vl_loads, fast_obj_node[o], exit);
				put(&vl_loads, "if(!any_is_sub(rax)||any_to_val(rax,p64)[0]!=");
				put_fast_name(&vl_loads, "_fh", o);
				put(&vl_loads, "[0])goto _vg");
				put_i64(&vl_loads, exit);
				put(&vl_loads, ";");
				put_fast_name(&vl_loads, "_clp", o);
				put(&vl_loads, "[_cli]=mem_to_get(any_to_val(rax,p64),p64);");
			}
			put(&vl_loads, "}}");
		}
	}
	if (exit >= 0) {
		/* nothing is written before the guards, so a block that does not fit restarts the iteration in
		   the general copy, whose block learns */
		put(&buf, "if(!_fg)goto _vg");
		put_i64(&buf, exit);
		put(&buf, ";");
		if (poly) for (int o = 0; o < fast_nobj; o++) if (!fixed[o]) put_poly_keys(&buf, o);
		put(&buf, "{");
	} else {
		put(&buf, "if(_fg){");
	}
	for (int l = 0; l < fast_nlocal; l++) {
		put_fast_name(&buf, "f64 _fl", l);
		put(&buf, "=({");
		put_text(&buf, fast_local[l]);
		put(&buf, "bits_to_f64(*pax);});");
	}
	fast_on = 1;
	for (size_t i = start; i < entries->length; i++) {
		discard(entries->items[i]);
		put(&buf, "{");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_children_dispatch(value, entries->items[i], frame, stack, (int64_t)i);emit_sink=emit_inner;}
		put(&buf, "}");
	}
	fast_on = 0;
	for (int l = 0; l < fast_nlocal; l++) {
		if (!fast_local_store[l] || fast_local_declared[l]) continue;
		put(&buf, "{");
		put_text(&buf, fast_local[l]);
		put_fast_name(&buf, "*pax=f64_to_bits(_fl", l);
		put(&buf, ");}");
	}
	if (exit >= 0) {
		put(&buf, "}}");
		return emit_leave(emit_saved, finish(&buf));
	}
	put(&buf, "}else{");
	put_text(&buf, finish(&general));
	/* learn each object's shape with the position of every key it is used with, each holding a raw f64,
	   into the entry already holding that shape, else the first free one, else the last */
	for (int o = 0; o < fast_nobj; o++) {
		put(&buf, "{");
		put_text(&buf, fast_obj[o]);
		put(&buf, "i64 _fv=rax,_fk=1;");
		for (int k = 0; k < fast_nkey; k++) {
			if (fast_key_obj[k] != o) continue;
			put(&buf, "i64 _lq");
			put_i64(&buf, k);
			put(&buf, "=0;{");
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_key(fast_key[k]);emit_sink=emit_inner;}
			put(&buf, "_fk&=fast_learn(_fv,rax,&_lq");
			put_i64(&buf, k);
			put(&buf, ");}");
		}
		put(&buf, "if(_fk){i64 _s=any_to_val(_fv,p64)[0];p64 _h=");
		put_fast_name(&buf, "_fh", o);
		put(&buf, ";i64 _e=0;while(_e<3&&_h[_e]!=-1&&_h[_e]!=_s)_e++;");
		for (int k = 0; k < fast_nkey; k++) {
			if (fast_key_obj[k] != o) continue;
			put_fast_name(&buf, "_fq", k);
			put(&buf, "[_e]=_lq");
			put_i64(&buf, k);
			put(&buf, ";");
		}
		put(&buf, "_h[_e]=_s;if(_e==0)");
		put_fast_name(&buf, "_fk", o);
		put(&buf, "=1");
		for (int k = 0; k < fast_nkey; k++) {
			int64_t at = predict_key(fast_key[k]);
			if (fast_key_obj[k] != o || at < 0) continue;
			put(&buf, "&&_lq");
			put_i64(&buf, k);
			put(&buf, "==");
			put_i64(&buf, at);
		}
		put(&buf, ";}}");
	}
	put(&buf, "}}");
	return emit_leave(emit_saved, finish(&buf));
}

/* ------------------------------------------------------------------ int

   An expression built only from int variables, int(...) casts and integer literals with + - * / % & | ^
   and shifts, containing at least one int variable or cast, is int: it compiles to a C i64 expression
   that wraps on overflow, divides and takes remainders as C does, and masks shift counts to 0..63.
   Integer literals alone keep decimal arithmetic. */

/* Whether a node is an identifier declared int. */
static int is_int_id (Node *n) {
	return n && n->token == token_identifier && n->declared == token_integer;
}

/* a number literal spelled as an integer that fits an i64, stored to *out */
static int int_literal (Node *n, int64_t *out) {
	if (!flt_is_number(n) || n->token != token_literal || !n->literal_integer) return 0;
	*out = n->literal_int;
	return 1;
}

/* Whether a node is an int(...) cast. */
static int int_cast (Node *n) {
	return n && n->token == token_expression && n->value == token_operator && n->props == token_integer;
}

/* The C operator for an int arithmetic, bitwise or shift token, or NULL. */
static const char *int_operator (int64_t op) {
	switch (op) {
		case token_addition: return "+";
		case token_subtract: return "-";
		case token_multiply: return "*";
		case token_division: return "/";
		case token_modulous: return "%";
		case token_bitwise_and: return "&";
		case token_bitwise_or: return "|";
		case token_bitwise_xor: return "^";
		case token_shift_arithmetic_left:
		case token_shift_logical_left: return "<<";
		case token_shift_arithmetic_right: return ">>";
		case token_shift_logical_right: return ">>>";
		default: return NULL;
	}
}

/* the arithmetic operator of a compound int assignment */
static const char *int_assign_operator (int64_t op) {
	switch (op) {
		case token_assignment_addition: return int_operator(token_addition);
		case token_assignment_subtract: return int_operator(token_subtract);
		case token_assignment_multiply: return int_operator(token_multiply);
		case token_assignment_division: return int_operator(token_division);
		case token_assignment_modulous: return int_operator(token_modulous);
		case token_assignment_bitwise_and: return int_operator(token_bitwise_and);
		case token_assignment_bitwise_or: return int_operator(token_bitwise_or);
		case token_assignment_bitwise_xor: return int_operator(token_bitwise_xor);
		case token_assignment_shift_arithmetic_left:
		case token_assignment_shift_logical_left: return "<<";
		case token_assignment_shift_arithmetic_right: return ">>";
		case token_assignment_shift_logical_right: return ">>>";
		default: return NULL;
	}
}

/* whether n is made of int pieces; *typed is set when one of them is an int variable or cast */
static int int_ok (Node *n, int *typed) {
	int64_t v;
	if (!n) return 0;
	if (is_int_id(n) || int_cast(n)) return *typed = 1;
	if (int_literal(n, &v)) return 1;
	if (n->token == token_operator && (n->props == token_subtract || n->props == token_addition)) return 1;
	if (n->token != token_expression || n->child_kind != CHILD_NODES || !n->child.nodes) return 0;
	if (n->value != token_operator) return n->child.nodes->length == 1 && int_ok(n->child.nodes->items[0], typed);
	if (!int_operator(n->props)) return 0;
	return int_ok(nodes_get(n->child.nodes, 0), typed) && int_ok(nodes_get(n->child.nodes, 1), typed);
}

/* Whether an expression is made of int pieces and includes an int variable or cast. */
static int is_int_expr (Node *n) {
	int typed = 0;
	return int_ok(n, &typed) && typed;
}

/* Whether a flt array index is an int identifier, int expression, or integer literal. */
static int flt_raw_index (Node *n) {
	int64_t v;
	n = bind_unwrap(n);
	return n && (is_int_expr(n) || is_int_id(n) || int_literal(n, &v));
}

/* Mix a pointer, alone or with a slot, into a table index. */
static uint32_t idx_mix_ptr (const void *p) {
	uint64_t x = (uint64_t)(uintptr_t)p;
	x ^= x >> 33;
	x *= 0xff51afd7ed558ccdULL;
	x ^= x >> 33;
	return (uint32_t)x;
}
static uint32_t idx_mix_slot (const void *frame, int64_t slot) {
	uint64_t x = (uint64_t)(uintptr_t)frame;
	x ^= (uint64_t)slot * 0x9e3779b97f4a7c15ULL;
	x ^= x >> 33;
	x *= 0xff51afd7ed558ccdULL;
	x ^= x >> 33;
	return (uint32_t)x;
}
static uint32_t idx_mix_text (Text *text) {
	uint32_t h = 2166136261u;
	if (!text) return h;
	h ^= (uint32_t)text->length;
	h *= 16777619u;
	for (size_t i = 0; i < text->length; i++) {
		h ^= text_ch(text, i);
		h *= 16777619u;
	}
	return h;
}
/* Grow a pointer table and zero the new tail. */
static void *idx_grow (void *ptr, int *cap, int need, size_t elem) {
	if (need <= *cap) return ptr;
	int next = *cap ? *cap : 256;
	while (next < need) next *= 2;
	void *grown = realloc(ptr, (size_t)next * elem);
	if (!grown) ally_fatal("ally: out of memory");
	memset((char *)grown + (size_t)*cap * elem, 0, (size_t)(next - *cap) * elem);
	*cap = next;
	return grown;
}
/* Open-address table of record indexes. Empty slots are -1. */
static void idx_tab_fit (int **tab, int *cap, int need) {
	if (*cap && need * 2 <= *cap) return;
	int next = *cap ? *cap * 2 : 512;
	while (need * 2 > next) next *= 2;
	int *grown = malloc((size_t)next * sizeof(int));
	if (!grown) ally_fatal("ally: out of memory");
	for (int i = 0; i < next; i++) grown[i] = -1;
	free(*tab);
	*tab = grown;
	*cap = next;
}
static int idx_tab_get (int *tab, int cap, uint32_t hash, int (*same) (int, void *), void *key) {
	if (!tab || !cap) return -1;
	uint32_t mask = (uint32_t)cap - 1;
	for (uint32_t i = hash & mask;; i = (i + 1) & mask) {
		int at = tab[i];
		if (at < 0) return -1;
		if (same(at, key)) return at;
	}
}
static void idx_tab_put (int *tab, int cap, uint32_t hash, int at) {
	uint32_t mask = (uint32_t)cap - 1;
	for (uint32_t i = hash & mask;; i = (i + 1) & mask) {
		if (tab[i] < 0) {
			tab[i] = at;
			return;
		}
	}
}

/* Await analysis. A value that cannot be a promise does not need an await check.
   A function suspends only when an await operand may be a promise. A call returns
   a promise only when that function can suspend; otherwise the call returns the
   function result, which itself may or may not be a promise. */
static Node **await_fn;
static int *await_suspends, *await_returns_promise, await_fn_n, await_fn_cap;
static Node **await_bind_frame;
static int64_t *await_bind_slot;
static int *await_bind_maybe, *await_bind_param, await_bind_n, await_bind_cap;
static Node **await_bind_fn;
static int await_analyzing, await_none;
static int *await_fn_tab, await_fn_tab_cap;
static int *await_bind_tab, await_bind_tab_cap;

typedef struct { Node *fn; } AwaitFnKey;
typedef struct { Node *frame; int64_t slot; } AwaitBindKey;

static int await_fn_same (int at, void *key) {
	return await_fn[at] == ((AwaitFnKey *)key)->fn;
}
static int await_bind_same (int at, void *key) {
	AwaitBindKey *k = key;
	return await_bind_frame[at] == k->frame && await_bind_slot[at] == k->slot;
}

/* Grow the await function and binding tables. */
static void await_fn_room (void) {
	if (await_fn_n < await_fn_cap) return;
	int old = await_fn_cap, need = await_fn_n + 1;
	await_fn = idx_grow(await_fn, &await_fn_cap, need, sizeof(Node *));
	await_suspends = realloc(await_suspends, (size_t)await_fn_cap * sizeof(int));
	await_returns_promise = realloc(await_returns_promise, (size_t)await_fn_cap * sizeof(int));
	if (!await_suspends || !await_returns_promise) ally_fatal("ally: out of memory");
	if (await_fn_cap > old) {
		memset(await_suspends + old, 0, (size_t)(await_fn_cap - old) * sizeof(int));
		memset(await_returns_promise + old, 0, (size_t)(await_fn_cap - old) * sizeof(int));
	}
}
static void await_bind_room (void) {
	if (await_bind_n < await_bind_cap) return;
	int need = await_bind_n + 1, old = await_bind_cap;
	await_bind_frame = idx_grow(await_bind_frame, &await_bind_cap, need, sizeof(Node *));
	await_bind_slot = realloc(await_bind_slot, (size_t)await_bind_cap * sizeof(int64_t));
	await_bind_maybe = realloc(await_bind_maybe, (size_t)await_bind_cap * sizeof(int));
	await_bind_param = realloc(await_bind_param, (size_t)await_bind_cap * sizeof(int));
	await_bind_fn = realloc(await_bind_fn, (size_t)await_bind_cap * sizeof(Node *));
	if (!await_bind_slot || !await_bind_maybe || !await_bind_param || !await_bind_fn) ally_fatal("ally: out of memory");
	if (await_bind_cap > old) {
		memset(await_bind_slot + old, 0, (size_t)(await_bind_cap - old) * sizeof(int64_t));
		memset(await_bind_maybe + old, 0, (size_t)(await_bind_cap - old) * sizeof(int));
		memset(await_bind_param + old, 0, (size_t)(await_bind_cap - old) * sizeof(int));
		memset(await_bind_fn + old, 0, (size_t)(await_bind_cap - old) * sizeof(Node *));
	}
}
static void await_fn_rehash (void) {
	idx_tab_fit(&await_fn_tab, &await_fn_tab_cap, await_fn_n + 1);
	for (int i = 0; i < await_fn_tab_cap; i++) await_fn_tab[i] = -1;
	for (int i = 0; i < await_fn_n; i++) idx_tab_put(await_fn_tab, await_fn_tab_cap, idx_mix_ptr(await_fn[i]), i);
}
static void await_bind_rehash (void) {
	idx_tab_fit(&await_bind_tab, &await_bind_tab_cap, await_bind_n + 1);
	for (int i = 0; i < await_bind_tab_cap; i++) await_bind_tab[i] = -1;
	for (int i = 0; i < await_bind_n; i++) idx_tab_put(await_bind_tab, await_bind_tab_cap, idx_mix_slot(await_bind_frame[i], await_bind_slot[i]), i);
}

/* The index of a function in the await table, or -1. */
static int await_fn_find (Node *fn) {
	AwaitFnKey key = {fn};
	return idx_tab_get(await_fn_tab, await_fn_tab_cap, idx_mix_ptr(fn), await_fn_same, &key);
}

/* The index of a binding in the await table, or -1. */
static int await_bind_find (Node *frame, int64_t slot) {
	AwaitBindKey key = {frame, slot};
	return idx_tab_get(await_bind_tab, await_bind_tab_cap, idx_mix_slot(frame, slot), await_bind_same, &key);
}

/* Find or create the await-table entry for an identifier. 0 when the identifier cannot be recorded. */
static int await_bind_of (Node *id, int *out) {
	if (!id || id->token != token_identifier) return 0;
	Node *frame = NULL;
	int64_t slot = id->index;
	/* Top-level declarations and their global uses share one slot. A use is marked
	   global; the declaration still sits on the program frame with state 0. */
	if (id->global || (id->frame && id->frame->state == 0 && !id->state)) {
		slot = id->global ? id->value : id->index;
	} else {
		frame = id->target ? id->target : id->frame;
		if (!frame) return 0;
	}
	int i = await_bind_find(frame, slot);
	if (i < 0) {
		await_bind_room();
		i = await_bind_n++;
		await_bind_frame[i] = frame;
		await_bind_slot[i] = slot;
		await_bind_maybe[i] = 1;
		await_bind_param[i] = 0;
		await_bind_fn[i] = NULL;
		if (await_bind_n * 2 > await_bind_tab_cap) await_bind_rehash();
		else idx_tab_put(await_bind_tab, await_bind_tab_cap, idx_mix_slot(frame, slot), i);
	}
	*out = i;
	return 1;
}

/* Drop expression wrappers that only hold one child. */
static Node *await_unwrap (Node *n) {
	while (n && n->token == token_expression && n->value != token_operator && n->child_kind == CHILD_NODES
			&& n->child.nodes && n->child.nodes->length == 1) n = n->child.nodes->items[0];
	return n;
}

/* Whether a value cannot be a promise, so an await of it need not suspend. */
static int never_promise (Node *n);

/* Whether a call returns a value that cannot be a promise. */
static int call_never_promise (Node *n) {
	n = await_unwrap(n);
	if (!n || n->token != token_expression || n->value != token_operator || n->props != token_expression
			|| n->child_kind != CHILD_NODES || !n->child.nodes) return 0;
	Node *callee = await_unwrap(nodes_get(n->child.nodes, 0));
	int b = -1;
	if (!callee || !await_bind_of(callee, &b) || !await_bind_fn[b]) return 0;
	int f = await_fn_find(await_bind_fn[b]);
	if (f < 0) return 0;
	return !await_suspends[f] && !await_returns_promise[f];
}

/* Whether an operator always produces a value that cannot be a promise. */
static int primitive_op (int64_t op) {
	switch (op) {
		case token_addition: case token_subtract: case token_multiply: case token_division:
		case token_modulous: case token_exponent:
		case token_bitwise_or: case token_bitwise_xor: case token_bitwise_and:
		case token_shift_arithmetic_left: case token_shift_arithmetic_right:
		case token_shift_logical_left: case token_shift_logical_right:
		case token_compare: case token_uncompare: case token_deep_compare: case token_deep_uncompare:
		case token_less_than: case token_greater_than: case token_equal_less_than: case token_equal_greater_than:
		case token_logical_not: case token_bitwise_not: case token_void: case token_typeof:
		case token_sizeof: case token_keyof: case token_instanceof: case token_in: case token_of:
		case token_increment: case token_decrement:
			return 1;
		default:
			return 0;
	}
}

/* Values that cannot be a promise. */
static int never_promise (Node *n) {
	n = await_unwrap(n);
	if (!n) return 0;
	if (n->token == token_expression && n->value == token_operator && n->props == token_await) return 1;
	if (flt_is_number(n) || is_int_id(n) || is_flt_id(n) || is_int_expr(n)) return 1;
	if (n->token == token_literal) {
		int64_t kind = n->value;
		if (kind == token_identifier || kind == token_variable) kind = n->props;
		if (kind == token_string || kind == token_regex || kind == token_null || kind == token_true || kind == token_false || kind == token_function) return 1;
	}
	if (n->token == token_membership || n->token == token_subroutine) return 1;
	if (n->token == token_identifier) {
		int b = -1;
		if (is_int_id(n) || is_flt_id(n)) return 1;
		if (await_analyzing && await_bind_of(n, &b) && !await_bind_maybe[b]) return 1;
	}
	if (n->token == token_expression && n->value == token_operator && n->child_kind == CHILD_NODES && n->child.nodes) {
		if (n->props == token_expression) return call_never_promise(n);
		if (primitive_op(n->props)) return 1;
		if ((n->props == token_assignment || n->props == token_initialize) && n->child.nodes->length > 1)
			return never_promise(n->child.nodes->items[1]);
		if (n->props == token_logical_and || n->props == token_logical_or || n->props == token_logical_null)
			return n->child.nodes->length > 1 && never_promise(n->child.nodes->items[0]) && never_promise(n->child.nodes->items[1]);
		if (n->props == token_logical_if && n->child.nodes->length > 1) {
			Node *arms = n->child.nodes->items[1];
			if (arms && arms->child_kind == CHILD_NODES && arms->child.nodes && arms->child.nodes->length > 1)
				return never_promise(arms->child.nodes->items[0]) && never_promise(arms->child.nodes->items[1]);
		}
	}
	return 0;
}

/* Collect functions and bindings, and note which names are stored from a function literal. */
static void await_collect (Node *n) {
	if (!n) return;
	if (n->token == token_literal && n->value == token_function) {
		{
			await_fn_room();
			await_fn[await_fn_n] = n;
			await_suspends[await_fn_n] = 1;
			await_returns_promise[await_fn_n] = 1;
			if (await_fn_n * 2 + 2 > await_fn_tab_cap) {
				await_fn_n++;
				await_fn_rehash();
			} else {
				idx_tab_put(await_fn_tab, await_fn_tab_cap, idx_mix_ptr(n), await_fn_n);
				await_fn_n++;
			}
		}
		if (n->child_kind == CHILD_NODES && n->child.nodes && n->child.nodes->length) {
			Node *params = n->child.nodes->items[0];
			if (params && params->child_kind == CHILD_NODES && params->child.nodes) {
				for (size_t i = 0; i < params->child.nodes->length; i++) {
					Node *p = params->child.nodes->items[i];
					int b = -1;
					if (p && await_bind_of(p, &b)) {
						await_bind_param[b] = 1;
						await_bind_maybe[b] = !(p->declared == token_integer || p->declared == token_float);
					}
				}
			}
		}
	}
	if (n->token == token_identifier) {
		int b = -1;
		await_bind_of(n, &b);
	}
	if (n->token == token_expression && n->value == token_operator
			&& (n->props == token_assignment || n->props == token_initialize)
			&& n->child_kind == CHILD_NODES && n->child.nodes && n->child.nodes->length > 1) {
		Node *lhs = await_unwrap(n->child.nodes->items[0]);
		Node *rhs = await_unwrap(n->child.nodes->items[1]);
		int b = -1;
		if (lhs && await_bind_of(lhs, &b) && rhs && rhs->token == token_literal && rhs->value == token_function) {
			if (await_bind_fn[b] && await_bind_fn[b] != rhs) await_bind_fn[b] = NULL;
			else await_bind_fn[b] = rhs;
		} else if (lhs && await_bind_of(lhs, &b)) {
			await_bind_fn[b] = NULL;
		}
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) await_collect(n->child.nodes->items[i]);
	}
}

/* Whether the tree contains a return, and set *maybe when a returned value may be a promise. */
static int returns_in (Node *node, int skip_functions, int *maybe) {
	if (!node) return 0;
	if (skip_functions && node->token == token_literal && node->value == token_function) return 0;
	if (node->token == token_statement && node->value == token_return) {
		Node *expr = node->child_kind == CHILD_NODES && node->child.nodes && node->child.nodes->length
			? node->child.nodes->items[0] : NULL;
		if (expr && !never_promise(expr)) *maybe = 1;
		return 1;
	}
	int found = 0;
	if (node->child_kind == CHILD_NODES && node->child.nodes) {
		for (size_t i = 0; i < node->child.nodes->length; i++)
			found |= returns_in(node->child.nodes->items[i], 1, maybe);
	}
	return found;
}

/* Whether a function can return a promise. */
static int body_returns_promise (Node *fn) {
	if (!fn || fn->child_kind != CHILD_NODES || !fn->child.nodes || fn->child.nodes->length < 2) return 1;
	Node *body = fn->child.nodes->items[1];
	int maybe = 0;
	returns_in(body, 0, &maybe);
	if (maybe) return 1;
	if (!body || body->child_kind != CHILD_NODES || !body->child.nodes || !body->child.nodes->length) return 0;
	Node *last = body->child.nodes->items[body->child.nodes->length - 1];
	if (last && last->token == token_statement && (last->value == token_return || last->value == token_throw)) return 0;
	return !never_promise(last);
}

/* Mark bindings that are stored a value that may be a promise. */
static void await_stores (Node *n, int skip_functions) {
	if (!n) return;
	if (skip_functions && n->token == token_literal && n->value == token_function) return;
	if (n->token == token_expression && n->value == token_operator
			&& n->child_kind == CHILD_NODES && n->child.nodes && n->child.nodes->length > 1) {
		Node *lhs = await_unwrap(n->child.nodes->items[0]);
		int b = -1;
		if (lhs && lhs->token == token_identifier && await_bind_of(lhs, &b)) {
			if (n->props == token_assignment || n->props == token_initialize) {
				if (!never_promise(n->child.nodes->items[1])) await_bind_maybe[b] = 1;
			} else if (n->props == token_assignment_addition || n->props == token_assignment_subtract
					|| n->props == token_assignment_division || n->props == token_assignment_modulous
					|| n->props == token_assignment_bitwise_or || n->props == token_assignment_bitwise_xor
					|| n->props == token_assignment_bitwise_and || n->props == token_assignment_multiply
					|| n->props == token_assignment_exponent || n->props == token_assignment_shift_arithmetic_left
					|| n->props == token_assignment_shift_arithmetic_right || n->props == token_assignment_shift_logical_left
					|| n->props == token_assignment_shift_logical_right || n->props == token_assignment_optional
					|| n->props == token_increment || n->props == token_decrement) {
				/* numeric updates produce numbers */
			} else if (n->props < 0) {
				await_bind_maybe[b] = 1;
			}
		}
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) await_stores(n->child.nodes->items[i], 1);
	}
}

/* Record which functions suspend and which bindings may hold a promise. */
static void await_analyze (Node *program) {
	await_fn_n = 0;
	await_bind_n = 0;
	await_none = !(program->subtree_flags & HAS_AWAIT);
	await_analyzing = 0;
	if (await_none) return;
	await_analyzing = 1;
	await_fn_rehash();
	await_bind_rehash();
	await_collect(program);
	for (int pass = 0;; pass++) {
		for (int b = 0; b < await_bind_n; b++) {
			if (await_bind_param[b]) continue;
			await_bind_maybe[b] = 0;
		}
		await_stores(program, 0);
		int changed = 0;
		for (int f = 0; f < await_fn_n; f++) {
			int suspends = suspends_in(await_fn[f], 0);
			/* A suspending call returns a promise. Otherwise the call returns the function result. */
			int returns_promise = suspends ? 1 : body_returns_promise(await_fn[f]);
			if (suspends != await_suspends[f] || returns_promise != await_returns_promise[f]) changed = 1;
			await_suspends[f] = suspends;
			await_returns_promise[f] = returns_promise;
		}
		if (!changed && pass) break;
	}
}

/* Whether this function, or this tree, can suspend at an await. */
static int node_suspends (Node *node) {
	if (await_none) return 0;
	int f = await_fn_find(node);
	if (f >= 0) return await_suspends[f];
	return suspends_in(node, 0);
}

/* the C operation a op b on i64 operands */
static Text *int_apply (const char *op, Text *a, Text *b) {
	Buf buf = buf_new();
	if (!strcmp(op, "/") || !strcmp(op, "%")) {
		put(&buf, *op == '/' ? "int_div(" : "int_mod(");
		put_text(&buf, a);
		put(&buf, ",");
		put_text(&buf, b);
		put(&buf, ")");
	} else if (!strcmp(op, "<<") || !strcmp(op, ">>>")) {
		put(&buf, "(i64)((u64)(");
		put_text(&buf, a);
		put(&buf, *op == '<' ? ")<<((" : ")>>((");
		put_text(&buf, b);
		put(&buf, ")&63))");
	} else if (!strcmp(op, ">>")) {
		put(&buf, "((");
		put_text(&buf, a);
		put(&buf, ")>>((");
		put_text(&buf, b);
		put(&buf, ")&63))");
	} else if (*op == '+' || *op == '-' || *op == '*') {
		put(&buf, "(i64)((u64)(");
		put_text(&buf, a);
		put(&buf, ")");
		put(&buf, op);
		put(&buf, "(u64)(");
		put_text(&buf, b);
		put(&buf, "))");
	} else {
		put(&buf, "((");
		put_text(&buf, a);
		put(&buf, ")");
		put(&buf, op);
		put(&buf, "(");
		put_text(&buf, b);
		put(&buf, "))");
	}
	return finish(&buf);
}

/* any expression as a C i64: int pieces directly, flt by saturating truncation, anything else through
   its value */
static Text *compile_int_expr_in (Node *n, Node *frame, int64_t stack, int64_t index);
static Text *compile_int_expr (Node *n, Node *frame, int64_t stack, int64_t index) {
	Buf *saved = emit_sink;
	emit_sink = NULL;
	Text *out = compile_int_expr_in(n, frame, stack, index);
	emit_sink = saved;
	return emit_done(out);
}
static Text *compile_int_expr_in (Node *n, Node *frame, int64_t stack, int64_t index) {
	int64_t v;
	char num[32];
	if (!n) return emit_done(text_ascii("0LL"));
	if (is_int_id(n)) {
		Buf buf = buf_new();
		put(&buf, "({");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_identifier_prologue(0, n, frame, stack, n->index);emit_sink=emit_inner;}
		put(&buf, flt_in_object(n, frame) ? "any_to_int(*pax);})" : "*pax;})");
		return finish(&buf);
	}
	if (int_literal(n, &v)) {
		snprintf(num, sizeof(num), "(%lldLL)", (long long)v);
		return emit_done(text_ascii(num));
	}
	if (n->token == token_operator && (n->props == token_subtract || n->props == token_addition)) return emit_done(text_ascii("0LL"));
	if (int_cast(n)) return compile_int_expr_in(nodes_get(n->child.nodes, 1), frame, stack, index);
	if (is_flt_expr(n)) {
		Buf buf = buf_new();
		put(&buf, "f64_to_int(");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_flt_expr(n, frame, stack, index);emit_sink=emit_inner;}
		put(&buf, ")");
		return finish(&buf);
	}
	int typed = 0;
	if (n->token == token_expression && n->child_kind == CHILD_NODES && n->child.nodes && int_ok(n, &typed)) {
		if (n->value != token_operator) return compile_int_expr_in(n->child.nodes->items[0], frame, stack, index);
		return int_apply(int_operator(n->props), compile_int_expr_in(nodes_get(n->child.nodes, 0), frame, stack, index),
			compile_int_expr_in(nodes_get(n->child.nodes, 1), frame, stack, index));
	}
	Buf buf = buf_new();
	put(&buf, "({");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(0, n, frame, stack, index);emit_sink=emit_inner;}
	put(&buf, "any_to_int(rax);})");
	return finish(&buf);
}

/* assignments to an int variable, and int comparisons and arithmetic; NULL when the operation is not one */
static Text *compile_int_operator (int64_t value, Node *lhs, Node *rhs, int used, Node *frame, int64_t stack, int64_t index) {
	Buf *emit_saved = emit_sink;
	emit_sink = NULL;
	if (is_int_id(lhs) && (!lhs->types || node_req(frame)->types != token_subroutine)) {
		int boxed = flt_in_object(lhs, frame);
		const char *load = boxed ? "any_to_int(*pax)" : "*pax";
		const char *aop = value == token_initialize || value == token_assignment ? "" : int_assign_operator(value);
		Text *rhs_code = NULL;
		if (value == token_increment || value == token_decrement) {
			aop = value == token_increment ? "+" : "-";
			rhs_code = text_ascii("1LL");
		} else if (aop) {
			rhs_code = compile_int_expr(rhs, frame, stack, index);
		}
		if (aop) {
			Buf buf = buf_new();
			put(&buf, "{i64 _iv=");
			put_text(&buf, rhs_code);
			put(&buf, ";");
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_identifier_prologue(0, lhs, frame, stack, lhs->index);emit_sink=emit_inner;}
			if (*aop) {
				put(&buf, "_iv=");
				put_text(&buf, int_apply(aop, text_ascii(load), text_ascii("_iv")));
				put(&buf, ";");
			}
			put(&buf, boxed ? "*pax=int_to_any(_iv);" : "*pax=_iv;");
			if (used) put(&buf, "rax=int_to_any(_iv);");
			put(&buf, "}");
			return emit_leave(emit_saved, finish(&buf));
		}
	}
	int lt = 0, rt = 0;
	if (!int_ok(lhs, &lt) || !int_ok(rhs, &rt) || !(lt || rt)) return emit_leave(emit_saved, NULL);
	const char *cmp = NULL;
	switch (value) {
		case token_less_than: cmp = "<"; break;
		case token_equal_less_than: cmp = "<="; break;
		case token_greater_than: cmp = ">"; break;
		case token_equal_greater_than: cmp = ">="; break;
		case token_compare: cmp = "=="; break;
		case token_uncompare: cmp = "!="; break;
	}
	Buf buf = buf_new();
	if (cmp) {
		put(&buf, "{i64 _il=");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_int_expr(lhs, frame, stack, index);emit_sink=emit_inner;}
		put(&buf, ";i64 _ir=");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_int_expr(rhs, frame, stack, index);emit_sink=emit_inner;}
		put(&buf, ";rax=var_to_any(_il");
		put(&buf, cmp);
		put(&buf, "_ir);}");
		return emit_leave(emit_saved, finish(&buf));
	}
	const char *op = int_operator(value);
	if (!op) return emit_leave(emit_saved, NULL);
	put(&buf, "{i64 _il=");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_int_expr(lhs, frame, stack, index);emit_sink=emit_inner;}
	put(&buf, ";i64 _ir=");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_int_expr(rhs, frame, stack, index);emit_sink=emit_inner;}
	put(&buf, ";rax=int_to_any(");
	put_text(&buf, int_apply(op, text_ascii("_il"), text_ascii("_ir")));
	put(&buf, ");}");
	return emit_leave(emit_saved, finish(&buf));
}

/* ------------------------------------------------------------------ fast loops

   A while or for loop whose condition, step and body only assign int variables, plain variables and
   array elements, nested loops and ifs of the same kind included, has a second copy that runs on C
   locals: each variable is loaded before it and stored back after, and each array's elements and length
   are cached. Every
   expression in it is evaluated as the general copy evaluates it, int parts as C i64 and the rest with
   the same runtime operators on values, so the two copies agree. Its guard checks that each array
   variable holds an array of values; otherwise the general copy runs. The copy calls no user code, so
   nothing else sees those variables while it runs. An element access past the cached length takes the
   general element path, which may grow an array, so the copy reloads every array after a write there.

   When every array holds raw integers, or is empty and so can, a raw copy runs instead: it keeps integer
   elements as raw coefficients and converts them only where a value is needed. A write of anything else,
   or past the end other than growing at it, turns the arrays back into arrays of values, does that write
   as the general copy does, and jumps to the same point in the copy for arrays of values. */

#define LOOP_VARS 128
#define LOOP_FRAMES 64
static Text *lf_place[LOOP_VARS];
/* lf_array: 0 an int held raw, 1 an array, 2 a plain variable held as a value */
static int lf_array[LOOP_VARS], lf_inner[LOOP_VARS];
static int lf_n, lf_live;
static int64_t lf_stack;
static int64_t lf_frames[LOOP_FRAMES];
static int lf_nframes, lf_full;
static int64_t lf_id, lf_counter, lf_tmp;
/* lf_raw: generating the raw copy; lf_site: the element writes so far in the copy being generated */
static int lf_raw;
static int dg_seq;
static int64_t lf_site;
static int lf_bool[LOOP_VARS];
static Text *lf_dispatch;

/* Collect the named stack frames used inside a loop. */
static void lf_collect_frames (Node *n) {
	if (!n) return;
	if (n->frame_name) {
		if (lf_nframes == LOOP_FRAMES) lf_full = 1;
		else lf_frames[lf_nframes++] = n->frame_name;
	}
	if (n->child_kind != CHILD_NODES || !n->child.nodes) return;
	for (size_t i = 0; i < n->child.nodes->length; i++) lf_collect_frames(n->child.nodes->items[i]);
}

/* Inner loop frames live only inside the general copy. A fast copy that runs a certified
   region declares those frames itself and spills the live locals into them. */
static void lf_declare_inner_frames (Buf *buf, Node *n) {
	(void)n;
	for (int f = 0; f < lf_nframes; f++) {
		int64_t name = lf_frames[f], top = -1;
		int seen = 0;
		for (int g = 0; g < f; g++) if (lf_frames[g] == name) seen = 1;
		if (seen) continue;
		for (int k = 0; k < lf_n; k++) {
			Text *place = lf_place[k];
			if (!lf_inner[k] || !place || place->length < 4 || text_ch(place, 0) != 'f') continue;
			int64_t got = 0;
			size_t i = 1;
			while (i < place->length && text_ch(place, i) >= '0' && text_ch(place, i) <= '9') got = got * 10 + (text_ch(place, i++) - '0');
			if (got != name || i >= place->length || text_ch(place, i) != '[') continue;
			int64_t slot = 0;
			for (i++; i < place->length && text_ch(place, i) >= '0' && text_ch(place, i) <= '9'; i++) slot = slot * 10 + (text_ch(place, i) - '0');
			if (slot > top) top = slot;
		}
		if (top < 0) continue;
		put(buf, "i64 f");
		put_i64(buf, name);
		put(buf, "[");
		put_i64(buf, top + 1);
		put(buf, "]={0};");
	}
}

typedef struct {
	Text *place[LOOP_VARS];
	int array[LOOP_VARS], inner[LOOP_VARS], boolean[LOOP_VARS];
	int64_t frames[LOOP_FRAMES];
	int n, nframes, full, live, raw;
	int64_t id, stack, site;
} LfSave;

/* Copy the fast-loop tables so a nested certified region can restore them. */
static void lf_save (LfSave *s) {
	memcpy(s->place, lf_place, sizeof lf_place);
	memcpy(s->array, lf_array, sizeof lf_array);
	memcpy(s->inner, lf_inner, sizeof lf_inner);
	memcpy(s->boolean, lf_bool, sizeof lf_bool);
	memcpy(s->frames, lf_frames, sizeof lf_frames);
	s->n = lf_n; s->nframes = lf_nframes; s->full = lf_full; s->live = lf_live; s->raw = lf_raw;
	s->id = lf_id; s->stack = lf_stack; s->site = lf_site;
}

/* Restore the fast-loop tables saved by lf_save. */
static void lf_restore (LfSave *s) {
	memcpy(lf_place, s->place, sizeof lf_place);
	memcpy(lf_array, s->array, sizeof lf_array);
	memcpy(lf_inner, s->inner, sizeof lf_inner);
	memcpy(lf_bool, s->boolean, sizeof lf_bool);
	memcpy(lf_frames, s->frames, sizeof lf_frames);
	lf_n = s->n; lf_nframes = s->nframes; lf_full = s->full; lf_live = s->live; lf_raw = s->raw;
	lf_id = s->id; lf_stack = s->stack; lf_site = s->site;
}

/* the slot of a variable addressed directly (ars[N], arv[N] or fK[N]) as C text, or NULL; *frame_name
   is K for a stack frame, else 0 */
static Text *lf_slot (Node *n, Node *frame, int64_t *frame_name) {
	Buf *emit_saved = emit_sink;
	emit_sink = NULL;
	if (!n || n->token != token_identifier || n->self) {emit_sink = emit_saved; return NULL;}
	Text *p = compile_identifier_prologue(0, n, frame, 0, n->index);
	char s[64];
	if (p->length < 9 || p->length >= sizeof(s)) {emit_sink = emit_saved; return NULL;}
	for (size_t i = 0; i < p->length; i++) s[i] = (char)text_ch(p, i);
	s[p->length] = 0;
	if (strncmp(s, "pax=&", 5) || s[p->length - 1] != ';' || s[p->length - 2] != ']') {emit_sink = emit_saved; return NULL;}
	for (size_t i = 5; i < p->length - 1; i++) if (s[i] == ';' || s[i] == '(' || s[i] == '>') {emit_sink = emit_saved; return NULL;}
	*frame_name = 0;
	if (s[5] == 'f') for (size_t i = 6; s[i] >= '0' && s[i] <= '9'; i++) *frame_name = *frame_name * 10 + (s[i] - '0');
	s[p->length - 1] = 0;
	emit_sink = emit_saved;
	return text_ascii(s + 5);
}

/* the C local of a variable, registered while checking; -1 when it does not fit */
static int lf_var (Node *n, Node *frame, int array) {
	int64_t name;
	Text *place = lf_slot(n, frame, &name);
	if (!place) return -1;
	for (int i = 0; i < lf_n; i++) {
		if (text_equal(lf_place[i], place)) return lf_array[i] == array ? i : -1;
	}
	if (lf_n == LOOP_VARS) return -1;
	int inner = 0;
	for (int i = 0; i < lf_nframes; i++) if (name && lf_frames[i] == name) inner = 1;
	if (inner && array == 1) return -1;
	lf_place[lf_n] = place;
	lf_array[lf_n] = array;
	lf_inner[lf_n] = inner;
	return lf_n++;
}

/* an int variable held raw, as compile_int_operator assigns it */
static int lf_int_var (Node *n, Node *frame) {
	return is_int_id(n) && !flt_in_object(n, frame) && (!n->types || node_req(frame)->types != token_subroutine)
		&& lf_var(n, frame, 0) >= 0;
}

/* a variable without a type, held as a value */
static int lf_value_var (Node *n, Node *frame) {
	return n && n->token == token_identifier && !is_int_id(n) && !is_flt_id(n) && n->declared != token_integer
		&& n->declared != token_float && (!n->types || node_req(frame)->types != token_subroutine)
		&& lf_var(n, frame, 2) >= 0;
}

/* true, false or null as C text, or NULL */
static const char *lf_constant (Node *n) {
	if (!n || n->token != token_literal) return NULL;
	int64_t kind = n->value == token_identifier || n->value == token_variable ? n->props : n->value;
	if (kind == token_true) return "true";
	if (kind == token_false) return "false";
	if (kind == token_null || (kind == token_number && n->literal_exact == 2)) return "null";
	return NULL;
}

/* the runtime operator the general copy applies to two values */
static const char *lf_operator (int64_t op) {
	switch (op) {
		case token_addition: return "any_to_add";
		case token_subtract: return "any_to_sub";
		case token_multiply: return "any_to_mul";
		case token_division: return "any_to_div";
		case token_modulous: return "any_to_mod";
		case token_bitwise_or: return "any_to_nor";
		case token_bitwise_xor: return "any_to_xor";
		case token_bitwise_and: return "any_to_and";
		case token_shift_arithmetic_left: return "any_to_sal";
		case token_shift_arithmetic_right: return "any_to_sar";
		case token_shift_logical_left: return "any_to_sll";
		case token_shift_logical_right: return "any_to_slr";
		case token_compare: return "any_to_cmp";
		case token_uncompare: return "any_to_ump";
		case token_less_than: return "any_to_ltn";
		case token_greater_than: return "any_to_gtn";
		case token_equal_less_than: return "any_to_lte";
		case token_equal_greater_than: return "any_to_gte";
		default: return NULL;
	}
}

/* The C comparison operator for a token, or NULL. */
static const char *lf_compare (int64_t op) {
	switch (op) {
		case token_less_than: return "<";
		case token_equal_less_than: return "<=";
		case token_greater_than: return ">";
		case token_equal_greater_than: return ">=";
		case token_compare: return "==";
		case token_uncompare: return "!=";
		default: return NULL;
	}
}

/* The runtime operator a compound assignment applies, or NULL. */
static const char *lf_compound (int64_t op) {
	switch (op) {
		case token_assignment_addition: return lf_operator(token_addition);
		case token_assignment_subtract: return lf_operator(token_subtract);
		case token_assignment_multiply: return lf_operator(token_multiply);
		case token_assignment_division: return lf_operator(token_division);
		case token_assignment_modulous: return lf_operator(token_modulous);
		case token_assignment_bitwise_and: return lf_operator(token_bitwise_and);
		case token_assignment_bitwise_or: return lf_operator(token_bitwise_or);
		case token_assignment_bitwise_xor: return lf_operator(token_bitwise_xor);
		case token_assignment_shift_arithmetic_left: return lf_operator(token_shift_arithmetic_left);
		case token_assignment_shift_arithmetic_right: return lf_operator(token_shift_arithmetic_right);
		case token_assignment_shift_logical_left: return lf_operator(token_shift_logical_left);
		case token_assignment_shift_logical_right: return lf_operator(token_shift_logical_right);
		default: return NULL;
	}
}

/* Whether an expression can be evaluated as a C i64 in a fast loop. */
static int lf_int_ok (Node *n, Node *frame);
/* Whether an expression can be evaluated as a value in a fast loop. */
static int lf_value_ok (Node *n, Node *frame);

/* an operator expression the general copy compiles as int (compile_int_operator) */
static int lf_typed (Node *n) {
	int lt = 0, rt = 0;
	return n->token == token_expression && n->value == token_operator && n->child_kind == CHILD_NODES && n->child.nodes
		&& (int_operator(n->props) || lf_compare(n->props))
		&& int_ok(nodes_get(n->child.nodes, 0), &lt) && int_ok(nodes_get(n->child.nodes, 1), &rt) && (lt || rt);
}

/* an element a[i] of a plain variable a with an int index, which the general copy reads with any_to_idx_i */
static int lf_element_ok (Node *n, Node *frame) {
	int64_t v;
	if (!n || n->token != token_expression || n->value != token_operator) return 0;
	if (n->props != token_membership && n->props != token_assignment_membership) return 0;
	if (n->child_kind != CHILD_NODES || !n->child.nodes || n->child.nodes->length != 2) return 0;
	Node *a = n->child.nodes->items[0], *i = n->child.nodes->items[1];
	if (!a || a->token != token_identifier || a->declared == token_integer || a->declared == token_float) return 0;
	if (!is_int_expr(i) && !int_literal(i, &v) && !lf_value_ok(i, frame)) return 0;
	return lf_var(a, frame, 1) >= 0 && (lf_int_ok(i, frame) || lf_value_ok(i, frame));
}

/* a proven regex.test call, with receiver and argument list, or 0 */
static int lf_rex_test_of (Node *n, Node **recv, Node **args) {
	if (recv) *recv = NULL;
	if (args) *args = NULL;
	if (!n || n->token != token_expression || n->value != token_operator || n->props != token_expression
			|| n->child_kind != CHILD_NODES || !n->child.nodes || !n->child.nodes->length) return 0;
	Node *callee = n->child.nodes->items[0];
	if (!callee || callee->token != token_expression || callee->value != token_operator
			|| callee->props != token_properties || !callee->child.nodes || callee->child.nodes->length != 2) return 0;
	Node *base = callee->child.nodes->items[0];
	Node *key = callee->child.nodes->items[1];
	Node *arglist = n->child.nodes->length > 1 ? n->child.nodes->items[1] : NULL;
	if (!rex_test_direct(base, key, arglist)) return 0;
	if (recv) *recv = base;
	if (args) *args = arglist;
	return 1;
}

/* a direct type-method call, with its argument list, or NULL */
static Node *lf_method_of (Node *n, Node **args) {
	if (args) *args = NULL;
	if (!n || n->token != token_expression || n->value != token_operator || n->props != token_expression
			|| n->child_kind != CHILD_NODES || !n->child.nodes || !n->child.nodes->length) return NULL;
	Node *callee = n->child.nodes->items[0];
	if (!callee || callee->token != token_method || !callee->child.str) return NULL;
	if (!type_method(callee->props, callee->child.str)) return NULL;
	if (args) *args = n->child.nodes->length > 1 ? n->child.nodes->items[1] : NULL;
	return callee;
}

/* an expression evaluated to a value */
static int lf_value_ok (Node *n, Node *frame) {
	if (!n) return 0;
	if (lf_constant(n)) return 1;
	if (n->scalar && n->token == token_literal && n->value == token_regex) return 1;
	if (n->token == token_literal) return n->value == token_number && n->literal_exact == 1;
	if (n->scalar && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) {
			Node *e = n->child.nodes->items[i];
			Node *val = e && e->child.nodes && e->child.nodes->length > 1 ? e->child.nodes->items[1] : e;
			if (!lf_value_ok(val, frame)) return 0;
		}
		return 1;
	}
	if (n->token == token_identifier) return is_int_id(n) ? lf_int_var(n, frame) : lf_value_var(n, frame);
	if (n->token != token_expression || n->child_kind != CHILD_NODES || !n->child.nodes) return 0;
	if (n->value != token_operator) return n->child.nodes->length == 1 && lf_value_ok(n->child.nodes->items[0], frame);
	if (lf_typed(n)) return lf_int_ok(nodes_get(n->child.nodes, 0), frame) && lf_int_ok(nodes_get(n->child.nodes, 1), frame);
	if (lf_element_ok(n, frame)) return 1;
	if (flt_field_key(n) && scar_site(nodes_get(n->child.nodes, 0)) >= 0) return 1;
	if (flt_field_key(n)) return lf_value_ok(nodes_get(n->child.nodes, 0), frame);
	if (n->props == token_expression) {
		Node *sq = flt_sqrt_arg(n);
		if (sq) {
			Node *math = nodes_get(nodes_get(n->child.nodes, 0)->child.nodes, 0);
			if (!math || !math->global || !lf_value_ok(sq, frame)) return 0;
			return 1;
		}
		Node *method_args = NULL;
		if (lf_method_of(n, &method_args)) {
			if (method_args && method_args->child.nodes) {
				for (size_t i = 0; i < method_args->child.nodes->length; i++)
					if (!lf_value_ok(method_args->child.nodes->items[i], frame)) return 0;
			}
			return 1;
		}
		Node *test_recv = NULL, *test_args = NULL;
		if (lf_rex_test_of(n, &test_recv, &test_args)) {
			Node *base = bind_unwrap(test_recv);
			if (!(base && base->token == token_literal && base->value == token_regex) && !lf_value_ok(test_recv, frame)) return 0;
			if (test_args && test_args->child.nodes) {
				for (size_t i = 0; i < test_args->child.nodes->length; i++)
					if (!lf_value_ok(test_args->child.nodes->items[i], frame)) return 0;
			}
			return 1;
		}
		Node *callee = n->child.nodes->items[0], *args = n->child.nodes->length > 1 ? n->child.nodes->items[1] : NULL;
		Node *stable = known_callee(callee);
		if (!stable || !inline_call_ok(stable, args) || !args || !args->child.nodes) return 0;
		for (size_t i = 0; i < args->child.nodes->length; i++) if (!lf_value_ok(args->child.nodes->items[i], frame)) return 0;
		return 1;
	}
	if (int_cast(n)) return lf_value_ok(nodes_get(n->child.nodes, 1), frame);
	if (n->props == token_logical_and || n->props == token_logical_or)
		return lf_value_ok(nodes_get(n->child.nodes, 0), frame) && lf_value_ok(nodes_get(n->child.nodes, 1), frame);
	if (n->props == token_sizeof) {
		Node *arg = nodes_get(n->child.nodes, 1);
		if (!arg) arg = nodes_get(n->child.nodes, 0);
		return lf_value_ok(arg, frame);
	}
	if (!lf_operator(n->props)) return 0;
	return lf_value_ok(nodes_get(n->child.nodes, 0), frame) && lf_value_ok(nodes_get(n->child.nodes, 1), frame);
}

/* an expression evaluated to a C i64, as compile_int_expr evaluates it */
static int lf_int_ok (Node *n, Node *frame) {
	int64_t v;
	int typed = 0;
	if (!n) return 0;
	if (int_literal(n, &v)) return 1;
	if (n->token == token_operator && (n->props == token_subtract || n->props == token_addition)) return 1;
	if (is_int_id(n)) return lf_int_var(n, frame);
	if (int_cast(n)) return lf_int_ok(nodes_get(n->child.nodes, 1), frame);
	if (is_flt_expr(n)) return 0;
	if (n->token == token_expression && n->child_kind == CHILD_NODES && n->child.nodes && int_ok(n, &typed)) {
		if (n->value != token_operator) return lf_int_ok(n->child.nodes->items[0], frame);
		return lf_int_ok(nodes_get(n->child.nodes, 0), frame) && lf_int_ok(nodes_get(n->child.nodes, 1), frame);
	}
	return lf_value_ok(n, frame);
}

/* Whether a while or for statement fits a fast loop. */
static int lf_loop_ok (Node *n);

/* Whether a loop body fits a fast loop. */
static int lf_body_ok (Node *body);
/* while set, a loop with writes the float fast block can take does not count as an lf loop */
static int lf_exclude_float;

/* Whether a statement fits a fast loop. */
static int lf_statement_ok (Node *n, Node *frame) {
	if (!n) return 0;
	if (n->token == token_statement && n->value == token_if) {
		if (n->child_kind != CHILD_NODES || !n->child.nodes || n->child.nodes->length < 2) return 0;
		Node *otherwise = nodes_get(n->child.nodes, 2);
		return lf_value_ok(nodes_get(n->child.nodes, 0), frame) && lf_statement_ok(nodes_get(n->child.nodes, 1), frame)
			&& (!otherwise || lf_statement_ok(otherwise, frame));
	}
	if (n->token == token_statement && n->value == token_else) {
		return n->child_kind == CHILD_NODES && n->child.nodes && n->child.nodes->length == 1
			&& lf_statement_ok(n->child.nodes->items[0], frame);
	}
	if (n->token == token_statement) return lf_loop_ok(n);
	if (n->token == token_subroutine) return lf_body_ok(n);
	if (n->token != token_expression || n->child_kind != CHILD_NODES || !n->child.nodes) return 0;
	if (n->value != token_operator) return n->child.nodes->length == 1 && lf_statement_ok(n->child.nodes->items[0], frame);
	Node *lhs = nodes_get(n->child.nodes, 0), *rhs = nodes_get(n->child.nodes, 1);
	int plain = n->props == token_initialize || n->props == token_assignment;
	if (lhs && lhs->token == token_identifier && !is_int_id(lhs)) {
		if (plain && (scar_fill_here(bind_unwrap(rhs)) || scar_call_fill(rhs))) return lf_value_ok(rhs, frame);
		if (!lf_value_var(lhs, frame)) return 0;
		if (n->props == token_increment || n->props == token_decrement) return 1;
		return (plain || lf_compound(n->props)) && lf_value_ok(rhs, frame);
	}
	if (lhs && lhs->token == token_identifier) {
		if (!lf_int_var(lhs, frame)) return 0;
		if (n->props == token_increment || n->props == token_decrement) return 1;
		return (plain || int_assign_operator(n->props)) && lf_int_ok(rhs, frame);
	}
	if (flt_field_key(lhs)) {
		/* when the fields hold floats, the loop runs the float fast block in place of this copy, which boxes them */
		if (lf_exclude_float && fast_stmt(n, frame)) return 0;
		if (scar_site(nodes_get(lhs->child.nodes, 0)) >= 0 && scar_field(scar_site(nodes_get(lhs->child.nodes, 0)), flt_field_key(lhs)) >= 0)
			return (plain || lf_compound(n->props)) && lf_value_ok(rhs, frame);
		return (plain || lf_compound(n->props)) && lf_value_ok(nodes_get(lhs->child.nodes, 0), frame) && lf_value_ok(rhs, frame);
	}
	if ((!plain && !lf_compound(n->props)) || !lf_element_ok(lhs, frame)) return 0;
	return lf_value_ok(rhs, frame);
}

/* Whether a loop body fits a fast loop. */
static int lf_body_ok (Node *body) {
	if (!body || body->token != token_subroutine || body->child_kind != CHILD_NODES || !body->child.nodes) return 0;
	for (size_t i = 0; i < body->child.nodes->length; i++) {
		if (!lf_statement_ok(body->child.nodes->items[i], body)) return 0;
	}
	return 1;
}

/* a while or for statement that fits */
static int lf_loop_ok (Node *n) {
	if (!n || n->token != token_statement || n->child_kind != CHILD_NODES || !n->child.nodes) return 0;
	if (label_depth || (n->subtree_flags & HAS_LABEL)) return 0;
	NodeList *parts = n->child.nodes;
	if (parts->length < 2 || (parts->length > 2 && parts->items[2])) return 0;
	if (n->value == token_while) return lf_value_ok(parts->items[0], n) && lf_body_ok(parts->items[1]);
	if (n->value != token_for) return 0;
	Node *head = parts->items[0];
	if (!head || head->props != token_separator || head->child_kind != CHILD_NODES || !head->child.nodes) return 0;
	NodeList *entries = head->child.nodes;
	if (entries->length < 2) return 0;
	for (size_t i = 0; i + 2 < entries->length; i++) if (!lf_statement_ok(entries->items[i], n)) return 0;
	return lf_value_ok(entries->items[entries->length - 2], n)
		&& lf_statement_ok(entries->items[entries->length - 1], n) && lf_body_ok(parts->items[1]);
}

/* Write a generated fast-loop name: prefix, the loop id, an underscore, and an index. */
static void put_lf_name (Buf *buf, const char *prefix, int k) {
	put(buf, prefix);
	put_i64(buf, lf_id);
	put(buf, "_");
	put_i64(buf, k);
}

/* The C local of a variable in the fast loop. */
static Text *lf_local (Node *n, Node *frame, int array) {
	Buf buf = buf_new();
	put_lf_name(&buf, "_lv", lf_var(n, frame, array));
	return finish(&buf);
}

/* Reload each cached array's storage and length. */
static Text *lf_reload (void) {
	Buf buf = buf_new();
	for (int k = 0; k < lf_n; k++) {
		if (lf_array[k] != 1) continue;
		put(&buf, "{p64 _lo=any_to_val(");
		put_lf_name(&buf, "_lv", k);
		put(&buf, ",p64);");
		put_lf_name(&buf, "_la", k);
		put(&buf, "=mem_to_get(_lo,p64);");
		put_lf_name(&buf, "_ln", k);
		put(&buf, lf_raw ? "=arr_raw_len(_lo);" : "=len_to_get(_lo,u64);");
		put_lf_name(&buf, "_lc", k);
		put(&buf, "=arr_slot_cap(");
		put_lf_name(&buf, "_la", k);
		put(&buf, ");}");
	}
	return finish(&buf);
}

/* turns every array back into an array of values */
static Text *lf_plain (void) {
	Buf buf = buf_new();
	for (int k = 0; k < lf_n; k++) {
		if (lf_array[k] != 1) continue;
		put_lf_name(&buf, "arr_plain(any_to_val(_lv", k);
		put(&buf, ",p64));");
	}
	return finish(&buf);
}

/* A C i64 expression for a fast-loop value. */
static Text *lf_int (Node *n, Node *frame);
/* A C value expression for a fast-loop operand. */
static Text *lf_value (Node *n, Node *frame);
/* A decimal value expression in the number copy of a fast loop. */
static Text *lf_num_value (Node *n, Node *frame);
/* element i of array k, where i names a C local */
static void put_lf_at (Buf *buf, int k, const char *i) {
	put(buf, "(__builtin_expect((u64)");
	put(buf, i);
	put(buf, "<");
	put_lf_name(buf, "_ln", k);
	put(buf, lf_raw ? ",1)?cof_to_dec(" : ",1)?(");
	put_lf_name(buf, "_la", k);
	put(buf, "[");
	put(buf, i);
	put(buf, "]):idx_get_i(");
	put_lf_name(buf, "_lv", k);
	put(buf, ",");
	put(buf, i);
	put(buf, "))");
}

/* an array index as a C integer: an int expression, or a decimal truncated toward zero */
static Text *lf_index (Node *n, Node *frame) {
	int64_t v;
	if (is_int_expr(n) || int_literal(n, &v) || is_int_id(n)) return lf_int(n, frame);
	Buf buf = buf_new();
	put(&buf, "({i64 _ix=");
	put_text(&buf, lf_value(n, frame));
	put(&buf, ";((_ix&255)==0)?_ix>>8:any_to_int(_ix);})");
	return finish(&buf);
}

/* Read an array element in the fast loop. */
static Text *lf_element (Node *n, Node *frame) {
	int k = lf_var(n->child.nodes->items[0], frame, 1);
	char i[32];
	snprintf(i, sizeof(i), "_li%lld", (long long)lf_tmp++);
	Buf buf = buf_new();
	put(&buf, "({i64 ");
	put(&buf, i);
	put(&buf, "=");
	put_text(&buf, lf_index(n->child.nodes->items[1], frame));
	put(&buf, ";");
	put_lf_at(&buf, k, i);
	put(&buf, ";})");
	return finish(&buf);
}

/* Emit a two-argument runtime call. */
static Text *lf_call (const char *function, Text *a, Text *b) {
	Buf buf = buf_new();
	put(&buf, function);
	put(&buf, "(");
	put_text(&buf, a);
	put(&buf, ",");
	put_text(&buf, b);
	put(&buf, ")");
	return finish(&buf);
}

/* The memo arity of a pure function: 1 or 2, or 0 when it is not memoized. */
static int memo_arity (Node *fn);

/* a pure stable call, expanded into the fast loop with its arguments taken from loop locals */
static Text *lf_inline (Node *n, Node *frame) {
	Node *callee = n->child.nodes->items[0], *args = n->child.nodes->items[1];
	Node *fn = stable_callee(callee);
	Node *params = fn->child.nodes->items[0];
	Node *body = fn->child.nodes->items[1];
	int64_t slots = inline_slot_count(fn);
	int64_t label = call_tmp++;
	Buf buf = buf_new();
	put(&buf, "({i64 _il");
	put_i64(&buf, label);
	put(&buf, "[");
	put_i64(&buf, slots);
	put(&buf, "];");
	for (size_t i = 0; i < params->child.nodes->length; i++) {
		Node *p = params->child.nodes->items[i];
		put(&buf, "_il");
		put_i64(&buf, label);
		put(&buf, "[");
		put_i64(&buf, p->index);
		put(&buf, "]=");
		put_text(&buf, lf_value(args->child.nodes->items[i], frame));
		put(&buf, ";");
		/* fast-loop values are boxed; int and float parameters are stored raw, as compile_inline_call does */
		if (p->declared == token_integer || p->declared == token_float) {
			put(&buf, "_il");
			put_i64(&buf, label);
			put(&buf, "[");
			put_i64(&buf, p->index);
			put(&buf, "]=");
			put(&buf, p->declared == token_integer ? "any_to_int(" : "f64_to_bits(any_to_f64(");
			put(&buf, "_il");
			put_i64(&buf, label);
			put(&buf, "[");
			put_i64(&buf, p->index);
			put(&buf, p->declared == token_integer ? "]);" : "]));");
		}
	}
	int arity = memo_arity(fn);
	int64_t fid = fun_lookup(fn);
	if (arity) {
		Node *params = fn->child.nodes->items[0];
		put(&buf, "i64 _mr");
		put_i64(&buf, label);
		put(&buf, ";if(memo_load(");
		put_i64(&buf, fid);
		put(&buf, ",_il");
		put_i64(&buf, label);
		put(&buf, "[");
		put_i64(&buf, params->child.nodes->items[0]->index);
		put(&buf, "],");
		if (arity == 2) {
			put(&buf, "_il");
			put_i64(&buf, label);
			put(&buf, "[");
			put_i64(&buf, params->child.nodes->items[1]->index);
			put(&buf, "]");
		} else put(&buf, "0");
		put(&buf, ",");
		put_i64(&buf, arity);
		put(&buf, ",&_mr");
		put_i64(&buf, label);
		put(&buf, "))rax=_mr");
		put_i64(&buf, label);
		put(&buf, ";else{");
	}
	Node *outer_fn = inline_fn;
	int64_t outer_slot = inline_slot, outer_label = inline_label;
	inline_fn = fn;
	inline_slot = label;
	inline_label = label;
	inline_active[inline_depth++] = fn;
	int64_t need = inline_stack_need(body, 0);
	if (need > 0) {
		put(&buf, "p64 _iv");
		put_i64(&buf, label);
		put(&buf, "=arv;i64 _ia");
		put_i64(&buf, label);
		put(&buf, "[");
		put_i64(&buf, need);
		put(&buf, "];arv=_ia");
		put_i64(&buf, label);
		put(&buf, ";");
	}
	put(&buf, "{");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(token_expression, body, fn, 0, 0);emit_sink=emit_inner;}
	put(&buf, "}_ie");
	put_i64(&buf, label);
	put(&buf, ":;");
	if (need > 0) {
		put(&buf, "arv=_iv");
		put_i64(&buf, label);
		put(&buf, ";");
	}
	inline_depth--;
	inline_fn = outer_fn;
	inline_slot = outer_slot;
	inline_label = outer_label;
	if (arity) {
		Node *params = fn->child.nodes->items[0];
		put(&buf, "memo_save(");
		put_i64(&buf, fid);
		put(&buf, ",_il");
		put_i64(&buf, label);
		put(&buf, "[");
		put_i64(&buf, params->child.nodes->items[0]->index);
		put(&buf, "],");
		if (arity == 2) {
			put(&buf, "_il");
			put_i64(&buf, label);
			put(&buf, "[");
			put_i64(&buf, params->child.nodes->items[1]->index);
			put(&buf, "]");
		} else put(&buf, "0");
		put(&buf, ",");
		put_i64(&buf, arity);
		put(&buf, ",rax);}");
	}
	put(&buf, "rax;})");
	return finish(&buf);
}

/* A C value expression for a fast-loop operand. */
static Text *lf_value (Node *n, Node *frame) {
	if (lf_constant(n)) return emit_done(text_ascii(lf_constant(n)));
	if (n && n->token != token_identifier) {
		Text *folded = prim_fold(n);
		if (folded) return folded;
	}
	if (scar_fill_here(n)) {
		Buf buf = buf_new();
		put(&buf, "({");
		scar_fill_into(&buf, n, frame, 0, 0);
		put(&buf, "null;})");
		return finish(&buf);
	}
	if (n && flt_field_key(n) && scar_site(nodes_get(n->child.nodes, 0)) >= 0) {
		int s = scar_site(nodes_get(n->child.nodes, 0));
		int f = scar_field(s, flt_field_key(n));
		Node *recv = nodes_get(n->child.nodes, 0);
		Node *lit = bind_unwrap(recv);
		if (scar_call_fill(recv)) {
			Buf buf = buf_new();
			put(&buf, "({");
			put_text(&buf, lf_inline(bind_unwrap(recv), frame));
			put(&buf, ";");
			put_text(&buf, scar_slot(s, f));
			put(&buf, ";})");
			return finish(&buf);
		}
		if (scar_fill_here(lit)) {
			Buf buf = buf_new();
			put(&buf, "({");
			scar_fill_into(&buf, lit, frame, 0, 0);
			put_text(&buf, scar_slot(s, f));
			put(&buf, ";})");
			return finish(&buf);
		}
		return scar_slot(s, f);
	}
	if (n->token == token_literal) {
		Buf buf = buf_new();
		put(&buf, "any_to_dec(");
		put_i64(&buf, n->literal_coef);
		put(&buf, ",");
		put_i64(&buf, n->props);
		put(&buf, ")");
		return finish(&buf);
	}
	if (n->token == token_identifier && !is_int_id(n)) {
		Text *folded = prim_fold(n);
		if (folded) return folded;
		return lf_local(n, frame, 2);
	}
	if (n->token == token_identifier) {
		Buf buf = buf_new();
		put(&buf, "int_to_any(");
		put_text(&buf, lf_local(n, frame, 0));
		put(&buf, ")");
		return finish(&buf);
	}
	if (n->value != token_operator) return lf_value(n->child.nodes->items[0], frame);
	Node *lhs = nodes_get(n->child.nodes, 0), *rhs = nodes_get(n->child.nodes, 1);
	if (lf_typed(n)) {
		Buf buf = buf_new();
		const char *cmp = lf_compare(n->props);
		put(&buf, cmp ? "var_to_any(" : "int_to_any(");
		if (cmp) {
			put(&buf, "(");
			put_text(&buf, lf_int(lhs, frame));
			put(&buf, ")");
			put(&buf, cmp);
			put(&buf, "(");
			put_text(&buf, lf_int(rhs, frame));
			put(&buf, ")");
		} else {
			put_text(&buf, int_apply(int_operator(n->props), lf_int(lhs, frame), lf_int(rhs, frame)));
		}
		put(&buf, ")");
		return finish(&buf);
	}
	if (n->props == token_membership) return lf_element(n, frame);
	if (flt_field_key(n)) {
		int64_t t = lf_tmp++;
		int at = shape_index(lhs, flt_field_key(n)->child.str);
		Buf buf = buf_new();
		put(&buf, "({i64 _fo");
		put_i64(&buf, t);
		put(&buf, "=");
		put_text(&buf, lf_value(lhs, frame));
		if (at >= 0) {
			put(&buf, ";p64 _sm=0;i64 _sk=0, _sv=0;if(any_is_sub(_fo");
			put_i64(&buf, t);
			put(&buf, ")){p64 _sb=any_to_val(_fo");
			put_i64(&buf, t);
			put(&buf, ",p64);_sm=mem_to_get(_sb,p64);if(_sm&&");
			put_i64(&buf, at);
			put(&buf, "<len_to_get(_sb,i64))_sk=_sm[(_sm[-2]&GC_SIZE_MASK)/16+");
			put_i64(&buf, at);
			put(&buf, "];}if(_sm&&key_raw(_sk)==str_to_any(_s");
			put_i64(&buf, string_slot(flt_field_key(n)->child.str));
			put(&buf, "))_sv=key_is_flt(_sk)?flt_to_any(bits_to_f64(_sm[");
			put_i64(&buf, at);
			put(&buf, "])):_sm[");
			put_i64(&buf, at);
			put(&buf, "];else{static i64 _lk");
			put_i64(&buf, t);
			put(&buf, "[2]={-1,0};_sv=fast_field_get(_fo");
			put_i64(&buf, t);
			put(&buf, ",str_to_any(_s");
			put_i64(&buf, string_slot(flt_field_key(n)->child.str));
			put(&buf, "),_lk");
			put_i64(&buf, t);
			put(&buf, ");}_sv;");
		} else {
			put(&buf, ";static i64 _lk");
			put_i64(&buf, t);
			put(&buf, "[2]={-1,0};fast_field_get(_fo");
			put_i64(&buf, t);
			put(&buf, ",str_to_any(_s");
			put_i64(&buf, string_slot(flt_field_key(n)->child.str));
			put(&buf, "),_lk");
			put_i64(&buf, t);
			put(&buf, ");");
		}
		put(&buf, "})");
		return finish(&buf);
	}
	if (n->props == token_expression) {
		Node *sq = flt_sqrt_arg(n);
		if (sq) {
			Buf buf = buf_new();
			put(&buf, "ally_math_sqrt(");
			put_text(&buf, lf_value(sq, frame));
			put(&buf, ")");
			return finish(&buf);
		}
		Node *method_args = NULL;
		Node *test_recv = NULL, *test_args = NULL;
		if (lf_rex_test_of(n, &test_recv, &test_args)) {
			int64_t argc = test_args && test_args->child.nodes ? (int64_t)test_args->child.nodes->length : 0;
			int64_t t = lf_tmp++;
			Buf buf = buf_new();
			Node *lit = rex_test_literal(test_recv);
			if (lit && argc >= 1) {
				/* The compiled pattern is known, so the matcher does not reload it from the object. */
				if (argc == 1) {
					put(&buf, "typ_rex_test_rx(_r");
					put_i64(&buf, regex_literal_slot(lit));
					put(&buf, ",");
					put_text(&buf, lf_value(test_args->child.nodes->items[0], frame));
					put(&buf, ")");
					return finish(&buf);
				}
				put(&buf, "({i64 _lt");
				put_i64(&buf, t);
				put(&buf, "=");
				put_text(&buf, lf_value(test_args->child.nodes->items[0], frame));
				put(&buf, ";");
				for (int64_t i = 1; i < argc; i++) {
					put(&buf, "(void)(");
					put_text(&buf, lf_value(test_args->child.nodes->items[i], frame));
					put(&buf, ");");
				}
				put(&buf, "typ_rex_test_rx(_r");
				put_i64(&buf, regex_literal_slot(lit));
				put(&buf, ",_lt");
				put_i64(&buf, t);
				put(&buf, ");})");
				return finish(&buf);
			}
			put(&buf, "({i64 _lt");
			put_i64(&buf, t);
			put(&buf, "[2];{");
			Node *base = bind_unwrap(test_recv);
			if (base && base->token == token_literal && base->value == token_regex) {
				put_text(&buf, compile_literal_regex(base));
			} else {
				put(&buf, "rax=");
				put_text(&buf, lf_value(test_recv, frame));
				put(&buf, ";");
			}
			put(&buf, "_lt");
			put_i64(&buf, t);
			put(&buf, "[0]=rax;}");
			if (argc >= 1) {
				put(&buf, "_lt");
				put_i64(&buf, t);
				put(&buf, "[1]=");
				put_text(&buf, lf_value(test_args->child.nodes->items[0], frame));
				put(&buf, ";");
				for (int64_t i = 1; i < argc; i++) {
					put(&buf, "(void)(");
					put_text(&buf, lf_value(test_args->child.nodes->items[i], frame));
					put(&buf, ");");
				}
				put(&buf, "typ_rex_test(2,_lt");
			} else {
				put(&buf, "typ_rex_test(1,_lt");
			}
			put_i64(&buf, t);
			put(&buf, ");})");
			return finish(&buf);
		}
		Node *method = lf_method_of(n, &method_args);
		if (method) {
			int64_t argc = method_args && method_args->child.nodes ? (int64_t)method_args->child.nodes->length : 0;
			int64_t t = lf_tmp++;
			Buf buf = buf_new();
			put(&buf, "({i64 _lm");
			put_i64(&buf, t);
			put(&buf, "[");
			put_i64(&buf, argc > 0 ? argc : 1);
			put(&buf, "];");
			for (int64_t i = 0; i < argc; i++) {
				put(&buf, "_lm");
				put_i64(&buf, t);
				put(&buf, "[");
				put_i64(&buf, i);
				put(&buf, "]=");
				put_text(&buf, lf_value(method_args->child.nodes->items[i], frame));
				put(&buf, ";");
			}
			put(&buf, type_method(method->props, method->child.str));
			put(&buf, "(");
			put_i64(&buf, argc);
			put(&buf, ",_lm");
			put_i64(&buf, t);
			put(&buf, ");})");
			return finish(&buf);
		}
		return lf_inline(n, frame);
	}
	if (n->props == token_sizeof) {
		Node *arg = nodes_get(n->child.nodes, 1);
		if (!arg) arg = nodes_get(n->child.nodes, 0);
		return lf_call("any_to_len", text_ascii("0"), lf_value(arg, frame));
	}
	if (int_cast(n)) return lf_call("any_to_cast", lf_value(rhs, frame), text_ascii("9"));
	return lf_call(lf_operator(n->props), lf_value(lhs, frame), lf_value(rhs, frame));
}

/* A C i64 expression for a fast-loop value. */
static Text *lf_int (Node *n, Node *frame) {
	int64_t v;
	int typed = 0;
	char num[32];
	if (int_literal(n, &v)) {
		snprintf(num, sizeof(num), "(%lldLL)", (long long)v);
		return emit_done(text_ascii(num));
	}
	if (n->token == token_operator) return emit_done(text_ascii("0LL"));
	if (is_int_id(n)) return lf_local(n, frame, 0);
	if (lf_raw && n->token == token_expression && n->value == token_operator && n->props == token_membership) {
		int k = lf_var(n->child.nodes->items[0], frame, 1);
		char i[32];
		snprintf(i, sizeof(i), "_li%lld", (long long)lf_tmp++);
		Buf buf = buf_new();
		put(&buf, "({i64 ");
		put(&buf, i);
		put(&buf, "=");
		put_text(&buf, lf_index(n->child.nodes->items[1], frame));
		put(&buf, ";__builtin_expect((u64)");
		put(&buf, i);
		put_lf_name(&buf, "<_ln", k);
		put_lf_name(&buf, ",1)?_la", k);
		put(&buf, "[");
		put(&buf, i);
		put_lf_name(&buf, "]:any_to_int(idx_get_i(_lv", k);
		put(&buf, ",");
		put(&buf, i);
		put(&buf, "));})");
		return finish(&buf);
	}
	if (int_cast(n)) return lf_int(nodes_get(n->child.nodes, 1), frame);
	if (n->token == token_expression && int_ok(n, &typed)) {
		if (n->value != token_operator) return lf_int(n->child.nodes->items[0], frame);
		return int_apply(int_operator(n->props), lf_int(nodes_get(n->child.nodes, 0), frame), lf_int(nodes_get(n->child.nodes, 1), frame));
	}
	Buf buf = buf_new();
	put(&buf, "any_to_int(");
	put_text(&buf, lf_value(n, frame));
	put(&buf, ")");
	return finish(&buf);
}

/* a loop condition as a C truth value */
static Text *lf_condition (Node *n, Node *frame) {
	while (n->token == token_expression && n->value != token_operator && n->child.nodes->length == 1) n = n->child.nodes->items[0];
	Buf buf = buf_new();
	if (n->token == token_expression && n->value == token_operator && n->child.nodes && n->child.nodes->length == 2
			&& (n->props == token_logical_and || n->props == token_logical_or)) {
		Buf logic = buf_new();
		put(&logic, "(");
		put_text(&logic, lf_condition(nodes_get(n->child.nodes, 0), frame));
		put(&logic, n->props == token_logical_and ? "&&" : "||");
		put_text(&logic, lf_condition(nodes_get(n->child.nodes, 1), frame));
		put(&logic, ")");
		return finish(&logic);
	}
	const char *cmp = n->token == token_expression ? lf_compare(n->props) : NULL;
	if (cmp && lf_typed(n)) {
		put(&buf, "((");
		put_text(&buf, lf_int(nodes_get(n->child.nodes, 0), frame));
		put(&buf, ")");
		put(&buf, cmp);
		put(&buf, "(");
		put_text(&buf, lf_int(nodes_get(n->child.nodes, 1), frame));
		put(&buf, "))");
		return finish(&buf);
	}
	if (cmp && n->child_kind == CHILD_NODES && n->child.nodes && n->child.nodes->length == 2) {
		put(&buf, "(val_order(");
		put_text(&buf, lf_value(nodes_get(n->child.nodes, 0), frame));
		put(&buf, ",");
		put_text(&buf, lf_value(nodes_get(n->child.nodes, 1), frame));
		put(&buf, ")");
		put(&buf, cmp);
		put(&buf, "0)");
		return finish(&buf);
	}
	if (n->token == token_expression && (n->props == token_compare || n->props == token_uncompare)
			&& n->child_kind == CHILD_NODES && n->child.nodes && n->child.nodes->length == 2) {
		put(&buf, n->props == token_uncompare ? "(!val_eq(" : "(val_eq(");
		put_text(&buf, lf_value(nodes_get(n->child.nodes, 0), frame));
		put(&buf, ",");
		put_text(&buf, lf_value(nodes_get(n->child.nodes, 1), frame));
		put(&buf, "))");
		return finish(&buf);
	}
	put(&buf, "any_to_bit(");
	put_text(&buf, lf_value(n, frame));
	put(&buf, ",i64)");
	return finish(&buf);
}

/* Compile a nested while or for inside a fast loop. */
static Text *lf_loop (Node *n);
/* Compile the body of a fast loop. */
static Text *lf_loop_body (Node *n);
/* Compile a block inside a fast loop. */
static Text *lf_body (Node *body);
/* The coefficient local of a plain variable in the whole-number copy. */
static Text *lf_cof (Node *n, Node *frame);
/* A whole-number coefficient expression. */
static Text *lf_whole_value (Node *n, Node *frame);
/* A statement in the whole-number copy. */
static Text *lf_whole_statement (Node *n, Node *frame);
/* A condition in the whole-number copy. */
static Text *lf_whole_condition (Node *n, Node *frame);
/* A nested loop in the whole-number copy. */
static Text *lf_whole_loop (Node *n);
/* Whether a scalar loop can stay on whole-number coefficients. */
static int lf_whole_ok (Node *n);
/* The returned expression when fn is a zero-argument function whose body is one return, or NULL. */
static Node *lf_const_return (Node *fn);
/* A decimal value expression in the number copy of a fast loop. */
static Text *lf_num_value (Node *n, Node *frame);
/* C text for a decimal constant, or NULL. */
static Text *const_dec_text (Node *n);
/* true or false for a comparison of decimal constants, or NULL. */
static Text *const_cmp_text (Node *n);
/* A statement in the number copy of a fast loop. */
static Text *lf_num_statement (Node *n, Node *frame);
/* A condition in the number copy of a fast loop. */
static Text *lf_num_condition (Node *n, Node *frame);
/* A nested loop in the number copy of a fast loop. */
static Text *lf_num_loop (Node *n);
/* Whether a loop can run in the number copy. */
static int lf_num_ok (Node *n);
static int lf_ix;
static int64_t lf_ix_limit;
static int lf_ix_lim;
static int64_t lf_ix_cmp;
static Node *lf_ix_for;

/* Emit the for-index limit: a local shifted down, or a constant. */
static void put_lf_ix_limit (Buf *buf) {
	if (lf_ix_lim >= 0) {
		put_lf_name(buf, "_lv", lf_ix_lim);
		put(buf, ">>8");
	} else put_i64(buf, lf_ix_limit);
}

/* the end of a raw copy's write of element i of array k: the element as a raw integer _lw when _lz, else
   as the value x; value is the assigned expression, or NULL for a compound assignment n */
static Text *lf_raw_write (Buf *buf, int k, const char *i, const char *x, Node *value, Node *n, Node *frame) {
	Buf *emit_saved = emit_sink;
	emit_sink = NULL;
	int64_t site = lf_site++;
	put(buf, ";i64 ");
	put(buf, x);
	put(buf, "=0,_lw;int _lz;");
	while (value && value->token == token_expression && value->value != token_operator && value->child_kind == CHILD_NODES
			&& value->child.nodes && value->child.nodes->length == 1) value = value->child.nodes->items[0];
	int64_t v;
	if (value && (is_int_expr(value) || int_literal(value, &v))) {
		/* an int is stored as int_to_any stores it, raw when that is exact */
		put(buf, "_lw=");
		put_text(buf, lf_int(value, frame));
		put(buf, ";_lz=_lw==((i64)((u64)_lw<<8)>>8);if(!_lz)");
		put(buf, x);
		put(buf, "=int_to_any(_lw);");
	} else if (value && value->token == token_expression && value->value == token_operator && value->props == token_membership) {
		int from = lf_var(value->child.nodes->items[0], frame, 1);
		put(buf, "{i64 _lj=");
		put_text(buf, lf_index(value->child.nodes->items[1], frame));
		put(buf, ";if(__builtin_expect((u64)_lj<");
		put_lf_name(buf, "_ln", from);
		put_lf_name(buf, ",1)){_lw=_la", from);
		put(buf, "[_lj];_lz=1;}else{");
		put(buf, x);
		put_lf_name(buf, "=idx_get_i(_lv", from);
		put(buf, ",_lj);_lz=any_to_exo(");
		put(buf, x);
		put(buf, ")==0;_lw=");
		put(buf, x);
		put(buf, ">>8;}}");
	} else {
		put(buf, x);
		put(buf, "=");
		if (value) {
			put_text(buf, lf_value(value, frame));
		} else {
			Buf at = buf_new();
			put_lf_at(&at, k, i);
			Text *place = finish(&at);
			Node *rhs = nodes_get(n->child.nodes, 1);
			put_text(buf, lf_call(lf_compound(n->props), place, lf_value(rhs, frame)));
		}
		put(buf, ";_lz=any_to_exo(");
		put(buf, x);
		put(buf, ")==0;_lw=");
		put(buf, x);
		put(buf, ">>8;");
	}
	put(buf, "if(__builtin_expect(_lz&&(u64)");
	put(buf, i);
	put_lf_name(buf, "<_ln", k);
	put_lf_name(buf, ",1))_la", k);
	put(buf, "[");
	put(buf, i);
	put(buf, "]=_lw;else if(_lz&&");
	put(buf, i);
	put(buf, "==(i64)");
	put_lf_name(buf, "_ln", k);
	put(buf, "&&(u64)");
	put(buf, i);
	put(buf, "<");
	put_lf_name(buf, "_lc", k);
	put(buf, "){");
	put_lf_name(buf, "_la", k);
	put(buf, "[");
	put(buf, i);
	put(buf, "]=_lw;");
	put_lf_name(buf, "_ln", k);
	put(buf, "++;any_to_val(");
	put_lf_name(buf, "_lv", k);
	put(buf, ",p64)[0]=(i64)((");
	put_lf_name(buf, "_ln", k);
	put(buf, "<<2)|3);");
	put(buf, "}else if(_lz&&idx_put_raw_i(");
	put_lf_name(buf, "_lv", k);
	put(buf, ",");
	put(buf, i);
	put(buf, ",_lw)){");
	put_text(buf, lf_reload());
	put(buf, "}else{if(_lz)");
	put(buf, x);
	put(buf, "=cof_to_dec(_lw);");
	put_text(buf, lf_plain());
	lf_raw = 0;
	put_lf_name(buf, "idx_put_i(_lv", k);
	put(buf, ",");
	put(buf, i);
	put(buf, ",");
	put(buf, x);
	put(buf, ");");
	put_text(buf, lf_reload());
	lf_raw = 1;
	put_lf_name(buf, "goto _lp", (int)site);
	put(buf, ";}}");
	emit_sink = emit_saved;
	return emit_leave(emit_saved, finish(buf));
}

/* Compile one statement of a fast loop. */
static Text *lf_statement (Node *n, Node *frame) {
	Buf *emit_saved = emit_sink;
	emit_sink = NULL;
	if (n->token == token_statement && n->value == token_if) {
		Node *otherwise = nodes_get(n->child.nodes, 2);
		Buf buf = buf_new();
		put(&buf, "if(");
		put_text(&buf, lf_condition(nodes_get(n->child.nodes, 0), frame));
		put(&buf, "){");
		put_text(&buf, lf_statement(nodes_get(n->child.nodes, 1), frame));
		put(&buf, "}");
		if (otherwise) {
			put(&buf, "else{");
			put_text(&buf, lf_statement(otherwise, frame));
			put(&buf, "}");
		}
		emit_sink = emit_saved;
		return emit_leave(emit_saved, finish(&buf));
	}
	if (n->token == token_statement && n->value == token_else) return emit_leave(emit_saved, lf_statement(n->child.nodes->items[0], frame));
	if (n->token == token_statement) return emit_leave(emit_saved, lf_loop(n));
	if (n->token == token_subroutine) return emit_leave(emit_saved, lf_body(n));
	if (n->value != token_operator) return emit_leave(emit_saved, lf_statement(n->child.nodes->items[0], frame));
	Node *lhs = nodes_get(n->child.nodes, 0), *rhs = nodes_get(n->child.nodes, 1);
	Buf buf = buf_new();
	if (lhs->token == token_identifier && (n->props == token_initialize || n->props == token_assignment)
			&& (scar_fill_here(bind_unwrap(rhs)) || scar_call_fill(rhs))) {
		if (scar_call_fill(rhs)) {
			put_text(&buf, lf_inline(bind_unwrap(rhs), frame));
			put(&buf, ";");
		} else scar_fill_into(&buf, bind_unwrap(rhs), frame, 0, 0);
		emit_sink = emit_saved;
		return emit_leave(emit_saved, finish(&buf));
	}
	if (flt_field_key(lhs) && scar_site(nodes_get(lhs->child.nodes, 0)) >= 0
			&& scar_field(scar_site(nodes_get(lhs->child.nodes, 0)), flt_field_key(lhs)) >= 0) {
		int s = scar_site(nodes_get(lhs->child.nodes, 0));
		int f = scar_field(s, flt_field_key(lhs));
		int plain = n->props == token_initialize || n->props == token_assignment;
		if (scar_call_fill(nodes_get(lhs->child.nodes, 0))) {
			put_text(&buf, lf_inline(bind_unwrap(nodes_get(lhs->child.nodes, 0)), frame));
			put(&buf, ";");
		}
		put_scar_slot(&buf, s, f);
		put(&buf, "=");
		if (plain) put_text(&buf, lf_value(rhs, frame));
		else {
			Text *place = scar_slot(s, f);
			put_text(&buf, lf_call(lf_compound(n->props), place, lf_value(rhs, frame)));
		}
		put(&buf, ";");
		emit_sink = emit_saved;
		return emit_leave(emit_saved, finish(&buf));
	}
	if (lhs->token == token_identifier && !is_int_id(lhs)) {
		Text *var = lf_local(lhs, frame, 2);
		put_text(&buf, var);
		put(&buf, "=");
		if (n->props == token_increment || n->props == token_decrement) {
			put_text(&buf, lf_call(n->props == token_increment ? "any_to_add" : "any_to_sub", var, text_ascii("any_to_dec(1,0)")));
		} else if (n->props == token_initialize || n->props == token_assignment) {
			put_text(&buf, lf_value(rhs, frame));
		} else if (n->props == token_assignment_addition && str_acc_ok(lhs)) {
			put_text(&buf, lf_call("any_to_add_owned", var, lf_value(rhs, frame)));
		} else {
			put_text(&buf, lf_call(lf_compound(n->props), var, lf_value(rhs, frame)));
		}
		put(&buf, ";");
		emit_sink = emit_saved;
		return emit_leave(emit_saved, finish(&buf));
	}
	if (lhs->token == token_identifier) {
		Text *var = lf_local(lhs, frame, 0);
		put_text(&buf, var);
		put(&buf, "=");
		if (n->props == token_increment || n->props == token_decrement) {
			put_text(&buf, int_apply(n->props == token_increment ? "+" : "-", var, text_ascii("1LL")));
		} else if (n->props == token_initialize || n->props == token_assignment) {
			put_text(&buf, lf_int(rhs, frame));
		} else {
			put_text(&buf, int_apply(int_assign_operator(n->props), var, lf_int(rhs, frame)));
		}
		put(&buf, ";");
		emit_sink = emit_saved;
		return emit_leave(emit_saved, finish(&buf));
	}
	if (flt_field_key(lhs)) {
		int64_t t = lf_tmp++;
		int plain = n->props == token_initialize || n->props == token_assignment;
		put(&buf, "{i64 _fo");
		put_i64(&buf, t);
		put(&buf, "=");
		put_text(&buf, lf_value(nodes_get(lhs->child.nodes, 0), frame));
		put(&buf, ",_fv");
		put_i64(&buf, t);
		put(&buf, "=");
		if (plain) put_text(&buf, lf_value(rhs, frame));
		else {
			put_text(&buf, lf_call(lf_compound(n->props), lf_value(lhs, frame), lf_value(rhs, frame)));
		}
		int at = shape_index(nodes_get(lhs->child.nodes, 0), flt_field_key(lhs)->child.str);
		if (at >= 0) {
			put(&buf, ";if(any_is_sub(_fo");
			put_i64(&buf, t);
			put(&buf, ")){p64 _sb=any_to_val(_fo");
			put_i64(&buf, t);
			put(&buf, ",p64);p64 _sm=mem_to_get(_sb,p64);if(_sm&&");
			put_i64(&buf, at);
			put(&buf, "<len_to_get(_sb,i64)&&_sm[(_sm[-2]&GC_SIZE_MASK)/16+");
			put_i64(&buf, at);
			put(&buf, "]==str_to_any(_s");
			put_i64(&buf, string_slot(flt_field_key(lhs)->child.str));
			put(&buf, "))_sm[");
			put_i64(&buf, at);
			put(&buf, "]=_fv");
			put_i64(&buf, t);
			put(&buf, ";else{static i64 _lk");
			put_i64(&buf, t);
			put(&buf, "[2]={-1,0};fast_field_set(_fo");
			put_i64(&buf, t);
			put(&buf, ",str_to_any(_s");
			put_i64(&buf, string_slot(flt_field_key(lhs)->child.str));
			put(&buf, "),_fv");
			put_i64(&buf, t);
			put(&buf, ",_lk");
			put_i64(&buf, t);
			put(&buf, ");}}else{static i64 _lk");
			put_i64(&buf, t);
			put(&buf, "[2]={-1,0};fast_field_set(_fo");
			put_i64(&buf, t);
			put(&buf, ",str_to_any(_s");
			put_i64(&buf, string_slot(flt_field_key(lhs)->child.str));
			put(&buf, "),_fv");
			put_i64(&buf, t);
			put(&buf, ",_lk");
			put_i64(&buf, t);
			put(&buf, ");}}");
		} else {
			put(&buf, ";static i64 _lk");
			put_i64(&buf, t);
			put(&buf, "[2]={-1,0};fast_field_set(_fo");
			put_i64(&buf, t);
			put(&buf, ",str_to_any(_s");
			put_i64(&buf, string_slot(flt_field_key(lhs)->child.str));
			put(&buf, "),_fv");
			put_i64(&buf, t);
			put(&buf, ",_lk");
			put_i64(&buf, t);
			put(&buf, ");}");
		}
		emit_sink = emit_saved;
		return emit_leave(emit_saved, finish(&buf));
	}
	int k = lf_var(lhs->child.nodes->items[0], frame, 1);
	char i[32], x[32];
	int64_t t = lf_tmp++;
	snprintf(i, sizeof(i), "_li%lld", (long long)t);
	snprintf(x, sizeof(x), "_lx%lld", (long long)t);
	put(&buf, "{i64 ");
	put(&buf, i);
	put(&buf, "=");
	put_text(&buf, lf_index(lhs->child.nodes->items[1], frame));
	int plain = n->props == token_initialize || n->props == token_assignment;
	if (lf_raw) return emit_leave(emit_saved, lf_raw_write(&buf, k, i, x, plain ? rhs : NULL, n, frame));
	put(&buf, ";i64 ");
	put(&buf, x);
	put(&buf, "=");
	if (plain) {
		put_text(&buf, lf_value(rhs, frame));
	} else {
		Buf at = buf_new();
		put_lf_at(&at, k, i);
		Text *place = finish(&at);
		put_text(&buf, lf_call(lf_compound(n->props), place, lf_value(rhs, frame)));
	}
	int64_t site = lf_site++;
	put(&buf, ";if(__builtin_expect((u64)");
	put(&buf, i);
	put(&buf, "<");
	put_lf_name(&buf, "_ln", k);
	put(&buf, ",1))");
	put_lf_name(&buf, "_la", k);
	put(&buf, "[");
	put(&buf, i);
	put(&buf, "]=");
	put(&buf, x);
	put(&buf, ";else{idx_put_i(");
	put_lf_name(&buf, "_lv", k);
	put(&buf, ",");
	put(&buf, i);
	put(&buf, ",");
	put(&buf, x);
	put(&buf, ");");
	put_text(&buf, lf_reload());
	put(&buf, "}}");
	put_lf_name(&buf, "_lp", (int)site);
	put(&buf, ":;");
	emit_sink = emit_saved;
	return emit_leave(emit_saved, finish(&buf));
}

/* an update o.k = o.k + c, o.k = c + o.k, o.k = o.k - c, or its compound form */
typedef struct {
	Node *obj;
	Text *key;
	Node *delta;
	int sub;
} LfDecUpdate;

/* Drop expression wrappers that only hold one child. */
static Node *lf_dg_unwrap (Node *n) {
	while (n && n->token == token_expression && n->value != token_operator && n->child_kind == CHILD_NODES
			&& n->child.nodes && n->child.nodes->length == 1) n = n->child.nodes->items[0];
	return n;
}

/* Whether two identifiers are the same untyped variable in this loop. */
static int lf_same_object (Node *a, Node *b, Node *frame) {
	if (!a || !b || a->token != token_identifier || b->token != token_identifier || a->self || b->self) return 0;
	if (is_int_id(a) || is_int_id(b) || is_flt_id(a) || is_flt_id(b)) return 0;
	return text_equal(lf_value(a, frame), lf_value(b, frame));
}

/* Whether a delta is a decimal literal or an untyped loop variable. */
static int lf_dec_delta (Node *n, Node *frame) {
	if (!n) return 0;
	if (n->token == token_literal) return n->value == token_number && n->literal_exact == 1;
	if (n->token == token_identifier && !n->self && lf_value_var(n, frame)) return 1;
	return 0;
}

/* Whether a statement adds or subtracts a decimal from one field of an object. */
static int lf_dec_update (Node *n, Node *frame, LfDecUpdate *u) {
	n = lf_dg_unwrap(n);
	if (!n || n->token != token_expression || n->value != token_operator || n->child_kind != CHILD_NODES
			|| !n->child.nodes || n->child.nodes->length != 2) return 0;
	Node *lhs = nodes_get(n->child.nodes, 0), *rhs = lf_dg_unwrap(nodes_get(n->child.nodes, 1));
	Node *key = flt_field_key(lhs);
	if (!key || !rhs) return 0;
	Node *obj = nodes_get(lhs->child.nodes, 0);
	if (!obj || obj->token != token_identifier || obj->self || is_int_id(obj) || is_flt_id(obj)) return 0;
	u->obj = obj;
	u->key = key->child.str;
	u->delta = NULL;
	u->sub = 0;
	if (n->props == token_assignment_addition || n->props == token_assignment_subtract) {
		u->delta = rhs;
		u->sub = n->props == token_assignment_subtract;
	} else if (n->props == token_assignment && rhs->token == token_expression && rhs->value == token_operator
			&& (rhs->props == token_addition || rhs->props == token_subtract)
			&& rhs->child_kind == CHILD_NODES && rhs->child.nodes && rhs->child.nodes->length == 2 && !lf_typed(rhs)) {
		Node *a = lf_dg_unwrap(nodes_get(rhs->child.nodes, 0)), *b = lf_dg_unwrap(nodes_get(rhs->child.nodes, 1));
		Node *ak = flt_field_key(a), *bk = flt_field_key(b);
		if (ak && text_equal(ak->child.str, u->key) && lf_same_object(obj, nodes_get(a->child.nodes, 0), frame)) {
			u->delta = b;
			u->sub = rhs->props == token_subtract;
		} else if (rhs->props == token_addition && bk && text_equal(bk->child.str, u->key)
				&& lf_same_object(obj, nodes_get(b->child.nodes, 0), frame)) {
			u->delta = a;
		}
	}
	if (!lf_dec_delta(u->delta, frame)) return 0;
	if (u->sub && u->delta->token == token_literal && u->delta->literal_coef == -(1LL << 55)) return 0;
	return 1;
}

/* How many consecutive decimal updates of one object start at i. */
static size_t lf_dec_span (NodeList *entries, size_t i, Node *body) {
	LfDecUpdate u[8];
	int n = 0;
	for (; i + (size_t)n < entries->length && n < 8; n++) {
		if (!lf_dec_update(entries->items[i + (size_t)n], body, &u[n])) break;
		if (n && !lf_same_object(u[0].obj, u[n].obj, body)) break;
		int dup = 0;
		for (int k = 0; k < n; k++) if (text_equal(u[k].key, u[n].key)) dup = 1;
		if (dup) break;
	}
	return n < 2 ? 0 : (size_t)n;
}

/* Fill grouped-update keys once before the loop that uses them. */
static void lf_dec_prep (Buf *buf, Node *body) {
	if (!body || body->child_kind != CHILD_NODES || !body->child.nodes) return;
	NodeList *entries = body->child.nodes;
	int seq = dg_seq;
	for (size_t i = 0; i < entries->length; i++) {
		size_t n = lf_dec_span(entries, i, body);
		if (!n) continue;
		LfDecUpdate u;
		put_fmt(buf, "static i64 _dgk%lld_%d_%d[%d];static unsigned char _dgk%lld_%d_%dok;if(!_dgk%lld_%d_%dok){",
			(long long)lf_id, lf_raw, seq, (int)n, (long long)lf_id, lf_raw, seq, (long long)lf_id, lf_raw, seq);
		for (size_t k = 0; k < n; k++) {
			lf_dec_update(entries->items[i + k], body, &u);
			put_fmt(buf, "_dgk%lld_%d_%d[%d]=str_to_any(_s%lld);",
				(long long)lf_id, lf_raw, seq, (int)k, (long long)string_slot(u.key));
		}
		put_fmt(buf, "_dgk%lld_%d_%dok=1;}", (long long)lf_id, lf_raw, seq);
		seq++;
		i += n - 1;
	}
}

/* consecutive independent decimal updates of one object, done together */
static size_t lf_dec_group (Buf *buf, NodeList *entries, size_t i, Node *body) {
	LfDecUpdate u[8];
	int n = 0;
	for (; i + (size_t)n < entries->length && n < 8; n++) {
		if (!lf_dec_update(entries->items[i + (size_t)n], body, &u[n])) break;
		if (n && !lf_same_object(u[0].obj, u[n].obj, body)) break;
		int dup = 0;
		for (int k = 0; k < n; k++) if (text_equal(u[k].key, u[n].key)) dup = 1;
		if (dup) break;
	}
	if (n < 2) return 0;

	int constant = 1, hinted = 1;
	for (int k = 0; k < n; k++) {
		if (u[k].delta->token != token_literal) constant = 0;
		if (shape_index(u[k].obj, u[k].key) < 0) hinted = 0;
	}
	int gid = dg_seq++;
	put_fmt(buf, "{i64 *_dgk=_dgk%lld_%d_%d;", (long long)lf_id, lf_raw, gid);
	if (hinted) {
		put(buf, "static const i64 _dgh[]={");
		for (int k = 0; k < n; k++) {
			if (k) put(buf, ",");
			put_i64(buf, shape_index(u[k].obj, u[k].key));
		}
		put(buf, "};");
	}
	put(buf, constant ? "static const i64 _dgd[]={" : "i64 _dgd[]={");
	for (int k = 0; k < n; k++) {
		if (k) put(buf, ",");
		if (u[k].sub && u[k].delta->token == token_literal) {
			put_fmt(buf, "any_to_dec(%lldLL,%lldLL)", (long long)-u[k].delta->literal_coef, (long long)u[k].delta->props);
		} else put_text(buf, lf_value(u[k].delta, body));
	}
	put_fmt(buf, "};static dg_entry _dgc%lld_%d_%d[DG_WAYS];dg_entry *_dgc=_dgc%lld_%d_%d;",
		(long long)lf_id, lf_raw, gid, (long long)lf_id, lf_raw, gid);
	if (!constant) {
		put(buf, "int _dgok=1;");
		for (int k = 0; k < n; k++) {
			if (u[k].sub && u[k].delta->token != token_literal)
				put_fmt(buf, "_dgok&=dg_negate(_dgd[%d],&_dgd[%d]);", k, k);
			else if (u[k].delta->token != token_literal)
				put_fmt(buf, "_dgok&=!any_is_nan(_dgd[%d]);", k);
		}
	}
	int whole = constant && hinted;
	for (int k = 0; whole && k < n; k++) {
		if ((u[k].delta->props & 0xFF) != 0) whole = 0;
		if (shape_index(u[k].obj, u[k].key) != shape_index(u[0].obj, u[0].key) + k) whole = 0;
	}
	put_fmt(buf, "if(%s!%s(", constant ? "" : "!_dgok||", whole ? "dg_update_int" : "dg_update");
	put_text(buf, lf_value(u[0].obj, body));
	put_fmt(buf, ",%d,_dgk,_dgd,%s,_dgc)){", n, hinted ? "_dgh" : "0");
	for (int k = 0; k < n; k++) put_text(buf, lf_statement(entries->items[i + (size_t)k], body));
	put(buf, "}}");
	return (size_t)n;
}

/* A counted loop whose body loads one array slot and then applies one grouped integer update to it. */
static Text *lf_dec_pin_loop (Node *n) {
	Buf *emit_saved = emit_sink;
	emit_sink = NULL;
	if (lf_raw || !lf_live || !n || n->value != token_for || !n->child.nodes || n->child.nodes->length < 2)
		return emit_leave(emit_saved, NULL);
	Node *body = n->child.nodes->items[1];
	if (!body || body->child_kind != CHILD_NODES || !body->child.nodes || body->child.nodes->length < 3)
		return emit_leave(emit_saved, NULL);
	NodeList *entries = body->child.nodes;
	Node *st = lf_dg_unwrap(entries->items[0]);
	if (!st || st->token != token_expression || st->value != token_operator || !st->child.nodes
			|| (st->props != token_initialize && st->props != token_assignment))
		return emit_leave(emit_saved, NULL);
	Node *obj = lf_dg_unwrap(nodes_get(st->child.nodes, 0)), *rhs = lf_dg_unwrap(nodes_get(st->child.nodes, 1));
	if (!obj || obj->token != token_identifier || obj->self || is_int_id(obj) || is_flt_id(obj))
		return emit_leave(emit_saved, NULL);
	if (!rhs || rhs->token != token_expression || rhs->value != token_operator || rhs->props != token_membership
			|| !rhs->child.nodes || rhs->child.nodes->length != 2)
		return emit_leave(emit_saved, NULL);
	Node *arr = lf_dg_unwrap(rhs->child.nodes->items[0]), *idx = rhs->child.nodes->items[1];
	int ak = arr && arr->token == token_identifier ? lf_var(arr, body, 1) : -1;
	int ok = lf_var(obj, body, 2);
	if (ak < 0 || ok < 0) return emit_leave(emit_saved, NULL);
	size_t span = lf_dec_span(entries, 1, body);
	if (span < 2 || 1 + span != entries->length) return emit_leave(emit_saved, NULL);
	LfDecUpdate u[8];
	int hinted = 1, constant = 1;
	for (size_t k = 0; k < span; k++) {
		if (!lf_dec_update(entries->items[1 + k], body, &u[k]) || !lf_same_object(obj, u[k].obj, body))
			return emit_leave(emit_saved, NULL);
		if (u[k].delta->token != token_literal) constant = 0;
		if (shape_index(u[k].obj, u[k].key) < 0) hinted = 0;
	}
	int whole = constant && hinted;
	for (size_t k = 0; whole && k < span; k++) {
		if ((u[k].delta->props & 0xFF) != 0) whole = 0;
		if (shape_index(u[k].obj, u[k].key) != shape_index(u[0].obj, u[0].key) + (int)k) whole = 0;
	}
	if (!whole) return emit_leave(emit_saved, NULL);

	int gid = dg_seq++;
	Buf buf = buf_new();
	put_fmt(&buf, "{i64 *_dgk=_dgk%lld_%d_%d;static const i64 _dgh[]={", (long long)lf_id, lf_raw, gid);
	for (size_t k = 0; k < span; k++) {
		if (k) put(&buf, ",");
		put_i64(&buf, shape_index(u[k].obj, u[k].key));
	}
	put(&buf, "};static const i64 _dgd[]={");
	for (size_t k = 0; k < span; k++) {
		if (k) put(&buf, ",");
		if (u[k].sub) put_fmt(&buf, "any_to_dec(%lldLL,%lldLL)", (long long)-u[k].delta->literal_coef, (long long)u[k].delta->props);
		else put_fmt(&buf, "any_to_dec(%lldLL,%lldLL)", (long long)u[k].delta->literal_coef, (long long)u[k].delta->props);
	}
	put_fmt(&buf, "};static dg_entry _dgc%lld_%d_%d[DG_WAYS];dg_entry *_dgc=_dgc%lld_%d_%d;",
		(long long)lf_id, lf_raw, gid, (long long)lf_id, lf_raw, gid);
	put(&buf, "p64 _dpm[32];u64 _dpn=");
	put_lf_name(&buf, "_ln", ak);
	put(&buf, ";int _dpok=_dpn>0&&_dpn<=32;if(_dpok){for(u64 _dpi=0;_dpi<_dpn;_dpi++){i64 _dpv=");
	put_lf_name(&buf, "_la", ak);
	put(&buf, "[_dpi];_dpm[_dpi]=dg_pin_mem(_dpv,");
	put_i64(&buf, (int64_t)span);
	put(&buf, ",_dgk,_dgh,_dgc);if(!_dpm[_dpi])_dpok=0;}}");
	NodeList *head = n->child.nodes->items[0]->child.nodes;
	put(&buf, "if(_dpok){i64 _dplast=-1;while(");
	put_text(&buf, lf_condition(head->items[head->length - 2], n));
	put(&buf, "){i64 _dpi=");
	{
		Buf *saved = emit_sink;
		emit_sink = NULL;
		put_text(&buf, lf_index(idx, body));
		emit_sink = saved;
	}
	put(&buf, ";_dplast=_dpi;if((u64)_dpi>=_dpn||!dg_add_ints(_dpm[_dpi],");
	put_i64(&buf, (int64_t)span);
	put(&buf, ",_dgd)){");
	put_lf_name(&buf, "_lv", ok);
	put(&buf, "=");
	put_lf_at(&buf, ak, "_dpi");
	put(&buf, ";");
	for (size_t k = 0; k < span; k++) put_text(&buf, lf_statement(entries->items[1 + k], body));
	put(&buf, "}");
	put_text(&buf, lf_statement(head->items[head->length - 1], n));
	put(&buf, "}if(_dplast>=0){");
	put_lf_name(&buf, "_lv", ok);
	put(&buf, "=");
	put_lf_at(&buf, ak, "_dplast");
	put(&buf, ";}}else");
	return emit_leave(emit_saved, finish(&buf));
}

/* Compile a block inside a fast loop. */
static Text *lf_body (Node *body) {
	Buf buf = buf_new();
	NodeList *entries = body->child.nodes;
	for (size_t i = 0; i < entries->length; i++) {
		if (lf_live && cf_while_ok(entries->items[i])) {
			LfSave saved;
			lf_save(&saved);
			for (int k = 0; k < lf_n; k++) {
				if (lf_array[k] == 1) continue;
				put_text(&buf, lf_place[k]);
				put_lf_name(&buf, "=_lv", k);
				put(&buf, ";");
			}
			size_t span = cf_region(&buf, entries, i, body, token_subroutine, lf_stack, 1);
			lf_restore(&saved);
			if (span) {
				for (int k = 0; k < lf_n; k++) {
					if (lf_array[k] == 1) continue;
					put_lf_name(&buf, "_lv", k);
					put(&buf, "=");
					put_text(&buf, lf_place[k]);
					put(&buf, ";");
				}
				i += span - 1;
				continue;
			}
		}
		size_t grouped = lf_dec_group(&buf, entries, i, body);
		if (grouped) {
			i += grouped - 1;
			continue;
		}
		put_text(&buf, lf_statement(entries->items[i], body));
	}
	return finish(&buf);
}

/* The coefficient local of a plain variable in the whole-number copy. */
static Text *lf_cof (Node *n, Node *frame) {
	Buf buf = buf_new();
	put_lf_name(&buf, "_lc", lf_var(n, frame, 2));
	return finish(&buf);
}

/* box every coefficient and leave the raw copy; the packed copy resumes from these values */
static void put_lf_whole_fail (Buf *buf) {
	for (int k = 0; k < lf_n; k++) {
		if (lf_array[k] != 2) continue;
		put_lf_name(buf, "_lv", k);
		put(buf, "=");
		put_lf_name(buf, "_lc", k);
		put(buf, "<<8;");
	}
	put(buf, "goto _lw");
	put_i64(buf, lf_id);
	put(buf, ";");
}

/* Keep a coefficient in range, or box the locals and leave the whole-number copy. */
static Text *lf_whole_fit (Text *expr) {
	Buf buf = buf_new();
	put(&buf, "({i64 _wf=");
	put_text(&buf, expr);
	put(&buf, ";if(_wf>36028797018963967LL||_wf<-36028797018963968LL){");
	put_lf_whole_fail(&buf);
	put(&buf, "}_wf;})");
	return finish(&buf);
}

/* A whole-number add, subtract or multiply that leaves the copy on overflow. */
static Text *lf_whole_binop (const char *op, Text *a, Text *b) {
	Buf buf = buf_new();
	put(&buf, "({i64 _wa=");
	put_text(&buf, a);
	put(&buf, ",_wb=");
	put_text(&buf, b);
	put(&buf, ",_wr;if(__builtin_");
	put(&buf, op);
	put(&buf, "_overflow(_wa,_wb,&_wr)||_wr>36028797018963967LL||_wr<-36028797018963968LL){");
	put_lf_whole_fail(&buf);
	put(&buf, "}_wr;})");
	return finish(&buf);
}

/* A whole-number coefficient expression. */
static Text *lf_whole_value (Node *n, Node *frame) {
	if (lf_constant(n)) {
		if (lf_constant(n)[0] == 't') return emit_done(text_ascii("1LL"));
		if (lf_constant(n)[0] == 'f' || lf_constant(n)[0] == 'n') return emit_done(text_ascii("0LL"));
	}
	if (n->token == token_literal && n->value == token_number && n->literal_exact == 1 && n->props == 0) {
		Buf buf = buf_new();
		put(&buf, "(");
		put_i64(&buf, n->literal_coef);
		put(&buf, "LL)");
		return finish(&buf);
	}
	if (n->token == token_identifier && !is_int_id(n)) return lf_cof(n, frame);
	if (n->token == token_identifier) return lf_local(n, frame, 0);
	if (n->value != token_operator) return lf_whole_value(n->child.nodes->items[0], frame);
	Node *lhs = nodes_get(n->child.nodes, 0), *rhs = nodes_get(n->child.nodes, 1);
	if (n->props == token_expression) {
		Node *fn = known_callee(lhs);
		Node *expr = fn ? lf_const_return(fn) : NULL;
		if (expr) return lf_whole_value(expr, frame);
	}
	if (n->props == token_addition) return lf_whole_binop("add", lf_whole_value(lhs, frame), lf_whole_value(rhs, frame));
	if (n->props == token_subtract) return lf_whole_binop("sub", lf_whole_value(lhs, frame), lf_whole_value(rhs, frame));
	if (n->props == token_multiply) return lf_whole_binop("mul", lf_whole_value(lhs, frame), lf_whole_value(rhs, frame));
	if (n->props == token_subtract && !rhs) return lf_whole_binop("sub", text_ascii("0LL"), lf_whole_value(lhs, frame));
	const char *cmp = lf_compare(n->props);
	if (cmp) {
		Buf buf = buf_new();
		put(&buf, "((");
		put_text(&buf, lf_whole_value(lhs, frame));
		put(&buf, ")");
		put(&buf, cmp);
		put(&buf, "(");
		put_text(&buf, lf_whole_value(rhs, frame));
		put(&buf, "))");
		return finish(&buf);
	}
	return lf_whole_value(lhs, frame);
}

/* A condition in the whole-number copy. */
static Text *lf_whole_condition (Node *n, Node *frame) {
	while (n->token == token_expression && n->value != token_operator && n->child.nodes->length == 1) n = n->child.nodes->items[0];
	Buf buf = buf_new();
	put(&buf, "(");
	put_text(&buf, lf_whole_value(n, frame));
	put(&buf, ")");
	return finish(&buf);
}

/* A statement in the whole-number copy. */
static Text *lf_whole_statement (Node *n, Node *frame) {
	if (n->token == token_statement && n->value == token_if) {
		Node *otherwise = nodes_get(n->child.nodes, 2);
		Buf buf = buf_new();
		put(&buf, "if(");
		put_text(&buf, lf_whole_condition(nodes_get(n->child.nodes, 0), frame));
		put(&buf, "){");
		put_text(&buf, lf_whole_statement(nodes_get(n->child.nodes, 1), frame));
		put(&buf, "}");
		if (otherwise) {
			put(&buf, "else{");
			put_text(&buf, lf_whole_statement(otherwise, frame));
			put(&buf, "}");
		}
		return finish(&buf);
	}
	if (n->token == token_statement && n->value == token_else) return lf_whole_statement(n->child.nodes->items[0], frame);
	if (n->token == token_statement) return lf_whole_loop(n);
	if (n->token == token_subroutine) {
		Buf buf = buf_new();
		for (size_t i = 0; i < n->child.nodes->length; i++) put_text(&buf, lf_whole_statement(n->child.nodes->items[i], n));
		return finish(&buf);
	}
	if (n->value != token_operator) return lf_whole_statement(n->child.nodes->items[0], frame);
	Node *lhs = nodes_get(n->child.nodes, 0), *rhs = nodes_get(n->child.nodes, 1);
	Buf buf = buf_new();
	if (lhs->token == token_identifier && !is_int_id(lhs)) {
		Text *var = lf_cof(lhs, frame);
		put_text(&buf, var);
		put(&buf, "=");
		if (n->props == token_increment) put_text(&buf, lf_whole_binop("add", var, text_ascii("1LL")));
		else if (n->props == token_decrement) put_text(&buf, lf_whole_binop("sub", var, text_ascii("1LL")));
		else if (n->props == token_initialize || n->props == token_assignment) put_text(&buf, lf_whole_fit(lf_whole_value(rhs, frame)));
		else if (n->props == token_assignment_addition) put_text(&buf, lf_whole_binop("add", var, lf_whole_value(rhs, frame)));
		else if (n->props == token_assignment_subtract) put_text(&buf, lf_whole_binop("sub", var, lf_whole_value(rhs, frame)));
		else put_text(&buf, lf_whole_binop("mul", var, lf_whole_value(rhs, frame)));
		put(&buf, ";");
		return finish(&buf);
	}
	if (lhs->token == token_identifier) return lf_statement(n, frame);
	return lf_statement(n, frame);
}

/* A nested loop in the whole-number copy. */
static Text *lf_whole_loop (Node *n) {
	NodeList *parts = n->child.nodes;
	Buf buf = buf_new();
	put(&buf, "{");
	if (n->value == token_while) {
		put(&buf, "while(");
		put_text(&buf, lf_whole_condition(parts->items[0], n));
		put(&buf, "){");
		put_text(&buf, lf_whole_statement(parts->items[1], n));
		put(&buf, "}}");
		return finish(&buf);
	}
	NodeList *entries = parts->items[0]->child.nodes;
	for (size_t i = 0; i + 2 < entries->length; i++) put_text(&buf, lf_whole_statement(entries->items[i], n));
	put(&buf, "while(");
	put_text(&buf, lf_whole_condition(entries->items[entries->length - 2], n));
	put(&buf, "){");
	put_text(&buf, lf_whole_statement(parts->items[1], n));
	put_text(&buf, lf_whole_statement(entries->items[entries->length - 1], n));
	put(&buf, "}}");
	return finish(&buf);
}

/* Whether n contains no identifier. */
static int lf_ident_free (Node *n) {
	if (!n) return 1;
	if (n->token == token_identifier) return 0;
	if (n->child_kind != CHILD_NODES || !n->child.nodes) return 1;
	for (size_t i = 0; i < n->child.nodes->length; i++) if (!lf_ident_free(n->child.nodes->items[i])) return 0;
	return 1;
}

/* The returned expression when fn is a zero-argument function whose body is one return, or NULL. */
static Node *lf_const_return (Node *fn) {
	if (!fn || !fn->child.nodes || fn->child.nodes->length < 2) return NULL;
	Node *params = fn->child.nodes->items[0];
	if (!params || !params->child.nodes || params->child.nodes->length) return NULL;
	Node *body = fn->child.nodes->items[1];
	if (!body || body->child_kind != CHILD_NODES || !body->child.nodes || body->child.nodes->length != 1) return NULL;
	Node *ret = body->child.nodes->items[0];
	if (!ret || ret->token != token_statement || ret->value != token_return) return NULL;
	if (ret->child_kind != CHILD_NODES || !ret->child.nodes || ret->child.nodes->length != 1) return NULL;
	Node *expr = ret->child.nodes->items[0];
	return expr && lf_ident_free(expr) ? expr : NULL;
}

/* A scalar loop stays on integer coefficients when every literal is a whole number, every operator is +, - or *, and every call returns a constant whole number. */
static int lf_whole_ok (Node *n) {
	if (!n) return 1;
	if (n->token == token_method) return 0;
	if (n->token == token_statement && (n->value == token_while || n->value == token_for)) return 0;
	if (n->token == token_literal) {
		if (n->value == token_number) return n->literal_exact == 1 && n->props == 0
			&& n->literal_coef >= -36028797018963968LL && n->literal_coef <= 36028797018963967LL;
		return 0;
	}
	if (n->token == token_identifier) return 1;
	if (n->token == token_expression && n->value == token_operator && n->child_kind == CHILD_NODES && n->child.nodes) {
		int64_t op = n->props;
		if (op == token_expression) {
			/* A zero-argument call that returns a constant can stay on the coefficient path. */
			Node *args = n->child.nodes->length > 1 ? n->child.nodes->items[1] : NULL;
			if (args && args->child.nodes && args->child.nodes->length) return 0;
			Node *fn = known_callee(n->child.nodes->items[0]);
			Node *expr = fn && inline_call_ok(fn, args) ? lf_const_return(fn) : NULL;
			return expr && lf_whole_ok(expr);
		}
		if (op == token_division || op == token_modulous || op == token_assignment_division || op == token_assignment_modulous
				|| op == token_membership || op == token_assignment_membership) return 0;
		if (!(op == token_addition || op == token_subtract || op == token_multiply || op == token_assignment
				|| op == token_initialize || op == token_assignment_addition || op == token_assignment_subtract
				|| op == token_assignment_multiply || op == token_increment || op == token_decrement
				|| op == token_less_than || op == token_greater_than || op == token_equal_less_than
				|| op == token_equal_greater_than || op == token_compare || op == token_uncompare
				|| n->value != token_operator)) return 0;
	}
	if (n->child_kind != CHILD_NODES || !n->child.nodes) return 1;
	for (size_t i = 0; i < n->child.nodes->length; i++) if (!lf_whole_ok(n->child.nodes->items[i])) return 0;
	return 1;
}

/* a loop the number copy can run: finite decimals, with no ints, arrays, strings or booleans */
static int lf_num_expr_ok (Node *n) {
	if (!n) return 0;
	if (lf_constant(n)) return 0;
	if (n->token == token_literal) return n->value == token_number && n->literal_exact == 1;
	if (n->token == token_identifier) return !is_int_id(n) && !is_flt_id(n);
	if (n->token != token_expression || n->child_kind != CHILD_NODES || !n->child.nodes) return 0;
	if (n->value != token_operator) return n->child.nodes->length == 1 && lf_num_expr_ok(n->child.nodes->items[0]);
	int64_t op = n->props;
	if (op == token_subtract && n->child.nodes->length == 1) return lf_num_expr_ok(n->child.nodes->items[0]);
	if (!(op == token_addition || op == token_subtract || op == token_multiply || op == token_division || op == token_modulous)) return 0;
	return n->child.nodes->length == 2 && lf_num_expr_ok(n->child.nodes->items[0]) && lf_num_expr_ok(n->child.nodes->items[1]);
}

/* Whether a number-copy condition is a comparison of decimal expressions. */
static int lf_num_cond_ok (Node *n) {
	while (n && n->token == token_expression && n->value != token_operator && n->child_kind == CHILD_NODES && n->child.nodes && n->child.nodes->length == 1)
		n = n->child.nodes->items[0];
	if (!n || n->token != token_expression || n->value != token_operator || !n->child.nodes || n->child.nodes->length != 2) return 0;
	if (n->props == token_logical_and || n->props == token_logical_or)
		return lf_num_cond_ok(n->child.nodes->items[0]) && lf_num_cond_ok(n->child.nodes->items[1]);
	if (!lf_compare(n->props)) return 0;
	return lf_num_expr_ok(n->child.nodes->items[0]) && lf_num_expr_ok(n->child.nodes->items[1]);
}

/* Whether a loop can run in the number copy. */
static int lf_num_ok (Node *n) {
	if (!n) return 0;
	if (n->token == token_statement && n->value == token_if) {
		if (n->child_kind != CHILD_NODES || !n->child.nodes || n->child.nodes->length < 2) return 0;
		Node *otherwise = nodes_get(n->child.nodes, 2);
		return lf_num_cond_ok(nodes_get(n->child.nodes, 0)) && lf_num_ok(nodes_get(n->child.nodes, 1))
			&& (!otherwise || lf_num_ok(otherwise));
	}
	if (n->token == token_statement && n->value == token_else) return lf_num_ok(n->child.nodes->items[0]);
	if (n->token == token_statement && (n->value == token_while || n->value == token_for)) {
		NodeList *parts = n->child.nodes;
		if (!parts || parts->length < 2) return 0;
		if (n->value == token_while) return lf_num_cond_ok(parts->items[0]) && lf_num_ok(parts->items[1]);
		Node *head = parts->items[0];
		if (!head || !head->child.nodes || head->child.nodes->length < 2) return 0;
		NodeList *entries = head->child.nodes;
		for (size_t i = 0; i + 2 < entries->length; i++) if (!lf_num_ok(entries->items[i])) return 0;
		return lf_num_cond_ok(entries->items[entries->length - 2]) && lf_num_ok(entries->items[entries->length - 1]) && lf_num_ok(parts->items[1]);
	}
	if (n->token == token_subroutine) {
		if (!n->child.nodes) return 0;
		for (size_t i = 0; i < n->child.nodes->length; i++) if (!lf_num_ok(n->child.nodes->items[i])) return 0;
		return 1;
	}
	if (n->token == token_statement) return 0;
	if (n->token != token_expression || n->child_kind != CHILD_NODES || !n->child.nodes) return 0;
	if (n->value != token_operator) return n->child.nodes->length == 1 && lf_num_ok(n->child.nodes->items[0]);
	Node *lhs = nodes_get(n->child.nodes, 0);
	if (!lhs || lhs->token != token_identifier || is_int_id(lhs) || is_flt_id(lhs)) return 0;
	if (n->props == token_increment || n->props == token_decrement) return 1;
	if (n->props == token_initialize || n->props == token_assignment) return lf_num_expr_ok(nodes_get(n->child.nodes, 1));
	if (n->props == token_assignment_addition || n->props == token_assignment_subtract
			|| n->props == token_assignment_multiply || n->props == token_assignment_division
			|| n->props == token_assignment_modulous)
		return lf_num_expr_ok(nodes_get(n->child.nodes, 1));
	return 0;
}

/* Whether the tree assigns a variable with this name. */
static int lf_writes (Node *n, Text *name) {
	if (!n || !name) return 0;
	if (n->token == token_expression && n->value == token_operator && n->child_kind == CHILD_NODES && n->child.nodes) {
		Node *x = nodes_get(n->child.nodes, 0);
		int writes = n->props == token_initialize || n->props == token_assignment || n->props == token_increment
			|| n->props == token_decrement || lf_compound(n->props);
		if (writes && x && x->token == token_identifier && x->child_kind == CHILD_STR && text_equal(x->child.str, name)) return 1;
	}
	if (n->child_kind != CHILD_NODES || !n->child.nodes) return 0;
	for (size_t i = 0; i < n->child.nodes->length; i++) if (lf_writes(n->child.nodes->items[i], name)) return 1;
	return 0;
}

/* the for index, when it starts as a whole number, steps by one, and the body never assigns it */
static void lf_find_index (Node *n, Node *frame) {
	lf_ix = -1;
	lf_ix_lim = -1;
	lf_ix_cmp = 0;
	lf_ix_for = NULL;
	if (!n || n->value != token_for || !n->child.nodes) return;
	NodeList *entries = n->child.nodes->items[0]->child.nodes;
	if (!entries || entries->length != 3) return;
	Node *init = entries->items[0], *cond = entries->items[1], *step = entries->items[2];
	if (!init || init->value != token_operator || (init->props != token_initialize && init->props != token_assignment)) return;
	Node *id = nodes_get(init->child.nodes, 0), *rhs = nodes_get(init->child.nodes, 1);
	if (!id || id->token != token_identifier || !rhs || rhs->token != token_literal || rhs->value != token_number
			|| rhs->literal_exact != 1 || rhs->props != 0) return;
	if (!step || step->value != token_operator || (step->props != token_increment && step->props != token_decrement)) return;
	Node *sid = nodes_get(step->child.nodes, 0);
	if (!sid || sid->token != token_identifier || !text_equal(sid->child.str, id->child.str)) return;
	while (cond && cond->token == token_expression && cond->value != token_operator && cond->child.nodes && cond->child.nodes->length == 1)
		cond = cond->child.nodes->items[0];
	if (!cond || cond->value != token_operator || !lf_compare(cond->props) || cond->props == token_compare || cond->props == token_uncompare) return;
	Node *lhs = nodes_get(cond->child.nodes, 0), *rhs2 = nodes_get(cond->child.nodes, 1);
	Node *lim = NULL;
	int64_t cmp = cond->props;
	if (lhs && lhs->token == token_identifier && text_equal(lhs->child.str, id->child.str)) lim = rhs2;
	else if (rhs2 && rhs2->token == token_identifier && text_equal(rhs2->child.str, id->child.str)) {
		lim = lhs;
		cmp = cmp == token_less_than ? token_greater_than : cmp == token_greater_than ? token_less_than
			: cmp == token_equal_less_than ? token_equal_greater_than : token_equal_less_than;
	} else return;
	if (lf_writes(n->child.nodes->items[1], id->child.str)) return;
	int k = lf_var(id, frame, 2);
	if (k < 0 || lf_array[k] != 2) return;
	int limk = -1;
	int64_t limit = 0;
	if (lim && lim->token == token_literal && lim->value == token_number && lim->literal_exact == 1 && lim->props == 0)
		limit = lim->literal_coef;
	else if (lim && lim->token == token_identifier && !is_int_id(lim) && !lf_writes(n, lim->child.str)) {
		limk = lf_var(lim, frame, 2);
		if (limk < 0 || lf_array[limk] != 2) return;
	} else return;
	lf_ix = k;
	lf_ix_limit = limit;
	lf_ix_lim = limk;
	lf_ix_cmp = cmp;
	lf_ix_for = n;
	(void)step;
}

/* A decimal value expression in the number copy of a fast loop. */
static Text *lf_num_value (Node *n, Node *frame) {
	Text *folded = const_dec_text(n);
	if (folded) return folded;
	if (n->token == token_literal) {
		Buf buf = buf_new();
		put(&buf, "any_to_dec(");
		put_i64(&buf, n->literal_coef);
		put(&buf, ",");
		put_i64(&buf, n->props);
		put(&buf, ")");
		return finish(&buf);
	}
	if (n->token == token_identifier) {
		int k = lf_var(n, frame, 2);
		if (k == lf_ix) return emit_done(text_ascii("cof_to_dec(_li)"));
		return lf_local(n, frame, 2);
	}
	if (n->value != token_operator) return lf_num_value(n->child.nodes->items[0], frame);
	Node *lhs = nodes_get(n->child.nodes, 0), *rhs = nodes_get(n->child.nodes, 1);
	if (n->props == token_subtract && !rhs) {
		Buf buf = buf_new();
		put(&buf, "({i64 _na=0,_nb=");
		put_text(&buf, lf_num_value(lhs, frame));
		put(&buf, ";((i08)_nb!=-128)?num_add(_na,_nb,-1):any_to_sub(_na,_nb);})");
		return finish(&buf);
	}
	if (n->props == token_addition || n->props == token_subtract) {
		Buf buf = buf_new();
		put(&buf, "({i64 _na=");
		put_text(&buf, lf_num_value(lhs, frame));
		put(&buf, ",_nb=");
		put_text(&buf, lf_num_value(rhs, frame));
		put(&buf, ";((i08)_na!=-128&&(i08)_nb!=-128)?num_add(_na,_nb,");
		put(&buf, n->props == token_addition ? "1" : "-1");
		put(&buf, n->props == token_addition ? "):any_to_add(_na,_nb);})" : "):any_to_sub(_na,_nb);})");
		return finish(&buf);
	}
	if (n->props == token_multiply) return lf_call("any_to_mul", lf_num_value(lhs, frame), lf_num_value(rhs, frame));
	if (n->props == token_division) return lf_call("any_to_div", lf_num_value(lhs, frame), lf_num_value(rhs, frame));
	return lf_call("any_to_mod", lf_num_value(lhs, frame), lf_num_value(rhs, frame));
}

/* A condition in the number copy of a fast loop. */
static Text *lf_num_condition (Node *n, Node *frame) {
	while (n->token == token_expression && n->value != token_operator && n->child.nodes->length == 1) n = n->child.nodes->items[0];
	Text *folded_cmp = const_cmp_text(n);
	if (folded_cmp) return emit_done(text_ascii(text_ch(folded_cmp, 0) == 't' ? "1" : "0"));
	Buf buf = buf_new();
	if (n->props == token_compare || n->props == token_uncompare) {
		put(&buf, n->props == token_uncompare ? "(!val_eq(" : "(val_eq(");
		put_text(&buf, lf_num_value(nodes_get(n->child.nodes, 0), frame));
		put(&buf, ",");
		put_text(&buf, lf_num_value(nodes_get(n->child.nodes, 1), frame));
		put(&buf, "))");
		return finish(&buf);
	}
	if (n->props == token_logical_and || n->props == token_logical_or) {
		put(&buf, "(");
		put_text(&buf, lf_num_condition(nodes_get(n->child.nodes, 0), frame));
		put(&buf, n->props == token_logical_and ? "&&" : "||");
		put_text(&buf, lf_num_condition(nodes_get(n->child.nodes, 1), frame));
		put(&buf, ")");
		return finish(&buf);
	}
	put(&buf, "(val_order(");
	put_text(&buf, lf_num_value(nodes_get(n->child.nodes, 0), frame));
	put(&buf, ",");
	put_text(&buf, lf_num_value(nodes_get(n->child.nodes, 1), frame));
	put(&buf, ")");
	put(&buf, lf_compare(n->props));
	put(&buf, "0)");
	return finish(&buf);
}

/* A statement in the number copy of a fast loop. */
static Text *lf_num_statement (Node *n, Node *frame) {
	if (n->token == token_statement && n->value == token_if) {
		Node *otherwise = nodes_get(n->child.nodes, 2);
		Buf buf = buf_new();
		put(&buf, "if(");
		put_text(&buf, lf_num_condition(nodes_get(n->child.nodes, 0), frame));
		put(&buf, "){");
		put_text(&buf, lf_num_statement(nodes_get(n->child.nodes, 1), frame));
		put(&buf, "}");
		if (otherwise) {
			put(&buf, "else{");
			put_text(&buf, lf_num_statement(otherwise, frame));
			put(&buf, "}");
		}
		return finish(&buf);
	}
	if (n->token == token_statement && n->value == token_else) return lf_num_statement(n->child.nodes->items[0], frame);
	if (n->token == token_statement) return lf_num_loop(n);
	if (n->token == token_subroutine) {
		Buf buf = buf_new();
		for (size_t i = 0; i < n->child.nodes->length; i++) put_text(&buf, lf_num_statement(n->child.nodes->items[i], n));
		return finish(&buf);
	}
	if (n->value != token_operator) return lf_num_statement(n->child.nodes->items[0], frame);
	Node *lhs = nodes_get(n->child.nodes, 0), *rhs = nodes_get(n->child.nodes, 1);
	Buf buf = buf_new();
	int k = lf_var(lhs, frame, 2);
	if (k == lf_ix) return emit_done(text_ascii(""));
	put_text(&buf, lf_local(lhs, frame, 2));
	put(&buf, "=");
	if (n->props == token_increment || n->props == token_decrement) {
		put(&buf, "({i64 _na=");
		put_text(&buf, lf_local(lhs, frame, 2));
		put(&buf, ";((i08)_na!=-128)?num_add(_na,any_to_dec(1,0),");
		put(&buf, n->props == token_increment ? "1):any_to_add(_na,any_to_dec(1,0));})" : "-1):any_to_sub(_na,any_to_dec(1,0));})");
	} else if (n->props == token_initialize || n->props == token_assignment) put_text(&buf, lf_num_value(rhs, frame));
	else if (n->props == token_assignment_addition && str_acc_ok(lhs)) {
		put_text(&buf, lf_call("any_to_add_owned", lf_local(lhs, frame, 2), lf_num_value(rhs, frame)));
	} else if (n->props == token_assignment_addition || n->props == token_assignment_subtract) {
		put(&buf, "({i64 _na=");
		put_text(&buf, lf_local(lhs, frame, 2));
		put(&buf, ",_nb=");
		put_text(&buf, lf_num_value(rhs, frame));
		put(&buf, ";((i08)_na!=-128&&(i08)_nb!=-128)?num_add(_na,_nb,");
		put(&buf, n->props == token_assignment_addition ? "1):any_to_add(_na,_nb);})" : "-1):any_to_sub(_na,_nb);})");
	} else if (n->props == token_assignment_multiply) put_text(&buf, lf_call("any_to_mul", lf_local(lhs, frame, 2), lf_num_value(rhs, frame)));
	else if (n->props == token_assignment_division) put_text(&buf, lf_call("any_to_div", lf_local(lhs, frame, 2), lf_num_value(rhs, frame)));
	else put_text(&buf, lf_call("any_to_mod", lf_local(lhs, frame, 2), lf_num_value(rhs, frame)));
	put(&buf, ";");
	return finish(&buf);
}

/* A nested loop in the number copy of a fast loop. */
static Text *lf_num_loop (Node *n) {
	NodeList *parts = n->child.nodes;
	Buf buf = buf_new();
	put(&buf, "{");
	if (n->value == token_while) {
		put(&buf, "while(");
		put_text(&buf, lf_num_condition(parts->items[0], n));
		put(&buf, "){");
		put_text(&buf, lf_num_statement(parts->items[1], n));
		put(&buf, "}}");
		return finish(&buf);
	}
	NodeList *entries = parts->items[0]->child.nodes;
	for (size_t i = 0; i + 2 < entries->length; i++) put_text(&buf, lf_num_statement(entries->items[i], n));
	put(&buf, "while(");
	if (n == lf_ix_for) {
		put(&buf, "(_li");
		put(&buf, lf_compare(lf_ix_cmp));
		put(&buf, "_ll)");
	} else put_text(&buf, lf_num_condition(entries->items[entries->length - 2], n));
	put(&buf, "){");
		put_text(&buf, lf_num_statement(parts->items[1], n));
		if (n == lf_ix_for) {
			int down = entries->items[entries->length - 1]->props == token_decrement;
			put(&buf, "if(_li");
			put(&buf, down ? "<=-36028797018963968LL" : ">=36028797018963967LL");
			put(&buf, "){");
			put_lf_name(&buf, "_lv", lf_ix);
			put(&buf, "=cof_to_dec(_li);");
			put_lf_name(&buf, "_lv", lf_ix);
			put(&buf, down ? "=any_to_sub(" : "=any_to_add(");
			put_lf_name(&buf, "_lv", lf_ix);
			put(&buf, ",any_to_dec(1,0));goto _ln");
			put_i64(&buf, lf_id);
			put(&buf, ";}");
			put(&buf, down ? "_li--;" : "_li++;");
		} else put_text(&buf, lf_num_statement(entries->items[entries->length - 1], n));
	put(&buf, "}}");
	return finish(&buf);
}

/* Compile the body of a fast loop. */
static Text *lf_loop_body (Node *n) {
	NodeList *parts = n->child.nodes;
	if (n->value != token_while && cf_pair_for_ok(n)) return cf_pair_for(n);
	Buf buf = buf_new();
	put(&buf, "{");
	if (n->value == token_while) {
		put(&buf, "while(");
		put_text(&buf, lf_condition(parts->items[0], n));
		put(&buf, "){");
		put_text(&buf, lf_body(parts->items[1]));
		put(&buf, "}}");
		return finish(&buf);
	}
	NodeList *entries = parts->items[0]->child.nodes;
	put(&buf, "while(");
	put_text(&buf, lf_condition(entries->items[entries->length - 2], n));
	put(&buf, "){");
	put_text(&buf, lf_body(parts->items[1]));
	put_text(&buf, lf_statement(entries->items[entries->length - 1], n));
	put(&buf, "}}");
	return finish(&buf);
}

/* Drop expression wrappers that only hold one child. */
static Node *lf_unwrap (Node *n) {
	while (n && n->token == token_expression && n->value != token_operator && n->child_kind == CHILD_NODES
			&& n->child.nodes && n->child.nodes->length == 1)
		n = n->child.nodes->items[0];
	return n;
}

/* a[index] of a plain array, when index is the loop variable */
static int lf_map_elem (Node *n, Node *index, Node *frame) {
	n = lf_unwrap(n);
	if (!n || n->token != token_expression || n->value != token_operator
			|| (n->props != token_membership && n->props != token_assignment_membership)) return -1;
	if (!n->child.nodes || n->child.nodes->length != 2) return -1;
	Node *a = lf_unwrap(n->child.nodes->items[0]), *i = lf_unwrap(n->child.nodes->items[1]);
	if (!a || a->token != token_identifier || !i || i->token != token_identifier || !index) return -1;
	if (!text_equal(i->child.str, index->child.str)) return -1;
	return lf_var(a, frame, 1);
}

/* one decimal operand of a map: an array element, a plain variable, or a number literal */
static int lf_map_operand (Node *n, Node *index, Node *frame, int *arr, Text **scalar) {
	Buf *emit_saved = emit_sink;
	emit_sink = NULL;
	n = lf_unwrap(n);
	*arr = -1;
	*scalar = NULL;
	if (!n) {emit_sink = emit_saved; return 0;}
	int k = lf_map_elem(n, index, frame);
	if (k >= 0) { *arr = k; {emit_sink = emit_saved; return 1;} }
	if (n->token == token_literal && n->value == token_number && n->literal_exact == 1) {
		Buf buf = buf_new();
		put(&buf, "any_to_dec(");
		put_i64(&buf, n->literal_coef);
		put(&buf, ",");
		put_i64(&buf, n->props);
		put(&buf, ")");
		*scalar = finish(&buf);
		emit_sink = emit_saved;
		{emit_sink = emit_saved; return 1;}
	}
	if (n->token == token_identifier && !is_int_id(n) && !is_flt_id(n) && lf_var(n, frame, 2) >= 0) {
		*scalar = lf_local(n, frame, 2);
		emit_sink = emit_saved;
		{emit_sink = emit_saved; return 1;}
	}
	emit_sink = emit_saved;
	{emit_sink = emit_saved; return 0;}
}

/* a counted loop whose body is z[i] = x[i] +/- y[i], or the same with one scalar.
   The map runs the in-range prefix; the ordinary loop resumes if an array is short. */
static Text *lf_dec_map (Node *n) {
	Buf *emit_saved = emit_sink;
	emit_sink = NULL;
	if (lf_raw || !lf_live || !n || n->value != token_for || !n->child.nodes || n->child.nodes->length < 2) return emit_leave(emit_saved, NULL);
	Node *head = n->child.nodes->items[0], *body = n->child.nodes->items[1];
	if (!head || !head->child.nodes || head->child.nodes->length != 3) return emit_leave(emit_saved, NULL);
	Node *init = head->child.nodes->items[0], *cond = lf_unwrap(head->child.nodes->items[1]), *step = head->child.nodes->items[2];
	if (!init || !cond || !step || step->value != token_operator || step->props != token_increment) return emit_leave(emit_saved, NULL);
	Node *index = lf_unwrap(nodes_get(init->child.nodes, 0));
	Node *step_id = lf_unwrap(nodes_get(step->child.nodes, 0));
	if (!index || index->token != token_identifier || !step_id || step_id->token != token_identifier) return emit_leave(emit_saved, NULL);
	if (!text_equal(index->child.str, step_id->child.str) || lf_writes(body, index->child.str)) return emit_leave(emit_saved, NULL);
	if (cond->value != token_operator || (cond->props != token_less_than && cond->props != token_equal_less_than)) return emit_leave(emit_saved, NULL);
	Node *lhs = lf_unwrap(nodes_get(cond->child.nodes, 0)), *lim = lf_unwrap(nodes_get(cond->child.nodes, 1));
	if (!lhs || lhs->token != token_identifier || !text_equal(lhs->child.str, index->child.str) || !lim) return emit_leave(emit_saved, NULL);
	int ix = lf_var(index, n, 2);
	if (ix < 0) return emit_leave(emit_saved, NULL);
	int inclusive = cond->props == token_equal_less_than;
	Text *limit = NULL;
	if (lim->token == token_literal && lim->value == token_number && lim->literal_exact == 1 && lim->props == 0) {
		Buf b = buf_new();
		put_i64(&b, lim->literal_coef);
		put(&b, "LL");
		limit = finish(&b);
	} else if (lim->token == token_identifier && lf_var(lim, n, 2) >= 0 && !lf_writes(body, lim->child.str)) {
		Buf b = buf_new();
		put(&b, "((");
		put_text(&b, lf_local(lim, n, 2));
		put(&b, ")>>8)");
		limit = finish(&b);
	} else return emit_leave(emit_saved, NULL);

	if (!body || body->token != token_subroutine || !body->child.nodes || body->child.nodes->length != 1) return emit_leave(emit_saved, NULL);
	Node *stmt = body->child.nodes->items[0];
	while (stmt && stmt->token != token_expression && stmt->child_kind == CHILD_NODES && stmt->child.nodes && stmt->child.nodes->length == 1)
		stmt = stmt->child.nodes->items[0];
	stmt = lf_unwrap(stmt);
	if (!stmt || stmt->token != token_expression || stmt->value != token_operator || !stmt->child.nodes || stmt->child.nodes->length != 2)
		return emit_leave(emit_saved, NULL);
	int sign = 0, compound = 0;
	Node *dest = lf_unwrap(stmt->child.nodes->items[0]), *rhs = lf_unwrap(stmt->child.nodes->items[1]);
	if (stmt->props == token_assignment || stmt->props == token_initialize) {
		if (!rhs || rhs->value != token_operator || (rhs->props != token_addition && rhs->props != token_subtract) || !rhs->child.nodes || rhs->child.nodes->length != 2)
			return emit_leave(emit_saved, NULL);
		sign = rhs->props == token_addition ? 1 : -1;
	} else if (stmt->props == token_assignment_addition || stmt->props == token_assignment_subtract) {
		compound = 1;
		sign = stmt->props == token_assignment_addition ? 1 : -1;
	} else return emit_leave(emit_saved, NULL);
	int zk = lf_map_elem(dest, index, n);
	if (zk < 0) return emit_leave(emit_saved, NULL);
	int xa = -1, ya = -1, scalar_left = 0;
	Text *xs = NULL, *ys = NULL;
	if (compound) {
		xa = zk;
		if (!lf_map_operand(rhs, index, n, &ya, &ys)) return emit_leave(emit_saved, NULL);
	} else {
		if (!lf_map_operand(rhs->child.nodes->items[0], index, n, &xa, &xs)) return emit_leave(emit_saved, NULL);
		if (!lf_map_operand(rhs->child.nodes->items[1], index, n, &ya, &ys)) return emit_leave(emit_saved, NULL);
	}
	if (xa < 0 && ya < 0) return emit_leave(emit_saved, NULL);
	if (xa < 0) scalar_left = 1;
	if (ya < 0 && xa < 0) return emit_leave(emit_saved, NULL);
	/* two scalars is not a map; one missing array means the other side is the scalar */
	if (xa >= 0 && ya >= 0 && (xs || ys)) return emit_leave(emit_saved, NULL);

	Buf buf = buf_new();
	put(&buf, "if(((");
	put_lf_name(&buf, "_lv", ix);
	put(&buf, ")&255)==0");
	if (lim->token == token_identifier) {
		put(&buf, "&&((");
		put_text(&buf, lf_local(lim, n, 2));
		put(&buf, ")&255)==0");
	}
	put(&buf, "){i64 _dm=");
	put_lf_name(&buf, "_lv", ix);
	put(&buf, ">>8,_dt=");
	put_text(&buf, limit);
	put(&buf, inclusive ? ";if(_dt<36028797018963967LL)_dt++;else _dt=_dm;" : ";");
	put(&buf, "if(_dm>=0&&_dt>=_dm)_dm=");
	if (xa >= 0 && ya >= 0) {
		put(&buf, "num_add_map(");
		put_lf_name(&buf, "_la", xa);
		put(&buf, ",");
		put_lf_name(&buf, "_ln", xa);
		put(&buf, ",");
		put_lf_name(&buf, "_la", ya);
		put(&buf, ",");
		put_lf_name(&buf, "_ln", ya);
		put(&buf, ",");
		put_lf_name(&buf, "_la", zk);
		put(&buf, ",");
		put_lf_name(&buf, "_ln", zk);
		put(&buf, ",_dm,_dt,");
		put_i64(&buf, sign);
		put(&buf, ");");
	} else {
		put(&buf, "num_add_map_scalar(");
		put_lf_name(&buf, "_la", xa >= 0 ? xa : ya);
		put(&buf, ",");
		put_lf_name(&buf, "_ln", xa >= 0 ? xa : ya);
		put(&buf, ",");
		put_text(&buf, xa < 0 ? xs : ys);
		put(&buf, ",");
		put_lf_name(&buf, "_la", zk);
		put(&buf, ",");
		put_lf_name(&buf, "_ln", zk);
		put(&buf, ",_dm,_dt,");
		put_i64(&buf, sign);
		put(&buf, ",");
		put_i64(&buf, scalar_left);
		put(&buf, ");");
	}
	put_lf_name(&buf, "_lv", ix);
	put(&buf, "=cof_to_dec(_dm);}");
	emit_sink = emit_saved;
	return emit_leave(emit_saved, finish(&buf));
}

/* Compile a nested while or for inside a fast loop. */
static Text *lf_loop (Node *n) {
	NodeList *parts = n->child.nodes;
	Buf buf = buf_new();
	if (lf_num_ok(n)) {
		if (n->value != token_while) {
			NodeList *entries = parts->items[0]->child.nodes;
			for (size_t i = 0; i + 2 < entries->length; i++) put_text(&buf, lf_statement(entries->items[i], n));
		}
		put_text(&buf, lf_num_loop(n));
		return finish(&buf);
	}
	if (n->value != token_while) {
		NodeList *entries = parts->items[0]->child.nodes;
		for (size_t i = 0; i + 2 < entries->length; i++) put_text(&buf, lf_statement(entries->items[i], n));
	}
	Text *map = lf_dec_map(n);
	if (map) put_text(&buf, map);
	dg_seq = 0;
	lf_dec_prep(&buf, n->value == token_while ? parts->items[1] : parts->items[1]);
	dg_seq = 0;
	Text *pin = lf_dec_pin_loop(n);
	if (pin) {
		put_text(&buf, pin);
		dg_seq = 0;
		put_text(&buf, lf_loop_body(n));
		put(&buf, "}");
	} else put_text(&buf, lf_loop_body(n));
	return finish(&buf);
}

/* number copy of a scalar loop whose locals are already in _lv; packed copy resumes at _ln */
static void put_lf_num_path (Buf *buf, Node *n) {
	lf_find_index(n, n);
	put(buf, "if(1");
	for (int k = 0; k < lf_n; k++) {
		put(buf, "&&(i08)");
		put_lf_name(buf, "_lv", k);
		put(buf, "!=-128");
	}
	if (lf_ix >= 0) {
		put(buf, "&&(");
		put_lf_name(buf, "_lv", lf_ix);
		put(buf, "&255)==0");
	}
	if (lf_ix_lim >= 0) {
		put(buf, "&&(");
		put_lf_name(buf, "_lv", lf_ix_lim);
		put(buf, "&255)==0");
	}
	put(buf, "){");
	if (lf_ix >= 0) {
		put(buf, "i64 _li=");
		put_lf_name(buf, "_lv", lf_ix);
		put(buf, ">>8;i64 _ll=");
		put_lf_ix_limit(buf);
		put(buf, ";");
	}
	{
		Node *body = n->value == token_for && n->child.nodes ? n->child.nodes->items[1] : NULL;
		Node *step = NULL;
		int acc = -1, add = -1, sign = 1;
		int64_t coef = 0, exp = 0;
		if (lf_ix >= 0 && body && body->child.nodes && body->child.nodes->length == 1) step = body->child.nodes->items[0];
		while (step && step->token == token_expression && step->value != token_operator && step->child.nodes && step->child.nodes->length == 1)
			step = step->child.nodes->items[0];
		if (step && step->token == token_expression && step->value == token_operator && step->child.nodes && step->child.nodes->length == 2
				&& (step->props == token_assignment_addition || step->props == token_assignment_subtract
					|| (step->props == token_assignment && step->child.nodes->items[1]
						&& step->child.nodes->items[1]->value == token_operator
						&& (step->child.nodes->items[1]->props == token_addition || step->child.nodes->items[1]->props == token_subtract)))) {
			Node *lhs = step->child.nodes->items[0], *rhs = step->child.nodes->items[1];
			if (step->props == token_assignment) {
				Node *sum = rhs;
				rhs = sum->child.nodes->items[1];
				if (!sum->child.nodes->items[0] || sum->child.nodes->items[0]->token != token_identifier
						|| !lhs || lhs->token != token_identifier || !text_equal(sum->child.nodes->items[0]->child.str, lhs->child.str))
					rhs = NULL;
				sign = sum->props == token_subtract ? -1 : 1;
			} else sign = step->props == token_assignment_subtract ? -1 : 1;
			if (lhs && lhs->token == token_identifier && rhs && rhs->token == token_literal && rhs->value == token_number && rhs->literal_exact == 1) {
				acc = lf_var(lhs, n, 2);
				coef = rhs->literal_coef;
				exp = rhs->props;
			} else if (lhs && lhs->token == token_identifier && rhs && rhs->token == token_identifier
					&& !lf_writes(n, rhs->child.str)) {
				acc = lf_var(lhs, n, 2);
				add = lf_var(rhs, n, 2);
			}
		}
		if (acc >= 0 && acc != lf_ix && lf_array[acc] == 2 && (add < 0 || (add != acc && add != lf_ix && lf_array[add] == 2))) {
			/* Keep the accumulator on one decimal scale. A whole-number step such as
			   x -= 1 on 10000000.3 scales the step into the accumulator exponent and
			   adds coefficients. Zero adopts the step scale. Mixed scales that cannot
			   align without dropping digits fall through to the decimal copy. */
			put(buf, "if((i08)");
			put_lf_name(buf, "_lv", acc);
			put(buf, "!=-128");
			if (add >= 0) {
				put(buf, "&&(i08)");
				put_lf_name(buf, "_lv", add);
				put(buf, "!=-128");
			}
			put(buf, "){i64 _av=");
			put_lf_name(buf, "_lv", acc);
			put(buf, ",_bv=");
			if (add >= 0) put_lf_name(buf, "_lv", add);
			else {
				put(buf, "any_to_dec(");
				put_i64(buf, coef);
				put(buf, ",");
				put_i64(buf, exp);
				put(buf, ")");
			}
			put(buf, ";i08 _ae=_av?(i08)_av:(_bv?(i08)_bv:0),_be=_bv?(i08)_bv:0;i64 _ac=_av?_av>>8:0,_bc=_bv?_bv>>8:0;"
				"i08 _se=_ae<_be?_ae:_be;int _ka=_ae-_se,_kb=_be-_se,_sok=_ka<=18&&_kb<=18;"
				"if(_sok&&_ka){i64 _sx;_sok=!__builtin_mul_overflow(_ac,dec_ten[_ka],&_sx)&&_sx<=36028797018963967LL&&_sx>=-36028797018963968LL;_ac=_sx;}"
				"if(_sok&&_kb){i64 _sy;_sok=!__builtin_mul_overflow(_bc,dec_ten[_kb],&_sy)&&_sy<=36028797018963967LL&&_sy>=-36028797018963968LL;_bc=_sy;}"
				"if(_sok){i64 _sc=_ac,_sd=");
			if (sign < 0) put(buf, "-_bc");
			else put(buf, "_bc");
			int straight = n->child.nodes->items[0]->child.nodes->items[2]->props == token_increment && lf_ix_cmp == token_less_than;
			if (straight) {
				put(buf, ";{i64 _ln=_ll-_li,_sp,_hi,_lo;if(_ln>0&&!__builtin_mul_overflow(_ln,_sd<0?-_sd:_sd,&_sp)&&!__builtin_add_overflow(_sc,_sp,&_hi)&&!__builtin_sub_overflow(_sc,_sp,&_lo)&&_hi<=36028797018963967LL&&_lo>=-36028797018963968LL){while(_ln--){_sc+=_sd;_li++;}}else while((_li<");
				put(buf, "_ll)){i64 _sn;if(__builtin_add_overflow(_sc,_sd,&_sn)||_sn>36028797018963967LL||_sn<-36028797018963968LL||_li");
			} else {
				put(buf, ";while((_li");
				put(buf, lf_compare(lf_ix_cmp));
				put(buf, "_ll)){i64 _sn;if(__builtin_add_overflow(_sc,_sd,&_sn)||_sn>36028797018963967LL||_sn<-36028797018963968LL||_li");
			}
			put(buf, n->child.nodes->items[0]->child.nodes->items[2]->props == token_decrement ? "<=-36028797018963968LL" : ">=36028797018963967LL");
			put(buf, "){");
			put_lf_name(buf, "_lv", acc);
			put(buf, "=_sc?any_to_dec(_sc,_se):0;");
			put_lf_name(buf, "_lv", lf_ix);
			put(buf, "=cof_to_dec(_li);goto _ln");
			put_i64(buf, lf_id);
			put(buf, ";}_sc=_sn;_li");
			put(buf, n->child.nodes->items[0]->child.nodes->items[2]->props == token_decrement ? "--;" : "++;");
			put(buf, straight ? "}}" : "}");
			put_lf_name(buf, "_lv", acc);
			put(buf, "=_sc?any_to_dec(_sc,_se):0;");
			put_lf_name(buf, "_lv", lf_ix);
			put(buf, "=cof_to_dec(_li);goto _ld");
			put_i64(buf, lf_id);
			put(buf, ";}}");
		}
	}
	put_text(buf, lf_num_loop(n));
	if (lf_ix >= 0) {
		put_lf_name(buf, "_lv", lf_ix);
		put(buf, "=cof_to_dec(_li);");
	}
	put(buf, "goto _ld");
	put_i64(buf, lf_id);
	put(buf, ";}");
	put(buf, "_ln");
	put_i64(buf, lf_id);
	put(buf, ":;");
	lf_ix = -1;
	lf_ix_for = NULL;
	put_text(buf, lf_loop_body(n));
}

/* coefficient copy of a raw-integer loop: locals stay unboxed while every value is a whole number */
static int lf_icoef_num (Node *n, Node *frame);
/* Whether a coefficient-copy condition fits. */
static int lf_icoef_cond (Node *n, Node *frame);
/* Whether a coefficient-copy statement fits. */
static int lf_icoef_stmt (Node *n, Node *frame);
/* A coefficient expression in the raw-integer copy. */
static Text *lf_icoef_value (Node *n, Node *frame);
/* A condition in the raw-integer copy. */
static Text *lf_icoef_condition (Node *n, Node *frame);
/* A statement in the raw-integer copy. */
static Text *lf_icoef_statement (Node *n, Node *frame);
/* A nested loop in the raw-integer copy. */
static Text *lf_icoef_loop (Node *n);

/* Box the coefficient locals and jump out of the raw-integer copy. */
static void lf_icoef_fail (Buf *buf) {
	for (int k = 0; k < lf_n; k++) {
		if (lf_array[k] != 2 || lf_bool[k]) continue;
		put_lf_name(buf, "_lv", k);
		put(buf, "=");
		put_lf_name(buf, "_lc", k);
		put(buf, "<<8;");
	}
	put(buf, "goto _lico");
	put_i64(buf, lf_id);
	put(buf, ";");
}

/* Keep a coefficient in range, or leave the raw-integer copy. */
static Text *lf_icoef_fit (Text *expr) {
	Buf buf = buf_new();
	put(&buf, "({i64 _wf=");
	put_text(&buf, expr);
	put(&buf, ";if(_wf>36028797018963967LL||_wf<-36028797018963968LL){");
	lf_icoef_fail(&buf);
	put(&buf, "}_wf;})");
	return finish(&buf);
}

/* A coefficient add, subtract or multiply that leaves the copy on overflow. */
static Text *lf_icoef_binop (const char *op, Text *a, Text *b) {
	Buf buf = buf_new();
	put(&buf, "({i64 _wa=");
	put_text(&buf, a);
	put(&buf, ",_wb=");
	put_text(&buf, b);
	put(&buf, ",_wr;if(__builtin_");
	put(&buf, op);
	put(&buf, "_overflow(_wa,_wb,&_wr)||_wr>36028797018963967LL||_wr<-36028797018963968LL){");
	lf_icoef_fail(&buf);
	put(&buf, "}_wr;})");
	return finish(&buf);
}

/* Whether a node is a boolean constant, comparison, or logical operator. */
static int lf_icoef_boolish (Node *n) {
	const char *c = lf_constant(n);
	if (c && (c[0] == 't' || c[0] == 'f')) return 1;
	if (!n || n->token != token_expression || n->value != token_operator) return 0;
	return lf_compare(n->props) || n->props == token_logical_and || n->props == token_logical_or
		|| n->props == token_compare || n->props == token_uncompare;
}

/* Mark locals that hold booleans, so the coefficient copy keeps them boxed. */
static void lf_icoef_mark (Node *n, Node *frame) {
	if (!n) return;
	if (n->token == token_expression && n->value == token_operator && n->child_kind == CHILD_NODES && n->child.nodes
			&& (n->props == token_initialize || n->props == token_assignment) && n->child.nodes->length == 2) {
		Node *lhs = n->child.nodes->items[0], *rhs = n->child.nodes->items[1];
		while (rhs && rhs->token == token_expression && rhs->value != token_operator && rhs->child.nodes && rhs->child.nodes->length == 1)
			rhs = rhs->child.nodes->items[0];
		if (lhs && lhs->token == token_identifier && lf_icoef_boolish(rhs)) {
			int k = lf_var(lhs, frame, 2);
			if (k >= 0) lf_bool[k] = 1;
		}
	}
	if ((n->token == token_statement && (n->value == token_while || n->value == token_if))
			|| (n->token == token_expression && n->value == token_operator && lf_compare(n->props) == NULL
				&& n->props != token_logical_and && n->props != token_logical_or)) {
		Node *cond = n->token == token_statement ? nodes_get(n->child.nodes, 0) : NULL;
		while (cond && cond->token == token_expression && cond->value != token_operator && cond->child.nodes && cond->child.nodes->length == 1)
			cond = cond->child.nodes->items[0];
		if (cond && cond->token == token_identifier) {
			int k = lf_var(cond, frame, 2);
			if (k >= 0) lf_bool[k] = 1;
		}
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) lf_icoef_mark(n->child.nodes->items[i], frame);
	}
}

/* Whether a node is a whole number in the coefficient copy. */
static int lf_icoef_num (Node *n, Node *frame) {
	if (!n) return 0;
	if (n->token == token_literal) return n->value == token_number && n->literal_exact == 1 && n->props == 0;
	if (n->token == token_identifier) {
		if (is_int_id(n) || is_flt_id(n)) return 0;
		int k = lf_var(n, frame, 2);
		return k >= 0 && !lf_bool[k];
	}
	if (n->token != token_expression || n->child_kind != CHILD_NODES || !n->child.nodes) return 0;
	if (n->value != token_operator) return n->child.nodes->length == 1 && lf_icoef_num(n->child.nodes->items[0], frame);
	if (n->props == token_membership) {
		Node *a = n->child.nodes->items[0], *i = n->child.nodes->items[1];
		return a && a->token == token_identifier && lf_var(a, frame, 1) >= 0 && lf_icoef_num(i, frame);
	}
	if (n->props == token_subtract && n->child.nodes->length == 1) return lf_icoef_num(n->child.nodes->items[0], frame);
	if (n->props == token_addition || n->props == token_subtract || n->props == token_multiply || n->props == token_modulous)
		return n->child.nodes->length == 2 && lf_icoef_num(n->child.nodes->items[0], frame) && lf_icoef_num(n->child.nodes->items[1], frame);
	return 0;
}

/* Whether a coefficient-copy condition fits. */
static int lf_icoef_cond (Node *n, Node *frame) {
	while (n && n->token == token_expression && n->value != token_operator && n->child_kind == CHILD_NODES && n->child.nodes && n->child.nodes->length == 1)
		n = n->child.nodes->items[0];
	if (!n) return 0;
	if (lf_constant(n)) return 1;
	if (n->token == token_identifier) return lf_var(n, frame, 2) >= 0;
	if (n->token != token_expression || n->value != token_operator || !n->child.nodes) return 0;
	if (n->props == token_logical_and || n->props == token_logical_or)
		return lf_icoef_cond(n->child.nodes->items[0], frame) && lf_icoef_cond(n->child.nodes->items[1], frame);
	if (lf_compare(n->props))
		return lf_icoef_num(n->child.nodes->items[0], frame) && lf_icoef_num(n->child.nodes->items[1], frame);
	return lf_icoef_num(n, frame);
}

/* Whether a coefficient-copy statement fits. */
static int lf_icoef_stmt (Node *n, Node *frame) {
	if (!n) return 0;
	if (n->token == token_statement && n->value == token_if) {
		Node *otherwise = nodes_get(n->child.nodes, 2);
		return lf_icoef_cond(nodes_get(n->child.nodes, 0), frame) && lf_icoef_stmt(nodes_get(n->child.nodes, 1), frame)
			&& (!otherwise || lf_icoef_stmt(otherwise, frame));
	}
	if (n->token == token_statement && n->value == token_else) return lf_icoef_stmt(n->child.nodes->items[0], frame);
	if (n->token == token_statement && (n->value == token_while || n->value == token_for)) {
		NodeList *parts = n->child.nodes;
		if (!parts || parts->length < 2) return 0;
		if (n->value == token_while) return lf_icoef_cond(parts->items[0], frame) && lf_icoef_stmt(parts->items[1], frame);
		Node *head = parts->items[0];
		if (!head || !head->child.nodes || head->child.nodes->length < 2) return 0;
		NodeList *entries = head->child.nodes;
		for (size_t i = 0; i + 2 < entries->length; i++) if (!lf_icoef_stmt(entries->items[i], frame)) return 0;
		return lf_icoef_cond(entries->items[entries->length - 2], frame) && lf_icoef_stmt(entries->items[entries->length - 1], frame)
			&& lf_icoef_stmt(parts->items[1], frame);
	}
	if (n->token == token_subroutine) {
		if (!n->child.nodes) return 0;
		for (size_t i = 0; i < n->child.nodes->length; i++) if (!lf_icoef_stmt(n->child.nodes->items[i], frame)) return 0;
		return 1;
	}
	if (n->token == token_statement) return 0;
	if (n->token != token_expression || n->child_kind != CHILD_NODES || !n->child.nodes) return 0;
	if (n->value != token_operator) return n->child.nodes->length == 1 && lf_icoef_stmt(n->child.nodes->items[0], frame);
	Node *lhs = nodes_get(n->child.nodes, 0), *rhs = nodes_get(n->child.nodes, 1);
	if (n->props == token_increment || n->props == token_decrement)
		return lhs && lhs->token == token_identifier && lf_icoef_num(lhs, frame);
	if (n->props == token_initialize || n->props == token_assignment || n->props == token_assignment_addition
			|| n->props == token_assignment_subtract || n->props == token_assignment_multiply || n->props == token_assignment_modulous) {
		if (lhs && lhs->token == token_identifier) {
			int k = lf_var(lhs, frame, 2);
			if (k < 0) return 0;
			if (lf_bool[k]) return (n->props == token_initialize || n->props == token_assignment)
				&& (lf_constant(rhs) || (rhs && rhs->token == token_identifier && lf_var(rhs, frame, 2) >= 0 && lf_bool[lf_var(rhs, frame, 2)]));
			if (n->props == token_assignment_addition || n->props == token_assignment_subtract
					|| n->props == token_assignment_multiply || n->props == token_assignment_modulous)
				return lf_icoef_num(rhs, frame);
			return lf_icoef_num(rhs, frame);
		}
		if (lhs && lhs->token == token_expression && (lhs->props == token_membership || lhs->props == token_assignment_membership))
			return lf_icoef_num(lhs->child.nodes->items[1], frame) && lf_var(lhs->child.nodes->items[0], frame, 1) >= 0
				&& (n->props == token_initialize || n->props == token_assignment) && lf_icoef_num(rhs, frame);
	}
	return 0;
}

/* A coefficient expression in the raw-integer copy. */
static Text *lf_icoef_value (Node *n, Node *frame) {
	if (n->token == token_literal) {
		Buf buf = buf_new();
		put(&buf, "(");
		put_i64(&buf, n->literal_coef);
		put(&buf, "LL)");
		return finish(&buf);
	}
	if (n->token == token_identifier) {
		Buf buf = buf_new();
		put_lf_name(&buf, "_lc", lf_var(n, frame, 2));
		return finish(&buf);
	}
	if (n->value != token_operator) return lf_icoef_value(n->child.nodes->items[0], frame);
	Node *lhs = nodes_get(n->child.nodes, 0), *rhs = nodes_get(n->child.nodes, 1);
	if (n->props == token_membership) {
		int k = lf_var(lhs, frame, 1);
		char i[32];
		snprintf(i, sizeof(i), "_lq%lld", (long long)lf_tmp++);
		Buf buf = buf_new();
		put(&buf, "({i64 ");
		put(&buf, i);
		put(&buf, "=");
		put_text(&buf, lf_icoef_value(rhs, frame));
		put(&buf, ";if(__builtin_expect((u64)");
		put(&buf, i);
		put(&buf, ">=");
		put_lf_name(&buf, "_ln", k);
		put(&buf, ",0)){");
		lf_icoef_fail(&buf);
		put(&buf, "}");
		put_lf_name(&buf, "_la", k);
		put(&buf, "[");
		put(&buf, i);
		put(&buf, "];})");
		return finish(&buf);
	}
	if (n->props == token_subtract && !rhs) return lf_icoef_binop("sub", text_ascii("0LL"), lf_icoef_value(lhs, frame));
	if (n->props == token_addition) return lf_icoef_binop("add", lf_icoef_value(lhs, frame), lf_icoef_value(rhs, frame));
	if (n->props == token_subtract) return lf_icoef_binop("sub", lf_icoef_value(lhs, frame), lf_icoef_value(rhs, frame));
	if (n->props == token_multiply) return lf_icoef_binop("mul", lf_icoef_value(lhs, frame), lf_icoef_value(rhs, frame));
	Buf buf = buf_new();
	put(&buf, "({i64 _wa=");
	put_text(&buf, lf_icoef_value(lhs, frame));
	put(&buf, ",_wb=");
	put_text(&buf, lf_icoef_value(rhs, frame));
	put(&buf, ";if(!_wb){");
	lf_icoef_fail(&buf);
	put(&buf, "}_wa%_wb;})");
	return finish(&buf);
}

/* A condition in the raw-integer copy. */
static Text *lf_icoef_condition (Node *n, Node *frame) {
	while (n->token == token_expression && n->value != token_operator && n->child.nodes->length == 1) n = n->child.nodes->items[0];
	Buf buf = buf_new();
	if (lf_constant(n)) {
		put(&buf, lf_constant(n)[0] == 't' ? "1" : "0");
		return finish(&buf);
	}
	if (n->props == token_logical_and || n->props == token_logical_or) {
		put(&buf, "(");
		put_text(&buf, lf_icoef_condition(nodes_get(n->child.nodes, 0), frame));
		put(&buf, n->props == token_logical_and ? "&&" : "||");
		put_text(&buf, lf_icoef_condition(nodes_get(n->child.nodes, 1), frame));
		put(&buf, ")");
		return finish(&buf);
	}
	const char *cmp = n->token == token_expression ? lf_compare(n->props) : NULL;
	if (cmp) {
		put(&buf, "((");
		put_text(&buf, lf_icoef_value(nodes_get(n->child.nodes, 0), frame));
		put(&buf, ")");
		put(&buf, cmp);
		put(&buf, "(");
		put_text(&buf, lf_icoef_value(nodes_get(n->child.nodes, 1), frame));
		put(&buf, "))");
		return finish(&buf);
	}
	if (n->token == token_identifier) {
		int k = lf_var(n, frame, 2);
		if (lf_bool[k]) {
			put(&buf, "any_to_bit(");
			put_lf_name(&buf, "_lv", k);
			put(&buf, ",i64)");
		} else {
			put_lf_name(&buf, "_lc", k);
			put(&buf, "!=0");
		}
		return finish(&buf);
	}
	put(&buf, "(");
	put_text(&buf, lf_icoef_value(n, frame));
	put(&buf, "!=0)");
	return finish(&buf);
}

/* A statement in the raw-integer copy. */
static Text *lf_icoef_statement (Node *n, Node *frame) {
	Buf *emit_saved = emit_sink;
	emit_sink = NULL;
	if (n->token == token_statement && n->value == token_if) {
		Node *otherwise = nodes_get(n->child.nodes, 2);
		Buf buf = buf_new();
		put(&buf, "if(");
		put_text(&buf, lf_icoef_condition(nodes_get(n->child.nodes, 0), frame));
		put(&buf, "){");
		put_text(&buf, lf_icoef_statement(nodes_get(n->child.nodes, 1), frame));
		put(&buf, "}");
		if (otherwise) {
			put(&buf, "else{");
			put_text(&buf, lf_icoef_statement(otherwise, frame));
			put(&buf, "}");
		}
		return emit_leave(emit_saved, finish(&buf));
	}
	if (n->token == token_statement && n->value == token_else) return emit_leave(emit_saved, lf_icoef_statement(n->child.nodes->items[0], frame));
	if (n->token == token_statement) return emit_leave(emit_saved, lf_icoef_loop(n));
	if (n->token == token_subroutine) {
		Buf buf = buf_new();
		for (size_t i = 0; i < n->child.nodes->length; i++) put_text(&buf, lf_icoef_statement(n->child.nodes->items[i], n));
		return emit_leave(emit_saved, finish(&buf));
	}
	if (n->value != token_operator) return emit_leave(emit_saved, lf_icoef_statement(n->child.nodes->items[0], frame));
	Node *lhs = nodes_get(n->child.nodes, 0), *rhs = nodes_get(n->child.nodes, 1);
	Buf buf = buf_new();
	if (lhs->token == token_identifier) {
		int k = lf_var(lhs, frame, 2);
		if (lf_bool[k]) {
			put_lf_name(&buf, "_lv", k);
			put(&buf, "=");
			while (rhs && rhs->token == token_expression && rhs->value != token_operator && rhs->child.nodes && rhs->child.nodes->length == 1)
				rhs = rhs->child.nodes->items[0];
			if (lf_constant(rhs)) put(&buf, lf_constant(rhs));
			else if (rhs->token == token_identifier) put_lf_name(&buf, "_lv", lf_var(rhs, frame, 2));
			else put_text(&buf, lf_icoef_condition(rhs, frame));
			put(&buf, ";");
			return emit_leave(emit_saved, finish(&buf));
		}
		put_lf_name(&buf, "_lc", k);
		put(&buf, "=");
		if (n->props == token_increment) put_text(&buf, lf_icoef_binop("add", lf_icoef_value(lhs, frame), text_ascii("1LL")));
		else if (n->props == token_decrement) put_text(&buf, lf_icoef_binop("sub", lf_icoef_value(lhs, frame), text_ascii("1LL")));
		else if (n->props == token_assignment_addition) put_text(&buf, lf_icoef_binop("add", lf_icoef_value(lhs, frame), lf_icoef_value(rhs, frame)));
		else if (n->props == token_assignment_subtract) put_text(&buf, lf_icoef_binop("sub", lf_icoef_value(lhs, frame), lf_icoef_value(rhs, frame)));
		else if (n->props == token_assignment_multiply) put_text(&buf, lf_icoef_binop("mul", lf_icoef_value(lhs, frame), lf_icoef_value(rhs, frame)));
		else if (n->props == token_assignment_modulous) {
			Buf mod = buf_new();
			put(&mod, "({i64 _wa=");
			put_text(&mod, lf_icoef_value(lhs, frame));
			put(&mod, ",_wb=");
			put_text(&mod, lf_icoef_value(rhs, frame));
			put(&mod, ";if(!_wb){");
			lf_icoef_fail(&mod);
			put(&mod, "}_wa%_wb;})");
			put_text(&buf, finish(&mod));
		}
		else put_text(&buf, lf_icoef_fit(lf_icoef_value(rhs, frame)));
		put(&buf, ";");
		return emit_leave(emit_saved, finish(&buf));
	}
	if (!lhs->child.nodes || (lhs->props != token_membership && lhs->props != token_assignment_membership)) return emit_leave(emit_saved, emit_done(text_ascii("")));
	int k = lf_var(lhs->child.nodes->items[0], frame, 1);
	char i[32];
	snprintf(i, sizeof(i), "_lq%lld", (long long)lf_tmp++);
	put(&buf, "{i64 ");
	put(&buf, i);
	put(&buf, "=");
	put_text(&buf, lf_icoef_value(lhs->child.nodes->items[1], frame));
	put(&buf, ",_lw=");
	put_text(&buf, lf_icoef_value(rhs, frame));
	put(&buf, ";if(__builtin_expect((u64)");
	put(&buf, i);
	put(&buf, "<");
	put_lf_name(&buf, "_ln", k);
	put(&buf, ",1))");
	put_lf_name(&buf, "_la", k);
	put(&buf, "[");
	put(&buf, i);
	put(&buf, "]=_lw;else if(");
	put(&buf, i);
	put(&buf, "==(i64)");
	put_lf_name(&buf, "_ln", k);
	put(&buf, "&&(u64)");
	put(&buf, i);
	put(&buf, "<");
	put_lf_name(&buf, "_lc", k);
	put(&buf, "){");
	put_lf_name(&buf, "_la", k);
	put(&buf, "[");
	put(&buf, i);
	put(&buf, "]=_lw;");
	put_lf_name(&buf, "_ln", k);
	put(&buf, "++;any_to_val(");
	put_lf_name(&buf, "_lv", k);
	put(&buf, ",p64)[0]=(i64)((");
	put_lf_name(&buf, "_ln", k);
	put(&buf, "<<2)|3);");
	put(&buf, "}else if(idx_put_raw_i(");
	put_lf_name(&buf, "_lv", k);
	put(&buf, ",");
	put(&buf, i);
	put(&buf, ",_lw)){");
	put_text(&buf, lf_reload());
	put(&buf, "}else{");
	lf_icoef_fail(&buf);
	put(&buf, "}}");
	return emit_leave(emit_saved, finish(&buf));
}

/* A nested loop in the raw-integer copy. */
static Text *lf_icoef_loop (Node *n) {
	NodeList *parts = n->child.nodes;
	Buf buf = buf_new();
	put(&buf, "{");
	if (n->value == token_while) {
		put(&buf, "while(");
		put_text(&buf, lf_icoef_condition(parts->items[0], n));
		put(&buf, "){");
		put_text(&buf, lf_icoef_statement(parts->items[1], n));
		put(&buf, "}}");
		return finish(&buf);
	}
	NodeList *entries = parts->items[0]->child.nodes;
	for (size_t i = 0; i + 2 < entries->length; i++) put_text(&buf, lf_icoef_statement(entries->items[i], n));
	put(&buf, "while(");
	put_text(&buf, lf_icoef_condition(entries->items[entries->length - 2], n));
	put(&buf, "){");
	put_text(&buf, lf_icoef_statement(parts->items[1], n));
	put_text(&buf, lf_icoef_statement(entries->items[entries->length - 1], n));
	put(&buf, "}}");
	return finish(&buf);
}

/* the loop n with a fast copy in front of general, its compiled general copy, when it fits */
#include "compile-float.c"

/* Whether the tree contains a certified while. */
static int cf_has_cert_while (Node *n) {
	if (!n) return 0;
	if (cf_while_ok(n)) return 1;
	if (n->child_kind == CHILD_NODES && n->child.nodes)
		for (size_t i = 0; i < n->child.nodes->length; i++) if (cf_has_cert_while(n->child.nodes->items[i])) return 1;
	return 0;
}

/* Build the fast copy of a loop, or return the general copy when it does not fit. */
static Text *compile_fast_loop_copy (Node *n, Text *general) {
	if (cf_plain_fallback) return general;
	lf_n = lf_nframes = lf_full = 0;
	lf_collect_frames(n);
	if (lf_full || !lf_loop_ok(n)) return general;
	int live = lf_live;
	lf_live = 1;
	int arrays = 0;
	for (int k = 0; k < lf_n; k++) arrays += lf_array[k] == 1;
	lf_id = lf_counter++;
	if (!arrays) {
		Buf buf = buf_new();
		put(&buf, "{");
		if (cf_has_cert_while(n)) lf_declare_inner_frames(&buf, n);
		for (int k = 0; k < lf_n; k++) {
			put_lf_name(&buf, "i64 _lv", k);
			put(&buf, "=");
			if (lf_inner[k]) put(&buf, "0");
			else put_text(&buf, lf_place[k]);
			put(&buf, ";");
		}
		int whole = 1;
		if (n->child_kind == CHILD_NODES && n->child.nodes) {
			for (size_t i = 0; i < n->child.nodes->length; i++) if (!lf_whole_ok(n->child.nodes->items[i])) whole = 0;
		} else whole = 0;
		int numbers = 1;
		for (int k = 0; k < lf_n; k++) if (lf_array[k] != 2) numbers = 0;
		if (!numbers || !lf_num_ok(n)) numbers = 0;
		if (whole) {
			if (n->value != token_while) {
				NodeList *entries = n->child.nodes->items[0]->child.nodes;
				for (size_t i = 0; i + 2 < entries->length; i++) put_text(&buf, lf_statement(entries->items[i], n));
			}
			put(&buf, "i64 _lwok=1;");
			for (int k = 0; k < lf_n; k++) {
				if (lf_array[k] != 2) continue;
				put(&buf, "if((");
				put_lf_name(&buf, "_lv", k);
				put(&buf, "&255)!=0)_lwok=0;");
			}
			put(&buf, "if(_lwok){");
			for (int k = 0; k < lf_n; k++) {
				if (lf_array[k] != 2) continue;
				put_lf_name(&buf, "i64 _lc", k);
				put(&buf, "=");
				put_lf_name(&buf, "_lv", k);
				put(&buf, ">>8;");
			}
			put_text(&buf, lf_whole_loop(n));
			for (int k = 0; k < lf_n; k++) {
				if (lf_array[k] != 2) continue;
				put_lf_name(&buf, "_lv", k);
				put(&buf, "=");
				put_lf_name(&buf, "_lc", k);
				put(&buf, "<<8;");
			}
			put(&buf, "goto _ld");
			put_i64(&buf, lf_id);
			put(&buf, ";}");
			put(&buf, "_lw");
			put_i64(&buf, lf_id);
			put(&buf, ":;");
			if (numbers) put_lf_num_path(&buf, n);
			else put_text(&buf, lf_loop_body(n));
		} else if (numbers) {
			if (n->value != token_while) {
				NodeList *entries = n->child.nodes->items[0]->child.nodes;
				for (size_t i = 0; i + 2 < entries->length; i++) put_text(&buf, lf_statement(entries->items[i], n));
			}
			put_lf_num_path(&buf, n);
		} else {
			lf_ix = -1;
			lf_ix_for = NULL;
			put_text(&buf, lf_loop(n));
		}
		put(&buf, "_ld");
		put_i64(&buf, lf_id);
		put(&buf, ":;");
		for (int k = 0; k < lf_n; k++) {
			if (lf_array[k] == 1 || lf_inner[k]) continue;
			put_text(&buf, lf_place[k]);
			put_lf_name(&buf, "=_lv", k);
			put(&buf, ";");
		}
		put(&buf, "}");
		lf_live = live;
		return finish(&buf);
	}
	Buf buf = buf_new();
	put(&buf, "{");
	if (cf_has_cert_while(n)) lf_declare_inner_frames(&buf, n);
	put(&buf, "i64 _lg=1;");
	if (lf_dispatch) {
		put(&buf, "if(");
		put_text(&buf, lf_dispatch);
		put(&buf, ")_lg=0;");
	}
	for (int k = 0; k < lf_n; k++) {
		put_lf_name(&buf, "i64 _lv", k);
		put(&buf, "=");
		if (lf_inner[k]) put(&buf, "0");
		else put_text(&buf, lf_place[k]);
		put(&buf, ";");
		if (lf_array[k] != 1) continue;
		put_lf_name(&buf, "p64 _la", k);
		put_lf_name(&buf, "=0;u64 _ln", k);
		put_lf_name(&buf, "=0;u64 _lc", k);
		put(&buf, "=0;if(!any_is_mem(");
		put_lf_name(&buf, "_lv", k);
		put(&buf, ")||arr_is_f64(any_to_val(");
		put_lf_name(&buf, "_lv", k);
		put(&buf, ",p64)))_lg=0;");
	}
	put(&buf, "if(_lg){i64 _lk=1;");
	for (int k = 0; k < lf_n; k++) {
		if (lf_array[k] != 1) continue;
		put_lf_name(&buf, "if(!arr_int_ready(_lv", k);
		put(&buf, "))_lk=0;");
	}
	put(&buf, "if(_lk){");
	lf_raw = 1;
	lf_site = 0;
	put_text(&buf, lf_reload());
	memset(lf_bool, 0, sizeof lf_bool);
	lf_icoef_mark(n, n);
	int icoef = lf_icoef_stmt(n, n);
	for (int k = 0; k < lf_n && icoef; k++) if (lf_array[k] == 0) icoef = 0;
	if (icoef) {
		put(&buf, "i64 _icok=1;");
		for (int k = 0; k < lf_n; k++) {
			if (lf_array[k] != 2 || lf_bool[k]) continue;
			put(&buf, "if((");
			put_lf_name(&buf, "_lv", k);
			put(&buf, "&255)!=0)_icok=0;");
		}
		put(&buf, "if(_icok){");
		for (int k = 0; k < lf_n; k++) {
			if (lf_array[k] != 2 || lf_bool[k]) continue;
			put_lf_name(&buf, "i64 _lc", k);
			put(&buf, "=");
			put_lf_name(&buf, "_lv", k);
			put(&buf, ">>8;");
		}
		put_text(&buf, lf_icoef_loop(n));
		for (int k = 0; k < lf_n; k++) {
			if (lf_array[k] != 2 || lf_bool[k]) continue;
			put_lf_name(&buf, "_lv", k);
			put(&buf, "=");
			put_lf_name(&buf, "_lc", k);
			put(&buf, "<<8;");
		}
		put_lf_name(&buf, "goto _ld", 0);
		put(&buf, ";}");
		put(&buf, "_lico");
		put_i64(&buf, lf_id);
		put(&buf, ":;");
		lf_site = 0;
		put_text(&buf, lf_reload());
	}
	put_text(&buf, lf_loop(n));
	lf_raw = 0;
	put_lf_name(&buf, "goto _ld", 0);
	put(&buf, ";}");
	put_text(&buf, lf_plain());
	put_text(&buf, lf_reload());
	lf_site = 0;
	put_text(&buf, lf_loop(n));
	put_lf_name(&buf, "_ld", 0);
	put(&buf, ":;");
	for (int k = 0; k < lf_n; k++) {
		if (lf_array[k] == 1 || lf_inner[k]) continue;
		put_text(&buf, lf_place[k]);
		put_lf_name(&buf, "=_lv", k);
		put(&buf, ";");
	}
	put(&buf, "rax=false;}else{");
	put_text(&buf, general);
	put(&buf, "}}");
	lf_live = live;
	return finish(&buf);
}

/* 1 when the loop has a field write the float fast block can take, 2 when one of them always writes a float */
static int lf_float_writes (Node *n, Node *frame) {
	if (!n) return 0;
	if (n->token == token_statement && (n->value == token_while || n->value == token_for)) frame = n;
	if (n->token == token_subroutine) frame = n;
	if (n->token == token_expression && n->value == token_operator && n->child_kind == CHILD_NODES && n->child.nodes
			&& flt_field_key(nodes_get(n->child.nodes, 0)) && fast_stmt(n, frame))
		return is_flt_expr(nodes_get(n->child.nodes, 1)) ? 2 : 1;
	int found = 0;
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) {
			int f = lf_float_writes(n->child.nodes->items[i], frame);
			if (f > found) found = f;
		}
	}
	return found;
}

/* a loop whose field writes may be floats or decimals chooses by the values it starts with */
/* a loop whose field writes may be floats or decimals chooses by the values it starts with.
   A loop compiled inside another fast loop restores that loop's tables afterward. */
static Text *compile_fast_loop_try (Node *n, Text *general);
static Text *compile_fast_loop (Node *n, Text *general) {
	Buf *emit_saved = emit_sink;
	emit_sink = NULL;
	if (!lf_live) return emit_leave(emit_saved, compile_fast_loop_try(n, general));
	LfSave saved;
	lf_save(&saved);
	Text *text = compile_fast_loop_try(n, general);
	lf_restore(&saved);
	return emit_leave(emit_saved, text);
}
static Text *compile_fast_loop_try (Node *n, Text *general) {
	Buf *emit_saved = emit_sink;
	emit_sink = NULL;
	if (cf_plain_fallback) return emit_leave(emit_saved, general);
	int floats = lf_float_writes(n, n);
	if (!floats) return emit_leave(emit_saved, compile_fast_loop_copy(n, general));
	if (floats == 2) return emit_leave(emit_saved, general);
	lf_n = lf_nframes = lf_full = 0;
	lf_collect_frames(n);
	if (lf_full || !lf_loop_ok(n)) return emit_leave(emit_saved, general);
	Buf guard = buf_new();
	int count = 0, arrays = 0;
	for (int k = 0; k < lf_n; k++) {
		arrays += lf_array[k] == 1;
		if (lf_array[k] == 0 || lf_inner[k]) continue;
		if (count++) put(&guard, "||");
		put(&guard, "lf_float_values(");
		put_text(&guard, lf_place[k]);
		put(&guard, ")");
	}
	if (!count) return emit_leave(emit_saved, general);
	Text *check = finish(&guard);
	if (arrays) {
		lf_dispatch = check;
		Text *fast = compile_fast_loop_copy(n, general);
		lf_dispatch = NULL;
		return emit_leave(emit_saved, fast);
	}
	Text *fast = compile_fast_loop_copy(n, general);
	if (fast == general) return emit_leave(emit_saved, general);
	Buf buf = buf_new();
	put(&buf, "{if(");
	put_text(&buf, check);
	put(&buf, "){");
	put_text(&buf, general);
	put(&buf, "}else");
	put_text(&buf, fast);
	put(&buf, "}");
	return emit_leave(emit_saved, finish(&buf));
}

/* ------------------------------------------------------------------ versioned loops

   A loop that calls nothing, whose body starts with statements x = a[i] (an int index, a not x) or
   is one fast block after them, has a fast copy in front of the general one. Until the first other
   statement an iteration has only set such locals, which running it again sets the same, so there
   the copy reads an element in place and a block skips its general path: an element past the length
   or of something not an array, or a block whose guard fails, jumps to the same iteration in the
   general copy, which runs the rest of the loop. The general copy does not version its inner loops. */

static int64_t vl_counter;
static int vl_off;

/* x = a[i] with x a local, a another variable and i an int */
static int vl_prefix (Node *n) {
	int64_t v;
	while (n && n->token == token_expression && n->value != token_operator && n->child_kind == CHILD_NODES && n->child.nodes
			&& n->child.nodes->length == 1) n = n->child.nodes->items[0];
	if (!n || n->token != token_expression || n->value != token_operator || n->child_kind != CHILD_NODES || !n->child.nodes) return 0;
	if (n->props != token_initialize && n->props != token_assignment) return 0;
	Node *x = nodes_get(n->child.nodes, 0), *r = nodes_get(n->child.nodes, 1);
	if (!x || x->token != token_identifier || x->global || x->self || x->child_kind != CHILD_STR) return 0;
	while (r && r->token == token_expression && r->value != token_operator && r->child_kind == CHILD_NODES && r->child.nodes
			&& r->child.nodes->length == 1) r = r->child.nodes->items[0];
	if (!r || r->token != token_expression || r->value != token_operator || r->props != token_membership
			|| r->child_kind != CHILD_NODES || !r->child.nodes || r->child.nodes->length != 2) return 0;
	Node *a = r->child.nodes->items[0], *i = r->child.nodes->items[1];
	if (!a || a->token != token_identifier || a->self || a->child_kind != CHILD_STR || text_equal(a->child.str, x->child.str)) return 0;
	return is_int_expr(i) || int_literal(i, &v);
}

/* whether the loop with this body gets a fast copy */
static int vl_fits (Node *loop, Node *body) {
	if (vl_off || !body || body->token != token_subroutine || body->child_kind != CHILD_NODES || !body->child.nodes) return 0;
	if (label_depth || (body->subtree_flags & HAS_LABEL) || (loop && (loop->subtree_flags & HAS_LABEL))) return 0;
	if (body->types == token_subroutine || !hoist_pure(loop) || frame_has(body, token_continue)) return 0;
	LfSave saved;
	int held = lf_live;
	if (held) lf_save(&saved);
	lf_n = lf_nframes = lf_full = 0;
	lf_collect_frames(loop);
	lf_exclude_float = 1;
	int lf_ok = !lf_full && lf_loop_ok(loop);
	lf_exclude_float = 0;
	int fits = 1;
	if (lf_ok) {
		for (int k = 0; k < lf_n; k++) if (lf_array[k] == 1) fits = 0;
	}
	if (fits) {
		NodeList *entries = body->child.nodes;
		size_t fast = fast_suffix(entries, body), p = 0;
		while (p < fast && vl_prefix(entries->items[p])) p++;
		fits = p > 0 || (p == fast && fast < entries->length);
	}
	if (held) lf_restore(&saved);
	return fits;
}

/* whether anything in n assigns a variable named name */
static int vl_assigns (Node *n, Text *name) {
	if (!n) return 0;
	if (n->token == token_expression && n->value == token_operator && n->child_kind == CHILD_NODES && n->child.nodes) {
		Node *x = nodes_get(n->child.nodes, 0);
		int writes = n->props != token_membership && n->props != token_properties && n->props != token_expression
			&& (n->props == token_initialize || n->props == token_assignment || n->props == token_increment
				|| n->props == token_decrement || lf_compound(n->props));
		if (writes && x && x->token == token_identifier && x->child_kind == CHILD_STR && text_equal(x->child.str, name)) return 1;
	}
	if (n->child_kind != CHILD_NODES || !n->child.nodes) return 0;
	for (size_t i = 0; i < n->child.nodes->length; i++) if (vl_assigns(n->child.nodes->items[i], name)) return 1;
	return 0;
}

/* a variable the loop being versioned never assigns */
static int vl_invariant (Node *n) {
	return vl_loop && n && n->token == token_identifier && !n->self && n->child_kind == CHILD_STR && !vl_assigns(vl_loop, n->child.str);
}

/* Emit a versioned-loop label. */
static void put_vl_label (Buf *buf, const char *prefix, int64_t exit) {
	put(buf, prefix);
	put_i64(buf, exit);
	put(buf, ":;");
}

/* Whether an expression is a string: a string literal, a str name, a str cast, or a concatenation. */
static int is_str_expr (Node *n) {
	n = bind_unwrap(n);
	if (!n) return 0;
	if (n->token == token_literal && n->value == token_string) return 1;
	if (n->token == token_identifier && n->declared == token_string) return 1;
	if (n->token != token_expression || n->child_kind != CHILD_NODES || !n->child.nodes) return 0;
	if (n->value == token_operator && n->props == token_string) return 1;
	if (n->value == token_operator && n->props == token_addition)
		return is_str_expr(nodes_get(n->child.nodes, 0)) || is_str_expr(nodes_get(n->child.nodes, 1));
	return 0;
}

/* Whether an expression is a flt value: a flt name, a cast, sqrt, or arithmetic that includes one. */
static int is_flt_expr (Node *n) {
	if (!n) return 0;
	if (is_flt_id(n)) return 1;
	Node *sq = flt_sqrt_arg(n);
	if (sq && is_flt_expr(sq)) return 1;
	if (n->token == token_expression) {
		if (n->value == token_operator) {
			if (n->props == token_float) return 1;
			switch (n->props) {
				case token_addition:
					if (is_str_expr(nodes_get(n->child.nodes, 0)) || is_str_expr(nodes_get(n->child.nodes, 1))) return 0;
					/* fall through: addition of two numeric operands can still be flt */
				case token_subtract:
				case token_multiply:
				case token_division:
					return is_flt_expr(nodes_get(n->child.nodes, 0)) || is_flt_expr(nodes_get(n->child.nodes, 1));
				default: return 0;
			}
		}
		if (n->child.nodes && n->child.nodes->length == 1) {
			return is_flt_expr(n->child.nodes->items[0]);
		}
	}
	return 0;
}

/* A C f64 expression for a flt value. */
static Text *compile_flt_expr (Node *n, Node *frame, int64_t stack, int64_t index) {
	if (!n) return emit_done(text_ascii("0.0"));
	Node *sq = flt_sqrt_arg(n);
	Node *sq_obj = sq ? nodes_get(nodes_get(n->child.nodes, 0)->child.nodes, 0) : NULL;
	if (fast_on && sq && sq_obj->global && is_flt_expr(sq)) {
		Buf buf = buf_new();
		put(&buf, "sqrt(");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_flt_expr(sq, frame, stack, index);emit_sink=emit_inner;}
		put(&buf, ")");
		return finish(&buf);
	}
	if (fast_on && fast_typed_call(n)) {
		Node *callee = nodes_get(n->child.nodes, 0), *args = nodes_get(n->child.nodes, 1);
		Buf buf = buf_new();
		put(&buf, "fun");
		put_i64(&buf, typed_name[typed_find_slot(callee->value)]);
		put(&buf, "_f(");
		for (size_t i = 0; i < args->child.nodes->length; i++) {
			if (i) put(&buf, ",");
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_flt_expr(args->child.nodes->items[i], frame, stack, index);emit_sink=emit_inner;}
		}
		put(&buf, ")");
		return finish(&buf);
	}
	if (flt_field_key(n) && scar_site(nodes_get(n->child.nodes, 0)) >= 0) {
		Buf buf = buf_new();
		Node *recv = nodes_get(n->child.nodes, 0);
		put(&buf, "any_to_f64(");
		if (scar_call_fill(recv)) {
			put(&buf, "({");
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(token_expression, recv, frame, stack, index);emit_sink=emit_inner;}
			put_text(&buf, scar_slot(scar_site(recv), scar_field(scar_site(recv), flt_field_key(n))));
			put(&buf, ";})");
		} else put_text(&buf, scar_slot(scar_site(recv), scar_field(scar_site(recv), flt_field_key(n))));
		put(&buf, ")");
		return finish(&buf);
	}
	if (fast_on && fast_field(n)) return fast_field_read(n, frame, stack, index);
	int local = fast_on ? fast_find_local(n, frame, stack, 0) : -1;
	if (local >= 0) {
		Buf buf = buf_new();
		put_fast_name(&buf, "_fl", local);
		return finish(&buf);
	}
	if (is_int_expr(n)) {
		Buf buf = buf_new();
		put(&buf, "((f64)");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_int_expr(n, frame, stack, index);emit_sink=emit_inner;}
		put(&buf, ")");
		return finish(&buf);
	}
	if (sq && sq_obj->constant && sq_obj->global && is_flt_expr(sq)) {
		Buf buf = buf_new();
		put(&buf, "sqrt(");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_flt_expr(sq, frame, stack, index);emit_sink=emit_inner;}
		put(&buf, ")");
		return finish(&buf);
	}
	if (n->token == token_expression && n->value == token_operator && n->props == token_expression
			&& n->child_kind == CHILD_NODES && n->child.nodes) {
		Node *callee = nodes_get(n->child.nodes, 0), *args = nodes_get(n->child.nodes, 1);
		int t = callee && callee->token == token_identifier && callee->global ? typed_find_slot(callee->value) : -1;
		int ok = t >= 0 && args && args->child_kind == CHILD_NODES && args->child.nodes
			&& (int64_t)args->child.nodes->length == typed_params[t];
		for (size_t i = 0; ok && i < args->child.nodes->length; i++) ok = flt_pure(args->child.nodes->items[i]);
		if (ok && (callee->constant || known_callee(callee))) {
			Buf buf = buf_new();
			put(&buf, "fun");
			put_i64(&buf, typed_name[t]);
			put(&buf, "_f(");
			for (size_t i = 0; i < args->child.nodes->length; i++) {
				if (i) put(&buf, ",");
				{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_flt_expr(args->child.nodes->items[i], frame, stack, index);emit_sink=emit_inner;}
			}
			put(&buf, ")");
			return finish(&buf);
		}
		if (ok) {
			/* a lambda binding can be reassigned, so the twin runs only while the name still holds it */
			int64_t k = flt_tmp++;
			Buf buf = buf_new();
			put(&buf, "({i64 _tc");
			put_i64(&buf, k);
			put(&buf, ";{");
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_identifier_prologue(0, callee, frame, stack, callee->index);emit_sink=emit_inner;}
			put(&buf, "_tc");
			put_i64(&buf, k);
			put(&buf, "=*pax;}");
			for (size_t i = 0; i < args->child.nodes->length; i++) {
				put(&buf, "f64 _ta");
				put_i64(&buf, k);
				put(&buf, "_");
				put_i64(&buf, (int64_t)i);
				put(&buf, "=");
				{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_flt_expr(args->child.nodes->items[i], frame, stack, index);emit_sink=emit_inner;}
				put(&buf, ";");
			}
			put(&buf, "(any_is_fun(_tc");
			put_i64(&buf, k);
			put(&buf, ")&&fun_to_get(any_to_val(_tc");
			put_i64(&buf, k);
			put(&buf, ",p64),x64)==&fun");
			put_i64(&buf, typed_name[t]);
			put(&buf, ")?fun");
			put_i64(&buf, typed_name[t]);
			put(&buf, "_f(");
			for (size_t i = 0; i < args->child.nodes->length; i++) {
				if (i) put(&buf, ",");
				put(&buf, "_ta");
				put_i64(&buf, k);
				put(&buf, "_");
				put_i64(&buf, (int64_t)i);
			}
			put(&buf, "):({");
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(0, n, frame, stack, index);emit_sink=emit_inner;}
			put(&buf, "any_to_f64(rax);});})");
			return finish(&buf);
		}
	}
	if (is_flt_id(n)) {
		Buf buf = buf_new();
		put(&buf, "({");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_identifier_prologue(0, n, frame, stack, n->index);emit_sink=emit_inner;}
		put(&buf, flt_in_object(n, frame) ? "any_to_f64(*pax);})" : "bits_to_f64(*pax);})");
		return finish(&buf);
	}
	Node *element = flt_element_index(n);
	if (element) {
		int64_t k = flt_tmp++;
		Buf buf = buf_new();
		put(&buf, "({");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(0, nodes_get(n->child.nodes, 0), frame, stack, index);emit_sink=emit_inner;}
		put(&buf, "i64 _ao");
		put_i64(&buf, k);
		put(&buf, "=rax;");
		if (flt_raw_index(element)) {
			put(&buf, "idx_get_f64_i(");
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_int_expr(element, frame, stack, index);emit_sink=emit_inner;}
			put(&buf, ",_ao");
			put_i64(&buf, k);
			put(&buf, ");})");
		} else {
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(0, element, frame, stack, index);emit_sink=emit_inner;}
			put(&buf, "idx_get_f64(rax,_ao");
			put_i64(&buf, k);
			put(&buf, ");})");
		}
		return finish(&buf);
	}
	Node *field = flt_field_key(n);
	if (field) {
		int64_t k = flt_tmp++;
		Buf buf = buf_new();
		put(&buf, "({");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(0, nodes_get(n->child.nodes, 0), frame, stack, index);emit_sink=emit_inner;}
		put(&buf, "i64 _ko");
		put_i64(&buf, k);
		put(&buf, "=rax;");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_key(field->child.str);emit_sink=emit_inner;}
		put(&buf, "static fsite _kp");
		put_i64(&buf, k);
		put(&buf, "={-1};key_get_f64(rax,_ko");
		put_i64(&buf, k);
		put(&buf, ",&_kp");
		put_i64(&buf, k);
		put(&buf, ");})");
		return finish(&buf);
	}
	if (n->token == token_literal || n->token == token_operator) {
		int64_t kind = n->token == token_operator ? n->props : n->value;
		if (kind == token_identifier || kind == token_variable) kind = n->props;
		if (kind == token_number) {
			char num[64];
			if (n->literal_exact == 1) {
				double v = (double)n->literal_coef * pow(10.0, (double)n->props);
				snprintf(num, sizeof(num), "(%a)", v);
			} else {
				snprintf(num, sizeof(num), "(%a)", n->child.num);
			}
			return emit_done(text_ascii(num));
		}
		if (kind == token_subtract || kind == token_addition) return emit_done(text_ascii("0.0"));
	}
	if (n->token == token_expression) {
		if (n->value == token_operator) {
			Node *lhs = nodes_get(n->child.nodes, 0), *rhs = nodes_get(n->child.nodes, 1);
			if (n->props == token_float) return compile_flt_expr(rhs, frame, stack, index);
			if (n->props == token_addition && (is_str_expr(lhs) || is_str_expr(rhs))) {
				Buf buf = buf_new();
				put(&buf, "({");
				{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(0, n, frame, stack, index);emit_sink=emit_inner;}
				put(&buf, "any_to_f64(rax);})");
				return finish(&buf);
			}
			const char *op = NULL;
			switch (n->props) {
				case token_addition: op = "+"; break;
				case token_subtract: op = "-"; break;
				case token_multiply: op = "*"; break;
				case token_division: op = "/"; break;
			}
			if (op) {
				Buf buf = buf_new();
				put(&buf, "(");
				{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_flt_expr(lhs, frame, stack, index);emit_sink=emit_inner;}
				put(&buf, op);
				{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_flt_expr(rhs, frame, stack, index);emit_sink=emit_inner;}
				put(&buf, ")");
				return finish(&buf);
			}
		} else if (n->child.nodes && n->child.nodes->length == 1) {
			return compile_flt_expr(n->child.nodes->items[0], frame, stack, index);
		}
	}
	Buf buf = buf_new();
	put(&buf, "({");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(0, n, frame, stack, index);emit_sink=emit_inner;}
	put(&buf, "any_to_f64(rax);})");
	return finish(&buf);
}

/* Bindings stored once with one function literal, and never written again, are
   stable: a call can name that function directly. A call is ready only where the
   store has already run, including calls inside the function's own body. */
static Node **bind_frame;
static int64_t *bind_slot;
static Node **bind_fn;
static int *bind_stores, *bind_bad, *bind_stable;
static unsigned char *prim_ready, *prim_global_ok, *rex_bad;
static int *bind_held, *bind_moved, *bind_from, *bind_escape;
static Node **bind_hold;
static int *bind_init_at, *bind_enter_at;
static Node **bind_shape, **bind_elem;
static unsigned char *str_shared;
static int bind_n, bind_cap;
static int *bind_tab, bind_tab_cap;
/* top-level calls remember the function a reassigned name still holds at that point */
static Node **flow_id, **flow_fn;
static int flow_n, flow_cap;
static int *prop_bind;
static Text **prop_key;
static int *prop_next, *prop_head, *prop_tail;
static int prop_n, prop_cap, prop_head_cap;
static Node **fun_nodes;
static int fun_n, fun_cap;
static int *fun_tab, fun_tab_cap;
static Node **ready_id;
static int ready_n, ready_cap;
static int *ready_tab, ready_tab_cap;
static int *flow_tab, flow_tab_cap;
static int *inline_ok_fn, *inline_pure_fn, *memo_pure_fn, *memo_need_fn;
static Node **fun_ret_lit;
static unsigned char *fun_ret_ok;
static void memo_classify (Node *program);

typedef struct { Node *frame; int64_t slot; } BindKey;
static int bind_same (int at, void *key) {
	BindKey *k = key;
	return bind_frame[at] == k->frame && bind_slot[at] == k->slot;
}
static int fun_same (int at, void *key) {
	return fun_nodes[at] == *(Node **)key;
}
static int ready_same (int at, void *key) {
	return ready_id[at] == *(Node **)key;
}
static int flow_same (int at, void *key) {
	return flow_id[at] == *(Node **)key;
}

/* Grow the parallel binding arrays together, including the initial reservation. */
static void bind_room (int need) {
	if (need <= bind_cap) return;
	int old = bind_cap;
	bind_frame = idx_grow(bind_frame, &bind_cap, need, sizeof(Node *));
	bind_slot = realloc(bind_slot, (size_t)bind_cap * sizeof(int64_t));
	bind_fn = realloc(bind_fn, (size_t)bind_cap * sizeof(Node *));
	bind_stores = realloc(bind_stores, (size_t)bind_cap * sizeof(int));
	bind_bad = realloc(bind_bad, (size_t)bind_cap * sizeof(int));
	bind_stable = realloc(bind_stable, (size_t)bind_cap * sizeof(int));
	prim_ready = realloc(prim_ready, (size_t)bind_cap);
	prim_global_ok = realloc(prim_global_ok, (size_t)bind_cap);
	bind_held = realloc(bind_held, (size_t)bind_cap * sizeof(int));
	bind_moved = realloc(bind_moved, (size_t)bind_cap * sizeof(int));
	bind_from = realloc(bind_from, (size_t)bind_cap * sizeof(int));
	bind_escape = realloc(bind_escape, (size_t)bind_cap * sizeof(int));
	bind_hold = realloc(bind_hold, (size_t)bind_cap * sizeof(Node *));
	bind_init_at = realloc(bind_init_at, (size_t)bind_cap * sizeof(int));
	bind_enter_at = realloc(bind_enter_at, (size_t)bind_cap * sizeof(int));
	bind_shape = realloc(bind_shape, (size_t)bind_cap * sizeof(Node *));
	bind_elem = realloc(bind_elem, (size_t)bind_cap * sizeof(Node *));
	str_shared = realloc(str_shared, (size_t)bind_cap);
	rex_bad = realloc(rex_bad, (size_t)bind_cap);
	if (!bind_slot || !bind_fn || !bind_stores || !bind_bad || !bind_stable || !prim_ready || !prim_global_ok
			|| !bind_held || !bind_moved || !bind_from || !bind_escape || !bind_hold
			|| !bind_init_at || !bind_enter_at || !bind_shape || !bind_elem || !str_shared || !rex_bad) ally_fatal("ally: out of memory");
	if (bind_cap > old) {
		memset(bind_slot + old, 0, (size_t)(bind_cap - old) * sizeof(int64_t));
		memset(bind_fn + old, 0, (size_t)(bind_cap - old) * sizeof(Node *));
		memset(prim_ready + old, 0, (size_t)(bind_cap - old));
		memset(prim_global_ok + old, 0, (size_t)(bind_cap - old));
		memset(str_shared + old, 0, (size_t)(bind_cap - old));
	}
}
static void bind_rehash (void) {
	idx_tab_fit(&bind_tab, &bind_tab_cap, bind_cap ? bind_cap : 1);
	for (int i = 0; i < bind_tab_cap; i++) bind_tab[i] = -1;
	for (int i = 0; i < bind_n; i++) idx_tab_put(bind_tab, bind_tab_cap, idx_mix_slot(bind_frame[i], bind_slot[i]), i);
}
static void fun_rehash (void) {
	idx_tab_fit(&fun_tab, &fun_tab_cap, fun_n + 1);
	for (int i = 0; i < fun_tab_cap; i++) fun_tab[i] = -1;
	for (int i = 0; i < fun_n; i++) idx_tab_put(fun_tab, fun_tab_cap, idx_mix_ptr(fun_nodes[i]), i);
}
static void ready_rehash (void) {
	idx_tab_fit(&ready_tab, &ready_tab_cap, ready_n + 1);
	for (int i = 0; i < ready_tab_cap; i++) ready_tab[i] = -1;
	for (int i = 0; i < ready_n; i++) idx_tab_put(ready_tab, ready_tab_cap, idx_mix_ptr(ready_id[i]), i);
}
static void flow_rehash (void) {
	idx_tab_fit(&flow_tab, &flow_tab_cap, flow_n + 1);
	for (int i = 0; i < flow_tab_cap; i++) flow_tab[i] = -1;
	for (int i = 0; i < flow_n; i++) {
		/* the first note for a call site wins */
		if (idx_tab_get(flow_tab, flow_tab_cap, idx_mix_ptr(flow_id[i]), flow_same, &flow_id[i]) < 0)
			idx_tab_put(flow_tab, flow_tab_cap, idx_mix_ptr(flow_id[i]), i);
	}
}

/* Drop expression wrappers that only hold one child. */
static Node *bind_unwrap (Node *n) {
	while (n && n->token == token_expression && n->value != token_operator && n->child_kind == CHILD_NODES
			&& n->child.nodes && n->child.nodes->length == 1) n = n->child.nodes->items[0];
	return n;
}

/* Find or create the binding record for an identifier. -1 when there is none. */
static int bind_of (Node *id, int create) {
	if (!id || id->token != token_identifier) return -1;
	Node *frame = NULL;
	int64_t slot = id->index;
	if (id->global || (id->frame && id->frame->state == 0 && !id->state)) {
		slot = id->global ? id->value : id->index;
	} else {
		frame = id->target ? id->target : id->frame;
		if (!frame) return -1;
	}
	BindKey key = {frame, slot};
	int found = idx_tab_get(bind_tab, bind_tab_cap, idx_mix_slot(frame, slot), bind_same, &key);
	if (found >= 0) return found;
	if (!create) return -1;
	bind_room(bind_n + 1);
	int i = bind_n++;
	bind_frame[i] = frame;
	bind_slot[i] = slot;
	bind_fn[i] = NULL;
	bind_stores[i] = 0;
	bind_bad[i] = 0;
	bind_stable[i] = 0;
	bind_held[i] = 0;
	bind_moved[i] = 0;
	bind_from[i] = -1;
	bind_escape[i] = 0;
	bind_hold[i] = NULL;
	if (str_shared) str_shared[i] = 0;
	if (bind_n * 2 > bind_tab_cap) bind_rehash();
	else idx_tab_put(bind_tab, bind_tab_cap, idx_mix_slot(frame, slot), i);
	return i;
}

/* The reserved index of a function literal, or -1 when it has none. */
static int64_t fun_lookup (Node *fn) {
	if (!fn) return -1;
	return idx_tab_get(fun_tab, fun_tab_cap, idx_mix_ptr(fn), fun_same, &fn);
}

/* Reserve an index for every function literal in the tree. */
static void fun_reserve (Node *n) {
	if (!n || !(n->subtree_flags & HAS_FUNCTION)) return;
	if (n->token == token_literal && n->value == token_function) {
		fun_nodes = idx_grow(fun_nodes, &fun_cap, fun_n + 1, sizeof(Node *));
		fun_nodes[fun_n] = n;
		if ((fun_n + 1) * 2 > fun_tab_cap) {
			fun_n++;
			fun_rehash();
		} else {
			idx_tab_put(fun_tab, fun_tab_cap, idx_mix_ptr(n), fun_n);
			fun_n++;
		}
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) fun_reserve(n->child.nodes->items[i]);
	}
}

static unsigned char *fun_reach;
static int fun_side;
static int **fun_succ, *fun_succ_n, *fun_succ_cap, fun_succ_side;

/* Index a function-by-function matrix stored as one flat array. */
static unsigned char *fun_cell (unsigned char *mat, int from, int to) {
	return mat + (size_t)from * (size_t)fun_side + (size_t)to;
}

/* Record one known call edge, skipping a duplicate. */
static void fun_succ_add (int from, int to) {
	for (int i = 0; i < fun_succ_n[from]; i++) if (fun_succ[from][i] == to) return;
	if (fun_succ_n[from] == fun_succ_cap[from]) {
		int next = fun_succ_cap[from] ? fun_succ_cap[from] * 2 : 4;
		int *grown = realloc(fun_succ[from], (size_t)next * sizeof(int));
		if (!grown) ally_fatal("ally: out of memory");
		fun_succ[from] = grown;
		fun_succ_cap[from] = next;
	}
	fun_succ[from][fun_succ_n[from]++] = to;
}

/* Record a known call from one function to another. Nested function literals keep their own calls. */
static void fun_edge_walk (Node *n, int from) {
	if (!n) return;
	if (n->token == token_literal && n->value == token_function && fun_lookup(n) != from) return;
	if (n->token == token_expression && n->value == token_operator && n->props == token_expression
			&& n->child_kind == CHILD_NODES && n->child.nodes) {
		int64_t to = fun_lookup(known_callee(n->child.nodes->items[0]));
		if (to >= 0 && to < fun_n) fun_succ_add(from, (int)to);
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) fun_edge_walk(n->child.nodes->items[i], from);
	}
	if (n->superclass) fun_edge_walk(n->superclass, from);
}

/* Mark every function that `from` can reach through known calls. */
static void fun_reach_walk (int from, int at) {
	for (int i = 0; i < fun_succ_n[at]; i++) {
		int to = fun_succ[at][i];
		if (*fun_cell(fun_reach, from, to)) continue;
		*fun_cell(fun_reach, from, to) = 1;
		fun_reach_walk(from, to);
	}
}

/* Build the call graph once bindings are known, so a tail call can tell whether it is recursive. */
static void fun_cycle_analyze (void) {
	fun_side = fun_n > 0 ? fun_n : 1;
	free(fun_reach);
	fun_reach = calloc((size_t)fun_side * (size_t)fun_side, 1);
	if (!fun_reach) ally_fatal("ally: out of memory");
	if (fun_succ_side < fun_side) {
		for (int i = 0; i < fun_succ_side; i++) free(fun_succ[i]);
		free(fun_succ);
		free(fun_succ_n);
		free(fun_succ_cap);
		fun_succ = calloc((size_t)fun_side, sizeof(int *));
		fun_succ_n = calloc((size_t)fun_side, sizeof(int));
		fun_succ_cap = calloc((size_t)fun_side, sizeof(int));
		if (!fun_succ || !fun_succ_n || !fun_succ_cap) ally_fatal("ally: out of memory");
		fun_succ_side = fun_side;
	} else {
		for (int i = 0; i < fun_succ_side; i++) fun_succ_n[i] = 0;
	}
	for (int i = 0; i < fun_n; i++) {
		Node *fn = fun_nodes[i];
		if (!fn || !fn->child.nodes || fn->child.nodes->length < 2) continue;
		fun_edge_walk(fn->child.nodes->items[1], i);
	}
	if (fun_n) for (int i = 0; i < fun_n; i++) fun_reach_walk(i, i);
}

/* A tail call is recursive when the callee can call back into the caller, including a self call. */
static int fun_tail_cycle (int64_t from, int64_t to) {
	if (from < 0 || to < 0 || from >= fun_n || to >= fun_n) return 0;
	return *fun_cell(fun_reach, (int)to, (int)from);
}

/* Whether an operator writes its left operand. */
static int assign_op (int64_t op) {
	switch (op) {
		case token_initialize: case token_assignment: case token_assignment_addition:
		case token_assignment_subtract: case token_assignment_multiply: case token_assignment_division:
		case token_assignment_modulous: case token_assignment_bitwise_or: case token_assignment_bitwise_xor:
		case token_assignment_bitwise_and: case token_assignment_exponent:
		case token_assignment_shift_arithmetic_left: case token_assignment_shift_arithmetic_right:
		case token_assignment_shift_logical_left: case token_assignment_shift_logical_right:
		case token_assignment_optional: case token_assignment_logical_and:
		case token_assignment_logical_or: case token_assignment_logical_null:
		case token_increment: case token_decrement:
			return 1;
		default:
			return 0;
	}
}

/* Record a write to an identifier and whether it stores one function literal. */
static void bind_write_id (Node *id, Node *rhs, int plain) {
	int b = bind_of(id, 1);
	if (b < 0) return;
	rhs = bind_unwrap(rhs);
	if (!bind_held[b] && plain) {
		bind_held[b] = 1;
		bind_hold[b] = rhs;
	} else {
		bind_moved[b] = 1;
	}
	if (plain && rhs && rhs->token == token_literal && rhs->value == token_function && bind_stores[b] == 0 && !bind_bad[b]) {
		bind_fn[b] = rhs;
		bind_stores[b] = 1;
		return;
	}
	if (plain && rhs && rhs->token == token_identifier && bind_stores[b] == 0 && !bind_bad[b]) {
		bind_from[b] = bind_of(rhs, 1);
		bind_stores[b] = 1;
		return;
	}
	bind_stores[b]++;
	bind_bad[b] = 1;
	bind_fn[b] = NULL;
	bind_from[b] = -1;
}

/* Record writes through an assignment target. */
static void bind_write_lhs (Node *lhs, Node *rhs, int plain) {
	lhs = bind_unwrap(lhs);
	if (!lhs) return;
	if (lhs->token == token_identifier) {
		bind_write_id(lhs, rhs, plain);
		return;
	}
	if (lhs->token == token_expression && lhs->value == token_operator
			&& (lhs->props == token_properties || lhs->props == token_assignment_properties
				|| lhs->props == token_membership || lhs->props == token_assignment_membership
				|| lhs->props == token_properties_optional)) return;
	if (lhs->child_kind == CHILD_NODES && lhs->child.nodes) {
		for (size_t i = 0; i < lhs->child.nodes->length; i++) bind_write_lhs(lhs->child.nodes->items[i], NULL, 0);
	}
}

/* Scan the tree for assignments, parameters, loop bindings and catch bindings. */
static void bind_scan (Node *n) {
	if (!n) return;
	if (n->token == token_expression && n->value == token_operator && n->child_kind == CHILD_NODES && n->child.nodes) {
		Node *lhs = n->child.nodes->length ? n->child.nodes->items[0] : NULL;
		Node *rhs = n->child.nodes->length > 1 ? n->child.nodes->items[1] : NULL;
		if (assign_op(n->props) && lhs) {
			int plain = n->props == token_initialize || n->props == token_assignment;
			bind_write_lhs(lhs, rhs, plain);
		}
	}
	if ((n->token == token_statement || n->token == token_expression)
			&& (n->props == token_for_in || n->props == token_for_of || n->value == token_for_in || n->value == token_for_of)
			&& n->child_kind == CHILD_NODES && n->child.nodes && n->child.nodes->length) {
		bind_write_lhs(n->child.nodes->items[0], NULL, 0);
	}
	if (n->props == token_parameters && n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) {
			Node *p = bind_unwrap(n->child.nodes->items[i]);
			if (p && p->token == token_expression && p->child_kind == CHILD_NODES && p->child.nodes && p->child.nodes->length)
				p = bind_unwrap(p->child.nodes->items[0]);
			if (p && p->token == token_identifier) bind_write_lhs(p, NULL, 0);
		}
	}
	if ((n->token == token_statement || n->token == token_catch || n->props == token_catch || n->value == token_catch)
			&& n->child_kind == CHILD_NODES && n->child.nodes && n->child.nodes->length
			&& (n->value == token_catch || n->props == token_catch || n->token == token_catch)) {
		Node *bound = n->child.nodes->items[0];
		if (bound && bound->token == token_expression && bound->props == token_assignment && bound->child_kind == CHILD_NODES && bound->child.nodes)
			bound = bound->child.nodes->items[0];
		bind_write_lhs(bound, NULL, 0);
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) bind_scan(n->child.nodes->items[i]);
	}
}

/* Whether this call site is known to run after the callee's store. */
static int call_ready (Node *id) {
	if (!id) return 0;
	return idx_tab_get(ready_tab, ready_tab_cap, idx_mix_ptr(id), ready_same, &id) >= 0;
}

/* Mark a call site as running after the callee's store. */
static void ready_mark (Node *id) {
	if (!id || call_ready(id)) return;
	ready_id = idx_grow(ready_id, &ready_cap, ready_n + 1, sizeof(Node *));
	ready_id[ready_n] = id;
	if ((ready_n + 1) * 2 > ready_tab_cap) {
		ready_n++;
		ready_rehash();
	} else {
		idx_tab_put(ready_tab, ready_tab_cap, idx_mix_ptr(id), ready_n);
		ready_n++;
	}
}

/* The function a stable name holds, or NULL. */
static Node *stable_callee (Node *callee) {
	callee = bind_unwrap(callee);
	if (!callee || callee->token != token_identifier) return NULL;
	int b = bind_of(callee, 0);
	if (b < 0 || !bind_stable[b]) return NULL;
	return bind_fn[b];
}

/* The function a top-level call was recorded as holding, or NULL. */
static Node *flow_known (Node *id) {
	if (!id) return NULL;
	int at = idx_tab_get(flow_tab, flow_tab_cap, idx_mix_ptr(id), flow_same, &id);
	return at >= 0 ? flow_fn[at] : NULL;
}

/* the function this call holds: a name never reassigned, or a top-level name before its next reassignment */
static Node *known_callee (Node *callee) {
	Node *stable = stable_callee(callee);
	if (stable && call_ready(callee)) return stable;
	callee = bind_unwrap(callee);
	if (!callee || callee->token != token_identifier) return NULL;
	return flow_known(callee);
}

/* Whether a binding was stored once and never moved. */
static int bind_fixed (int b) {
	return b >= 0 && bind_held[b] && !bind_moved[b];
}

/* The value of a named entry in an object literal, or NULL. */
static Node *lit_prop_value (Node *lit, Text *key) {
	if (!lit || !key || lit->token != token_subroutine || lit->types != token_subroutine
			|| lit->child_kind != CHILD_NODES || !lit->child.nodes) return NULL;
	for (size_t i = 0; i < lit->child.nodes->length; i++) {
		Node *e = lit->child.nodes->items[i];
		Text *name = lit_entry_name(e);
		if (name && text_equal(name, key)) return bind_unwrap(e->child.nodes->items[1]);
	}
	return NULL;
}

static int *prop_tab, prop_tab_cap;
static unsigned char *prop_any;
static int prop_any_cap;

typedef struct { int b; Text *key; } PropKey;

static uint32_t prop_hash (int b, Text *key) {
	return idx_mix_text(key) ^ ((uint32_t)b * 16777619u);
}

static int prop_same (int at, void *key) {
	PropKey *k = key;
	if (prop_bind[at] != k->b) return 0;
	if (!prop_key[at] || !k->key) return prop_key[at] == k->key;
	return text_equal(prop_key[at], k->key);
}

static void prop_rehash (void) {
	idx_tab_fit(&prop_tab, &prop_tab_cap, prop_n + 1);
	for (int i = 0; i < prop_tab_cap; i++) prop_tab[i] = -1;
	for (int i = 0; i < prop_n; i++) {
		PropKey key = {prop_bind[i], prop_key[i]};
		if (idx_tab_get(prop_tab, prop_tab_cap, prop_hash(prop_bind[i], prop_key[i]), prop_same, &key) < 0)
			idx_tab_put(prop_tab, prop_tab_cap, prop_hash(prop_bind[i], prop_key[i]), i);
	}
}

/* Record that a property of a binding is written. */
static void prop_mark (int b, Text *key) {
	if (b < 0) return;
	int old = prop_cap;
	prop_bind = idx_grow(prop_bind, &prop_cap, prop_n + 1, sizeof(int));
	if (prop_cap != old || !prop_key) {
		prop_key = realloc(prop_key, (size_t)prop_cap * sizeof(Text *));
		prop_next = realloc(prop_next, (size_t)prop_cap * sizeof(int));
		if (!prop_key || !prop_next) ally_fatal("ally: out of memory");
	}
	if (b >= prop_any_cap) {
		int next = prop_any_cap ? prop_any_cap : 16;
		while (next <= b) next *= 2;
		unsigned char *grown = realloc(prop_any, (size_t)next);
		if (!grown) ally_fatal("ally: out of memory");
		memset(grown + prop_any_cap, 0, (size_t)(next - prop_any_cap));
		prop_any = grown;
		prop_any_cap = next;
	}
	prop_bind[prop_n] = b;
	prop_key[prop_n] = key;
	if (!key) prop_any[b] = 1;
	if (b >= prop_head_cap) {
		int next = prop_head_cap ? prop_head_cap : 16;
		while (next <= b) next *= 2;
		int *heads = realloc(prop_head, (size_t)next * sizeof(int));
		int *tails = realloc(prop_tail, (size_t)next * sizeof(int));
		if (!heads || !tails) ally_fatal("ally: out of memory");
		for (int i = prop_head_cap; i < next; i++) heads[i] = tails[i] = -1;
		prop_head = heads;
		prop_tail = tails;
		prop_head_cap = next;
	}
	prop_next[prop_n] = -1;
	if (prop_head[b] < 0) prop_head[b] = prop_n;
	else prop_next[prop_tail[b]] = prop_n;
	prop_tail[b] = prop_n;
	prop_n++;
	if (!prop_tab_cap || prop_n * 2 > prop_tab_cap) prop_rehash();
	else {
		PropKey found = {b, key};
		if (idx_tab_get(prop_tab, prop_tab_cap, prop_hash(b, key), prop_same, &found) < 0)
			idx_tab_put(prop_tab, prop_tab_cap, prop_hash(b, key), prop_n - 1);
	}
}

/* Whether a property of a binding, or any property, is written. */
static int prop_written (int b, Text *key) {
	if (b < 0) return 0;
	if (key && prop_any && b < prop_any_cap && prop_any[b]) return 1;
	if (!prop_tab_cap) return 0;
	PropKey found = {b, key};
	return idx_tab_get(prop_tab, prop_tab_cap, prop_hash(b, key), prop_same, &found) >= 0;
}

/* Whether the tree contains a call. Nested function literals are not entered. */
static int hold_has_call (Node *n) {
	if (!n || !(n->subtree_flags & HAS_CALL)) return 0;
	if (n->token == token_expression && n->value == token_operator && n->props == token_expression) return 1;
	if (n->token == token_literal && n->value == token_function) return 0;
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) if (hold_has_call(n->child.nodes->items[i])) return 1;
	}
	return n->superclass ? hold_has_call(n->superclass) : 0;
}

/* object uses that are not a property read or a method receiver can replace the object or its keys */
static void hold_escape (Node *n, Node *parent, int64_t parent_props) {
	if (!n) return;
	if (n->token == token_identifier) {
		int b = bind_of(n, 0);
		int kept = parent && (parent_props == token_properties || parent_props == token_properties_optional
			|| parent_props == token_assignment_properties || parent_props == token_assignment_properties_optional);
		int self = parent && (parent_props == token_initialize || parent_props == token_assignment) && parent->child_kind == CHILD_NODES
			&& parent->child.nodes && parent->child.nodes->length && bind_unwrap(parent->child.nodes->items[0]) == n;
		int copied = parent && (parent_props == token_initialize || parent_props == token_assignment) && parent->child_kind == CHILD_NODES
			&& parent->child.nodes && parent->child.nodes->length > 1 && bind_unwrap(parent->child.nodes->items[1]) == n
			&& bind_unwrap(parent->child.nodes->items[0]) && bind_unwrap(parent->child.nodes->items[0])->token == token_identifier;
		if (b >= 0 && !kept && !self && !copied) bind_escape[b] = 1;
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		int64_t props = n->token == token_expression && n->value == token_operator ? n->props : 0;
		for (size_t i = 0; i < n->child.nodes->length; i++) hold_escape(n->child.nodes->items[i], n, props);
	}
	if (n->superclass) hold_escape(n->superclass, n, 0);
}

/* Whether this call is console.print or console.write. */
static int str_print_call (Node *n) {
	n = bind_unwrap(n);
	if (!n || n->token != token_expression || n->value != token_operator || n->props != token_expression
			|| n->child_kind != CHILD_NODES || !n->child.nodes || !n->child.nodes->length) return 0;
	Node *callee = bind_unwrap(n->child.nodes->items[0]);
	if (!callee || callee->token != token_expression || callee->value != token_operator
			|| callee->props != token_properties || !callee->child.nodes || callee->child.nodes->length != 2) return 0;
	Node *obj = bind_unwrap(callee->child.nodes->items[0]), *key = callee->child.nodes->items[1];
	return obj && obj->token == token_identifier && obj->child.str && text_eq(obj->child.str, "console")
		&& key && key->token == token_identifier && key->child.str
		&& (text_eq(key->child.str, "print") || text_eq(key->child.str, "write"));
}

/* Mark a name shared unless this use only reads it or writes the same unique string. */
static void str_share_id (Node *n, int keep) {
	n = bind_unwrap(n);
	if (!n || n->token != token_identifier) return;
	int b = bind_of(n, 0);
	if (b >= 0 && !keep && str_shared) str_shared[b] = 1;
}

/* Walk a tree and mark every string name that is not uniquely owned. */
static void str_share_walk (Node *n);

/* Keep a direct identifier argument, and walk anything nested. */
static void str_share_keep (Node *n) {
	Node *u = bind_unwrap(n);
	if (u && u->token == token_identifier) return;
	str_share_walk(n);
}

static void str_share_walk (Node *n) {
	if (!n) return;
	if (n->token == token_identifier) {
		str_share_id(n, 0);
		return;
	}
	if (n->props == token_parameters && n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) {
			Node *p = n->child.nodes->items[i];
			if (p && p->token == token_expression && p->value == token_operator
					&& (p->props == token_initialize || p->props == token_assignment)
					&& p->child_kind == CHILD_NODES && p->child.nodes && p->child.nodes->length > 1)
				str_share_walk(p->child.nodes->items[1]);
			else if (p && p->child_kind == CHILD_NODES && p->child.nodes) {
				for (size_t j = 1; j < p->child.nodes->length; j++) str_share_walk(p->child.nodes->items[j]);
			}
		}
		return;
	}
	if (str_print_call(n)) {
		Node *args = n->child.nodes->length > 1 ? n->child.nodes->items[1] : NULL;
		if (args && args->child_kind == CHILD_NODES && args->child.nodes) {
			for (size_t i = 0; i < args->child.nodes->length; i++) str_share_keep(args->child.nodes->items[i]);
		} else str_share_keep(args);
		return;
	}
	if (n->token == token_expression && n->value == token_operator && n->child_kind == CHILD_NODES && n->child.nodes) {
		int64_t props = n->props;
		if (props == token_initialize || props == token_assignment || props == token_assignment_addition) {
			Node *lhs = n->child.nodes->length ? n->child.nodes->items[0] : NULL;
			Node *lu = bind_unwrap(lhs);
			if (lu && lu->token == token_identifier) str_share_id(lu, 1);
			else str_share_walk(lhs);
			if (n->child.nodes->length > 1) str_share_walk(n->child.nodes->items[1]);
			return;
		}
		if (props == token_membership || props == token_assignment_membership) {
			str_share_keep(n->child.nodes->length ? n->child.nodes->items[0] : NULL);
			if (n->child.nodes->length > 1) str_share_walk(n->child.nodes->items[1]);
			return;
		}
		if (props == token_sizeof || props == token_typeof) {
			Node *arg = n->child.nodes->length > 1 ? n->child.nodes->items[1] : (n->child.nodes->length ? n->child.nodes->items[0] : NULL);
			str_share_keep(arg);
			return;
		}
		if (props == token_compare || props == token_uncompare || props == token_deep_compare || props == token_deep_uncompare
				|| props == token_less_than || props == token_greater_than
				|| props == token_equal_less_than || props == token_equal_greater_than) {
			if (n->child.nodes->length) str_share_keep(n->child.nodes->items[0]);
			if (n->child.nodes->length > 1) str_share_keep(n->child.nodes->items[1]);
			return;
		}
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) str_share_walk(n->child.nodes->items[i]);
	}
	if (n->superclass) str_share_walk(n->superclass);
}

/* Whether n names a string whose object no other live value holds. */
static int str_acc_ok (Node *n) {
	n = bind_unwrap(n);
	if (!n || n->token != token_identifier || n->declared != token_string) return 0;
	int b = bind_of(n, 0);
	return b >= 0 && str_shared && !str_shared[b];
}

/* Record property writes, and treat a write through a non-name as escaping every object. */
static void hold_props (Node *n) {
	if (!n) return;
	if (n->token == token_expression && n->value == token_operator && n->child_kind == CHILD_NODES && n->child.nodes
			&& (n->props == token_assignment_properties || n->props == token_assignment_properties_optional
				|| n->props == token_assignment_membership || assign_op(n->props))) {
		Node *lhs = bind_unwrap(n->child.nodes->items[0]);
		if (lhs && lhs->token == token_expression && lhs->value == token_operator && lhs->child_kind == CHILD_NODES && lhs->child.nodes) {
			Node *obj = bind_unwrap(lhs->child.nodes->items[0]);
			Node *key = lhs->child.nodes->length > 1 ? lhs->child.nodes->items[1] : NULL;
			int b = obj && obj->token == token_identifier ? bind_of(obj, 1) : -1;
			if (lhs->props == token_membership || lhs->props == token_assignment_membership || !key || key->token != token_identifier)
				prop_mark(b, NULL);
			else prop_mark(b, key->child.str);
			if (b < 0) {
				/* a write through anything but a name can reach any object */
				for (int i = 0; i < bind_n; i++) bind_escape[i] = 1;
			}
		}
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) hold_props(n->child.nodes->items[i]);
	}
	if (n->superclass) hold_props(n->superclass);
}

/* Whether a method read on this receiver still holds the function from its object literal. */
static int method_fixed (Node *recv, Node *key) {
	recv = bind_unwrap(recv);
	if (!recv || recv->token != token_identifier || !key || key->token != token_identifier) return 0;
	int b = bind_of(recv, 0);
	if (!bind_fixed(b) || bind_escape[b] || prop_written(b, key->child.str)) return 0;
	Node *init = bind_unwrap(bind_hold[b]);
	if (init && init->token == token_identifier) {
		int src = bind_of(init, 0);
		if (!bind_fixed(src) || bind_escape[src] || prop_written(src, key->child.str)) return 0;
		init = bind_unwrap(bind_hold[src]);
	}
	return lit_prop_value(init, key->child.str) != NULL;
}

/* Whether args is a plain argument list, including an empty one. */
static int rex_test_args_ok (Node *args) {
	if (!args) return 1;
	if (args->child_kind != CHILD_NODES || !args->child.nodes) return 1;
	for (size_t i = 0; i < args->child.nodes->length; i++) {
		Node *a = args->child.nodes->items[i];
		if (!a || a->props == token_iterable) return 0;
	}
	return 1;
}

/* Whether this receiver is a regex whose `test` method cannot have been replaced. */
static int rex_test_recv (Node *recv) {
	recv = bind_unwrap(recv);
	if (!recv) return 0;
	/* A regex literal used only at this call is never held, so `test` cannot be written. */
	if (recv->token == token_literal && recv->value == token_regex) return 1;
	if (recv->token != token_identifier) return 0;
	int b = bind_of(recv, 0);
	if (b < 0 || !bind_fixed(b) || bind_escape[b] || prop_written(b, text_ascii("test"))) return 0;
	Node *init = bind_unwrap(bind_hold[b]);
	if (init && init->token == token_identifier) {
		int src = bind_of(init, 0);
		if (src < 0 || !bind_fixed(src) || bind_escape[src] || prop_written(src, text_ascii("test"))) return 0;
		init = bind_unwrap(bind_hold[src]);
	}
	return init && init->token == token_literal && init->value == token_regex;
}

/* The regex literal behind a proven `.test` receiver, or NULL. */
static Node *rex_test_literal (Node *recv) {
	recv = bind_unwrap(recv);
	if (!recv) return NULL;
	if (recv->token == token_literal && recv->value == token_regex) return recv;
	if (recv->token != token_identifier) return NULL;
	int b = bind_of(recv, 0);
	if (b < 0) return NULL;
	Node *init = bind_unwrap(bind_hold[b]);
	if (init && init->token == token_identifier) {
		int src = bind_of(init, 0);
		if (src < 0) return NULL;
		init = bind_unwrap(bind_hold[src]);
	}
	return init && init->token == token_literal && init->value == token_regex ? init : NULL;
}

/* Whether a `.test` call can skip the property lookup and call the regex matcher. */
static int rex_test_direct (Node *recv, Node *key, Node *args) {
	if (!key || key->token != token_identifier || !key->child.str || !text_eq(key->child.str, "test")) return 0;
	if (!rex_test_args_ok(args)) return 0;
	return rex_test_recv(recv);
}

/* Compile a proven regex.test as a direct matcher call, with no property lookup. */
static Text *compile_rex_test (Node *recv, Node *args, Node *frame, int64_t stack, int64_t index) {
	int64_t k = call_tmp++;
	int64_t argc = (args && args->child_kind == CHILD_NODES && args->child.nodes) ? (int64_t)args->child.nodes->length : 0;
	Buf buf = buf_new();
	Node *lit = rex_test_literal(recv);
	if (lit && argc >= 1) {
		/* The compiled pattern is known, so the matcher does not reload it from the object. */
		put(&buf, "{");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(0, method_arg_node(args, 0), frame, stack, index);emit_sink=emit_inner;}
		if (argc == 1) {
			put(&buf, "rax=typ_rex_test_rx(_r");
			put_i64(&buf, regex_literal_slot(lit));
			put(&buf, ",rax);}");
			return finish(&buf);
		}
		put(&buf, "i64 _rt");
		put_i64(&buf, k);
		put(&buf, "=rax;");
		for (int64_t i = 1; i < argc; i++) {
			put(&buf, "{");
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(0, method_arg_node(args, (size_t)i), frame, stack, index);emit_sink=emit_inner;}
			put(&buf, "}");
		}
		put(&buf, "rax=typ_rex_test_rx(_r");
		put_i64(&buf, regex_literal_slot(lit));
		put(&buf, ",_rt");
		put_i64(&buf, k);
		put(&buf, ");}");
		return finish(&buf);
	}
	put(&buf, "{i64 _rt");
	put_i64(&buf, k);
	put(&buf, "[2];{");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(0, recv, frame, stack, index);emit_sink=emit_inner;}
	put(&buf, "_rt");
	put_i64(&buf, k);
	put(&buf, "[0]=rax;}");
	if (argc >= 1) {
		put(&buf, "{");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(0, method_arg_node(args, 0), frame, stack, index);emit_sink=emit_inner;}
		put(&buf, "_rt");
		put_i64(&buf, k);
		put(&buf, "[1]=rax;}");
		for (int64_t i = 1; i < argc; i++) {
			put(&buf, "{");
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(0, method_arg_node(args, (size_t)i), frame, stack, index);emit_sink=emit_inner;}
			put(&buf, "}");
		}
		put(&buf, "rax=typ_rex_test(2,_rt");
		put_i64(&buf, k);
		put(&buf, ");}");
	} else {
		put(&buf, "rax=typ_rex_test(1,_rt");
		put_i64(&buf, k);
		put(&buf, ");}");
	}
	return finish(&buf);
}

#define FLOW_SLOTS 4096
static Node *flow_now[FLOW_SLOTS];
static unsigned char flow_dirty[FLOW_SLOTS];

/* Remember which function a top-level call holds. */
static void flow_note (Node *id, Node *fn) {
	if (!id || flow_known(id)) return;
	int old = flow_cap;
	flow_id = idx_grow(flow_id, &flow_cap, flow_n + 1, sizeof(Node *));
	if (flow_cap != old || !flow_fn) {
		flow_fn = realloc(flow_fn, (size_t)flow_cap * sizeof(Node *));
		if (!flow_fn) ally_fatal("ally: out of memory");
	}
	flow_id[flow_n] = id;
	flow_fn[flow_n] = fn;
	if ((flow_n + 1) * 2 > flow_tab_cap) {
		flow_n++;
		flow_rehash();
	} else {
		idx_tab_put(flow_tab, flow_tab_cap, idx_mix_ptr(id), flow_n);
		flow_n++;
	}
}

/* Mark globals that a function body may reassign. */
static void flow_touch_dirty (Node *n) {
	if (!n) return;
	if (n->token == token_expression && n->value == token_operator && n->child_kind == CHILD_NODES && n->child.nodes
			&& assign_op(n->props)) {
		Node *lhs = bind_unwrap(n->child.nodes->items[0]);
		if (lhs && lhs->token == token_identifier && lhs->global && lhs->value >= 0 && lhs->value < FLOW_SLOTS)
			flow_dirty[lhs->value] = 1;
	}
	if ((n->props == token_for_in || n->props == token_for_of || n->value == token_for_in || n->value == token_for_of)
			&& n->child_kind == CHILD_NODES && n->child.nodes && n->child.nodes->length) {
		Node *head = bind_unwrap(n->child.nodes->items[0]);
		if (head && head->token == token_identifier && head->global && head->value >= 0 && head->value < FLOW_SLOTS)
			flow_dirty[head->value] = 1;
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) flow_touch_dirty(n->child.nodes->items[i]);
	}
	if (n->superclass) flow_touch_dirty(n->superclass);
}

/* Forget the current function of every global a called function may reassign. */
static void flow_clear_dirty (void) {
	for (int i = 0; i < FLOW_SLOTS; i++) if (flow_dirty[i]) flow_now[i] = NULL;
}

/* Walk the program and record which function each top-level call holds. */
static void flow_walk (Node *n);
/* Forget globals written inside a loop, since the loop may run zero times. */
static void flow_forget_writes (Node *n);

/* Forget globals written inside a loop, since the loop may run zero times. */
static void flow_forget_writes (Node *n) {
	if (!n) return;
	if (n->token == token_literal && n->value == token_function) return;
	if (n->token == token_expression && n->value == token_operator && n->child_kind == CHILD_NODES && n->child.nodes
			&& assign_op(n->props)) {
		Node *lhs = bind_unwrap(n->child.nodes->items[0]);
		if (lhs && lhs->token == token_identifier && lhs->global && lhs->value >= 0 && lhs->value < FLOW_SLOTS)
			flow_now[lhs->value] = NULL;
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) flow_forget_writes(n->child.nodes->items[i]);
	}
}

/* Walk each child of a node. */
static void flow_walk_list (Node *n) {
	if (!n || n->child_kind != CHILD_NODES || !n->child.nodes) return;
	for (size_t i = 0; i < n->child.nodes->length; i++) flow_walk(n->child.nodes->items[i]);
}

/* Walk the program and record which function each top-level call holds. */
static void flow_walk (Node *n) {
	if (!n) return;
	if (n->token == token_literal && n->value == token_function) {
		flow_touch_dirty(n);
		return;
	}
	if (n->token == token_expression && n->value == token_operator && n->child_kind == CHILD_NODES && n->child.nodes) {
		if (n->props == token_expression) {
			Node *callee = bind_unwrap(n->child.nodes->items[0]);
			flow_walk_list(n);
			if (callee && callee->token == token_identifier && callee->global && callee->value >= 0 && callee->value < FLOW_SLOTS
					&& flow_now[callee->value])
				flow_note(callee, flow_now[callee->value]);
			/* a call can run a function that reassigns a global */
			flow_clear_dirty();
			return;
		}
		if ((n->props == token_initialize || n->props == token_assignment) && n->child.nodes->length > 1) {
			Node *lhs = bind_unwrap(n->child.nodes->items[0]);
			Node *rhs = bind_unwrap(n->child.nodes->items[1]);
			flow_walk(rhs);
			if (lhs && lhs->token == token_identifier && lhs->global && lhs->value >= 0 && lhs->value < FLOW_SLOTS) {
				Node *fn = NULL;
				if (rhs && rhs->token == token_literal && rhs->value == token_function) fn = rhs;
				else if (rhs && rhs->token == token_identifier && rhs->global && rhs->value >= 0 && rhs->value < FLOW_SLOTS)
					fn = flow_now[rhs->value];
				flow_now[lhs->value] = fn;
			}
			return;
		}
	}
	if (n->token == token_statement && (n->value == token_if || n->value == token_else
			|| n->value == token_while || n->value == token_for || n->value == token_do
			|| n->value == token_switch || n->value == token_try || n->value == token_catch || n->value == token_finally)) {
		Node *saved[FLOW_SLOTS];
		memcpy(saved, flow_now, sizeof saved);
		if (n->value == token_while || n->value == token_for || n->value == token_do) flow_forget_writes(n);
		flow_walk_list(n);
		/* a branch or loop may or may not have stored, so a name it writes is unknown afterward */
		for (int s = 0; s < FLOW_SLOTS; s++) if (flow_now[s] != saved[s]) flow_now[s] = NULL;
		return;
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) flow_walk_list(n);
}

/* Copy stability from an alias onto the name it was stored from. */
static void bind_resolve (void) {
	int aliases = 0;
	for (int i = 0; i < bind_n; i++) if (bind_from[i] >= 0) { aliases = 1; break; }
	if (!aliases) return;
	int *dep_head = malloc((size_t)bind_n * sizeof(int));
	int *dep_next = malloc((size_t)bind_n * sizeof(int));
	int *queue = malloc((size_t)bind_n * sizeof(int));
	if (!dep_head || !dep_next || !queue) ally_fatal("ally: out of memory");
	for (int i = 0; i < bind_n; i++) dep_head[i] = -1;
	for (int i = 0; i < bind_n; i++) {
		int src = bind_from[i];
		if (src < 0 || src >= bind_n) continue;
		dep_next[i] = dep_head[src];
		dep_head[src] = i;
	}
	int qn = 0;
	for (int i = 0; i < bind_n; i++) if (bind_stable[i] && bind_fn[i]) queue[qn++] = i;
	for (int qi = 0; qi < qn; qi++) {
		int src = queue[qi];
		for (int i = dep_head[src]; i >= 0; i = dep_next[i]) {
			if (bind_stable[i] || bind_from[i] != src || bind_stores[i] != 1 || bind_bad[i] || bind_moved[i]) continue;
			if (!bind_fn[src]) continue;
			bind_fn[i] = bind_fn[src];
			bind_stable[i] = 1;
			queue[qn++] = i;
		}
	}
	free(dep_head);
	free(dep_next);
	free(queue);
}

/* Record the first top-level statement that stores each binding. */
static void bind_note_init (Node *n, int at) {
	if (!n) return;
	if (n->token == token_literal && n->value == token_function) return;
	if (n->token == token_expression && n->value == token_operator
			&& (n->props == token_initialize || n->props == token_assignment)
			&& n->child_kind == CHILD_NODES && n->child.nodes && n->child.nodes->length > 1) {
		Node *lhs = bind_unwrap(n->child.nodes->items[0]);
		int b = lhs && lhs->token == token_identifier ? bind_of(lhs, 0) : -1;
		if (b >= 0 && bind_init_at[b] < 0) bind_init_at[b] = at;
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) bind_note_init(n->child.nodes->items[i], at);
	}
}

static int *enter_queue, enter_qn, enter_qcap;
static unsigned char *enter_queued;

/* Remember the earliest top-level statement that can enter this function. */
static void bind_enter_note (int b, int at) {
	if (b >= 0 && b < bind_n && bind_fn[b] && at < bind_enter_at[b]) {
		bind_enter_at[b] = at;
		if (enter_queued && !enter_queued[b]) {
			if (enter_qn == enter_qcap) {
				enter_qcap *= 2;
				int *grown = realloc(enter_queue, (size_t)enter_qcap * sizeof(int));
				if (!grown) ally_fatal("ally: out of memory");
				enter_queue = grown;
			}
			enter_queue[enter_qn++] = b;
			enter_queued[b] = 1;
		}
	}
}

/* Record reads of function names. A store's left side is not a read. bodies=0 skips function literals. */
static void bind_use_walk (Node *n, int at, int bodies) {
	if (!n) return;
	if (!bodies && n->token == token_literal && n->value == token_function) return;
	if (n->token == token_identifier) {
		int b = bind_of(n, 0);
		/* property keys reuse bind_of through a frame slot, so only a real name read counts */
		if (b >= 0 && bind_frame[b] == NULL && n->global && n->value == bind_slot[b]) bind_enter_note(b, at);
		else if (b >= 0 && bind_frame[b] && (n->target ? n->target : n->frame) == bind_frame[b] && n->index == bind_slot[b])
			bind_enter_note(b, at);
		return;
	}
	if (n->token == token_expression && n->value == token_operator
			&& (n->props == token_initialize || n->props == token_assignment)
			&& n->child_kind == CHILD_NODES && n->child.nodes && n->child.nodes->length > 1) {
		Node *lhs = bind_unwrap(n->child.nodes->items[0]);
		bind_use_walk(n->child.nodes->items[1], at, bodies);
		if (!(lhs && lhs->token == token_identifier)) bind_use_walk(n->child.nodes->items[0], at, bodies);
		return;
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) bind_use_walk(n->child.nodes->items[i], at, bodies);
	}
	if (n->superclass) bind_use_walk(n->superclass, at, bodies);
}

/* Mark calls inside a function that cannot start until the callee has been stored. */
static void bind_late_ready (Node *n, int owner) {
	if (!n || !(n->subtree_flags & HAS_CALL)) return;
	if (owner < 0 && n->token == token_expression && n->value == token_operator
			&& (n->props == token_initialize || n->props == token_assignment)
			&& n->child_kind == CHILD_NODES && n->child.nodes && n->child.nodes->length > 1) {
		Node *lhs = bind_unwrap(n->child.nodes->items[0]);
		Node *rhs = bind_unwrap(n->child.nodes->items[1]);
		if (lhs && lhs->token == token_identifier && rhs && rhs->token == token_literal && rhs->value == token_function) {
			bind_late_ready(rhs, bind_of(lhs, 0));
			return;
		}
	}
	if (n->token == token_literal && n->value == token_function) {
		if (n->child_kind == CHILD_NODES && n->child.nodes) {
			for (size_t i = 0; i < n->child.nodes->length; i++) bind_late_ready(n->child.nodes->items[i], owner);
		}
		return;
	}
	if (owner >= 0 && n->token == token_expression && n->value == token_operator && n->props == token_expression
			&& n->child_kind == CHILD_NODES && n->child.nodes) {
		Node *callee = bind_unwrap(n->child.nodes->items[0]);
		int b = callee && callee->token == token_identifier ? bind_of(callee, 0) : -1;
		if (b >= 0 && bind_stable[b] && bind_init_at[b] >= 0 && bind_enter_at[owner] < 1000000000
				&& bind_enter_at[owner] > bind_init_at[b])
			ready_mark(callee);
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) bind_late_ready(n->child.nodes->items[i], owner);
	}
	if (n->superclass) bind_late_ready(n->superclass, owner);
}

/* Share escape and property writes between a name and the binding it aliases. */
static void bind_share_aliases (void) {
	int qcap = bind_n ? bind_n : 1;
	int *queue = malloc((size_t)qcap * sizeof(int));
	unsigned char *queued = calloc((size_t)qcap, 1);
	if (!queue || !queued) ally_fatal("ally: out of memory");
	int qn = 0;
	for (int i = 0; i < bind_n; i++) {
		Node *init = bind_unwrap(bind_hold[i]);
		if (!init || init->token != token_identifier) continue;
		queue[qn++] = i;
		queued[i] = 1;
	}
	if (!qn) {
		free(queue);
		free(queued);
		return;
	}
	for (int qi = 0; qi < qn; qi++) {
		int i = queue[qi];
		queued[i] = 0;
		Node *init = bind_unwrap(bind_hold[i]);
		if (!init || init->token != token_identifier) continue;
		int src = bind_of(init, 0);
		if (src < 0) continue;
		int changed = 0;
		if ((bind_escape[i] || bind_moved[i]) && !bind_escape[src]) {
			bind_escape[src] = 1;
			changed = 1;
		}
		if (i < prop_head_cap) {
			int props = prop_n;
			for (int p = prop_head[i]; p >= 0 && p < props; p = prop_next[p]) {
				if (prop_written(src, prop_key[p])) continue;
				prop_mark(src, prop_key[p]);
				changed = 1;
			}
		}
		if (changed && src < bind_n && !queued[src]) {
			Node *hold = bind_unwrap(bind_hold[src]);
			if (hold && hold->token == token_identifier) {
				if (qn == qcap) {
					qcap *= 2;
					int *grown = realloc(queue, (size_t)qcap * sizeof(int));
					if (!grown) ally_fatal("ally: out of memory");
					queue = grown;
				}
				queue[qn++] = src;
				queued[src] = 1;
			}
		}
	}
	free(queue);
	free(queued);
}

/* Mark a binding as stored in the ready set. */
static void init_mark_binding (Node *id, unsigned char *ready) {
	int b = bind_of(id, 0);
	if (b >= 0) ready[b] = 1;
}

/* Walk the tree in order and mark call sites that run after a stable store. */
static void init_walk (Node *n, unsigned char *ready);

/* Walk a function body with its own ready set, treating its name as stored when it is bound. */
static void init_function (Node *fn, unsigned char *ready, Node *self) {
	unsigned char *inner = calloc((size_t)(bind_n ? bind_n : 1), 1);
	if (!inner) ally_fatal("ally: out of memory");
	memcpy(inner, ready, (size_t)bind_n);
	if (self) init_mark_binding(self, inner);
	if (fn->child_kind == CHILD_NODES && fn->child.nodes) {
		for (size_t i = 0; i < fn->child.nodes->length; i++) init_walk(fn->child.nodes->items[i], inner);
	}
	free(inner);
}

/* Walk the tree in order and mark call sites that run after a stable store. */
static void init_walk (Node *n, unsigned char *ready) {
	if (!n) return;
	if (n->token == token_literal && n->value == token_function) {
		init_function(n, ready, NULL);
		return;
	}
	if (n->token == token_expression && n->value == token_operator && n->props == token_expression
			&& n->child_kind == CHILD_NODES && n->child.nodes) {
		Node *callee = bind_unwrap(n->child.nodes->items[0]);
		if (callee && callee->token == token_identifier) {
			int b = bind_of(callee, 0);
			if (b >= 0 && bind_stable[b] && ready[b]) ready_mark(callee);
		}
	}
	if (n->token == token_expression && n->value == token_operator
			&& (n->props == token_initialize || n->props == token_assignment)
			&& n->child_kind == CHILD_NODES && n->child.nodes && n->child.nodes->length > 1) {
		Node *lhs = bind_unwrap(n->child.nodes->items[0]);
		Node *rhs = bind_unwrap(n->child.nodes->items[1]);
		if (rhs && rhs->token == token_literal && rhs->value == token_function) init_function(rhs, ready, lhs && lhs->token == token_identifier ? lhs : NULL);
		else init_walk(rhs, ready);
		init_walk(lhs, ready);
		if (lhs && lhs->token == token_identifier) {
			/* an alias is ready only once the name it copies already holds its function */
			if (rhs && rhs->token == token_identifier) {
				int sb = bind_of(rhs, 0);
				if (sb < 0 || !ready[sb]) return;
			}
			init_mark_binding(lhs, ready);
		}
		return;
	}
	if (n->token == token_statement && (n->value == token_if || n->value == token_else || n->value == token_while
			|| n->value == token_for || n->value == token_do || n->value == token_switch || n->value == token_try
			|| n->value == token_catch || n->value == token_finally)) {
		unsigned char *inner = calloc((size_t)(bind_n ? bind_n : 1), 1);
		if (!inner) ally_fatal("ally: out of memory");
		memcpy(inner, ready, (size_t)bind_n);
		if (n->child_kind == CHILD_NODES && n->child.nodes) {
			for (size_t i = 0; i < n->child.nodes->length; i++) init_walk(n->child.nodes->items[i], inner);
		}
		free(inner);
		return;
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		/* statement lists and blocks run in order; other nodes keep the same ready set */
		for (size_t i = 0; i < n->child.nodes->length; i++) init_walk(n->child.nodes->items[i], ready);
	}
}

/* Whether an identifier is declared by this function or by a block inside it.
   Object-literal fields live on the literal frame, not in the inline slot array. */
static int inline_local_id (Node *id, Node *fn) {
	if (!id || id->token != token_identifier || id->global || id->self || !fn) return 0;
	Node *target = id->target ? id->target : id->frame;
	if (target && target->token == token_subroutine && target->types == token_subroutine) return 0;
	for (int hops = 0; target && hops < 64; hops++, target = target->frame) if (target == fn) return 1;
	return 0;
}

/* A name declared by the function or by a block inside it. Captured outer names are not owned. */
static int inline_owned_id (Node *id, Node *fn) {
	return inline_local_id(id, fn);
}

/* Raise slots to cover every local identifier declared by fn. */
static int64_t inline_slot_walk (Node *n, Node *fn, int64_t slots) {
	if (!n) return slots;
	if (inline_local_id(n, fn) && n->index + 1 > slots) slots = n->index + 1;
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) slots = inline_slot_walk(n->child.nodes->items[i], fn, slots);
	}
	return slots;
}

/* Slots an inlined body needs for its parameters and locals. */
static int64_t inline_slot_count (Node *fn) {
	int64_t slots = fn && fn->count > 0 ? fn->count : 1;
	if (!fn || !fn->child.nodes || !fn->child.nodes->length) return slots;
	Node *params = fn->child.nodes->items[0];
	if (params && params->child.nodes) {
		for (size_t i = 0; i < params->child.nodes->length; i++) {
			Node *p = params->child.nodes->items[i];
			if (p && p->index + 1 > slots) slots = p->index + 1;
		}
	}
	if (fn->child.nodes->length > 1) slots = inline_slot_walk(fn->child.nodes->items[1], fn, slots);
	return slots;
}

/* A name the inlined body may read or write: a local, a captured variable, or a global. */
static int inline_name_id (Node *id) {
	return id && id->token == token_identifier && !id->self;
}

/* A pure body may use its own locals and other variables, including array and object literals
   and index reads. It calls only a stable name. Statement blocks are part of that body.
   Memoization keeps the closed form, which still rejects a fresh array or object. */
static int inline_pure (Node *n, Node *fn, int closed) {
	if (!n) return 1;
	if (n->token == token_literal && (n->value == token_function || n->props == token_function)) return 0;
	if (n->token == token_identifier) return closed ? inline_owned_id(n, fn) : inline_name_id(n);
	if (closed && n->token == token_subroutine && n->types == token_subroutine) return 0;
	if (closed && n->token == token_subroutine && n->types == token_membership) return 0;
	if (closed && n->token == token_membership) return 0;
	if (n->token == token_statement && (n->value == token_try || n->value == token_throw || n->value == token_break
			|| n->value == token_continue || n->value == token_import || n->value == token_export)) return 0;
	if (n->token == token_expression && n->value == token_operator) {
		if (n->props == token_await || n->props == token_yield) return 0;
		if (n->props == token_assignment_properties || n->props == token_assignment_properties_optional
				|| n->props == token_assignment_membership) return 0;
		if (n->props == token_expression) {
			Node *callee = n->child_kind == CHILD_NODES && n->child.nodes ? bind_unwrap(n->child.nodes->items[0]) : NULL;
			Node *args = n->child_kind == CHILD_NODES && n->child.nodes && n->child.nodes->length > 1 ? n->child.nodes->items[1] : NULL;
			if (!stable_callee(callee)) return 0;
			return inline_pure(args, fn, closed);
		}
		if (assign_op(n->props)) {
			Node *lhs = n->child_kind == CHILD_NODES && n->child.nodes ? bind_unwrap(n->child.nodes->items[0]) : NULL;
			if (closed ? !inline_owned_id(lhs, fn) : !inline_name_id(lhs)) return 0;
		}
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) if (!inline_pure(n->child.nodes->items[i], fn, closed)) return 0;
	}
	return 1;
}

/* Whether a function's parameters are plain names, at most eight, with no rest or self. */
static int inline_params_ok (Node *fn) {
	if (!fn || fn->child_kind != CHILD_NODES || !fn->child.nodes || fn->child.nodes->length != 2) return 0;
	Node *params = fn->child.nodes->items[0];
	if (!params || params->props != token_parameters || params->child_kind != CHILD_NODES || !params->child.nodes) return 0;
	if (params->child.nodes->length > 8) return 0;
	for (size_t i = 0; i < params->child.nodes->length; i++) {
		Node *p = params->child.nodes->items[i];
		if (!p || p->token != token_identifier || p->props == token_iterable || p->self) return 0;
	}
	return 1;
}

/* Whether a function was classified as inlinable. */
static int inline_fn_ok (Node *fn) {
	int64_t name = fun_lookup(fn);
	if (name < 0 || name >= fun_n || !inline_ok_fn[name]) return 0;
	return 1;
}

/* Whether every call in the tree is to a function classified as pure. */
static int inline_calls_pure (Node *n, int *pure) {
	if (!n) return 1;
	if (n->token == token_expression && n->value == token_operator && n->props == token_expression
			&& n->child_kind == CHILD_NODES && n->child.nodes) {
		Node *fn = stable_callee(n->child.nodes->items[0]);
		int64_t name = fun_lookup(fn);
		if (name < 0 || name >= fun_n || !pure[name]) return 0;
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) if (!inline_calls_pure(n->child.nodes->items[i], pure)) return 0;
	}
	return 1;
}

/* How many argument-area slots the inlined body needs. */
static int64_t inline_stack_need (Node *n, int64_t need) {
	if (!n) return need;
	if ((n->token == token_membership || (n->token == token_expression && n->props == token_membership))
			&& n->child_kind == CHILD_NODES && n->child.nodes) {
		int64_t end = n->index + (int64_t)n->child.nodes->length;
		if (end < 1) end = 1;
		if (end > need) need = end;
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) need = inline_stack_need(n->child.nodes->items[i], need);
	}
	return need;
}

/* Whether this function is already being inlined, so a recursive call stays a call. */
static int inline_active_has (Node *fn) {
	for (int i = 0; i < inline_depth; i++) if (inline_active[i] == fn) return 1;
	return 0;
}

/* Whether every path through a statement returns or throws, so a constructor never yields its instance. */
static int stmt_always_returns (Node *n) {
	if (!n) return 0;
	if (n->token == token_statement && (n->value == token_return || n->value == token_throw)) return 1;
	if (n->token == token_statement && n->value == token_if) {
		if (!n->child.nodes || n->child.nodes->length < 3) return 0;
		Node *other = n->child.nodes->items[2];
		return stmt_always_returns(n->child.nodes->items[1]) && stmt_always_returns(other);
	}
	if (n->token == token_statement && n->value == token_else) {
		return n->child.nodes && n->child.nodes->length ? stmt_always_returns(n->child.nodes->items[0]) : 0;
	}
	/* a return inside a loop, switch or try may be skipped, so those statements do not always return */
	if (n->token == token_statement && (n->value == token_while || n->value == token_for || n->value == token_do
			|| n->value == token_switch || n->value == token_try || n->value == token_catch || n->value == token_finally)) return 0;
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) {
			if (stmt_always_returns(n->child.nodes->items[i])) return 1;
		}
	}
	return 0;
}

/* A def whose every path returns a value: the instance is never the call result, so the body can
   be treated as a pure function for inlining and memoization. */
static int constructor_value_only (Node *fn) {
	if (!fn || fn->types != token_subroutine || !fn->child.nodes || fn->child.nodes->length < 2) return 0;
	return stmt_always_returns(fn->child.nodes->items[1]);
}

/* Classify which functions are pure and which calls can be inlined. */
static void inline_classify (void) {
	for (int i = 0; i < fun_n; i++) {
		Node *fn = fun_nodes[i];
		inline_ok_fn[i] = 0;
		inline_pure_fn[i] = 0;
		memo_pure_fn[i] = 0;
		if (!fn || fn->superclass || node_suspends(fn) || node_yields(fn)) continue;
		if (fn->types == token_subroutine && !constructor_value_only(fn)) continue;
		if (frame_has(fn, token_try) || !inline_params_ok(fn)) continue;
		Node *body = fn->child.nodes->items[1];
		/* a def body is stamped token_subroutine; it is still the statement list to classify */
		if (!body || (body->types && fn->types != token_subroutine) || body->child_kind != CHILD_NODES || !body->child.nodes) continue;
		int pure = 1, closed = 1;
		for (size_t s = 0; s < body->child.nodes->length; s++) {
			if (!inline_pure(body->child.nodes->items[s], fn, 0)) pure = 0;
			if (!inline_pure(body->child.nodes->items[s], fn, 1)) closed = 0;
		}
		inline_pure_fn[i] = pure;
		inline_ok_fn[i] = pure;
		memo_pure_fn[i] = closed;
	}
	for (int changed = 1; changed; ) {
		changed = 0;
		for (int i = 0; i < fun_n; i++) {
			Node *body = fun_nodes[i] && fun_nodes[i]->child.nodes && fun_nodes[i]->child.nodes->length > 1
				? fun_nodes[i]->child.nodes->items[1] : NULL;
			if (inline_pure_fn[i] && !inline_calls_pure(body, inline_pure_fn)) {
				inline_pure_fn[i] = 0;
				inline_ok_fn[i] = 0;
				changed = 1;
			}
			if (memo_pure_fn[i] && !inline_calls_pure(body, memo_pure_fn)) {
				memo_pure_fn[i] = 0;
				changed = 1;
			}
		}
	}
}

/* The object or regex literal n is, or NULL. */
static Node *factory_lit_value (Node *n) {
	n = bind_unwrap(n);
	return n && (stat_is_object(n) || stat_is_regex(n)) ? n : NULL;
}

/* The literal stored by `name = {..}` or `name = #/../`, or NULL. */
static Node *factory_assign_lit (Node *n) {
	n = bind_unwrap(n);
	if (!n || n->token != token_expression || n->value != token_operator || !n->child.nodes || n->child.nodes->length < 2)
		return NULL;
	if (n->props != token_initialize && n->props != token_assignment && n->props != token_assignment_optional) return NULL;
	Node *lhs = bind_unwrap(n->child.nodes->items[0]);
	if (!lhs || lhs->token != token_identifier) return NULL;
	return factory_lit_value(n->child.nodes->items[1]);
}

/* Whether this function body branches, so a returned name may not hold the stored literal. */
static int factory_plain_walk (Node *n, Node *fn) {
	if (!n) return 1;
	if (n != fn && n->token == token_literal && n->value == token_function) return 1;
	if (n->token == token_statement && (n->value == token_if || n->value == token_else || n->value == token_while
			|| n->value == token_for || n->value == token_do || n->value == token_switch || n->value == token_try
			|| n->value == token_catch || n->value == token_finally)) return 0;
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) if (!factory_plain_walk(n->child.nodes->items[i], fn)) return 0;
	}
	if (n->superclass && !factory_plain_walk(n->superclass, fn)) return 0;
	return 1;
}

/* Collect the one literal stored into binding b in this function. Nested stores fail the proof. */
static int factory_bind_store_walk (Node *n, Node *fn, int b, Node **lit, int *count, int nested) {
	if (!n) return 1;
	int inner = nested || (n != fn && n->token == token_literal && n->value == token_function);
	if (n->token == token_expression && n->value == token_operator && n->child.nodes && n->child.nodes->length
			&& assign_op(n->props)) {
		Node *lhs = bind_unwrap(n->child.nodes->items[0]);
		if (lhs && lhs->token == token_identifier && bind_of(lhs, 0) == b) {
			Node *stored = n->child.nodes->length > 1 ? factory_lit_value(n->child.nodes->items[1]) : NULL;
			if (inner || !stored || (n->props != token_initialize && n->props != token_assignment
					&& n->props != token_assignment_optional)) return 0;
			if (*lit && *lit != stored) return 0;
			*lit = stored;
			(*count)++;
		}
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) {
			if (!factory_bind_store_walk(n->child.nodes->items[i], fn, b, lit, count, inner)) return 0;
		}
	}
	if (n->superclass && !factory_bind_store_walk(n->superclass, fn, b, lit, count, inner)) return 0;
	return 1;
}

/* The fresh literal a return value yields: the literal itself, `name = lit`, or a name that holds it. */
static Node *factory_return_lit (Node *value, Node *fn) {
	Node *lit = factory_lit_value(value);
	if (lit) return lit;
	lit = factory_assign_lit(value);
	if (lit) return lit;
	value = bind_unwrap(value);
	if (!value || value->token != token_identifier || !fn || !fn->child.nodes || fn->child.nodes->length < 2) return NULL;
	Node *body = fn->child.nodes->items[1];
	if (!factory_plain_walk(body, fn)) return NULL;
	int b = bind_of(value, 0), count = 0;
	lit = NULL;
	if (b < 0 || !factory_bind_store_walk(body, fn, b, &lit, &count, 0) || count < 1 || !lit) return NULL;
	if (!inline_local_id(value, fn) && hold_has_call(body)) return NULL;
	return lit;
}

/* Whether every return in this function yields the same fresh literal, written to *lit. */
static int factory_ret_scan (Node *n, Node *fn, Node **lit) {
	if (!n) return 1;
	if (n != fn && n->token == token_literal && n->value == token_function) return 1;
	if (n->token == token_statement && n->value == token_return) {
		Node *value = n->child_kind == CHILD_NODES && n->child.nodes && n->child.nodes->length
			? n->child.nodes->items[0] : NULL;
		Node *got = factory_return_lit(value, fn);
		if (!got) return 0;
		if (*lit && *lit != got) return 0;
		*lit = got;
		return 1;
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) {
			if (!factory_ret_scan(n->child.nodes->items[i], fn, lit)) return 0;
		}
	}
	if (n->superclass && !factory_ret_scan(n->superclass, fn, lit)) return 0;
	return 1;
}

/* A call that analysis can treat as the factory body, without codegen's tail and depth limits. */
static int factory_call_plain (Node *fn, Node *args) {
	if (!inline_fn_ok(fn) || !inline_params_ok(fn)) return 0;
	Node *params = fn->child.nodes->items[0];
	return args_plain(args, params->child.nodes->length);
}

/* Drop a factory whose name is used as a value, or whose call cannot be inlined. */
static void factory_use_walk (Node *n) {
	if (!n) return;
	if (n->token == token_expression && n->value == token_operator && n->child_kind == CHILD_NODES && n->child.nodes) {
		Node *lhs = n->child.nodes->length ? n->child.nodes->items[0] : NULL;
		Node *rhs = n->child.nodes->length > 1 ? n->child.nodes->items[1] : NULL;
		if (n->props == token_expression && lhs) {
			Node *fn = known_callee(lhs);
			int64_t name = fun_lookup(fn);
			if (name >= 0 && name < fun_n && fun_ret_ok[name]) {
				if (!factory_call_plain(fn, rhs)) fun_ret_ok[name] = 0;
				factory_use_walk(rhs);
				return;
			}
			factory_use_walk(lhs);
			factory_use_walk(rhs);
			return;
		}
		if (assign_op(n->props)) {
			Node *target = bind_unwrap(lhs);
			if (!target || target->token != token_identifier) factory_use_walk(lhs);
			factory_use_walk(rhs);
			return;
		}
	}
	if (n->token == token_identifier) {
		Node *fn = stable_callee(n);
		int64_t name = fun_lookup(fn);
		if (name >= 0 && name < fun_n) fun_ret_ok[name] = 0;
		return;
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) factory_use_walk(n->child.nodes->items[i]);
	}
	if (n->superclass) factory_use_walk(n->superclass);
	if (n->module) factory_use_walk(n->module);
}

/* The object or regex literal a factory call returns, or NULL. */
static Node *factory_call_lit (Node *n) {
	n = bind_unwrap(n);
	if (!n || n->token != token_expression || n->value != token_operator || n->props != token_expression
			|| n->child_kind != CHILD_NODES || !n->child.nodes || !n->child.nodes->length) return NULL;
	Node *fn = known_callee(n->child.nodes->items[0]);
	int64_t name = fun_lookup(fn);
	if (name < 0 || name >= fun_n || !fun_ret_ok || !fun_ret_ok[name]) return NULL;
	return fun_ret_lit[name];
}

/* Whether this literal is the value an inlined factory returns. */
static int factory_ret_lit (Node *lit) {
	return factory_lit_fn(lit) != NULL;
}

/* The factory function that returns this literal, or NULL. */
static Node *factory_lit_fn (Node *lit) {
	if (!lit || !fun_ret_lit || !fun_ret_ok) return NULL;
	for (int i = 0; i < fun_n; i++) {
		if (fun_ret_ok[i] && fun_ret_lit[i] == lit) return fun_nodes[i];
	}
	return NULL;
}

/* The factory literal this function returns, or NULL. */
static Node *factory_fn_lit (Node *fn) {
	int64_t name = fun_lookup(fn);
	if (name < 0 || name >= fun_n || !fun_ret_ok || !fun_ret_ok[name]) return NULL;
	return fun_ret_lit[name];
}

/* Prove which inlinable functions return one fresh object or regex literal. */
static void factory_analyze (Node *program) {
	int side = fun_n > 0 ? fun_n : 1;
	fun_ret_lit = realloc(fun_ret_lit, (size_t)side * sizeof(Node *));
	fun_ret_ok = realloc(fun_ret_ok, (size_t)side);
	if (!fun_ret_lit || !fun_ret_ok) ally_fatal("ally: out of memory");
	for (int i = 0; i < fun_n; i++) {
		fun_ret_lit[i] = NULL;
		fun_ret_ok[i] = 0;
		Node *fn = fun_nodes[i];
		if (!inline_fn_ok(fn) || !fn->child.nodes || fn->child.nodes->length < 2) continue;
		Node *body = fn->child.nodes->items[1];
		Node *lit = NULL;
		if (!stmt_always_returns(body) || !factory_ret_scan(body, fn, &lit) || !lit) continue;
		fun_ret_lit[i] = lit;
		fun_ret_ok[i] = 1;
	}
	factory_use_walk(program);
}

static void rex_id_walk (Node *n, int safe);

/* Mark a regex literal or a name that holds one as identity-observed. */
static void rex_observe (Node *n) {
	n = bind_unwrap(n);
	if (!n) return;
	if (n->token == token_literal && n->value == token_regex) n->literal_exact = 0;
	else if (n->token == token_identifier) {
		int b = bind_of(n, 0);
		if (b >= 0 && rex_bad) rex_bad[b] = 1;
	} else rex_id_walk(n, 0);
}

/* Walk n. safe means this value's identity is not observed. */
static void rex_id_walk (Node *n, int safe) {
	if (!n) return;
	if (n->token == token_literal && n->value == token_regex) {
		if (!safe) n->literal_exact = 0;
		return;
	}
	if (n->token == token_identifier) {
		if (!safe) {
			int b = bind_of(n, 0);
			if (b >= 0 && rex_bad) rex_bad[b] = 1;
		}
		return;
	}
	if (str_print_call(n)) {
		Node *args = n->child.nodes->length > 1 ? n->child.nodes->items[1] : NULL;
		if (args && args->child_kind == CHILD_NODES && args->child.nodes) {
			for (size_t i = 0; i < args->child.nodes->length; i++) rex_id_walk(args->child.nodes->items[i], 1);
		} else rex_id_walk(args, 1);
		return;
	}
	if (n->token == token_expression && n->value == token_operator && n->child_kind == CHILD_NODES && n->child.nodes) {
		int64_t props = n->props;
		Node *lhs = n->child.nodes->length ? n->child.nodes->items[0] : NULL;
		Node *rhs = n->child.nodes->length > 1 ? n->child.nodes->items[1] : NULL;
		if (props == token_initialize || props == token_assignment || props == token_assignment_optional) {
			Node *lu = bind_unwrap(lhs);
			Node *ru = bind_unwrap(rhs);
			if (lu && lu->token == token_identifier && ru && ru->token == token_literal && ru->value == token_regex) {
				int b = bind_of(lu, 0);
				ru->literal_coef = b + 1;
			} else {
				rex_id_walk(lhs, 0);
				rex_id_walk(rhs, 0);
			}
			return;
		}
		if (props == token_properties || props == token_membership) {
			rex_id_walk(lhs, 1);
			rex_id_walk(rhs, 0);
			return;
		}
		if (props == token_assignment_properties || props == token_assignment_properties_optional
				|| props == token_assignment_membership) {
			rex_id_walk(lhs, 0);
			rex_id_walk(rhs, 0);
			return;
		}
		if (props == token_sizeof || props == token_typeof || props == token_keyof) {
			Node *arg = rhs ? rhs : lhs;
			rex_id_walk(arg, 1);
			if (lhs && rhs) rex_id_walk(lhs, 0);
			return;
		}
		if (props == token_in) {
			rex_id_walk(lhs, 0);
			rex_id_walk(rhs, 1);
			return;
		}
		if (props == token_compare || props == token_uncompare || props == token_deep_compare || props == token_deep_uncompare) {
			rex_observe(lhs);
			rex_observe(rhs);
			return;
		}
		if (props == token_expression) {
			Node *callee = bind_unwrap(lhs);
			if (callee && callee->token == token_expression && callee->value == token_operator
					&& (callee->props == token_properties || callee->props == token_membership)
					&& callee->child_kind == CHILD_NODES && callee->child.nodes) {
				rex_id_walk(callee->child.nodes->items[0], 1);
				if (callee->child.nodes->length > 1) rex_id_walk(callee->child.nodes->items[1], 0);
			} else rex_id_walk(lhs, 0);
			if (rhs && rhs->child_kind == CHILD_NODES && rhs->child.nodes) {
				for (size_t i = 0; i < rhs->child.nodes->length; i++) rex_id_walk(rhs->child.nodes->items[i], 0);
			} else rex_id_walk(rhs, 0);
			return;
		}
	}
	if (n->token == token_statement && (n->value == token_return || n->value == token_throw)
			&& n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) rex_id_walk(n->child.nodes->items[i], 0);
		return;
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) rex_id_walk(n->child.nodes->items[i], 0);
	}
	if (n->superclass) rex_id_walk(n->superclass, 0);
}

/* Clear intern on every regex literal stored in a binding whose identity was observed. */
static void rex_id_clear (Node *n) {
	if (!n || !(n->subtree_flags & HAS_REGEX)) return;
	if (n->token == token_literal && n->value == token_regex && n->literal_coef) {
		int b = (int)n->literal_coef - 1;
		if (b >= 0 && rex_bad && rex_bad[b]) n->literal_exact = 0;
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) rex_id_clear(n->child.nodes->items[i]);
	}
	if (n->superclass) rex_id_clear(n->superclass);
}

/* Start every regex literal as internable. */
static void rex_id_seed (Node *n) {
	if (!n || !(n->subtree_flags & HAS_REGEX)) return;
	if (n->token == token_literal && n->value == token_regex) {
		n->literal_exact = 1;
		n->literal_coef = 0;
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) rex_id_seed(n->child.nodes->items[i]);
	}
	if (n->superclass) rex_id_seed(n->superclass);
}

/* Intern a regex literal when no use observes identity, mutation, or aliasing. */
static void rex_intern_analyze (Node *program) {
	if (!(program->subtree_flags & HAS_REGEX)) return;
	if (rex_bad) memset(rex_bad, 0, (size_t)(bind_n ? bind_n : 1));
	rex_id_seed(program);
	rex_id_walk(program, 0);
	rex_id_clear(program);
}

/* Static regex and object sites. A failed proof leaves the site on the heap path
   and emits no static object for it. */
static Node **stat_node;
static int64_t *stat_nfields, *stat_rex, *stat_src, *stat_flg, *stat_sk, *stat_fk;
static unsigned char *stat_ok, *stat_regex, *stat_runtime, *stat_reentry;
static Node **stat_fn;
static int *stat_bind;
static int stat_n, stat_cap, stat_emit;
static Buf static_setup;

static void static_reset (void) {
	stat_n = 0;
	stat_emit = 0;
	static_setup = buf_new();
}

static void static_room (int need) {
	if (need <= stat_cap) return;
	int next = stat_cap ? stat_cap * 2 : 8;
	while (next < need) next *= 2;
	stat_node = realloc(stat_node, (size_t)next * sizeof(Node *));
	stat_nfields = realloc(stat_nfields, (size_t)next * sizeof(int64_t));
	stat_rex = realloc(stat_rex, (size_t)next * sizeof(int64_t));
	stat_src = realloc(stat_src, (size_t)next * sizeof(int64_t));
	stat_flg = realloc(stat_flg, (size_t)next * sizeof(int64_t));
	stat_sk = realloc(stat_sk, (size_t)next * sizeof(int64_t));
	stat_fk = realloc(stat_fk, (size_t)next * sizeof(int64_t));
	stat_ok = realloc(stat_ok, (size_t)next);
	stat_regex = realloc(stat_regex, (size_t)next);
	stat_runtime = realloc(stat_runtime, (size_t)next);
	stat_reentry = realloc(stat_reentry, (size_t)next);
	stat_fn = realloc(stat_fn, (size_t)next * sizeof(Node *));
	if (!stat_node || !stat_nfields || !stat_rex || !stat_src || !stat_flg || !stat_sk || !stat_fk
			|| !stat_ok || !stat_regex || !stat_runtime || !stat_reentry || !stat_fn)
		ally_fatal("ally: out of memory");
	stat_cap = next;
}

static int stat_index (Node *n) {
	if (!n || n->static_id <= 0 || n->static_id > stat_n) return -1;
	return (int)n->static_id - 1;
}

/* The function that owns a frame, or NULL at the top level. */
static Node *stat_owner (Node *frame) {
	while (frame && !(frame->token == token_literal && frame->value == token_function)) frame = frame->frame;
	return frame;
}

/* Object-literal field keys are recorded as bindings of the literal frame. */
static int stat_var_bind (int b) {
	if (b < 0) return 0;
	Node *f = bind_frame[b];
	return !(f && f->types == token_subroutine);
}

static void stat_fail (int s) {
	if (s >= 0 && s < stat_n) stat_ok[s] = 0;
}

static int stat_is_regex (Node *n) {
	n = bind_unwrap(n);
	return n && n->token == token_literal && n->value == token_regex;
}

static int stat_is_object (Node *n) {
	n = bind_unwrap(n);
	return n && n->token == token_subroutine && n->types == token_subroutine && lit_sealable(n);
}

static int stat_const_field (Node *n) {
	n = bind_unwrap(n);
	if (!n) return 0;
	if (n->token == token_literal && (n->value == token_number || n->value == token_string
			|| n->value == token_true || n->value == token_false || n->value == token_null)) return 1;
	if (n->token == token_keyword && (n->value == token_true || n->value == token_false || n->value == token_null)) return 1;
	return 0;
}

static int stat_object_runtime (Node *lit) {
	if (!lit || !lit->child.nodes) return 1;
	for (size_t i = 0; i < lit->child.nodes->length; i++) {
		Node *e = lit->child.nodes->items[i];
		if (!e || !e->child.nodes || e->child.nodes->length < 2 || !stat_const_field(e->child.nodes->items[1])) return 1;
	}
	return 0;
}

static void stat_seed_walk (Node *n, Node *fn, int in_loop) {
	if (!n || !(n->subtree_flags & (HAS_OBJECT | HAS_REGEX))) return;
	if (n->token == token_literal && n->value == token_function) {
		if (n->child_kind == CHILD_NODES && n->child.nodes) {
			for (size_t i = 0; i < n->child.nodes->length; i++) stat_seed_walk(n->child.nodes->items[i], n, 0);
		}
		if (n->superclass) stat_seed_walk(n->superclass, n, 0);
		return;
	}
	int loop = in_loop || (n->token == token_statement && (n->value == token_while || n->value == token_for
			|| n->value == token_do || n->value == token_for_in || n->value == token_for_of
			|| n->props == token_for_in || n->props == token_for_of));
	if (stat_is_regex(n) || stat_is_object(n)) {
		static_room(stat_n + 1);
		int s = stat_n++;
		stat_node[s] = n;
		stat_ok[s] = 1;
		stat_regex[s] = stat_is_regex(n);
		stat_runtime[s] = stat_regex[s] ? 0 : (unsigned char)stat_object_runtime(n);
		stat_reentry[s] = (unsigned char)(fn || loop);
		stat_fn[s] = fn;
		stat_nfields[s] = stat_regex[s] ? 3 : (n->child.nodes ? (int64_t)n->child.nodes->length : 0);
		stat_rex[s] = stat_src[s] = stat_flg[s] = stat_sk[s] = stat_fk[s] = -1;
		n->static_id = s + 1;
		n->statik = 0;
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) stat_seed_walk(n->child.nodes->items[i], fn, loop);
	}
	if (n->superclass) stat_seed_walk(n->superclass, fn, loop);
	if (n->module) stat_seed_walk(n->module, fn, loop);
}

static int stat_site_of (Node *n) {
	n = bind_unwrap(n);
	if (!n) return -1;
	if (n->static_id > 0) {
		int s = stat_index(n);
		return s >= 0 && stat_ok[s] ? s : -1;
	}
	if (n->token == token_identifier) {
		int b = bind_of(n, 0);
		if (b >= 0 && stat_bind && stat_bind[b] > 0) {
			int s = stat_bind[b] - 1;
			return s < stat_n && stat_ok[s] ? s : -1;
		}
	}
	Node *lit = factory_call_lit(n);
	if (lit && lit->static_id > 0) {
		int s = stat_index(lit);
		return s >= 0 && stat_ok[s] ? s : -1;
	}
	return -1;
}

static void stat_hold (int b, int s) {
	if (b < 0 || !stat_bind) return;
	if (stat_bind[b] == 0) {
		stat_bind[b] = s + 1;
		return;
	}
	if (stat_bind[b] != s + 1) {
		if (stat_bind[b] > 0) stat_fail(stat_bind[b] - 1);
		stat_fail(s);
		stat_bind[b] = -1;
	}
}

static int stat_stdlib_name (Text *name) {
	return name && (text_eq(name, "stringify") || text_eq(name, "fetch") || text_eq(name, "serve")
		|| text_eq(name, "parse"));
}

static int stat_stdlib_call (Node *n) {
	n = bind_unwrap(n);
	if (!n || n->token != token_expression || n->value != token_operator || n->props != token_expression
			|| !n->child.nodes || !n->child.nodes->length) return 0;
	Node *callee = bind_unwrap(n->child.nodes->items[0]);
	if (!callee) return 0;
	if (callee->token == token_method && callee->child.str && type_method(callee->props, callee->child.str)) return 1;
	if (str_print_call(n)) return 1;
	if (callee->token == token_identifier && callee->frozen && callee->child.str && stat_stdlib_name(callee->child.str))
		return 1;
	if (callee->token == token_expression && callee->value == token_operator
			&& (callee->props == token_properties || callee->props == token_properties_optional)
			&& callee->child.nodes && callee->child.nodes->length == 2) {
		Node *obj = bind_unwrap(callee->child.nodes->items[0]);
		Node *key = callee->child.nodes->items[1];
		return obj && obj->token == token_identifier && obj->frozen && key && key->token == token_identifier
			&& key->child.str && stat_stdlib_name(key->child.str);
	}
	return 0;
}

static int stat_test_call (Node *n, Node **recv) {
	if (recv) *recv = NULL;
	n = bind_unwrap(n);
	if (!n || n->token != token_expression || n->props != token_expression || !n->child.nodes || !n->child.nodes->length)
		return 0;
	Node *callee = bind_unwrap(n->child.nodes->items[0]);
	if (!callee || callee->token != token_expression || callee->value != token_operator
			|| (callee->props != token_properties && callee->props != token_properties_optional)
			|| !callee->child.nodes || callee->child.nodes->length != 2) return 0;
	Node *key = callee->child.nodes->items[1];
	if (!key || key->token != token_identifier || !key->child.str || !text_eq(key->child.str, "test")) return 0;
	Node *base = callee->child.nodes->items[0];
	int s = stat_site_of(base);
	if (s < 0 || !stat_regex[s]) return 0;
	if (recv) *recv = base;
	return 1;
}

static int stat_fn_overlap (Node *fn) {
	if (!fn) return 0;
	if (node_yields(fn) || node_suspends(fn)) return 1;
	int i = (int)fun_lookup(fn);
	if (i >= 0 && fun_reach && *fun_cell(fun_reach, i, i)) return 1;
	return 0;
}

static int stat_unknown_call (Node *n, Node *fn) {
	if (!n) return 0;
	if (n != fn && n->token == token_literal && n->value == token_function) return 0;
	if (n->token == token_expression && n->value == token_operator && n->props == token_expression
			&& n->child.nodes && n->child.nodes->length) {
		Node *callee = n->child.nodes->items[0];
		if (!(callee && callee->token == token_method) && !stat_stdlib_call(n) && !known_callee(callee)
				&& !stat_test_call(n, NULL))
			return 1;
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) if (stat_unknown_call(n->child.nodes->items[i], fn)) return 1;
	}
	return 0;
}

static void stat_touch (Node *n, int safe, Node *fn) {
	int s = stat_site_of(n);
	if (s < 0) return;
	if (!safe) {
		stat_fail(s);
		return;
	}
	if (stat_runtime[s] && stat_reentry[s] && fn != stat_fn[s] && !factory_ret_lit(stat_node[s])) stat_fail(s);
}

static void stat_walk (Node *n, int safe, Node *fn);

static void stat_walk_list (Node *n, int safe, Node *fn) {
	if (!n) return;
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) stat_walk(n->child.nodes->items[i], safe, fn);
	} else stat_walk(n, safe, fn);
}

static void stat_walk (Node *n, int safe, Node *fn) {
	if (!n) return;
	if (n->token == token_expression && n->value != token_operator && n->child_kind == CHILD_NODES
			&& n->child.nodes && n->child.nodes->length == 1) {
		stat_walk(n->child.nodes->items[0], safe, fn);
		return;
	}
	if (n->token == token_literal && n->value == token_function) {
		if (n->child_kind == CHILD_NODES && n->child.nodes) {
			for (size_t i = 0; i < n->child.nodes->length; i++) stat_walk(n->child.nodes->items[i], 0, n);
		}
		if (n->superclass) stat_walk(n->superclass, 0, n);
		return;
	}
	if (n->static_id > 0 || n->token == token_identifier || factory_call_lit(n)) {
		int s = stat_site_of(n);
		if (s >= 0) {
			stat_touch(n, safe, fn);
			if (n->token == token_identifier) return;
			if (factory_call_lit(n)) {
				Node *args = n->child.nodes && n->child.nodes->length > 1 ? n->child.nodes->items[1] : NULL;
				stat_walk_list(args, 0, fn);
				return;
			}
		} else if (n->token == token_identifier) return;
	}
	if (n->token == token_literal && n->value == token_regex) return;
	if (stat_is_object(n) && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) {
			Node *e = n->child.nodes->items[i];
			if (e && e->child.nodes && e->child.nodes->length > 1) stat_walk(e->child.nodes->items[1], 0, fn);
			else stat_walk(e, 0, fn);
		}
		return;
	}
	if (n->token == token_membership && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) stat_walk(n->child.nodes->items[i], 0, fn);
		return;
	}
	if (str_print_call(n) || stat_stdlib_call(n)) {
		Node *args = n->child.nodes->length > 1 ? n->child.nodes->items[1] : NULL;
		stat_walk(n->child.nodes->items[0], 1, fn);
		stat_walk_list(args, 1, fn);
		return;
	}
	if (stat_test_call(n, NULL)) {
		Node *recv = NULL;
		stat_test_call(n, &recv);
		stat_walk(recv, 1, fn);
		Node *args = n->child.nodes->length > 1 ? n->child.nodes->items[1] : NULL;
		stat_walk_list(args, 0, fn);
		return;
	}
	if (n->token == token_statement && (n->value == token_return || n->value == token_throw || n->value == token_yield)
			&& n->child.nodes) {
		Node *lit = factory_fn_lit(fn);
		for (size_t i = 0; i < n->child.nodes->length; i++) {
			Node *got = factory_return_lit(n->child.nodes->items[i], fn);
			stat_walk(n->child.nodes->items[i], lit && got == lit && n->value == token_return ? 1 : 0, fn);
		}
		return;
	}
	if (n->token == token_expression && n->value == token_operator && n->child.nodes) {
		int64_t props = n->props;
		Node *lhs = n->child.nodes->length ? n->child.nodes->items[0] : NULL;
		Node *rhs = n->child.nodes->length > 1 ? n->child.nodes->items[1] : NULL;
		if (props == token_initialize || props == token_assignment || props == token_assignment_optional) {
			Node *lu = bind_unwrap(lhs);
			int s = stat_site_of(rhs);
			int b = lu && lu->token == token_identifier ? bind_of(lu, 0) : -1;
			if (stat_var_bind(b) && s >= 0) {
				Node *owner = bind_frame[b] ? stat_owner(bind_frame[b]) : NULL;
				if (owner != stat_fn[s] && !factory_ret_lit(stat_node[s])) {
					stat_fail(s);
					stat_walk(rhs, 0, fn);
				} else {
					stat_hold(b, s);
					stat_walk(rhs, 1, fn);
				}
				return;
			}
			stat_walk(lhs, 0, fn);
			stat_walk(rhs, 0, fn);
			return;
		}
		if (props == token_properties || props == token_membership || props == token_properties_optional) {
			stat_walk(lhs, 1, fn);
			stat_walk(rhs, 0, fn);
			return;
		}
		if (props == token_assignment_properties || props == token_assignment_properties_optional
				|| props == token_assignment_membership) {
			stat_walk(lhs, 0, fn);
			stat_walk(rhs, 0, fn);
			return;
		}
		if (props == token_sizeof || props == token_typeof || props == token_keyof) {
			stat_walk(rhs ? rhs : lhs, 1, fn);
			if (lhs && rhs) stat_walk(lhs, 0, fn);
			return;
		}
		if (props == token_in) {
			stat_walk(lhs, 0, fn);
			stat_walk(rhs, 1, fn);
			return;
		}
		if (props == token_compare || props == token_uncompare || props == token_deep_compare || props == token_deep_uncompare) {
			stat_walk(lhs, 1, fn);
			stat_walk(rhs, 1, fn);
			return;
		}
		if (props == token_expression) {
			stat_walk(lhs, 0, fn);
			stat_walk_list(rhs, 0, fn);
			return;
		}
		if (props == token_logical_if) {
			stat_walk(lhs, 1, fn);
			if (rhs && rhs->child.nodes) {
				for (size_t i = 0; i < rhs->child.nodes->length; i++) stat_walk(rhs->child.nodes->items[i], safe, fn);
			} else stat_walk(rhs, safe, fn);
			return;
		}
		if (props == token_logical_or || props == token_logical_and || props == token_logical_null) {
			stat_walk(lhs, safe, fn);
			stat_walk(rhs, safe, fn);
			return;
		}
		if (props == token_await || props == token_yield) {
			stat_walk(lhs, 0, fn);
			stat_walk(rhs, 0, fn);
			return;
		}
	}
	if (n->token == token_statement && (n->value == token_if || n->value == token_while) && n->child.nodes && n->child.nodes->length) {
		stat_walk(n->child.nodes->items[0], 1, fn);
		for (size_t i = 1; i < n->child.nodes->length; i++) stat_walk(n->child.nodes->items[i], 0, fn);
		return;
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) stat_walk(n->child.nodes->items[i], 0, fn);
	}
	if (n->superclass) stat_walk(n->superclass, 0, fn);
	if (n->module) stat_walk(n->module, 0, fn);
}

/* Count factory calls and holders of one static site under an expression. */
static int factory_stat_values (Node *n, Node *lit, int s) {
	if (!n) return 0;
	if (n->token == token_literal && n->value == token_function) return 0;
	n = bind_unwrap(n);
	if (!n) return 0;
	if (factory_call_lit(n) == lit) return 1;
	if (n->token == token_identifier) {
		int b = bind_of(n, 0);
		return b >= 0 && stat_bind && stat_bind[b] == s + 1;
	}
	int count = 0;
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) count += factory_stat_values(n->child.nodes->items[i], lit, s);
	}
	return count;
}

/* Fail a factory static site when one expression keeps two of its results live. */
static void factory_stat_live (Node *n) {
	if (!n) return;
	if (n->token == token_expression && n->child_kind == CHILD_NODES && n->child.nodes) {
		for (int s = 0; s < stat_n; s++) {
			if (!stat_ok[s] || !factory_ret_lit(stat_node[s])) continue;
			if (factory_stat_values(n, stat_node[s], s) >= 2) stat_fail(s);
		}
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) factory_stat_live(n->child.nodes->items[i]);
	}
	if (n->superclass) factory_stat_live(n->superclass);
	if (n->module) factory_stat_live(n->module);
}

/* Fail a factory site when the function that calls it can overlap itself. */
static void factory_host_walk (Node *n, Node *host, int scalar) {
	if (!n) return;
	if (n->token == token_literal && n->value == token_function) {
		if (n->child_kind == CHILD_NODES && n->child.nodes) {
			for (size_t i = 0; i < n->child.nodes->length; i++) factory_host_walk(n->child.nodes->items[i], n, scalar);
		}
		if (n->superclass) factory_host_walk(n->superclass, n, scalar);
		return;
	}
	Node *lit = factory_call_lit(n);
	if (lit && host && (stat_fn_overlap(host) || stat_unknown_call(host, host))) {
		if (scalar) {
			int s = scar_index(lit);
			if (s >= 0) scar_fail(s);
		} else {
			int s = stat_index(lit);
			if (s >= 0) stat_fail(s);
		}
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) factory_host_walk(n->child.nodes->items[i], host, scalar);
	}
	if (n->superclass) factory_host_walk(n->superclass, host, scalar);
	if (n->module) factory_host_walk(n->module, host, scalar);
}

/* A positive binding holds site index + 1. Count once instead of scanning
   every binding for each site. */
static int *site_owners (int *bindings, int sites) {
	int *owners = calloc((size_t)sites, sizeof(int));
	if (!owners) ally_fatal("ally: out of memory");
	for (int b = 0; b < bind_n; b++) {
		if (bindings[b] > 0) owners[bindings[b] - 1]++;
	}
	return owners;
}

/* Fail factory static sites whose callers overlap or keep two results live. */
static void factory_stat_check (Node *program) {
	if (!fun_n) return;
	factory_host_walk(program, NULL, 0);
	factory_stat_live(program);
	int *owners = site_owners(stat_bind, stat_n);
	for (int s = 0; s < stat_n; s++) {
		if (stat_ok[s] && owners[s] > 1 && factory_ret_lit(stat_node[s])) stat_fail(s);
	}
	free(owners);
}

/* Fail factory scalar sites whose callers overlap. */
static void factory_scar_check (Node *program) {
	if (fun_n) factory_host_walk(program, NULL, 1);
}

/* Whether this literal should fill scalar slots at the current compile site. */
static int scar_fill_here (Node *lit) {
	if (!lit || !lit->scalar) return 0;
	Node *fn = factory_lit_fn(lit);
	return !fn || inline_fn == fn;
}

/* Whether this node is a factory call whose returned literal is scalar-replaced. */
static int scar_call_fill (Node *n) {
	Node *lit = factory_call_lit(n);
	return lit && lit->scalar;
}

static void static_analyze (Node *program) {
	static_reset();
	if (!(program->subtree_flags & (HAS_OBJECT | HAS_REGEX))) return;
	stat_seed_walk(program, NULL, 0);
	if (!stat_n) return;
	stat_bind = realloc(stat_bind, (size_t)(bind_n ? bind_n : 1) * sizeof(int));
	if (!stat_bind) ally_fatal("ally: out of memory");
	for (int i = 0; i < bind_n; i++) stat_bind[i] = 0;
	stat_walk(program, 0, NULL);
	factory_stat_check(program);
	for (int s = 0; s < stat_n; s++) {
		if (!stat_ok[s]) continue;
		if (stat_runtime[s] && (stat_fn_overlap(stat_fn[s]) || (stat_fn[s] && stat_unknown_call(stat_fn[s], stat_fn[s]))))
			stat_fail(s);
	}
	Node **keep_node = malloc((size_t)(stat_n ? stat_n : 1) * sizeof(Node *));
	int64_t *keep_nfields = malloc((size_t)(stat_n ? stat_n : 1) * sizeof(int64_t));
	unsigned char *keep_regex = malloc((size_t)(stat_n ? stat_n : 1));
	if (!keep_node || !keep_nfields || !keep_regex) ally_fatal("ally: out of memory");
	int emit = 0;
	for (int s = 0; s < stat_n; s++) {
		Node *n = stat_node[s];
		if (!stat_ok[s] || !n) {
			if (n) {
				n->statik = 0;
				n->static_id = 0;
			}
			continue;
		}
		n->statik = 1;
		n->static_id = emit;
		keep_node[emit] = n;
		keep_nfields[emit] = stat_nfields[s];
		keep_regex[emit] = stat_regex[s];
		emit++;
	}
	for (int i = 0; i < emit; i++) {
		stat_node[i] = keep_node[i];
		stat_nfields[i] = keep_nfields[i];
		stat_regex[i] = keep_regex[i];
		stat_ok[i] = 1;
		stat_rex[i] = stat_src[i] = stat_flg[i] = stat_sk[i] = stat_fk[i] = -1;
	}
	free(keep_node);
	free(keep_nfields);
	free(keep_regex);
	stat_emit = emit;
}

static void static_note_regex (Node *child, int64_t slot, int64_t source, int64_t flags, int64_t source_key, int64_t flags_key) {
	int s = (int)child->static_id;
	if (s < 0 || s >= stat_emit) return;
	stat_rex[s] = slot;
	stat_src[s] = source;
	stat_flg[s] = flags;
	stat_sk[s] = source_key;
	stat_fk[s] = flags_key;
	stat_regex[s] = 1;
	stat_nfields[s] = 3;
}

static void static_note_object (Node *child, int64_t n) {
	int s = (int)child->static_id;
	if (s < 0 || s >= stat_emit) return;
	stat_nfields[s] = n;
	stat_regex[s] = 0;
}

static int64_t static_words (int s) {
	int64_t n = stat_nfields[s] > 0 ? stat_nfields[s] : 1;
	int64_t cap = n < 2 ? 2 : n;
	return 2 + 6 + 2 + cap * 2;
}

/* Scalar-replaced object and regex literals. A failed proof leaves the site as a real object. */
static Node **scar_node;
static int64_t *scar_nfields;
static unsigned char *scar_ok;
static Node **scar_fn;
static int *scar_bind;
static Text ***scar_xkey;
static int *scar_nx;
static int scar_n, scar_cap, scar_emit;

static void scar_room (int need) {
	if (need <= scar_cap) return;
	int next = scar_cap ? scar_cap * 2 : 8;
	while (next < need) next *= 2;
	scar_node = realloc(scar_node, (size_t)next * sizeof(Node *));
	scar_nfields = realloc(scar_nfields, (size_t)next * sizeof(int64_t));
	scar_ok = realloc(scar_ok, (size_t)next);
	scar_fn = realloc(scar_fn, (size_t)next * sizeof(Node *));
	scar_xkey = realloc(scar_xkey, (size_t)next * sizeof(Text **));
	scar_nx = realloc(scar_nx, (size_t)next * sizeof(int));
	if (!scar_node || !scar_nfields || !scar_ok || !scar_fn || !scar_xkey || !scar_nx) ally_fatal("ally: out of memory");
	scar_cap = next;
}

static void scar_fail (int s) {
	if (s >= 0 && s < scar_n) scar_ok[s] = 0;
}

static Node *scar_key_node (Node *key) {
	key = bind_unwrap(key);
	return key && key->token == token_identifier && key->child_kind == CHILD_STR ? key : NULL;
}

static int scar_field_name (Node *lit, Text *name) {
	if (!lit || !name) return -1;
	if (lit->token == token_literal && lit->value == token_regex) {
		if (text_eq(name, "source")) return 0;
		if (text_eq(name, "flags")) return 1;
		if (text_eq(name, "test")) return 2;
		return -1;
	}
	if (!lit->child.nodes) return -1;
	for (size_t i = 0; i < lit->child.nodes->length; i++) {
		Text *have = lit_entry_name(lit->child.nodes->items[i]);
		if (have && text_equal(have, name)) return (int)i;
	}
	return -1;
}

static int scar_known (int s, Text *name) {
	if (s < 0 || s >= scar_n || !name) return -1;
	int at = scar_field_name(scar_node[s], name);
	if (at >= 0) return at;
	int base = scar_node[s] && scar_node[s]->token == token_literal && scar_node[s]->value == token_regex
		? 3 : (scar_node[s] && scar_node[s]->child.nodes ? (int)scar_node[s]->child.nodes->length : 0);
	for (int i = 0; i < scar_nx[s]; i++) {
		if (scar_xkey[s][i] && text_equal(scar_xkey[s][i], name)) return base + i;
	}
	return -1;
}

static int scar_add (int s, Text *name) {
	int at = scar_known(s, name);
	if (at >= 0) return at;
	if (s < 0 || s >= scar_n || !name || scar_nx[s] >= CAP_KEYS) {
		scar_fail(s);
		return -1;
	}
	scar_xkey[s] = realloc(scar_xkey[s], (size_t)(scar_nx[s] + 1) * sizeof(Text *));
	if (!scar_xkey[s]) ally_fatal("ally: out of memory");
	scar_xkey[s][scar_nx[s]++] = name;
	scar_nfields[s]++;
	return scar_known(s, name);
}

static int scar_field (int s, Node *key) {
	Node *k = scar_key_node(key);
	if (s < 0 || s >= scar_emit || !k) return -1;
	return scar_known(s, k->child.str);
}

static int scar_site (Node *n) {
	if (!scar_emit) return -1;
	n = bind_unwrap(n);
	if (!n) return -1;
	if (n->scalar && n->scalar_id >= 0 && n->scalar_id < scar_emit) return (int)n->scalar_id;
	if (n->token == token_identifier) {
		int b = bind_of(n, 0);
		if (b >= 0 && scar_bind && scar_bind[b] > 0) {
			int s = scar_bind[b] - 1;
			return s < scar_emit && scar_node[s] && scar_node[s]->scalar ? s : -1;
		}
	}
	Node *lit = factory_call_lit(n);
	if (lit && lit->scalar && lit->scalar_id >= 0 && lit->scalar_id < scar_emit) return (int)lit->scalar_id;
	return -1;
}

static void put_scar_slot (Buf *buf, int s, int f) {
	put(buf, "_sr");
	put_i64(buf, s);
	put(buf, "_");
	put_i64(buf, f);
}

static Text *scar_slot (int s, int f) {
	Buf *saved = emit_sink;
	emit_sink = NULL;
	Buf buf = buf_new();
	if (f < 0) put(&buf, "null");
	else put_scar_slot(&buf, s, f);
	Text *text = finish(&buf);
	emit_sink = saved;
	return text;
}

/* A field value that names a key of the same literal reads the object frame, which scalar fill never builds. */
static int scar_frame_value (Node *lit) {
	if (!lit || (lit->token == token_literal && lit->value == token_regex) || !lit->child.nodes) return 0;
	for (size_t i = 0; i < lit->child.nodes->length; i++) {
		Node *e = lit->child.nodes->items[i];
		Node *val = e && e->child.nodes && e->child.nodes->length > 1 ? e->child.nodes->items[1] : e;
		for (size_t j = 0; j < lit->child.nodes->length; j++) {
			Text *name = lit_entry_name(lit->child.nodes->items[j]);
			if (name && node_mentions(val, name)) return 1;
		}
	}
	return 0;
}

static void scar_hold (int b, int s) {
	if (b < 0 || !scar_bind) return;
	if (scar_bind[b] == 0) {
		scar_bind[b] = s + 1;
		return;
	}
	if (scar_bind[b] != s + 1) {
		if (scar_bind[b] > 0) scar_fail(scar_bind[b] - 1);
		scar_fail(s);
		scar_bind[b] = -1;
	}
}

static int scar_index (Node *n) {
	if (!n || n->scalar_id <= 0 || n->scalar_id > scar_n) return -1;
	return (int)n->scalar_id - 1;
}

static int scar_site_walk (Node *n) {
	n = bind_unwrap(n);
	if (!n) return -1;
	int s = scar_index(n);
	if (s >= 0) return scar_ok[s] ? s : -1;
	if (n->token == token_identifier) {
		int b = bind_of(n, 0);
		if (b >= 0 && scar_bind && scar_bind[b] > 0) {
			s = scar_bind[b] - 1;
			return s < scar_n && scar_ok[s] ? s : -1;
		}
	}
	Node *lit = factory_call_lit(n);
	if (lit) {
		s = scar_index(lit);
		return s >= 0 && scar_ok[s] ? s : -1;
	}
	return -1;
}

static void scar_seed_walk (Node *n, Node *fn) {
	if (!n || !(n->subtree_flags & (HAS_OBJECT | HAS_REGEX))) return;
	if (n->token == token_literal && n->value == token_function) {
		if (n->child_kind == CHILD_NODES && n->child.nodes) {
			for (size_t i = 0; i < n->child.nodes->length; i++) scar_seed_walk(n->child.nodes->items[i], n);
		}
		if (n->superclass) scar_seed_walk(n->superclass, n);
		return;
	}
	int regex = n->token == token_literal && n->value == token_regex;
	if (((n->token == token_subroutine && n->types == token_subroutine && lit_sealable(n)) || regex)
			&& n->scalar_id <= 0) {
		scar_room(scar_n + 1);
		int s = scar_n++;
		scar_node[s] = n;
		scar_ok[s] = 1;
		scar_fn[s] = fn;
		scar_nfields[s] = regex ? 3 : (n->child.nodes ? (int64_t)n->child.nodes->length : 0);
		scar_xkey[s] = NULL;
		scar_nx[s] = 0;
		n->scalar_id = s + 1;
		n->scalar = 0;
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) scar_seed_walk(n->child.nodes->items[i], fn);
	}
	if (n->superclass) scar_seed_walk(n->superclass, fn);
	if (n->module) scar_seed_walk(n->module, fn);
}

static void scar_walk (Node *n, int safe, Node *fn);

static void scar_walk_list (Node *n, int safe, Node *fn) {
	if (!n) return;
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) scar_walk(n->child.nodes->items[i], safe, fn);
	} else scar_walk(n, safe, fn);
}

static void scar_touch (Node *n, int safe) {
	int s = scar_site_walk(n);
	if (s < 0) return;
	if (!safe) scar_fail(s);
}

static int scar_prop (int64_t props) {
	return props == token_properties || props == token_properties_optional
		|| props == token_assignment_properties || props == token_assignment_properties_optional;
}

static void scar_walk (Node *n, int safe, Node *fn) {
	if (!n) return;
	if (n->token == token_expression && n->value != token_operator && n->child_kind == CHILD_NODES
			&& n->child.nodes && n->child.nodes->length == 1) {
		scar_walk(n->child.nodes->items[0], safe, fn);
		return;
	}
	if (n->token == token_literal && n->value == token_function) {
		if (n->child_kind == CHILD_NODES && n->child.nodes) {
			for (size_t i = 0; i < n->child.nodes->length; i++) scar_walk(n->child.nodes->items[i], 0, n);
		}
		if (n->superclass) scar_walk(n->superclass, 0, n);
		return;
	}
	if (n->scalar_id > 0 || n->token == token_identifier || factory_call_lit(n)) {
		int s = scar_site_walk(n);
		if (s >= 0) {
			scar_touch(n, safe);
			if (n->token == token_identifier) return;
			if (factory_call_lit(n)) {
				Node *args = n->child.nodes && n->child.nodes->length > 1 ? n->child.nodes->items[1] : NULL;
				scar_walk_list(args, 0, fn);
				return;
			}
		} else if (n->token == token_identifier) return;
	}
	if (n->token == token_literal && n->value == token_regex) return;
	if (stat_is_object(n) && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) {
			Node *e = n->child.nodes->items[i];
			if (e && e->child.nodes && e->child.nodes->length > 1) scar_walk(e->child.nodes->items[1], 0, fn);
			else scar_walk(e, 0, fn);
		}
		return;
	}
	if (n->token == token_expression && n->value == token_operator && n->child.nodes) {
		int64_t props = n->props;
		Node *lhs = n->child.nodes->length ? n->child.nodes->items[0] : NULL;
		Node *rhs = n->child.nodes->length > 1 ? n->child.nodes->items[1] : NULL;
		if (props == token_initialize || props == token_assignment || props == token_assignment_optional) {
			Node *lu = bind_unwrap(lhs);
			int s = scar_site_walk(rhs);
			int b = lu && lu->token == token_identifier ? bind_of(lu, 0) : -1;
			if (stat_var_bind(b) && s >= 0) {
				Node *owner = bind_frame[b] ? stat_owner(bind_frame[b]) : NULL;
				if (owner != scar_fn[s] && !factory_ret_lit(scar_node[s])) {
					scar_fail(s);
					scar_walk(rhs, 0, fn);
				} else {
					scar_hold(b, s);
					scar_walk(rhs, scar_bind && scar_bind[b] == s + 1, fn);
				}
				return;
			}
			if (b >= 0 && scar_bind && scar_bind[b]) scar_fail(scar_bind[b] > 0 ? scar_bind[b] - 1 : -1);
			if (lu && lu->token == token_expression && lu->value == token_operator && scar_prop(lu->props)
					&& lu->child.nodes && lu->child.nodes->length == 2) {
				Node *obj = lu->child.nodes->items[0], *key = lu->child.nodes->items[1];
				int os = scar_site_walk(obj);
				Node *kn = scar_key_node(key);
				if (os >= 0 && kn && scar_add(os, kn->child.str) >= 0) {
					scar_walk(obj, 1, fn);
					scar_walk(rhs, 0, fn);
					return;
				}
				if (os >= 0) scar_fail(os);
			}
			scar_walk(lhs, 0, fn);
			scar_walk(rhs, 0, fn);
			return;
		}
		if (assign_op(props) && props != token_initialize && props != token_assignment && props != token_assignment_optional) {
			Node *lu = bind_unwrap(lhs);
			if (lu && lu->token == token_expression && lu->value == token_operator && scar_prop(lu->props)
					&& lu->child.nodes && lu->child.nodes->length == 2) {
				Node *obj = lu->child.nodes->items[0], *key = lu->child.nodes->items[1];
				int os = scar_site_walk(obj);
				Node *kn = scar_key_node(key);
				if (os >= 0 && kn && scar_add(os, kn->child.str) >= 0) {
					scar_walk(obj, 1, fn);
					scar_walk(rhs, 0, fn);
					return;
				}
				if (os >= 0) scar_fail(os);
			}
		}
		if (scar_prop(props) || props == token_membership) {
			Node *kn = scar_key_node(rhs);
			int os = scar_site_walk(lhs);
			int write = props == token_assignment_properties || props == token_assignment_properties_optional;
			if (os >= 0 && kn && (!write || scar_add(os, kn->child.str) >= 0)) {
				scar_walk(lhs, 1, fn);
				scar_walk(rhs, 0, fn);
				return;
			}
			if (os >= 0) scar_fail(os);
			scar_walk(lhs, 0, fn);
			scar_walk(rhs, 0, fn);
			return;
		}
		if (props == token_assignment_membership) {
			scar_walk(lhs, 0, fn);
			scar_walk(rhs, 0, fn);
			return;
		}
		if (props == token_sizeof || props == token_typeof || props == token_keyof) {
			scar_walk(rhs ? rhs : lhs, 0, fn);
			if (lhs && rhs) scar_walk(lhs, 0, fn);
			return;
		}
		if (props == token_in) {
			scar_walk(lhs, 0, fn);
			scar_walk(rhs, 0, fn);
			return;
		}
		if (props == token_compare || props == token_uncompare || props == token_deep_compare || props == token_deep_uncompare) {
			scar_walk(lhs, 0, fn);
			scar_walk(rhs, 0, fn);
			return;
		}
		if (props == token_expression) {
			Node *recv = lhs;
			if (recv && recv->token == token_expression && recv->value == token_operator
					&& (recv->props == token_properties || recv->props == token_properties_optional)
					&& recv->child.nodes && recv->child.nodes->length)
				recv = recv->child.nodes->items[0];
			int os = scar_site_walk(recv);
			if (os >= 0) scar_fail(os);
			scar_walk(lhs, 0, fn);
			scar_walk_list(rhs, 0, fn);
			return;
		}
		if (props == token_logical_if) {
			scar_walk(lhs, 0, fn);
			if (rhs && rhs->child.nodes) {
				for (size_t i = 0; i < rhs->child.nodes->length; i++) scar_walk(rhs->child.nodes->items[i], safe, fn);
			} else scar_walk(rhs, safe, fn);
			return;
		}
		if (props == token_logical_or || props == token_logical_and || props == token_logical_null) {
			scar_walk(lhs, safe, fn);
			scar_walk(rhs, safe, fn);
			return;
		}
		if (props == token_await || props == token_yield) {
			scar_walk(lhs, 0, fn);
			scar_walk(rhs, 0, fn);
			return;
		}
	}
	if (n->token == token_statement && (n->value == token_return || n->value == token_throw || n->value == token_yield)
			&& n->child.nodes) {
		Node *lit = factory_fn_lit(fn);
		for (size_t i = 0; i < n->child.nodes->length; i++) {
			Node *got = factory_return_lit(n->child.nodes->items[i], fn);
			scar_walk(n->child.nodes->items[i], lit && got == lit && n->value == token_return ? 1 : 0, fn);
		}
		return;
	}
	if (n->token == token_statement && (n->value == token_if || n->value == token_while) && n->child.nodes && n->child.nodes->length) {
		scar_walk(n->child.nodes->items[0], 0, fn);
		for (size_t i = 1; i < n->child.nodes->length; i++) scar_walk(n->child.nodes->items[i], 0, fn);
		return;
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) scar_walk(n->child.nodes->items[i], 0, fn);
	}
	if (n->superclass) scar_walk(n->superclass, 0, fn);
	if (n->module) scar_walk(n->module, 0, fn);
}

static void scalar_analyze (Node *program) {
	scar_n = 0;
	scar_emit = 0;
	if (!(program->subtree_flags & (HAS_OBJECT | HAS_REGEX))) return;
	scar_seed_walk(program, NULL);
	if (!scar_n) return;
	scar_bind = realloc(scar_bind, (size_t)(bind_n ? bind_n : 1) * sizeof(int));
	if (!scar_bind) ally_fatal("ally: out of memory");
	for (int i = 0; i < bind_n; i++) scar_bind[i] = 0;
	scar_walk(program, 0, NULL);
	factory_scar_check(program);
	int *owners = site_owners(scar_bind, scar_n);
	for (int s = 0; s < scar_n; s++) {
		if (!scar_ok[s]) continue;
		if (scar_frame_value(scar_node[s])) scar_fail(s);
		if (scar_fn[s] && (stat_fn_overlap(scar_fn[s]) || stat_unknown_call(scar_fn[s], scar_fn[s]))) scar_fail(s);
		if (owners[s] > 1) scar_fail(s);
	}
	free(owners);
	Node **keep_node = malloc((size_t)(scar_n ? scar_n : 1) * sizeof(Node *));
	int64_t *keep_nfields = malloc((size_t)(scar_n ? scar_n : 1) * sizeof(int64_t));
	Text ***keep_xkey = malloc((size_t)(scar_n ? scar_n : 1) * sizeof(Text **));
	int *keep_nx = malloc((size_t)(scar_n ? scar_n : 1) * sizeof(int));
	if (!keep_node || !keep_nfields || !keep_xkey || !keep_nx) ally_fatal("ally: out of memory");
	int emit = 0;
	for (int s = 0; s < scar_n; s++) {
		Node *n = scar_node[s];
		if (!scar_ok[s] || !n) {
			if (n) {
				n->scalar = 0;
				n->scalar_id = 0;
			}
			continue;
		}
		n->scalar = 1;
		n->scalar_id = emit;
		n->statik = 0;
		keep_node[emit] = n;
		keep_nfields[emit] = scar_nfields[s];
		keep_xkey[emit] = scar_xkey[s];
		keep_nx[emit] = scar_nx[s];
		emit++;
	}
	for (int b = 0; b < bind_n; b++) {
		if (scar_bind[b] <= 0) continue;
		int s = scar_bind[b] - 1;
		scar_bind[b] = (s < scar_n && scar_node[s] && scar_node[s]->scalar) ? (int)scar_node[s]->scalar_id + 1 : 0;
	}
	for (int i = 0; i < emit; i++) {
		scar_node[i] = keep_node[i];
		scar_nfields[i] = keep_nfields[i];
		scar_xkey[i] = keep_xkey[i];
		scar_nx[i] = keep_nx[i];
		scar_ok[i] = 1;
	}
	free(keep_node);
	free(keep_nfields);
	free(keep_xkey);
	free(keep_nx);
	scar_emit = emit;
}

static void scar_fill_into (Buf *buf, Node *lit, Node *frame, int64_t stack, int64_t index) {
	int s = lit && lit->scalar ? (int)lit->scalar_id : -1;
	if (s < 0) return;
	int64_t filled = 0;
	if (lit->token == token_literal && lit->value == token_regex) {
		int64_t slot = regex_literal_slot(lit);
		int64_t source = regex_string_slot(state_regex_source->items[slot]);
		int64_t flags = regex_string_slot(state_regex_flags->items[slot]);
		put_scar_slot(buf, s, 0);
		put(buf, "=str_to_any(_s");
		put_i64(buf, source);
		put(buf, ");");
		put_scar_slot(buf, s, 1);
		put(buf, "=str_to_any(_s");
		put_i64(buf, flags);
		put(buf, ");");
		put_scar_slot(buf, s, 2);
		put(buf, "=rex_test_value();");
		filled = 3;
	} else if (lit->child.nodes) {
		for (size_t i = 0; i < lit->child.nodes->length; i++) {
			Node *e = lit->child.nodes->items[i];
			Node *val = e && e->child.nodes && e->child.nodes->length > 1 ? e->child.nodes->items[1] : e;
			if (lf_live && !inline_fn) {
				put_scar_slot(buf, s, (int)i);
				put(buf, "=");
				put_text(buf, lf_value(val, frame));
				put(buf, ";");
			} else {
				{Buf *emit_inner=emit_sink;emit_sink=buf;compile_dispatch(0, val, frame, stack, index);emit_sink=emit_inner;}
				put_scar_slot(buf, s, (int)i);
				put(buf, "=rax;");
			}
		}
		filled = (int64_t)lit->child.nodes->length;
	}
	for (int64_t i = filled; i < scar_nfields[s]; i++) {
		put_scar_slot(buf, s, (int)i);
		put(buf, "=null;");
	}
}

static Text *scar_fill (Node *lit, Node *frame, int64_t stack, int64_t index) {
	Buf buf = buf_new();
	put(&buf, "{");
	scar_fill_into(&buf, lit, frame, stack, index);
	put(&buf, "rax=null;}");
	return finish(&buf);
}

static Text *scar_read (Node *obj, Node *key, Node *frame, int64_t stack, int64_t index) {
	int s = scar_site(obj);
	int f = scar_field(s, key);
	Buf buf = buf_new();
	Node *lit = bind_unwrap(obj);
	put(&buf, "{");
	if (lit && lit->scalar) scar_fill_into(&buf, lit, frame, stack, index);
	put(&buf, "rax=");
	put_text(&buf, scar_slot(s, f));
	put(&buf, ";}");
	return finish(&buf);
}

static Text *scar_place (Node *obj, Node *key, Node *frame, int64_t stack, int64_t index) {
	int s = scar_site(obj);
	int f = scar_field(s, key);
	if (s < 0 || f < 0) return NULL;
	Buf buf = buf_new();
	Node *lit = bind_unwrap(obj);
	put(&buf, "{");
	if (lit && lit->scalar) scar_fill_into(&buf, lit, frame, stack, index);
	put(&buf, "pax=&");
	put_scar_slot(&buf, s, f);
	put(&buf, ";rax=*pax;}");
	return finish(&buf);
}

static void put_scalars (Buf *buf, const char *linkage) {
	for (int s = 0; s < scar_emit; s++) {
		int64_t n = scar_nfields[s] > 0 ? scar_nfields[s] : 1;
		for (int64_t f = 0; f < n; f++) {
			put(buf, linkage);
			put(buf, "i64 ");
			put_scar_slot(buf, s, (int)f);
			put(buf, ";\n");
		}
	}
}

static void put_scalar_externs (Buf *buf) {
	for (int s = 0; s < scar_emit; s++) {
		int64_t n = scar_nfields[s] > 0 ? scar_nfields[s] : 1;
		for (int64_t f = 0; f < n; f++) {
			put(buf, "extern i64 ");
			put_scar_slot(buf, s, (int)f);
			put(buf, ";");
		}
	}
}

/* Establish call order and which globals are initialized on function entry. */
static void bind_call_order (Node *program) {
	if (program->subtree_flags & HAS_CALL) {
		unsigned char *ready = calloc((size_t)(bind_n ? bind_n : 1), 1);
		if (!ready) ally_fatal("ally: out of memory");
		init_walk(program, ready);
		free(ready);
	}
	if (program && program->child_kind == CHILD_NODES && program->child.nodes) {
		int first = -1;
		for (int b = 0; b < bind_n; b++) bind_enter_at[b] = 1000000000;
		for (size_t i = 0; i < program->child.nodes->length; i++) {
			bind_note_init(program->child.nodes->items[i], (int)i);
			bind_use_walk(program->child.nodes->items[i], (int)i, 0);
			if (first < 0 && hold_has_call(program->child.nodes->items[i])) first = (int)i;
		}
		/* a function entered from another function can run no earlier than its caller */
		if (fun_n) {
			enter_qcap = bind_n ? bind_n : 1;
			enter_queue = malloc((size_t)enter_qcap * sizeof(int));
			enter_queued = calloc((size_t)enter_qcap, 1);
			if (!enter_queue || !enter_queued) ally_fatal("ally: out of memory");
			enter_qn = 0;
			for (int b = 0; b < bind_n; b++) {
				if (!bind_fn[b] || bind_enter_at[b] >= 1000000000) continue;
				enter_queue[enter_qn++] = b;
				enter_queued[b] = 1;
			}
			for (int qi = 0; qi < enter_qn; qi++) {
				int b = enter_queue[qi];
				enter_queued[b] = 0;
				bind_use_walk(bind_fn[b], bind_enter_at[b], 1);
			}
			free(enter_queue);
			free(enter_queued);
			enter_queue = NULL;
			enter_queued = NULL;
			enter_qn = enter_qcap = 0;
		}
		bind_late_ready(program, -1);
		/* a global that is never reassigned, and is set before any call can run, is the same
		   value for every later read, including reads inside functions compiled before it */
		for (int b = 0; b < bind_n; b++) {
			if (bind_fixed(b) && !bind_frame[b] && bind_init_at[b] >= 0 && (first < 0 || bind_init_at[b] < first))
				prim_global_ok[b] = 1;
		}
	} else {
		for (int b = 0; b < bind_n; b++) {
			if (bind_fixed(b) && !bind_frame[b] && bind_init_at[b] >= 0) prim_global_ok[b] = 1;
		}
	}
	if (program->subtree_flags & HAS_CALL) flow_walk(program);
}

/* Analyze bindings, shapes and which functions can be inlined. */
static void bind_analyze (Node *program) {
	bind_n = 0;
	fun_n = 0;
	ready_n = 0;
	flow_n = 0;
	prop_n = 0;
	if (prop_any) memset(prop_any, 0, (size_t)prop_any_cap);
	for (int i = 0; i < prop_head_cap; i++) prop_head[i] = prop_tail[i] = -1;
	if (prop_tab) for (int i = 0; i < prop_tab_cap; i++) prop_tab[i] = -1;
	memset(flow_now, 0, sizeof flow_now);
	memset(flow_dirty, 0, sizeof flow_dirty);
	if (prim_ready) memset(prim_ready, 0, (size_t)bind_cap);
	if (prim_global_ok) memset(prim_global_ok, 0, (size_t)bind_cap);
	/* Verification has already assigned slots to the top-level declarations. */
	if (program->count > 256) bind_room((int)program->count);
	bind_rehash();
	fun_rehash();
	ready_rehash();
	flow_rehash();
	fun_reserve(program);
	bind_scan(program);
	for (int i = 0; i < bind_n; i++) {
		bind_stable[i] = bind_fn[i] && bind_stores[i] == 1 && !bind_bad[i];
		bind_init_at[i] = -1;
	}
	bind_resolve();
	unsigned flags = program->subtree_flags;
	/* Once a candidate exists, uses and aliases anywhere in the program
	   can invalidate it. Only the site discovery walks can prune subtrees. */
	if (flags & HAS_ADD_ASSIGN) {
		if (str_shared) memset(str_shared, 0, (size_t)(bind_n ? bind_n : 1));
		str_share_walk(program);
	}
	if (flags & (HAS_OBJECT | HAS_REGEX)) {
		hold_escape(program, NULL, 0);
		hold_props(program);
		bind_share_aliases();
	}
	if (flags & HAS_FUNCTION) bind_call_order(program);
	fun_cycle_analyze();
	shape_analyze(program);
	if (fun_n) {
		int side = fun_n;
		inline_ok_fn = realloc(inline_ok_fn, (size_t)side * sizeof(int));
		inline_pure_fn = realloc(inline_pure_fn, (size_t)side * sizeof(int));
		memo_pure_fn = realloc(memo_pure_fn, (size_t)side * sizeof(int));
		memo_need_fn = realloc(memo_need_fn, (size_t)side * sizeof(int));
		if (!inline_ok_fn || !inline_pure_fn || !memo_pure_fn || !memo_need_fn) ally_fatal("ally: out of memory");
		inline_classify();
		memo_classify(program);
		factory_analyze(program);
	}
	rex_intern_analyze(program);
	static_analyze(program);
	scalar_analyze(program);
}

static Node shape_bad;
static int shape_changed;
static int shape_depth;
static int prim_depth;

/* Whether two object literals have the same keys in the same order. */
static int shape_same (Node *a, Node *b) {
	if (!a || !b || a == &shape_bad || b == &shape_bad) return 0;
	if (!a->child.nodes || !b->child.nodes || a->child.nodes->length != b->child.nodes->length) return 0;
	for (size_t i = 0; i < a->child.nodes->length; i++) {
		Text *ka = lit_entry_name(a->child.nodes->items[i]), *kb = lit_entry_name(b->child.nodes->items[i]);
		if (!ka || !kb || !text_equal(ka, kb)) return 0;
	}
	return 1;
}

/* Merge two shapes, or the bad shape when they differ. */
static Node *shape_merge (Node *a, Node *b) {
	if (!a) return b;
	if (!b || a == &shape_bad || b == &shape_bad) return &shape_bad;
	return shape_same(a, b) ? a : &shape_bad;
}

/* The object literal whose shape a node always has, or NULL. */
static Node *shape_of (Node *n);

/* The shape every return of a function agrees on, or NULL. */
static Node *shape_return (Node *n) {
	if (!n) return NULL;
	if (n->token == token_literal && n->value == token_function) return NULL;
	if (n->token == token_statement && n->value == token_return && n->child_kind == CHILD_NODES && n->child.nodes && n->child.nodes->length)
		return shape_of(n->child.nodes->items[0]);
	Node *got = NULL;
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) {
			Node *one = shape_return(n->child.nodes->items[i]);
			if (one) got = shape_merge(got, one);
		}
	}
	return got;
}

/* The object literal whose shape a node always has, or NULL. */
static Node *shape_of (Node *n) {
	n = bind_unwrap(n);
	if (!n || shape_depth > 8) return NULL;
	shape_depth++;
	Node *got = NULL;
	if (n->token == token_subroutine && n->types == token_subroutine && lit_sealable(n)) got = n;
	else if (n->token == token_identifier) {
		int b = bind_of(n, 0);
		if (b >= 0 && bind_shape[b] && bind_shape[b] != &shape_bad) got = bind_shape[b];
	} else if (n->token == token_expression && n->value == token_operator && n->props == token_membership
			&& n->child_kind == CHILD_NODES && n->child.nodes) {
		Node *arr = bind_unwrap(n->child.nodes->items[0]);
		int b = arr && arr->token == token_identifier ? bind_of(arr, 0) : -1;
		if (b >= 0 && bind_elem[b] && bind_elem[b] != &shape_bad) got = bind_elem[b];
	} else if (n->token == token_expression && n->value == token_operator && n->props == token_expression
			&& n->child_kind == CHILD_NODES && n->child.nodes) {
		Node *fn = known_callee(n->child.nodes->items[0]);
		int f = fun_lookup(fn);
		if (f >= 0) got = shape_return(fn->child.nodes->items[1]);
	} else if (n->token == token_membership && n->child_kind == CHILD_NODES && n->child.nodes) {
		got = NULL;
		if (n->child.nodes->length) {
			int same = 1;
			for (size_t i = 0; i < n->child.nodes->length; i++) {
				Node *one = shape_of(n->child.nodes->items[i]);
				got = i ? shape_merge(got, one) : one;
				if (!one) same = 0;
			}
			if (!same) got = NULL;
		}
	}
	shape_depth--;
	return got && got != &shape_bad ? got : NULL;
}

/* Update each binding's shape from the values stored into it. */
static void shape_scan (Node *n) {
	if (!n) return;
	if (n->token == token_expression && n->value == token_operator && n->child_kind == CHILD_NODES && n->child.nodes
			&& n->child.nodes->length > 1 && (n->props == token_initialize || n->props == token_assignment)) {
		Node *lhs = bind_unwrap(n->child.nodes->items[0]);
		Node *rhs = n->child.nodes->items[1];
		if (lhs && lhs->token == token_identifier) {
			int b = bind_of(lhs, 0);
			if (b >= 0) {
				Node *got = shape_of(rhs);
				if (got) {
					Node *merged = shape_merge(bind_shape[b], got);
					if (merged != bind_shape[b]) {
						bind_shape[b] = merged;
						shape_changed = 1;
					}
				}
				/* a later read of a known shape still checks the key, so a store of null or another
				   shapeless value does not have to erase the shape this binding held */
				if (rhs && rhs->token == token_membership && rhs->child.nodes) {
					Node *elem = NULL;
					int ok = rhs->child.nodes->length > 0;
					for (size_t e = 0; e < rhs->child.nodes->length; e++) {
						Node *one = shape_of(rhs->child.nodes->items[e]);
						if (!one) ok = 0;
						elem = e ? shape_merge(elem, one) : one;
					}
					if (ok) {
						Node *merged = shape_merge(bind_elem[b], elem);
						if (merged != bind_elem[b]) {
							bind_elem[b] = merged;
							shape_changed = 1;
						}
					} else if (bind_elem[b] && bind_elem[b] != &shape_bad) {
						bind_elem[b] = &shape_bad;
						shape_changed = 1;
					}
				}
			}
		} else if (lhs && lhs->token == token_expression && lhs->props == token_membership && lhs->child_kind == CHILD_NODES && lhs->child.nodes) {
			Node *arr = bind_unwrap(lhs->child.nodes->items[0]);
			int b = arr && arr->token == token_identifier ? bind_of(arr, 0) : -1;
			if (b >= 0) {
				Node *got = shape_of(rhs);
				if (got) {
					Node *merged = shape_merge(bind_elem[b], got);
					if (merged != bind_elem[b]) {
						bind_elem[b] = merged;
						shape_changed = 1;
					}
				} else if (bind_elem[b] && bind_elem[b] != &shape_bad) {
					bind_elem[b] = &shape_bad;
					shape_changed = 1;
				}
			}
		}
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) shape_scan(n->child.nodes->items[i]);
	}
	if (n->superclass) shape_scan(n->superclass);
}

/* Record the object shape each binding and array element still holds. */
static void shape_analyze (Node *program) {
	if (bind_shape) memset(bind_shape, 0, (size_t)bind_n * sizeof(Node *));
	if (bind_elem) memset(bind_elem, 0, (size_t)bind_n * sizeof(Node *));
	shape_depth = 0;
	if (!bind_n || !(program->subtree_flags & HAS_OBJECT)) return;
	for (int pass = 0; pass < 4; pass++) {
		shape_changed = 0;
		shape_scan(program);
		if (!shape_changed) break;
	}
}

/* The field index of a key on an object of known shape, or -1. */
static int shape_index (Node *obj, Text *key) {
	Node *lit = shape_of(obj);
	if (!lit || !key || !lit->child.nodes) return -1;
	for (size_t i = 0; i < lit->child.nodes->length; i++) {
		Node *entry = lit->child.nodes->items[i];
		Text *name = lit_entry_name(entry);
		if (name && text_equal(name, key)) {
			Node *id = entry->child.nodes->items[0];
			return id && id->index >= 0 ? (int)id->index : (int)i;
		}
	}
	return -1;
}

/* Mark a binding as already stored, so later reads of a constant can fold. */
static void prim_mark (Node *id) {
	int b = bind_of(id, 0);
	if (b >= 0) prim_ready[b] = 1;
}

/* C text for a folded decimal word, or null when it does not fit. */
static Text *dec_emit (int64_t word) {
	Buf *saved = emit_sink;
	emit_sink = NULL;
	int64_t coef, exp;
	Text *out;
	if (!dec_fold_coef(dec_fold_norm(word), &coef, &exp)) out = text_ascii("null");
	else {
		Buf buf = buf_new();
		put(&buf, "any_to_dec(");
		put_i64(&buf, coef);
		put(&buf, ",");
		put_i64(&buf, exp);
		put(&buf, ")");
		out = finish(&buf);
	}
	emit_sink = saved;
	return out;
}

/* The decimal-folder code for an operator, or 0 when it is not one. */
static int64_t dec_fold_code (int64_t op) {
	if (op == token_addition) return 1;
	if (op == token_subtract) return 2;
	if (op == token_multiply) return 3;
	if (op == token_division) return 4;
	if (op == token_modulous) return 5;
	if (op == token_less_than) return 10;
	if (op == token_equal_less_than) return 11;
	if (op == token_greater_than) return 12;
	if (op == token_equal_greater_than) return 13;
	if (op == token_compare) return 14;
	if (op == token_uncompare) return 15;
	return 0;
}

/* a decimal constant: a literal, a binding that still holds one, or arithmetic of those */
static int const_dec (Node *n, int64_t *word) {
	n = bind_unwrap(n);
	if (!n || prim_depth > 12) return 0;
	if (n->token == token_identifier) {
		int b = bind_of(n, 0);
		if (!bind_fixed(b)) return 0;
		if (!prim_ready[b] && !(state_function_depth && prim_global_ok[b])) return 0;
		if (n->declared == token_float || n->declared == token_integer) return 0;
		prim_depth++;
		int ok = const_dec(bind_hold[b], word);
		prim_depth--;
		return ok;
	}
	if (n->token == token_literal || n->token == token_operator) {
		int64_t kind = n->token == token_operator ? n->props : n->value;
		if (kind == token_identifier || kind == token_variable) kind = n->props;
		if (kind == token_number && n->literal_exact == 1) {
			*word = dec_fold_word(n->literal_coef, n->props);
			return 1;
		}
	}
	if (n->token != token_expression || n->value != token_operator || n->child_kind != CHILD_NODES || !n->child.nodes) return 0;
	if (n->props == token_subtract && n->child.nodes->length == 1) {
		int64_t inner;
		if (!const_dec(n->child.nodes->items[0], &inner)) return 0;
		*word = dec_fold_bin(2, dec_fold_word(0, 0), inner);
		return 1;
	}
	if (n->child.nodes->length != 2) return 0;
	int64_t code = dec_fold_code(n->props), a, b;
	if (!code || code >= 10) return 0;
	if (!const_dec(n->child.nodes->items[0], &a) || !const_dec(n->child.nodes->items[1], &b)) return 0;
	*word = dec_fold_bin(code, a, b);
	return 1;
}

/* C text for a decimal constant, or NULL. */
static Text *const_dec_text (Node *n) {
	int64_t word;
	if (!const_dec(n, &word)) return NULL;
	return dec_emit(word);
}

/* true or false for a comparison of decimal constants, or NULL. */
static Text *const_cmp_text (Node *n) {
	if (!n || n->token != token_expression || n->value != token_operator || !n->child.nodes || n->child.nodes->length != 2) return NULL;
	int64_t code = dec_fold_code(n->props), a, b;
	if (code < 10) return NULL;
	if (!const_dec(n->child.nodes->items[0], &a) || !const_dec(n->child.nodes->items[1], &b)) return NULL;
	return text_ascii(dec_fold_cmp(code, a, b) ? "true" : "false");
}

/* Fold a constant expression to C text, or NULL when it is not constant. */
static Text *prim_fold_in (Node *n);
static Text *prim_fold (Node *n) {
	Buf *saved = emit_sink;
	emit_sink = NULL;
	Text *out = prim_fold_in(n);
	emit_sink = saved;
	return out;
}
static Text *prim_fold_in (Node *n) {
	n = bind_unwrap(n);
	if (!n || prim_depth > 12) return NULL;
	Text *folded_cmp = const_cmp_text(n);
	if (folded_cmp) return folded_cmp;
	Text *folded_dec = const_dec_text(n);
	if (folded_dec && n->token != token_literal && n->token != token_identifier) return folded_dec;
	if (n->token == token_identifier) {
		int b = bind_of(n, 0);
		if (!bind_fixed(b)) return NULL;
		if (!prim_ready[b] && !(state_function_depth && prim_global_ok[b])) return NULL;
		prim_depth++;
		Text *got = prim_fold_in(bind_hold[b]);
		prim_depth--;
		if (!got) return NULL;
		if (n->declared == token_float || n->declared == token_integer) {
			Buf buf = buf_new();
			put(&buf, n->declared == token_float ? "flt_to_any(any_to_f64(" : "int_to_any(any_to_int(");
			put_text(&buf, got);
			put(&buf, "))");
			return finish(&buf);
		}
		return got;
	}
	if (n->token == token_literal || n->token == token_operator) {
		int64_t kind = n->token == token_operator ? n->props : n->value;
		if (kind == token_identifier || kind == token_variable) kind = n->props;
		if (kind == token_number && n->literal_exact == 1) {
			Buf buf = buf_new();
			put(&buf, "any_to_dec(");
			put_i64(&buf, n->literal_coef);
			put(&buf, ",");
			put_i64(&buf, n->props);
			put(&buf, ")");
			return finish(&buf);
		}
		if (kind == token_true) return emit_done(text_ascii("true"));
		if (kind == token_false) return emit_done(text_ascii("false"));
		if (kind == token_null || (kind == token_number && n->literal_exact == 2)) return emit_done(text_ascii("null"));
		if (kind == token_string && n->child_kind == CHILD_STR) {
			Buf buf = buf_new();
			put(&buf, "str_to_any(_s");
			put_i64(&buf, string_slot(n->child.str));
			put(&buf, ")");
			return finish(&buf);
		}
	}
	if (n->token == token_expression && n->value == token_operator && n->child_kind == CHILD_NODES && n->child.nodes) {
		const char *op = NULL;
		switch (n->props) {
			case token_addition: op = "any_to_add"; break;
			case token_subtract: op = "any_to_sub"; break;
			case token_multiply: op = "any_to_mul"; break;
			case token_division: op = "any_to_div"; break;
		}
		if (n->props == token_subtract && n->child.nodes->length == 1) {
			Text *inner = prim_fold_in(n->child.nodes->items[0]);
			if (!inner) return NULL;
			Buf buf = buf_new();
			put(&buf, "any_to_sub(any_to_dec(0,0),");
			put_text(&buf, inner);
			put(&buf, ")");
			return finish(&buf);
		}
		if (op && n->child.nodes->length == 2) {
			Text *a = prim_fold_in(n->child.nodes->items[0]), *b = prim_fold_in(n->child.nodes->items[1]);
			if (!a || !b) return NULL;
			Buf buf = buf_new();
			put(&buf, op);
			put(&buf, "(");
			put_text(&buf, a);
			put(&buf, ",");
			put_text(&buf, b);
			put(&buf, ")");
			return finish(&buf);
		}
	}
	return NULL;
}

/* Whether an identifier is a local of the function currently being inlined. */
static int inline_local (Node *id) {
	return inline_fn && inline_local_id(id, inline_fn);
}

/* Whether an argument list has this length and no rest argument. */
static int args_plain (Node *args, size_t count) {
	if (!args || args->child_kind != CHILD_NODES || !args->child.nodes || args->child.nodes->length != count) return 0;
	for (size_t i = 0; i < count; i++) {
		Node *a = args->child.nodes->items[i];
		if (!a || a->props == token_iterable) return 0;
	}
	return 1;
}

/* Whether a call of this function with these arguments can be inlined. */
static int inline_call_ok (Node *fn, Node *args) {
	if (tail_here) return 0;
	if (!inline_fn_ok(fn) || !inline_params_ok(fn)) return 0;
	if (inline_depth >= 16 || inline_active_has(fn)) return 0;
	Node *params = fn->child.nodes->items[0];
	return args_plain(args, params->child.nodes->length);
}

/* Whether a self call can restart this function after its parameters are bound. */
static int tail_self_restart (Node *fn) {
	if (!fn || fn->superclass || fn->types == token_subroutine || frame_has(fn, token_try)) return 0;
	if (node_suspends(fn) || node_yields(fn) || frame_escapes_inside(fn)) return 0;
	if (!fn->child.nodes || !fn->child.nodes->items[0] || !fn->child.nodes->items[0]->child.nodes) return 0;
	NodeList *params = fn->child.nodes->items[0]->child.nodes;
		if (params->length > 64) return 0;
	for (size_t i = 0; i < params->length; i++) {
		Node *p = params->items[i];
		if (!p || p->token != token_identifier || p->props == token_iterable) return 0;
	}
	return 1;
}

/* Store rax into one parameter slot, converting an int or flt parameter the way the binding does. */
static void put_param_store (Buf *buf, Node *param, Node *fn, int64_t stack) {
	if (param->declared == token_integer && !flt_in_object(param, fn)) put(buf, "rax=any_to_int(rax);");
	else if (param->declared == token_float && !flt_in_object(param, fn)) put(buf, "rax=f64_to_bits(any_to_f64(rax));");
	{Buf *emit_inner=emit_sink;emit_sink=buf;compile_identifier_prologue(0, param, fn, stack, param->index);emit_sink=emit_inner;}
	put(buf, "*pax=rax;");
}

/* A tail call: restart this function, or replace the current call with the callee. NULL when the
   call is not a plain tail call and the ordinary call path should run. */
static Text *compile_tail_call (Node *callee, Node *args, Node *frame, int64_t stack, int64_t index) {
	if (!tail_here || !tail_fn || inline_label >= 0 || state_try_depth) return NULL;
	if (!args_plain(args, args && args->child_kind == CHILD_NODES && args->child.nodes ? args->child.nodes->length : 0)
			&& !(args && args->child_kind == CHILD_NODES && args->child.nodes && args->child.nodes->length == 0)) return NULL;
	size_t count = args && args->child_kind == CHILD_NODES && args->child.nodes ? args->child.nodes->length : 0;
	if (count > 64) return NULL;
	if (args && args->child_kind == CHILD_NODES && args->child.nodes) {
		for (size_t i = 0; i < count; i++) {
			Node *a = args->child.nodes->items[i];
			if (!a || a->props == token_iterable) return NULL;
		}
	}
	Node *stable = known_callee(callee);
	if (stable && (node_yields(stable) || node_suspends(stable) || stable->superclass)) return NULL;
	/* tail-call optimization is only for a recursive cycle, where the chain can grow without bound */
	if (!stable || !fun_tail_cycle(fun_lookup(tail_fn), fun_lookup(stable))) return NULL;
	int self = stable && stable == tail_fn && tail_self_ok && tail_label >= 0
		&& tail_fn->child.nodes && tail_fn->child.nodes->items[0] && tail_fn->child.nodes->items[0]->child.nodes
		&& tail_fn->child.nodes->items[0]->child.nodes->length == count;
	int saved = tail_here;
	tail_here = 0;
	int64_t slot = ++call_tmp;
	Buf buf = buf_new();
	put(&buf, "{");
	if (count) {
		put(&buf, "i64 _tt");
		put_i64(&buf, slot);
		put(&buf, "[");
		put_i64(&buf, (int64_t)count);
		put(&buf, "];");
	}
	for (size_t i = 0; i < count; i++) {
		/* each argument may declare rsi, so it gets its own block */
		put(&buf, "{");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(token_expression, args->child.nodes->items[i], frame, stack, index);emit_sink=emit_inner;}
		put(&buf, "_tt");
		put_i64(&buf, slot);
		put(&buf, "[");
		put_i64(&buf, (int64_t)i);
		put(&buf, "]=rax;}");
	}
	if (self) {
		NodeList *params = tail_fn->child.nodes->items[0]->child.nodes;
		for (size_t i = 0; i < count; i++) {
			put(&buf, "rax=_tt");
			put_i64(&buf, slot);
			put(&buf, "[");
			put_i64(&buf, (int64_t)i);
			put(&buf, "];");
			put_param_store(&buf, params->items[i], tail_fn, stack);
		}
		put(&buf, "goto _ts");
		put_i64(&buf, tail_label);
		put(&buf, ";}");
		tail_here = saved;
		tail_done = 1;
		return finish(&buf);
	}
	/* the callee object carries the environment the next frame reads */
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(token_expression, callee, frame, stack, index);emit_sink=emit_inner;}
	put(&buf, "i64 _tc");
	put_i64(&buf, slot);
	put(&buf, "=rax;p64 _tp");
	put_i64(&buf, slot);
	put(&buf, "=any_to_obj(_tc");
	put_i64(&buf, slot);
	put(&buf, ",1);");
	put(&buf, "{p64 _tb");
	put_i64(&buf, slot);
	put(&buf, "=ally_tail_buf();");
	for (size_t i = 0; i < count; i++) {
		put(&buf, "_tb");
		put_i64(&buf, slot);
		put(&buf, "[");
		put_i64(&buf, (int64_t)i);
		put(&buf, "]=_tt");
		put_i64(&buf, slot);
		put(&buf, "[");
		put_i64(&buf, (int64_t)i);
		put(&buf, "];");
	}
	int64_t name = stable ? fun_lookup(stable) : -1;
	int raw = 0;
	if (name >= 0 && stable && direct_ok(stable) && stable->child.nodes->items[0]->child.nodes
			&& stable->child.nodes->items[0]->child.nodes->length == count) {
		raw = 1;
		NodeList *params = stable->child.nodes->items[0]->child.nodes;
		for (size_t i = 0; i < count; i++) {
			Node *p = params->items[i];
			if (p->declared == token_integer) {
				put(&buf, "_tb");
				put_i64(&buf, slot);
				put(&buf, "[");
				put_i64(&buf, (int64_t)i);
				put(&buf, "]=any_to_int(_tb");
				put_i64(&buf, slot);
				put(&buf, "[");
				put_i64(&buf, (int64_t)i);
				put(&buf, "]);");
			} else if (p->declared == token_float) {
				put(&buf, "_tb");
				put_i64(&buf, slot);
				put(&buf, "[");
				put_i64(&buf, (int64_t)i);
				put(&buf, "]=f64_to_bits(any_to_f64(_tb");
				put_i64(&buf, slot);
				put(&buf, "[");
				put_i64(&buf, (int64_t)i);
				put(&buf, "]));");
			}
		}
	}
	/* a direct body has an extra raw flag, so its tail call returns through ally_enter */
	put(&buf, "\n#if defined(__clang__) && !defined(__TINYC__)\n");
	if (!tail_direct && name >= 0) {
		put(&buf, "ally_musttail return fun");
		put_i64(&buf, name);
		put(&buf, raw ? "_ri(" : "_i(");
		put_i64(&buf, (int64_t)count);
		put(&buf, ",_tb");
		put_i64(&buf, slot);
		put(&buf, ",_tp");
		put_i64(&buf, slot);
		put(&buf, ");");
	} else if (!tail_direct) {
		put(&buf, "ally_tail_via();ally_musttail return fun_to_get(_tp");
		put_i64(&buf, slot);
		put(&buf, ",x64)(");
		put_i64(&buf, (int64_t)count);
		put(&buf, ",_tb");
		put_i64(&buf, slot);
		put(&buf, ",_tp");
		put_i64(&buf, slot);
		put(&buf, ");");
	} else {
		put(&buf, "ally_tail_start(");
		put_i64(&buf, (int64_t)count);
		put(&buf, ",_tp");
		put_i64(&buf, slot);
		put(&buf, ",");
		if (name >= 0) {
			put(&buf, "fun");
			put_i64(&buf, name);
			put(&buf, raw ? "_ri);" : "_i);");
		} else {
			put(&buf, "fun_to_get(_tp");
			put_i64(&buf, slot);
			put(&buf, ",x64));ally_tail_via();");
		}
		put(&buf, "return 0;");
	}
	put(&buf, "\n#else\nally_tail_start(");
	put_i64(&buf, (int64_t)count);
	put(&buf, ",_tp");
	put_i64(&buf, slot);
	put(&buf, ",");
	if (name >= 0) {
		put(&buf, "fun");
		put_i64(&buf, name);
		put(&buf, raw ? "_ri);" : "_i);");
	} else {
		put(&buf, "fun_to_get(_tp");
		put_i64(&buf, slot);
		put(&buf, ",x64));ally_tail_via();");
	}
	put(&buf, "return 0;\n#endif\n}}");
	tail_here = saved;
	tail_done = 1;
	return finish(&buf);
}

/* Call a known function directly, using its raw entry when every typed argument converted. */
static Text *compile_stable_call (Node *callee, Node *args, Node *fn, Node *frame, int64_t stack, int64_t index) {
	Buf *emit_saved = emit_sink;
	emit_sink = NULL;
	int64_t name = fun_lookup(fn);
	Text *packed = NULL;
	int raw = 0;
	if (direct_ok(fn) && args && args->child_kind == CHILD_NODES && args->child.nodes
			&& fn->child.nodes->items[0]->child.nodes
			&& args->child.nodes->length == fn->child.nodes->items[0]->child.nodes->length) {
		Node *params = fn->child.nodes->items[0];
		int typed = 0;
		for (size_t i = 0; i < params->child.nodes->length; i++) {
			Node *p = params->child.nodes->items[i];
			direct_kind[i] = p->declared == token_float || p->declared == token_integer ? p->declared : 0;
			typed += direct_kind[i] != 0;
		}
		Node *outer_args = direct_args;
		int outer_hits = direct_hits;
		direct_args = args;
		direct_hits = 0;
		packed = compile_dispatch(token_expression, args, frame, stack, index);
		raw = direct_hits == typed;
		direct_args = outer_args;
		direct_hits = outer_hits;
	}
	Buf buf = buf_new();
	put(&buf, "{");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(token_expression, callee, frame, stack, index);emit_sink=emit_inner;}
	put(&buf, "i64 rbx=rax;p64 pbx=0;{");
	if (raw) put_text(&buf, packed);
	else {Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(token_expression, args, frame, stack, index);emit_sink=emit_inner;}
	put(&buf, "pbx=any_to_obj(rbx,1);rax=fun");
	put_i64(&buf, name);
	int body = !node_yields(fn) && !node_suspends(fn);
	put(&buf, raw ? (body ? "_ri(rdi,rsp,pbx);\n#if !defined(__clang__) || defined(__TINYC__)\nrax=ally_tail_finish(rax);\n#endif\n}}" : "_r(rdi,rsp,pbx);}}") : (body ? "_i(rdi,rsp,pbx);\n#if !defined(__clang__) || defined(__TINYC__)\nrax=ally_tail_finish(rax);\n#endif\n}}" : "(rdi,rsp,pbx);}}"));
	return emit_leave(emit_saved, finish(&buf));
}

/* Expand a pure function into the caller, with its locals in a temporary array. */
static Text *compile_inline_call (Node *fn, Node *args, Node *frame, int64_t stack, int64_t index) {
	Node *params = fn->child.nodes->items[0];
	Node *body = fn->child.nodes->items[1];
	int64_t slots = inline_slot_count(fn);
	int64_t label = call_tmp++;
	Buf buf = buf_new();
	put(&buf, "{i64 _il");
	put_i64(&buf, label);
	put(&buf, "[");
	put_i64(&buf, slots);
	put(&buf, "]={0};");
	for (size_t i = 0; i < params->child.nodes->length; i++) {
		Node *p = params->child.nodes->items[i];
		put(&buf, "{");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(token_expression, args->child.nodes->items[i], frame, stack, index);emit_sink=emit_inner;}
		if (p->declared == token_integer) put(&buf, "rax=any_to_int(rax);");
		else if (p->declared == token_float) put(&buf, "rax=f64_to_bits(any_to_f64(rax));");
		put(&buf, "_il");
		put_i64(&buf, label);
		put(&buf, "[");
		put_i64(&buf, p->index);
		put(&buf, "]=rax;}");
	}
	int arity = memo_arity(fn);
	int64_t fid = fun_lookup(fn);
	if (arity) {
		put(&buf, "if(memo_load(");
		put_i64(&buf, fid);
		put(&buf, ",_il");
		put_i64(&buf, label);
		put(&buf, "[");
		put_i64(&buf, params->child.nodes->items[0]->index);
		put(&buf, "],");
		if (arity == 2) {
			put(&buf, "_il");
			put_i64(&buf, label);
			put(&buf, "[");
			put_i64(&buf, params->child.nodes->items[1]->index);
			put(&buf, "]");
		} else put(&buf, "0");
		put(&buf, ",");
		put_i64(&buf, arity);
		put(&buf, ",&rax));else{");
	}
	Node *outer_fn = inline_fn;
	int64_t outer_slot = inline_slot, outer_label = inline_label;
	int64_t need = inline_stack_need(body, 0);
	inline_fn = fn;
	inline_slot = label;
	inline_label = label;
	inline_active[inline_depth++] = fn;
	if (need > 0) {
		put(&buf, "p64 _iv");
		put_i64(&buf, label);
		put(&buf, "=arv;i64 _ia");
		put_i64(&buf, label);
		put(&buf, "[");
		put_i64(&buf, need);
		put(&buf, "];arv=_ia");
		put_i64(&buf, label);
		put(&buf, ";");
	}
	put(&buf, "{");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(token_expression, body, fn, 0, index);emit_sink=emit_inner;}
	put(&buf, "}_ie");
	put_i64(&buf, label);
	put(&buf, ":;");
	if (need > 0) {
		put(&buf, "arv=_iv");
		put_i64(&buf, label);
		put(&buf, ";");
	}
	put(&buf, "}");
	inline_depth--;
	inline_fn = outer_fn;
	inline_slot = outer_slot;
	inline_label = outer_label;
	if (arity) {
		put(&buf, "memo_save(");
		put_i64(&buf, fid);
		put(&buf, ",_il");
		put_i64(&buf, label);
		put(&buf, "[");
		put_i64(&buf, params->child.nodes->items[0]->index);
		put(&buf, "],");
		if (arity == 2) {
			put(&buf, "_il");
			put_i64(&buf, label);
			put(&buf, "[");
			put_i64(&buf, params->child.nodes->items[1]->index);
			put(&buf, "]");
		} else put(&buf, "0");
		put(&buf, ",");
		put_i64(&buf, arity);
		put(&buf, ",rax);}");
	}
	return finish(&buf);
}

/* Record binding indexes written anywhere under n. */
static void memo_writes (Node *n, int *wrote, int cap) {
	if (!n) return;
	if (n->token == token_expression && n->value == token_operator && n->child_kind == CHILD_NODES && n->child.nodes
			&& assign_op(n->props)) {
		Node *lhs = bind_unwrap(n->child.nodes->items[0]);
		if (lhs && lhs->token == token_identifier) {
			int b = bind_of(lhs, 0);
			if (b >= 0 && b < cap) wrote[b] = 1;
		}
	}
	if ((n->token == token_statement || n->token == token_expression)
			&& (n->value == token_for || n->props == token_for_in || n->props == token_for_of
				|| n->value == token_for_in || n->value == token_for_of)
			&& n->child_kind == CHILD_NODES && n->child.nodes && n->child.nodes->length) {
		Node *lhs = bind_unwrap(n->child.nodes->items[0]);
		if (lhs && lhs->token == token_identifier) {
			int b = bind_of(lhs, 0);
			if (b >= 0 && b < cap) wrote[b] = 1;
		}
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) memo_writes(n->child.nodes->items[i], wrote, cap);
	}
}

/* Whether every identifier in n is outside the names a surrounding loop writes, and n makes no call. */
static int memo_invariant (Node *n, int *wrote, int cap) {
	if (!n) return 1;
	if (n->token == token_expression && n->value == token_operator && n->props == token_expression) return 0;
	if (n->token == token_identifier) {
		int b = bind_of(n, 0);
		if (b < 0 || b >= cap || wrote[b]) return 0;
		return 1;
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) if (!memo_invariant(n->child.nodes->items[i], wrote, cap)) return 0;
	}
	return 1;
}

/* Mark a callee memo-worthy when a loop calls it with arguments the loop does not change. */
static void memo_loop_calls (Node *n, int in_loop, int *wrote, int cap) {
	if (!n) return;
	int loop = n->token == token_statement && (n->value == token_while || n->value == token_for
			|| n->value == token_for_in || n->value == token_for_of || n->props == token_for_in || n->props == token_for_of);
	if (n->token == token_expression && n->value == token_operator && n->props == token_expression
			&& n->child_kind == CHILD_NODES && n->child.nodes && n->child.nodes->length > 1 && in_loop) {
		Node *fn = known_callee(n->child.nodes->items[0]);
		int64_t name = fun_lookup(fn);
		Node *args = n->child.nodes->items[1];
		if (name >= 0 && name < fun_n && memo_invariant(args, wrote, cap)) memo_need_fn[name] |= 2;
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) memo_loop_calls(n->child.nodes->items[i], in_loop || loop, wrote, cap);
	}
}

/* Whether the body contains a call or a loop, so repeating it can cost more than a table lookup. */
static int memo_costly (Node *n) {
	if (!n) return 0;
	if (n->token == token_expression && n->value == token_operator && n->props == token_expression) return 1;
	if (n->token == token_statement && (n->value == token_while || n->value == token_for
			|| n->value == token_for_in || n->value == token_for_of || n->props == token_for_in || n->props == token_for_of)) return 1;
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) if (memo_costly(n->child.nodes->items[i])) return 1;
	}
	return 0;
}

/* Cycle calls that both run in one invocation. Branches take the larger side; sequences add. */
static int memo_cycle_calls (Node *n, int self, unsigned char *cycle) {
	if (!n) return 0;
	if (n->token == token_expression && n->value == token_operator && n->props == token_expression
			&& n->child_kind == CHILD_NODES && n->child.nodes) {
		Node *fn = known_callee(n->child.nodes->items[0]);
		int64_t name = fun_lookup(fn);
		int here = name >= 0 && name < fun_n && cycle[name] ? 1 : 0;
		int args = 0;
		if (n->child.nodes->length > 1) args = memo_cycle_calls(n->child.nodes->items[1], self, cycle);
		return here + args;
	}
	if (n->token == token_statement && (n->value == token_if || n->value == token_else)
			&& n->child_kind == CHILD_NODES && n->child.nodes) {
		int best = 0;
		for (size_t i = 0; i < n->child.nodes->length; i++) {
			int part = memo_cycle_calls(n->child.nodes->items[i], self, cycle);
			if (part > best) best = part;
		}
		return best;
	}
	int sum = 0;
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) sum += memo_cycle_calls(n->child.nodes->items[i], self, cycle);
	}
	return sum;
}

static int **memo_succ, *memo_succ_n, *memo_succ_cap, memo_succ_side;
static unsigned char *memo_reach;

static void memo_succ_add (int from, int to) {
	for (int i = 0; i < memo_succ_n[from]; i++) if (memo_succ[from][i] == to) return;
	if (memo_succ_n[from] == memo_succ_cap[from]) {
		int next = memo_succ_cap[from] ? memo_succ_cap[from] * 2 : 4;
		int *grown = realloc(memo_succ[from], (size_t)next * sizeof(int));
		if (!grown) ally_fatal("ally: out of memory");
		memo_succ[from] = grown;
		memo_succ_cap[from] = next;
	}
	memo_succ[from][memo_succ_n[from]++] = to;
}

static void memo_walk_edges (Node *n, int from) {
	if (!n) return;
	if (n->token == token_literal && n->value == token_function) return;
	if (n->token == token_expression && n->value == token_operator && n->props == token_expression
			&& n->child_kind == CHILD_NODES && n->child.nodes) {
		int64_t to = fun_lookup(known_callee(n->child.nodes->items[0]));
		if (to >= 0 && to < fun_n) memo_succ_add(from, (int)to);
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) memo_walk_edges(n->child.nodes->items[i], from);
	}
}

static void memo_dfs (int at) {
	for (int i = 0; i < memo_succ_n[at]; i++) {
		int to = memo_succ[at][i];
		if (memo_reach[to]) continue;
		memo_reach[to] = 1;
		memo_dfs(to);
	}
}

/* A loop call counts only when the same arguments can repeat. Recompute writes for each loop. */
static void memo_scan_loops (Node *n, int cap) {
	if (!n) return;
	int loop = n->token == token_statement && (n->value == token_while || n->value == token_for
			|| n->value == token_for_in || n->value == token_for_of || n->props == token_for_in || n->props == token_for_of);
	if (loop) {
		int *wrote = calloc((size_t)cap, sizeof(int));
		if (!wrote) return;
		memo_writes(n, wrote, cap);
		memo_loop_calls(n, 1, wrote, cap);
		free(wrote);
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		for (size_t i = 0; i < n->child.nodes->length; i++) memo_scan_loops(n->child.nodes->items[i], cap);
	}
}

/* Memo only a pure decimal function whose results are reused and whose body is not a trivial expression.
   Reuse is overlapping recursion, or a loop call whose arguments the loop leaves unchanged. */
static void memo_classify (Node *program) {
	int side = fun_n > 0 ? fun_n : 1;
	fun_side = side;
	memo_need_fn = realloc(memo_need_fn, (size_t)side * sizeof(int));
	inline_ok_fn = realloc(inline_ok_fn, (size_t)side * sizeof(int));
	inline_pure_fn = realloc(inline_pure_fn, (size_t)side * sizeof(int));
	memo_pure_fn = realloc(memo_pure_fn, (size_t)side * sizeof(int));
	free(memo_reach);
	if (memo_succ_side < side) {
		for (int i = 0; i < memo_succ_side; i++) free(memo_succ[i]);
		free(memo_succ);
		free(memo_succ_n);
		free(memo_succ_cap);
		memo_succ = calloc((size_t)side, sizeof(int *));
		memo_succ_n = calloc((size_t)side, sizeof(int));
		memo_succ_cap = calloc((size_t)side, sizeof(int));
		if (!memo_succ || !memo_succ_n || !memo_succ_cap) ally_fatal("ally: out of memory");
		memo_succ_side = side;
	} else {
		for (int i = 0; i < memo_succ_side; i++) memo_succ_n[i] = 0;
	}
	memo_reach = calloc((size_t)side, 1);
	unsigned char *cycle = calloc((size_t)side, 1);
	unsigned char *overlap = calloc((size_t)side, 1);
	if (!memo_need_fn || !inline_ok_fn || !inline_pure_fn || !memo_pure_fn || !memo_reach || !cycle || !overlap)
		ally_fatal("ally: out of memory");
	for (int i = 0; i < fun_n; i++) memo_need_fn[i] = 0;
	for (int i = 0; i < fun_n; i++) {
		Node *fn = fun_nodes[i];
		if (!fn || !fn->child.nodes || fn->child.nodes->length < 2) continue;
		memo_walk_edges(fn->child.nodes->items[1], i);
	}
	for (int i = 0; i < fun_n; i++) {
		memset(memo_reach, 0, (size_t)fun_n);
		memo_dfs(i);
		if (memo_reach[i]) cycle[i] = 1;
	}
	for (int i = 0; i < fun_n; i++) {
		if (!cycle[i] || !fun_nodes[i] || !fun_nodes[i]->child.nodes || fun_nodes[i]->child.nodes->length < 2) continue;
		if (memo_cycle_calls(fun_nodes[i]->child.nodes->items[1], i, cycle) >= 2) overlap[i] = 1;
	}
	for (int i = 0; i < fun_n; i++) {
		if (!cycle[i]) continue;
		/* one overlapping member means the cycle can recompute the same arguments */
		int hot = 0;
		memset(memo_reach, 0, (size_t)fun_n);
		memo_dfs(i);
		memo_reach[i] = 1;
		for (int j = 0; j < fun_n; j++) if (memo_reach[j] && overlap[j]) hot = 1;
		if (hot) memo_need_fn[i] |= 1;
	}
	if (fun_n) memo_scan_loops(program, bind_n);
	free(cycle);
	free(overlap);
	for (int i = 0; i < fun_n; i++) {
		Node *fn = fun_nodes[i];
		Node *body = fn && fn->child.nodes && fn->child.nodes->length > 1 ? fn->child.nodes->items[1] : NULL;
		if (!memo_need_fn[i] || !memo_costly(body)) memo_need_fn[i] = 0;
		else memo_need_fn[i] = 1;
	}
}

/* The memo arity of a pure function: 1 or 2, or 0 when it is not memoized.
   Memo keys are whole-number decimals. An int or flt parameter is a raw machine
   number, so those calls stay uncached and recurse in full. A function is memoized
   only when reuse is proven and the body contains a call or a loop. */
static int memo_arity (Node *fn) {
	int64_t name = fun_lookup(fn);
	if (name < 0 || name >= fun_n || !memo_pure_fn[name] || !memo_need_fn[name]) return 0;
	if (!fn->child.nodes || !fn->child.nodes->items[0] || !fn->child.nodes->items[0]->child.nodes) return 0;
	NodeList *params = fn->child.nodes->items[0]->child.nodes;
	size_t n = params->length;
	if (n != 1 && n != 2) return 0;
	for (size_t i = 0; i < n; i++) {
		Node *p = params->items[i];
		if (p && (p->declared == token_integer || p->declared == token_float)) return 0;
	}
	return (int)n;
}

/* Whether a function can take a raw entry: plain parameters, some of them flt or int. */
static int direct_ok (Node *fn) {
	if (!fn || fn->superclass || fn->types == token_subroutine || frame_has(fn, token_try) || node_suspends(fn) || node_yields(fn)) return 0;
	if (fn->child_kind != CHILD_NODES || !fn->child.nodes || fn->child.nodes->length != 2) return 0;
	Node *params = fn->child.nodes->items[0];
	if (!params || params->token != token_expression || params->props != token_parameters) return 0;
	if (params->child_kind != CHILD_NODES || !params->child.nodes || params->child.nodes->length > 8) return 0;
	int typed = 0;
	for (size_t i = 0; i < params->child.nodes->length; i++) {
		Node *p = params->child.nodes->items[i];
		if (!p || p->token != token_identifier || p->props == token_iterable) return 0;
		if (p->declared != token_float && p->declared != token_integer) continue;
		if (flt_in_object(p, params)) return 0;
		typed = 1;
	}
	return typed;
}

/* the function a call of callee with args goes to directly, or -1 */
static int direct_call (Node *callee, Node *args, Node *frame) {
	(void)frame;
	if (!callee || callee->token != token_identifier || !callee->global) return -1;
	Node *known = known_callee(callee);
	int d = direct_count - 1;
	if (known) {
		while (d >= 0 && direct_node[d] != known) d--;
	} else {
		while (d >= 0 && direct_slot[d] != callee->value) d--;
	}
	if (d < 0) return -1;
	size_t count = direct_node[d]->child.nodes->items[0]->child.nodes->length;
	size_t given = args && args->child_kind == CHILD_NODES && args->child.nodes ? args->child.nodes->length : 0;
	if (given != count) return -1;
	for (size_t i = 0; i < given; i++) {
		Node *a = args->child.nodes->items[i];
		if (!a || a->props == token_iterable || !hoist_pure(a)) return -1;
	}
	return d;
}

/* an argument for a raw parameter of kind, converted as the parameter converts the value */
static Text *direct_arg (int64_t value, Node *arg, int64_t kind, Node *frame, int64_t stack, int64_t index) {
	Buf buf = buf_new();
	if (kind == token_float && arg->token == token_literal && arg->value == token_number && arg->literal_exact == 1
			&& arg->props >= -17 && arg->props <= 17) {
		/* dec_to_f64 of the literal, done here */
		static const int64_t pow10[18] = {1, 10, 100, 1000, 10000, 100000, 1000000, 10000000, 100000000,
			1000000000, 10000000000, 100000000000, 1000000000000, 10000000000000, 100000000000000,
			1000000000000000, 10000000000000000, 100000000000000000};
		int64_t c = arg->literal_coef, e = arg->props;
		double x = c == 0 ? 0.0 : e == 0 ? (double)c : e > 0 ? (double)c * (double)pow10[e] : (double)c / (double)pow10[-e];
		char num[64];
		snprintf(num, sizeof(num), "f64_to_bits(%a)", x);
		put(&buf, num);
		return finish(&buf);
	}
	if (kind == token_float && is_flt_expr(arg)) {
		put(&buf, "f64_to_bits(");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_flt_expr(arg, frame, stack, index);emit_sink=emit_inner;}
		put(&buf, ")");
		return finish(&buf);
	}
	if (kind == token_float && is_int_expr(arg)) {
		put(&buf, "f64_to_bits(int_to_f64(");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_int_expr(arg, frame, stack, index);emit_sink=emit_inner;}
		put(&buf, "))");
		return finish(&buf);
	}
	if (kind == token_integer && is_int_expr(arg)) {
		put(&buf, "any_to_int(int_to_any(");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_int_expr(arg, frame, stack, index);emit_sink=emit_inner;}
		put(&buf, "))");
		return finish(&buf);
	}
	put(&buf, "({");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, arg, frame, stack, index);emit_sink=emit_inner;}
	put(&buf, kind == token_float ? "f64_to_bits(any_to_f64(rax));})" : "any_to_int(rax);})");
	return finish(&buf);
}

/* Compile an operator expression, taking a typed path when it fits. */
/* A property, index, or call that continues an optional chain. Parentheses end the chain. */
static int optional_chain_from (Node *n) {
	while (n && n->token == token_expression && n->value == token_operator) {
		if (n->props == token_properties_optional || n->props == token_membership_optional || n->props == token_call_optional) return 1;
		if (n->props == token_properties || n->props == token_membership || n->props == token_expression) {
			n = n->child_kind == CHILD_NODES && n->child.nodes && n->child.nodes->length ? n->child.nodes->items[0] : NULL;
			continue;
		}
		return 0;
	}
	return 0;
}

static Text *compile_operator (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	Buf *emit_saved = emit_sink;
	emit_sink = NULL;
	if (value == token_yield && (!child || !child->length)) {
		Buf buf = buf_new();
		put(&buf, "rax=null;");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_operator_epilogue(value, NULL, frame, stack, index);emit_sink=emit_inner;}
		return emit_leave(emit_saved, finish(&buf));
	}
	Node *callee = nodes_get(child, 0);
	if (value == token_expression && callee && callee->token == token_method) {
		return emit_leave(emit_saved, compile_method(callee, nodes_get(child, 1), frame, stack, index));
	}
	Node *lhs = nodes_get(child, 0), *rhs = nodes_get(child, 1);
	int used = child != discarded_op;
	int chain_op = value == token_properties || value == token_properties_optional || value == token_membership
		|| value == token_membership_optional || value == token_expression || value == token_call_optional;
	int chain_skip = chain_op && (value == token_properties_optional || value == token_membership_optional
		|| value == token_call_optional || optional_chain_from(lhs));
	if (chain_skip && !optional_lhs_node) {
		int64_t id = ++call_tmp;
		int64_t inner = value == token_membership_optional ? token_membership
			: value == token_call_optional ? token_expression : value;
		Buf buf = buf_new();
		put(&buf, "{");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, lhs, frame, stack, index);emit_sink=emit_inner;}
		put(&buf, "i64 _oc");
		put_i64(&buf, id);
		put(&buf, "=rax;if(_oc");
		put_i64(&buf, id);
		put(&buf, "!=null){");
		if (value == token_call_optional) {
			put(&buf, "i64 rbx=_oc");
			put_i64(&buf, id);
			put(&buf, ";");
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, rhs, frame, stack, index);emit_sink=emit_inner;}
			put(&buf, "if(any_is_fun(rbx)){p64 pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}else rax=rbx;");
		} else {
			Node *saved_node = optional_lhs_node;
			int64_t saved_id = optional_lhs_id;
			optional_lhs_node = lhs;
			optional_lhs_id = id;
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_operator(inner, child, frame, stack, index);emit_sink=emit_inner;}
			optional_lhs_node = saved_node;
			optional_lhs_id = saved_id;
		}
		put(&buf, "}}");
		return emit_leave(emit_saved, finish(&buf));
	}
	if (value == token_membership_optional) value = token_membership;
	if (value == token_call_optional) value = token_expression;
	if (value == token_assignment_logical_and || value == token_assignment_logical_or || value == token_assignment_logical_null) {
		Buf buf = buf_new();
		put(&buf, "{");
		int saved_target = identifier_target;
		identifier_target = 1;
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, lhs, frame, stack, index);emit_sink=emit_inner;}
		identifier_target = saved_target;
		put(&buf, "i64 rbx=rax;p64 pbx=pax;");
		if (value == token_assignment_logical_and) put(&buf, "if(any_to_bit(rbx,i64)){");
		else if (value == token_assignment_logical_or) put(&buf, "if(!any_to_bit(rbx,i64)){");
		else put(&buf, "if(rbx==null){");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(0, rhs, frame, stack, index);emit_sink=emit_inner;}
		put(&buf, "*pbx=rax;}else rax=rbx;}");
		return emit_leave(emit_saved, finish(&buf));
	}
	if (value == token_initialize && frame && frame->types == token_subroutine
			&& lhs && (lhs->token == token_membership || lhs->value == token_membership
				|| (lhs->token == token_literal && lhs->value == token_string))) {
		NodeList *keys = lhs->child_kind == CHILD_NODES ? lhs->child.nodes : NULL;
		Node *key = (lhs->token == token_literal && lhs->value == token_string) ? lhs
			: keys && keys->length ? keys->items[0] : lhs;
		int64_t t = flt_tmp++;
		Buf buf = buf_new();
		put(&buf, "{");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(0, key, frame, stack, index);emit_sink=emit_inner;}
		put(&buf, "i64 _ck");
		put_i64(&buf, t);
		put(&buf, "=rax;");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(0, rhs, frame, stack, index);emit_sink=emit_inner;}
		put(&buf, "i64 _cv");
		put_i64(&buf, t);
		put(&buf, "=rax;i64 rbx=sub_to_any(rbp);p64 pbx=any_to_obj(rbx,1);rax=_ck");
		put_i64(&buf, t);
		put(&buf, ";static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,1);pax=slt;rax=_cv");
		put_i64(&buf, t);
		put(&buf, ";*pax=rax;}");
		return emit_leave(emit_saved, finish(&buf));
	}
	if ((value == token_properties || value == token_properties_optional) && scar_site(lhs) >= 0 && scar_key_node(rhs)) {
		if (scar_call_fill(lhs)) {
			Buf buf = buf_new();
			int s = scar_site(lhs), f = scar_field(scar_site(lhs), rhs);
			put(&buf, "{");
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(token_expression, lhs, frame, stack, index);emit_sink=emit_inner;}
			put(&buf, "rax=");
			put_text(&buf, scar_slot(s, f));
			put(&buf, ";}");
			return emit_leave(emit_saved, finish(&buf));
		}
		return emit_leave(emit_saved, scar_read(lhs, rhs, frame, stack, index));
	}
	if ((value == token_assignment_properties || value == token_assignment_properties_optional)
			&& scar_site(lhs) >= 0 && scar_key_node(rhs)) {
		if (scar_call_fill(lhs)) {
			Buf buf = buf_new();
			put(&buf, "{");
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(token_expression, lhs, frame, stack, index);emit_sink=emit_inner;}
			put_text(&buf, scar_place(lhs, rhs, frame, stack, index));
			put(&buf, "}");
			return emit_leave(emit_saved, finish(&buf));
		}
		Text *place = scar_place(lhs, rhs, frame, stack, index);
		if (place) return emit_leave(emit_saved, place);
	}
	if ((value == token_initialize || value == token_assignment) && (scar_fill_here(bind_unwrap(rhs)) || scar_call_fill(rhs))) {
		if (scar_call_fill(rhs)) {
			Buf buf = buf_new();
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(token_expression, rhs, frame, stack, index);emit_sink=emit_inner;}
			return emit_leave(emit_saved, finish(&buf));
		}
		Buf buf = buf_new();
		put_text(&buf, scar_fill(bind_unwrap(rhs), frame, stack, index));
		return emit_leave(emit_saved, finish(&buf));
	}
	if (assign_op(value) && lhs && lhs->token == token_expression && lhs->value == token_operator
			&& (lhs->props == token_assignment_properties || lhs->props == token_assignment_properties_optional)
			&& lhs->child_kind == CHILD_NODES && lhs->child.nodes && lhs->child.nodes->length == 2) {
		Node *obj = lhs->child.nodes->items[0], *key = lhs->child.nodes->items[1];
		int s = scar_site(obj), f = scar_field(s, key);
		if (s >= 0 && f >= 0) {
			Buf buf = buf_new();
			put(&buf, "{");
			put_text(&buf, scar_place(obj, key, frame, stack, index));
			put(&buf, "i64 rbx=*pax;p64 pbx=pax;");
			if (value == token_increment || value == token_decrement) {
				put(&buf, "rax=*pbx=");
				put(&buf, value == token_increment ? "any_to_add(rbx,any_to_dec(1,0));}" : "any_to_sub(rbx,any_to_dec(1,0));}");
				return emit_leave(emit_saved, finish(&buf));
			}
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(0, rhs, frame, stack, index);emit_sink=emit_inner;}
			if (value == token_assignment || value == token_initialize || value == token_assignment_optional) {
				put(&buf, "*pbx=rax;}");
			} else {
				const char *op = NULL;
				switch (value) {
					case token_assignment_addition: op = "any_to_add"; break;
					case token_assignment_subtract: op = "any_to_sub"; break;
					case token_assignment_multiply: op = "any_to_mul"; break;
					case token_assignment_division: op = "any_to_div"; break;
					case token_assignment_modulous: op = "any_to_mod"; break;
					case token_assignment_bitwise_and: op = "any_to_and"; break;
					case token_assignment_bitwise_or: op = "any_to_nor"; break;
					case token_assignment_bitwise_xor: op = "any_to_xor"; break;
					case token_assignment_shift_arithmetic_left: op = "any_to_sal"; break;
					case token_assignment_shift_arithmetic_right: op = "any_to_sar"; break;
					case token_assignment_shift_logical_left: op = "any_to_sll"; break;
					case token_assignment_shift_logical_right: op = "any_to_slr"; break;
				}
				if (!op) {
					/* exponent and any other compound form stay on the object path */
				} else {
					put(&buf, "rax=*pbx=");
					put(&buf, op);
					put(&buf, "(rbx,rax);}");
					return emit_leave(emit_saved, finish(&buf));
				}
			}
			if (value == token_assignment || value == token_initialize || value == token_assignment_optional)
				return emit_leave(emit_saved, finish(&buf));
		}
	}
	if (value == token_properties && lhs && rhs && rhs->token == token_identifier && rhs->child_kind == CHILD_STR) {
		int at = shape_index(lhs, rhs->child.str);
		if (at >= 0) {
			Buf buf = buf_new();
			put(&buf, "{");
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(0, lhs, frame, stack, index);emit_sink=emit_inner;}
			put(&buf, "i64 _so=rax;p64 _sm=0;i64 _sk=0;if(any_is_sub(_so)){p64 _sb=any_to_val(_so,p64);_sm=mem_to_get(_sb,p64);if(_sm&&");
			put_i64(&buf, at);
			put(&buf, "<len_to_get(_sb,i64))_sk=_sm[(_sm[-2]&GC_SIZE_MASK)/16+");
			put_i64(&buf, at);
			put(&buf, "];}if(_sm&&key_raw(_sk)==str_to_any(_s");
			put_i64(&buf, string_slot(rhs->child.str));
			put(&buf, "))rax=key_is_flt(_sk)?flt_to_any(bits_to_f64(_sm[");
			put_i64(&buf, at);
			put(&buf, "])):_sm[");
			put_i64(&buf, at);
			put(&buf, "];else{i64 rbx=_so;p64 pbx=any_to_obj(rbx,1);");
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_key(rhs->child.str);emit_sink=emit_inner;}
			put(&buf, "static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);}}");
			return emit_leave(emit_saved, finish(&buf));
		}
	}
	/* before the known-shape store, which writes a boxed value and would hide this path */
	if (fast_on && fast_field(lhs) && fast_field_rhs(value, rhs)) {
		const char *aop = NULL;
		switch (value) {
			case token_assignment: aop = ""; break;
			case token_assignment_addition: aop = "+"; break;
			case token_assignment_subtract: aop = "-"; break;
			case token_assignment_multiply: aop = "*"; break;
			case token_assignment_division: aop = "/"; break;
		}
		if (aop) {
			Text *place = fast_field_place(lhs, frame, stack, index);
			Buf buf = buf_new();
			put(&buf, "{f64 _fv=");
			if (*aop) {
				put(&buf, "bits_to_f64(");
				put_text(&buf, place);
				put(&buf, ")");
				put(&buf, aop);
				put(&buf, "(");
			}
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_flt_expr(rhs, frame, stack, index);emit_sink=emit_inner;}
			if (*aop) put(&buf, ")");
			put(&buf, ";");
			put_text(&buf, place);
			put(&buf, "=f64_to_bits(_fv);}");
			return emit_leave(emit_saved, finish(&buf));
		}
	}
	if (value == token_assignment && lhs && rhs && lhs->token == token_expression
			&& lhs->value == token_operator && lhs->props == token_assignment_properties
			&& lhs->child_kind == CHILD_NODES
			&& lhs->child.nodes && lhs->child.nodes->length == 2) {
		Node *obj = lhs->child.nodes->items[0], *key = lhs->child.nodes->items[1];
		int at = key && key->token == token_identifier && key->child_kind == CHILD_STR ? shape_index(obj, key->child.str) : -1;
		if (at >= 0) {
			int64_t t = flt_tmp++;
			Buf buf = buf_new();
			put(&buf, "{");
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(0, obj, frame, stack, index);emit_sink=emit_inner;}
			put(&buf, "i64 _wo");
			put_i64(&buf, t);
			put(&buf, "=rax;");
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(0, rhs, frame, stack, index);emit_sink=emit_inner;}
			put(&buf, "i64 _wv");
			put_i64(&buf, t);
			put(&buf, "=rax;p64 _sm=0;if(any_is_sub(_wo");
			put_i64(&buf, t);
			put(&buf, ")){p64 _sb=any_to_val(_wo");
			put_i64(&buf, t);
			put(&buf, ",p64);_sm=mem_to_get(_sb,p64);if(_sm&&");
			put_i64(&buf, at);
			put(&buf, "<len_to_get(_sb,i64)&&_sm[(_sm[-2]&GC_SIZE_MASK)/16+");
			put_i64(&buf, at);
			put(&buf, "]==str_to_any(_s");
			put_i64(&buf, string_slot(key->child.str));
			put(&buf, "))_sm[");
			put_i64(&buf, at);
			put(&buf, "]=_wv");
			put_i64(&buf, t);
			put(&buf, ";else _sm=0;}if(!_sm){i64 rbx=_wo");
			put_i64(&buf, t);
			put(&buf, ";p64 pbx=any_to_obj(rbx,1);");
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_key(key->child.str);emit_sink=emit_inner;}
			put(&buf, "static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,1);pax=slt;rax=_wv");
			put_i64(&buf, t);
			put(&buf, ";*pax=rax;}rax=_wv");
			put_i64(&buf, t);
			put(&buf, ";}");
			return emit_leave(emit_saved, finish(&buf));
		}
	}
	if (lit_seal && value == token_initialize && frame == lit_seal && lit_raw_entry(child)) {
		Buf buf = buf_new();
		put(&buf, "{f64 _fv=");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_flt_expr(rhs, frame, stack, index);emit_sink=emit_inner;}
		put(&buf, ";");
		int saved_target = identifier_target;
		identifier_target = 1;
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, lhs, frame, stack, index);emit_sink=emit_inner;}
		identifier_target = saved_target;
		put(&buf, "*pax=f64_to_bits(_fv);pax[");
		put_i64(&buf, lit_cap);
		put(&buf, "]=key_to_flt(rax);}");
		return emit_leave(emit_saved, finish(&buf));
	}
	Node *element = flt_element_index(lhs);
	if (element && is_flt_expr(rhs)) {
		const char *aop = NULL;
		switch (value) {
			case token_assignment: aop = ""; break;
			case token_assignment_addition: aop = "+"; break;
			case token_assignment_subtract: aop = "-"; break;
			case token_assignment_multiply: aop = "*"; break;
			case token_assignment_division: aop = "/"; break;
		}
		if (aop) {
			/* stored raw when the array holds raw f64s */
			Buf buf = buf_new();
			put(&buf, "{");
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(0, nodes_get(lhs->child.nodes, 0), frame, stack, index);emit_sink=emit_inner;}
			put(&buf, "i64 _ao=rax;");
			int raw = flt_raw_index(element);
			if (raw) {
				put(&buf, "i64 _ai=");
				{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_int_expr(element, frame, stack, index);emit_sink=emit_inner;}
				put(&buf, ";");
			} else {
				{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(0, element, frame, stack, index);emit_sink=emit_inner;}
				put(&buf, "i64 _ai=rax;");
			}
			if (*aop) put(&buf, raw ? "f64 _fo=idx_get_f64_i(_ai,_ao);" : "f64 _fo=idx_get_f64(_ai,_ao);");
			put(&buf, "f64 _fv=");
			if (*aop) {
				put(&buf, "_fo");
				put(&buf, aop);
				put(&buf, "(");
			}
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_flt_expr(rhs, frame, stack, index);emit_sink=emit_inner;}
			if (*aop) put(&buf, ")");
			put(&buf, raw ? ";idx_set_f64_i(_ai,_ao,_fv);" : ";idx_set_f64(_ai,_ao,_fv);");
			if (used) put(&buf, "rax=flt_to_any(_fv);");
			put(&buf, "}");
			return emit_leave(emit_saved, finish(&buf));
		}
	}
	Node *field = flt_field_key(lhs);
	if (field && is_flt_expr(rhs)) {
		const char *aop = NULL;
		switch (value) {
			case token_assignment: aop = ""; break;
			case token_assignment_addition: aop = "+"; break;
			case token_assignment_subtract: aop = "-"; break;
			case token_assignment_multiply: aop = "*"; break;
			case token_assignment_division: aop = "/"; break;
		}
		if (aop) {
			/* stored raw in the field when the object allows it, so nothing is allocated */
			int64_t k = flt_tmp++;
			Buf buf = buf_new();
			put(&buf, "{");
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(0, nodes_get(lhs->child.nodes, 0), frame, stack, index);emit_sink=emit_inner;}
			put(&buf, "i64 _ko=rax;");
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_key(field->child.str);emit_sink=emit_inner;}
			put(&buf, "i64 _kk=rax;static fsite _kp");
			put_i64(&buf, k);
			put(&buf, "={-1};");
			if (*aop) {
				put(&buf, "f64 _fo=key_get_f64(_kk,_ko,&_kp");
				put_i64(&buf, k);
				put(&buf, ");");
			}
			put(&buf, "f64 _fv=");
			if (*aop) {
				put(&buf, "_fo");
				put(&buf, aop);
				put(&buf, "(");
			}
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_flt_expr(rhs, frame, stack, index);emit_sink=emit_inner;}
			if (*aop) put(&buf, ")");
			put(&buf, ";key_set_f64(_kk,_ko,&_kp");
			put_i64(&buf, k);
			put(&buf, ",_fv);");
			if (used) put(&buf, "rax=flt_to_any(_fv);");
			put(&buf, "}");
			return emit_leave(emit_saved, finish(&buf));
		}
	}
	int local = fast_on ? fast_find_local(lhs, frame, stack, 0) : -1;
	if (local >= 0) {
		const char *aop = NULL;
		switch (value) {
			case token_initialize:
			case token_assignment: aop = ""; break;
			case token_assignment_addition: aop = "+"; break;
			case token_assignment_subtract: aop = "-"; break;
			case token_assignment_multiply: aop = "*"; break;
			case token_assignment_division: aop = "/"; break;
		}
		if (aop) {
			Buf buf = buf_new();
			put(&buf, "{f64 _fv=");
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_flt_expr(rhs, frame, stack, index);emit_sink=emit_inner;}
			put(&buf, ";");
			put_fast_name(&buf, "_fl", local);
			put(&buf, "=");
			if (*aop) {
				put_fast_name(&buf, "_fl", local);
				put(&buf, aop);
			}
			put(&buf, "_fv;}");
			return emit_leave(emit_saved, finish(&buf));
		}
	}
	if (is_flt_id(lhs) && (!lhs->types || (node_req(frame)->types != token_subroutine))) {
		int boxed = flt_in_object(lhs, frame);
		const char *load = boxed ? "any_to_f64(*pax)" : "bits_to_f64(*pax)";
		const char *store = boxed ? "*pax=flt_to_any(" : "*pax=f64_to_bits(";
		const char *aop = NULL;
		switch (value) {
			case token_initialize:
			case token_assignment: aop = ""; break;
			case token_assignment_addition: aop = "+"; break;
			case token_assignment_subtract: aop = "-"; break;
			case token_assignment_multiply: aop = "*"; break;
			case token_assignment_division: aop = "/"; break;
			case token_increment:
			case token_decrement: {
				Buf buf = buf_new();
				put(&buf, "{");
				{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_identifier_prologue(0, lhs, frame, stack, lhs->index);emit_sink=emit_inner;}
				put(&buf, store);
				put(&buf, load);
				put(&buf, value == token_increment ? "+1.0" : "-1.0");
				put(&buf, ");}");
				return emit_leave(emit_saved, finish(&buf));
			}
		}
		if (aop) {
			Buf buf = buf_new();
			put(&buf, "{f64 _fv=");
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_flt_expr(rhs, frame, stack, index);emit_sink=emit_inner;}
			put(&buf, ";");
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_identifier_prologue(0, lhs, frame, stack, lhs->index);emit_sink=emit_inner;}
			put(&buf, store);
			if (*aop) {
				put(&buf, load);
				put(&buf, aop);
			}
			put(&buf, "_fv);");
			if (used) {
				put(&buf, "rax=flt_to_any(");
				put(&buf, load);
				put(&buf, ");");
			}
			put(&buf, "}");
			return emit_leave(emit_saved, finish(&buf));
		}
	}
	Text *integer = compile_int_operator(value, lhs, rhs, used, frame, stack, index);
	if (integer) return emit_leave(emit_saved, integer);
	int64_t literal;
	if ((value == token_membership || value == token_assignment_membership) && (is_int_expr(rhs) || int_literal(rhs, &literal))) {
		Buf buf = buf_new();
		put(&buf, "{");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, lhs, frame, stack, index);emit_sink=emit_inner;}
		put(&buf, "i64 rbx=rax;p64 pbx=pax;{i64 _ii=");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_int_expr(rhs, frame, stack, index);emit_sink=emit_inner;}
		if (value == token_membership && vl_exit >= 0 && vl_poly && vl_poly_arrays && vl_invariant(lhs) && !lhs->types) {
			/* an array the polymorphic loop never reassigns: its storage and length are read once */
			Text *place = compile_dispatch(value, lhs, frame, stack, index);
			int a = 0;
			while (a < vl_npoly_arrays && !text_equal(vl_poly_array[a], place)) a++;
			if (a == vl_npoly_arrays && a < 16) {
				vl_poly_array[vl_npoly_arrays++] = place;
				put_fmt(&vl_loads, "p64 _pa%lld_%d=0;u64 _pn%lld_%d=0;{", (long long)vl_exit, a, (long long)vl_exit, a);
				put_text(&vl_loads, place);
				put_fmt(&vl_loads, "if(!any_is_mem(rax))goto _vg%lld;p64 _po=any_to_val(rax,p64);"
					"_pa%lld_%d=mem_to_get(_po,p64);_pn%lld_%d=len_to_get(_po,u64);}",
					(long long)vl_exit, (long long)vl_exit, a, (long long)vl_exit, a);
			}
			if (a < vl_npoly_arrays) {
				put_fmt(&buf, ";if(__builtin_expect((u64)_ii>=_pn%lld_%d,0))goto _vg%lld;pax=&_pa%lld_%d[_ii];rax=*pax;}}",
					(long long)vl_exit, a, (long long)vl_exit, (long long)vl_exit, a);
				return emit_leave(emit_saved, finish(&buf));
			}
		}
		if (value == token_membership && vl_exit >= 0) {
			/* an element of an array of values within its length; anything else restarts the iteration
			   in the general copy */
			put(&buf, ";p64 _vo=any_to_val(rbx,p64);if(__builtin_expect(!any_is_mem(rbx)||(u64)_ii>=len_to_get(_vo,u64),0))goto _vg");
			put_i64(&buf, vl_exit);
			put(&buf, ";pax=&mem_to_get(_vo,p64)[_ii];rax=*pax;}}");
			return emit_leave(emit_saved, finish(&buf));
		}
		put(&buf, value == token_membership ? ";p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}"
			: ";p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,pbx);pax=slt;}}");
		return emit_leave(emit_saved, finish(&buf));
	}
	if (!(value == token_addition && (is_str_expr(lhs) || is_str_expr(rhs))) && (is_flt_expr(lhs) || is_flt_expr(rhs))) {
		const char *cmp = NULL;
		switch (value) {
			case token_less_than: cmp = "<"; break;
			case token_equal_less_than: cmp = "<="; break;
			case token_greater_than: cmp = ">"; break;
			case token_equal_greater_than: cmp = ">="; break;
			case token_compare: cmp = "=="; break;
			case token_uncompare: cmp = "!="; break;
		}
		if (cmp) {
			Buf buf = buf_new();
			put(&buf, "{f64 _fl=");
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_flt_expr(lhs, frame, stack, index);emit_sink=emit_inner;}
			put(&buf, ";f64 _fr=");
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_flt_expr(rhs, frame, stack, index);emit_sink=emit_inner;}
			put(&buf, ";rax=var_to_any(_fl");
			put(&buf, cmp);
			put(&buf, "_fr);}");
			return emit_leave(emit_saved, finish(&buf));
		}
		const char *op = NULL;
		switch (value) {
			case token_addition: op = "+"; break;
			case token_subtract: op = "-"; break;
			case token_multiply: op = "*"; break;
			case token_division: op = "/"; break;
		}
		if (op) {
			Buf buf = buf_new();
			put(&buf, "{f64 _fl=");
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_flt_expr(lhs, frame, stack, index);emit_sink=emit_inner;}
			put(&buf, ";f64 _fr=");
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_flt_expr(rhs, frame, stack, index);emit_sink=emit_inner;}
			put(&buf, ";rax=flt_to_any(_fl");
			put(&buf, op);
			put(&buf, "_fr);}");
			return emit_leave(emit_saved, finish(&buf));
		}
	}
	if (value == token_expression && lhs && lhs->token == token_expression && lhs->value == token_operator
			&& lhs->props == token_properties && lhs->child_kind == CHILD_NODES && lhs->child.nodes
			&& lhs->child.nodes->length == 2 && rhs && rhs->child_kind == CHILD_NODES && rhs->child.nodes
			&& rhs->child.nodes->length == 1) {
		Node *obj = lhs->child.nodes->items[0], *prop = lhs->child.nodes->items[1];
		if (obj && obj->token == token_identifier && obj->constant && obj->global && obj->props == TOKEN_H4('m','a','t','h')
				&& prop && prop->token == token_identifier && prop->props == TOKEN_H4('s','q','r','t')) {
			Buf buf = buf_new();
			put(&buf, "{");
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(0, rhs->child.nodes->items[0], frame, stack, index);emit_sink=emit_inner;}
			put(&buf, "rax=ally_math_sqrt(rax);}");
			return emit_leave(emit_saved, finish(&buf));
		}
	}
	if (value == token_expression && tail_here) {
		Text *tail = compile_tail_call(lhs, rhs, frame, stack, index);
		if (tail) return emit_leave(emit_saved, tail);
	}
	int d = value == token_expression ? direct_call(lhs, rhs, frame) : -1;
	Node *named = NULL;
	if (value == token_expression && lhs && lhs->token == token_expression && lhs->value == token_operator
			&& lhs->props == token_properties && lhs->child_kind == CHILD_NODES && lhs->child.nodes
			&& lhs->child.nodes->length == 2) {
		Node *key = lhs->child.nodes->items[1];
		if (key && key->token == token_identifier && key->child_kind == CHILD_STR) named = key;
	}
	if (value == token_expression) {
		Node *stable = known_callee(lhs);
		if (stable && fun_lookup(stable) >= 0) {
			if (inline_call_ok(stable, rhs)) return emit_leave(emit_saved, compile_inline_call(stable, rhs, frame, stack, index));
			return emit_leave(emit_saved, compile_stable_call(lhs, rhs, stable, frame, stack, index));
		}
	}
	if (named && rex_test_direct(lhs->child.nodes->items[0], named, rhs)) {
		return emit_leave(emit_saved, compile_rex_test(lhs->child.nodes->items[0], rhs, frame, stack, index));
	}
	if (named) {
		Node *recv = lhs->child.nodes->items[0];
		int fixed = (recv && recv->token == token_identifier && recv->frozen) || method_fixed(recv, named);
		for (Node *walk = recv; !fixed && walk && walk->token == token_expression && walk->value == token_operator
				&& (walk->props == token_properties || walk->props == token_properties_optional)
				&& walk->child_kind == CHILD_NODES && walk->child.nodes && walk->child.nodes->length; ) {
			walk = walk->child.nodes->items[0];
			fixed = walk && walk->token == token_identifier && walk->frozen;
		}
		int64_t k = call_tmp++;
		Buf buf = buf_new();
		put(&buf, "{");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, recv, frame, stack, index);emit_sink=emit_inner;}
		put(&buf, "i64 _br=rax;static i64 _bf");
		put_i64(&buf, k);
		put(&buf, ";");
		if (!fixed) {
			put(&buf, "static i64 _bp");
			put_i64(&buf, k);
			put(&buf, "=-1;");
		}
		put(&buf, "i64 rbx;p64 pbx=0;if(");
		if (fixed) put(&buf, "_bf");
		else {
			put(&buf, "call_kept(_br,_bf");
			put_i64(&buf, k);
			put(&buf, ",_bp");
			put_i64(&buf, k);
			put(&buf, ")");
		}
		if (fixed) put_i64(&buf, k);
		put(&buf, ")rbx=_bf");
		put_i64(&buf, k);
		put(&buf, ";else{rbx=_br;pbx=any_to_obj(rbx,1);");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_key(named->child.str);emit_sink=emit_inner;}
		put(&buf, "static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;");
		if (fixed) {
			put(&buf, "_bf");
			put_i64(&buf, k);
			put(&buf, "=rax;rbx=rax;}{");
		} else {
			put(&buf, "rbx=call_keep(rax,slt,_br,&_bf");
			put_i64(&buf, k);
			put(&buf, ",&_bp");
			put_i64(&buf, k);
			put(&buf, ");}{");
		}
		put(&buf, "i64 _sv");
		put_i64(&buf, k);
		put(&buf, "=call_recv_get();call_recv_set(_br);");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_operator_epilogue(value, rhs, frame, stack, index);emit_sink=emit_inner;}
		put(&buf, "call_recv_set(_sv");
		put_i64(&buf, k);
		put(&buf, ");}}");
		return emit_leave(emit_saved, finish(&buf));
	}
	if (value == token_assignment_addition && lhs && rhs && str_acc_ok(lhs)) {
		Buf buf = buf_new();
		put(&buf, "{");
		int saved_target = identifier_target;
		identifier_target = 1;
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, lhs, frame, stack, index);emit_sink=emit_inner;}
		identifier_target = saved_target;
		put(&buf, "i64 _sa=*pax;p64 _sp=pax;");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(0, rhs, frame, stack, index);emit_sink=emit_inner;}
		put(&buf, "rax=*_sp=any_to_add_owned(_sa,rax);}");
		return emit_leave(emit_saved, finish(&buf));
	}
	Text *args = NULL;
	Buf buf = buf_new();
	put(&buf, "{");
	int saved_target = identifier_target;
	if (assign_op(value)) identifier_target = 1;
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, nodes_get(child, 0), frame, stack, index);emit_sink=emit_inner;}
	identifier_target = saved_target;
	put(&buf, "i64 rbx=rax;p64 pbx=pax;{");
	if (d >= 0) {
		Node *params = direct_node[d]->child.nodes->items[0];
		for (size_t i = 0; i < params->child.nodes->length; i++) {
			Node *p = params->child.nodes->items[i];
			direct_kind[i] = p->declared == token_float || p->declared == token_integer ? p->declared : 0;
		}
		int typed = 0;
		for (size_t i = 0; i < params->child.nodes->length; i++) typed += direct_kind[i] != 0;
		Node *outer_args = direct_args;
		int outer_hits = direct_hits;
		direct_args = rhs;
		direct_hits = 0;
		args = compile_dispatch(value, rhs, frame, stack, index);
		int hits = direct_hits;
		direct_args = outer_args;
		direct_hits = outer_hits;
		if (hits != typed) d = -1;
	}
	if (d >= 0 && lhs && (lhs->constant || known_callee(lhs))) {
		put_text(&buf, args);
		put(&buf, "pbx=any_to_obj(rbx,1);rax=fun");
		put_i64(&buf, direct_name[d]);
		int body = !node_yields(direct_node[d]) && !node_suspends(direct_node[d]);
		put(&buf, body ? "_ri(rdi,rsp,pbx);\n#if !defined(__clang__) || defined(__TINYC__)\nrax=ally_tail_finish(rax);\n#endif\n}}" : "_r(rdi,rsp,pbx);}}");
		return emit_leave(emit_saved, finish(&buf));
	}
	if (d >= 0) {
		put(&buf, "if(any_is_fun(rbx)&&fun_to_get(any_to_val(rbx,p64),x64)==&fun");
		put_i64(&buf, direct_name[d]);
		put(&buf, "){");
		put_text(&buf, args);
		put(&buf, "pbx=any_to_obj(rbx,1);rax=fun");
		put_i64(&buf, direct_name[d]);
		int body = !node_yields(direct_node[d]) && !node_suspends(direct_node[d]);
		put(&buf, body ? "_ri(rdi,rsp,pbx);\n#if !defined(__clang__) || defined(__TINYC__)\nrax=ally_tail_finish(rax);\n#endif\n}else{" : "_r(rdi,rsp,pbx);}else{");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_operator_epilogue(value, nodes_get(child, 1), frame, stack, index);emit_sink=emit_inner;}
		put(&buf, "}}}");
		return emit_leave(emit_saved, finish(&buf));
	}
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_operator_epilogue(value, nodes_get(child, 1), frame, stack, index);emit_sink=emit_inner;}
	put(&buf, "}}");
	if ((value == token_initialize || value == token_assignment) && lhs && lhs->token == token_identifier) {
		int t = typed_find_node(rhs);
		int64_t slot = ident_global_slot(lhs, frame);
		if (t >= 0 && slot >= 0) typed_slot[t] = slot;
		for (int d = 0; d < direct_count; d++) if (direct_node[d] == rhs && slot >= 0) direct_slot[d] = slot;
		prim_mark(lhs);
	}
	return emit_leave(emit_saved, finish(&buf));
}

/* Finish an operator: compile a remaining operand or property key when needed, then apply it. */
static Text *compile_operator_epilogue (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	switch (value) {
		case token_for_in:
		case token_for_of: {
			Buf buf = buf_new();
			put(&buf, "if(rbp==0){{");
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, child, frame, stack, index);emit_sink=emit_inner;}
			put(&buf, value == token_for_in
				? "}rsi=rax;rbp=any_to_plain(rax);}if(rdi<len_to_get(rbp,i64)){rax=*pbx=key_in_obj(rbp,rdi++,rsi);}else{break;}"
				: "}rsi=rax;if(any_is_gen(rax)){rbp=(p64)1;rdi=-1;}else{rbp=any_to_plain(rax);}}if(rdi<0){if(!gen_to_step(rsi,&rax))break;*pbx=rax;}else if(rdi<len_to_get(rbp,i64)){rax=*pbx=key_of_obj(rbp,rdi++,rsi);}else{break;}");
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
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_operator_dispatch(value, child, frame, stack, index);emit_sink=emit_inner;}
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, child, frame, stack, index);emit_sink=emit_inner;}
			return finish(&buf);
		}
		case token_assignment_optional: {
			Buf buf = buf_new();
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_operator_dispatch(value, child, frame, stack, index);emit_sink=emit_inner;}
			put(&buf, "{");
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, child, frame, stack, index);emit_sink=emit_inner;}
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_operator_dispatch(token_assignment, child, frame, stack, index);emit_sink=emit_inner;}
			put(&buf, "}");
			return finish(&buf);
		}
		case token_properties:
		case token_properties_optional:
		case token_assignment_properties:
		case token_assignment_properties_optional:
		case token_subroutine: {
			Buf buf = buf_new();
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_operator_property(child);emit_sink=emit_inner;}
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_operator_dispatch(value, child, frame, stack, index);emit_sink=emit_inner;}
			return finish(&buf);
		}
		case token_iterable: {
			Buf buf = buf_new();
			put(&buf, "{");
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, child, frame, stack, index);emit_sink=emit_inner;}
			put(&buf, "}");
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_operator_dispatch(value, child, frame, stack, index);emit_sink=emit_inner;}
			return finish(&buf);
		}
		default: {
			Buf buf = buf_new();
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, child, frame, stack, index);emit_sink=emit_inner;}
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_operator_dispatch(value, child, frame, stack, index);emit_sink=emit_inner;}
			return finish(&buf);
		}
	}
}

/* Apply a compound assignment: the operator, then the store. */
static Text *compound (int64_t op, Node *child, Node *frame, int64_t stack, int64_t index) {
	Buf buf = buf_new();
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_operator_dispatch(op, child, frame, stack, index);emit_sink=emit_inner;}
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_operator_dispatch(token_assignment, child, frame, stack, index);emit_sink=emit_inner;}
	return finish(&buf);
}

/* Apply an operator to the values already in rbx and rax, or leave a store address in pax. */
static Text *compile_operator_dispatch (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	switch (value) {
		case token_decimal: return emit_done(text_ascii("rax=any_to_cast(rax,3);"));
		case token_float: return emit_done(text_ascii("rax=any_to_cast(rax,4);"));
		case token_integer: return emit_done(text_ascii("rax=any_to_cast(rax,9);"));
		case token_nil: return emit_done(text_ascii("rax=any_to_cast(rax,8);"));
		case token_string: return emit_done(text_ascii("rax=any_to_cast(rax,5);"));
		case token_object: return emit_done(text_ascii("rax=any_to_cast(rax,6);"));
		case token_variable: return emit_done(text_ascii("rax=any_to_cast(rax,7);"));
		case token_expression: return emit_done(text_ascii("pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);"));
		case token_membership: return emit_done(text_ascii("{p64 slt;rax=any_to_idx(rax,rbx,&slt,0);pax=slt;}"));
		case token_assignment_membership: return emit_done(text_ascii("{p64 slt;rax=any_to_idx(rax,rbx,&slt,pbx);pax=slt;}"));
		case token_direction: return emit_done(text_ascii("break;"));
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
		case token_assignment: return emit_done(text_ascii("*pbx=rax;"));
		case token_assignment_optional: return emit_done(text_ascii("if(rax==null)"));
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
		case token_logical_or: return emit_done(text_ascii("if(!any_to_bit(rax,i64))"));
		case token_logical_and: return emit_done(text_ascii("if(any_to_bit(rax,i64))"));
		case token_logical_null: return emit_done(text_ascii("if(rax==null)"));
		case token_compare: return emit_done(text_ascii("rax=any_to_cmp(rbx,rax);"));
		case token_uncompare: return emit_done(text_ascii("rax=any_to_ump(rbx,rax);"));
		case token_deep_compare: return emit_done(text_ascii("rax=any_to_cmq(rbx,rax);"));
		case token_deep_uncompare: return emit_done(text_ascii("rax=any_to_umq(rbx,rax);"));
		case token_less_than: return emit_done(text_ascii("rax=any_to_ltn(rbx,rax);"));
		case token_greater_than: return emit_done(text_ascii("rax=any_to_gtn(rbx,rax);"));
		case token_equal_less_than: return emit_done(text_ascii("rax=any_to_lte(rbx,rax);"));
		case token_equal_greater_than: return emit_done(text_ascii("rax=any_to_gte(rbx,rax);"));
		case token_in: return emit_done(text_ascii("{i64 rsi;p64 slt;any_to_key(rbx,rax,&slt,0,&rsi,0,0);pax=slt;rax=var_to_any(rsi!=-1);}"));
		case token_of: return emit_done(text_ascii("rax=any_to_has(rbx,rax);"));
		case token_instanceof: return emit_done(text_ascii("rax=any_to_iof(rbx,rax);"));
		case token_addition: return emit_done(text_ascii("rax=any_to_add(rbx,rax);"));
		case token_subtract: return emit_done(text_ascii("rax=any_to_sub(rbx,rax);"));
		case token_modulous: return emit_done(text_ascii("rax=any_to_mod(rbx,rax);"));
		case token_division: return emit_done(text_ascii("rax=any_to_div(rbx,rax);"));
		case token_multiply: return emit_done(text_ascii("rax=any_to_mul(rbx,rax);"));
		case token_exponent: return emit_done(text_ascii("rax=any_to_pow(rbx,rax);"));
		case token_bitwise_or: return emit_done(text_ascii("rax=any_to_nor(rbx,rax);"));
		case token_bitwise_xor: return emit_done(text_ascii("rax=any_to_xor(rbx,rax);"));
		case token_bitwise_and: return emit_done(text_ascii("rax=any_to_and(rbx,rax);"));
		case token_shift_arithmetic_left: return emit_done(text_ascii("rax=any_to_sal(rbx,rax);"));
		case token_shift_arithmetic_right: return emit_done(text_ascii("rax=any_to_sar(rbx,rax);"));
		case token_shift_logical_left: return emit_done(text_ascii("rax=any_to_sll(rbx,rax);"));
		case token_shift_logical_right: return emit_done(text_ascii("rax=any_to_slr(rbx,rax);"));
		case token_void: return emit_done(text_ascii("rax=null;"));
		case token_yield: return emit_done(text_ascii("rax=any_to_yield(rax);"));
		case token_await: return emit_done(never_promise(child) ? text_ascii("") : text_ascii("if(any_is_promise(rax))rax=any_to_await(rax);"));
		case token_keyof: return emit_done(text_ascii("rax=any_to_map(rax,0);"));
		case token_typeof: return emit_done(text_ascii("rax=any_to_tof(rax,0);"));
		case token_sizeof: return emit_done(text_ascii("rax=any_to_len(rbx,rax);"));
		case token_logical_not: return emit_done(text_ascii("rax=var_to_any(!any_to_bit(rax,i64));"));
		case token_bitwise_not: return emit_done(text_ascii("rax=any_to_not(rbx,rax);"));
		case token_increment:
			return emit_done(node_req(child)->token == token_operator
				? text_ascii("rbx=*pax=any_to_add(rbx,any_to_dec(1,0));")
				: text_ascii("rax=*pbx=any_to_add(rax,any_to_dec(1,0));"));
		case token_decrement:
			return emit_done(node_req(child)->token == token_operator
				? text_ascii("rbx=*pax=any_to_sub(rbx,any_to_dec(1,0));")
				: text_ascii("rax=*pbx=any_to_sub(rax,any_to_dec(1,0));"));
		case token_properties:
		case token_properties_optional: {
			Buf buf = buf_new();
			put(&buf, "pbx=any_to_obj(rbx,1);");
			{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_operator_dispatch(token_subroutine, child, frame, stack, index);emit_sink=emit_inner;}
			return finish(&buf);
		}
		case token_assignment_properties:
		case token_assignment_properties_optional:
			return emit_done(text_ascii("pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,1);pax=slt;"));
		case token_subroutine:
			return emit_done(text_ascii("static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;"));
		default:
			return emit_done(text_ascii(""));
	}
}

/* Spread a rest argument, object entries, or array elements into the current frame. */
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
			return emit_done(text_ascii("rdi=any_to_sat(rax,rbp);rsp=mem_to_get(rbp,p64);"));
		case token_membership: {
			Buf buf = buf_new();
			put(&buf, "rbx=any_to_mat(rax,rax,rbp,rsp,rsi+");
			put_i64(&buf, index);
			put(&buf, ",rdi);rsi+=rbx-1;rdi+=rbx-1;if(rbp)rsp=mem_to_get(rbp,p64);");
			return finish(&buf);
		}
		default:
			return emit_done(text_ascii(""));
	}
}

/* Build a range value, and in a case also test that range against the switch value. */
static Text *compile_operator_generate (Node *frame) {
	if (node_req(frame)->props == token_case) {
		Buf buf = buf_new();
		put(&buf, "rax=any_to_gen(rbx,rax);");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_range();emit_sink=emit_inner;}
		return finish(&buf);
	}
	return emit_done(text_ascii("rax=any_to_gen(rbx,rax);"));
}

/* Emit the property name of an access into rax, or empty text when the key is computed. */
static Text *compile_operator_property (Node *child) {
	if (node_req(child)->token == token_identifier && child->child_kind == CHILD_STR) {
		return compile_key(child->child.str);
	}
	return emit_done(text_ascii(""));
}

/* ------------------------------------------------------------------ statement */

/* Run an else branch when the matching if did not run. */
static Text *compile_else (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	if (!child) return emit_done(text_ascii(""));
	Buf buf = buf_new();
	put(&buf, "if(!zfg){");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, child, frame, stack, index);emit_sink=emit_inner;}
	put(&buf, "zfg=1;}");
	return finish(&buf);
}

/* Compile an if, setting zfg from the condition and running the else when it is false. */
static Text *compile_if (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	Buf buf = buf_new();
	int saved = tail_here;
	tail_here = 0;
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, nodes_get(child, 0), frame, stack, index);emit_sink=emit_inner;}
	tail_here = saved;
	put(&buf, "i64 zfg=any_to_bit(rax,i64);if(zfg){");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, nodes_get(child, 1), frame, stack, index);emit_sink=emit_inner;}
	put(&buf, "}");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_else(value, nodes_get(child, 2), frame, stack, index);emit_sink=emit_inner;}
	return finish(&buf);
}

/* Compile a switch: evaluate the value, then the cases, and leave null if none matched. */
static Text *compile_switch (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	Buf buf = buf_new();
	jump_target_push(0);
	put(&buf, "switch(0){default:");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, nodes_get(child, 0), frame, stack, index);emit_sink=emit_inner;}
	put(&buf, "i64 zfg=0;i64 cfg=0;i64 sfg=rax;");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, nodes_get(child, 1), frame, stack, index);emit_sink=emit_inner;}
	put(&buf, "if(!zfg)rax=null;");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, nodes_get(child, 2), frame, stack, index);emit_sink=emit_inner;}
	put(&buf, "}");
	if (jump_target_n) jump_target_n--;
	return finish(&buf);
}

/* Match one case, run its body when it matches, then the following case. */
static Text *compile_case (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	Buf buf = buf_new();
	put(&buf, "if(!cfg){");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, nodes_get(child, 0), frame, stack, index);emit_sink=emit_inner;}
	put(&buf, "i64 rbx=sfg;rax=any_to_cmp(rbx,rax);if(rax==true)zfg=cfg=1;}");
	Node *body = nodes_get(child, 1);
	if (body) {
		put(&buf, "if(cfg){");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, body, frame, stack, index);emit_sink=emit_inner;}
		put(&buf, "break;}");
	}
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, nodes_get(child, 2), frame, stack, index);emit_sink=emit_inner;}
	return finish(&buf);
}

/* Walk a generated range and mark the switch matched when an element equals the switch value. */
static Text *compile_range (void) {
	return emit_done(text_ascii("if(!cfg){i64 rbp=any_to_plain(rax);p64 rsp=mem_to_get(rbp,p64);i64 rdi=len_to_get(rbp,i64);i64 rbx=sfg;for(i64 rsi=0;rsi<rdi;rsi++){if(cfg)break;rax=rsp[rsi];rax=any_to_cmp(rbx,rax);if(rax==true)zfg=cfg=1;}}"));
}

/* A loop body sits in its own block, since a body frame on the chain rebinds art for the rest of its
   block. When the body has a continue, the do-while condition and the for step run at the top of the
   next pass, behind lfg, so that continue reaches them. */
static Text *compile_do_in (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);

/* Compile a do loop, nesting it so an outer versioned loop does not jump back into its fast copy. */
static Text *compile_do (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	Buf *emit_saved = emit_sink;
	emit_sink = NULL;
	loop_nest++;
	jump_target_push(1);
	Text *code = compile_do_in(value, child, frame, stack, index);
	if (jump_target_n) jump_target_n--;
	loop_nest--;
	return emit_leave(emit_saved, code);
}

/* Emit a do loop. When the body can continue, the condition runs at the top of the next pass. */
static Text *compile_do_in (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	Buf buf = buf_new();
	int outer_here = loop_here_n;
	int64_t outer_ids[32];
	for (int i = 0; i < loop_here_n; i++) outer_ids[i] = loop_here[i];
	loop_here_n = take_loop_pending(loop_here);
	if (!frame_has(nodes_get(child, 0), token_continue)) {
		put(&buf, "while(1){{");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, nodes_get(child, 0), frame, stack, index);emit_sink=emit_inner;}
		put(&buf, "}");
		put_loop_continues(&buf, loop_here, loop_here_n, NULL);
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, nodes_get(child, 1), frame, stack, index);emit_sink=emit_inner;}
		put(&buf, "i64 zfg=any_to_bit(rax,i64);if(!zfg)break;");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, nodes_get(child, 2), frame, stack, index);emit_sink=emit_inner;}
		put(&buf, "}");
		loop_here_n = outer_here;
		for (int i = 0; i < outer_here; i++) loop_here[i] = outer_ids[i];
		return finish(&buf);
	}
	put(&buf, "{i64 lfg=0;while(1){");
	put_loop_continues(&buf, loop_here, loop_here_n, NULL);
	put(&buf, "if(lfg){");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, nodes_get(child, 1), frame, stack, index);emit_sink=emit_inner;}
	put(&buf, "i64 zfg=any_to_bit(rax,i64);if(!zfg)break;");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, nodes_get(child, 2), frame, stack, index);emit_sink=emit_inner;}
	put(&buf, "}lfg=1;{");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, nodes_get(child, 0), frame, stack, index);emit_sink=emit_inner;}
	put(&buf, "}}}");
		loop_here_n = outer_here;
		for (int i = 0; i < outer_here; i++) loop_here[i] = outer_ids[i];
	return finish(&buf);
}

/* Emit one while loop: test the condition, then run the body. */
static Text *compile_while_copy (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	Buf buf = buf_new();
	int outer_here = loop_here_n;
	int64_t outer_ids[32];
	for (int i = 0; i < loop_here_n; i++) outer_ids[i] = loop_here[i];
	loop_here_n = take_loop_pending(loop_here);
	put_loop_continues(&buf, loop_here, loop_here_n, NULL);
	put(&buf, "while(1){");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, nodes_get(child, 0), frame, stack, index);emit_sink=emit_inner;}
	put(&buf, "i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{");
	Node *outer_body = loop_body;
	loop_body = nodes_get(child, 1);
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, nodes_get(child, 1), frame, stack, index);emit_sink=emit_inner;}
	loop_body = outer_body;
	put(&buf, "}");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, nodes_get(child, 2), frame, stack, index);emit_sink=emit_inner;}
	put(&buf, "}");
	loop_here_n = outer_here;
	for (int i = 0; i < outer_here; i++) loop_here[i] = outer_ids[i];
	return finish(&buf);
}

/* Bind the current for-of value into the loop variable. The identifier compile leaves the slot in pax. */
static Text *compile_for_of_bind (int64_t value, Node *head, Node *frame, int64_t stack, int64_t index) {
	Buf buf = buf_new();
	put(&buf, "{");
	int saved_target = identifier_target;
	identifier_target = 1;
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, node_at(head, 0), frame, stack, index);emit_sink=emit_inner;}
	identifier_target = saved_target;
	put(&buf, "i64 rbx=rax;p64 pbx=pax;*pbx=rax;}");
	return finish(&buf);
}

/* Arrays keep the old length walk. Generators take a separate loop, so the array path never checks rdi.
   Iterable setup declares its own rsi, rdi and rbp, so it stays in a nested block. */
static Text *compile_for_of_copy (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	Node *head = node_req(nodes_get(child, 0));
	Buf buf = buf_new();
	int outer_here = loop_here_n;
	int64_t outer_ids[32];
	for (int i = 0; i < loop_here_n; i++) outer_ids[i] = loop_here[i];
	loop_here_n = take_loop_pending(loop_here);
	put(&buf, "{{");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, node_at(head, 1), frame, stack, index);emit_sink=emit_inner;}
	put(&buf, "}rsi=rax;}");
	if (loop_here_n) put(&buf, "i64 _ljk=any_is_gen(rsi);");
	put(&buf, "if(any_is_gen(rsi)){while(1){");
	put_loop_continues(&buf, loop_here, loop_here_n, "g");
	put(&buf, "if(!gen_to_step(rsi,&rax))break;");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_for_of_bind(value, head, frame, stack, index);emit_sink=emit_inner;}
	put(&buf, "{");
	Node *outer_body = loop_body;
	loop_body = nodes_get(child, 1);
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, nodes_get(child, 1), frame, stack, index);emit_sink=emit_inner;}
	loop_body = outer_body;
	put(&buf, "}");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, nodes_get(child, 2), frame, stack, index);emit_sink=emit_inner;}
	put(&buf, "}}else{rbp=any_to_plain(rsi);while(1){");
	put_loop_continues(&buf, loop_here, loop_here_n, "a");
	put(&buf, "if(rdi>=len_to_get(rbp,i64))break;rax=key_of_obj(rbp,rdi++,rsi);");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_for_of_bind(value, head, frame, stack, index);emit_sink=emit_inner;}
	put(&buf, "{");
	loop_body = nodes_get(child, 1);
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, nodes_get(child, 1), frame, stack, index);emit_sink=emit_inner;}
	loop_body = outer_body;
	put(&buf, "}");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, nodes_get(child, 2), frame, stack, index);emit_sink=emit_inner;}
	put(&buf, "}}");
	if (loop_here_n) {
		put(&buf, "goto _lje");
		put_i64(&buf, loop_here[0]);
		put(&buf, ";");
		for (int i = 0; i < loop_here_n; i++) {
			put(&buf, "_ljc");
			put_i64(&buf, loop_here[i]);
			put(&buf, ":;if(_ljk)goto _ljc");
			put_i64(&buf, loop_here[i]);
			put(&buf, "g;goto _ljc");
			put_i64(&buf, loop_here[i]);
			put(&buf, "a;");
		}
		put(&buf, "_lje");
		put_i64(&buf, loop_here[0]);
		put(&buf, ":;");
	}
	loop_here_n = outer_here;
	for (int i = 0; i < outer_here; i++) loop_here[i] = outer_ids[i];
	return finish(&buf);
}

/* Emit one for loop after its prologue, including a for-of copy. */
static Text *compile_for_copy (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	Node *first = nodes_get(child, 0);
	if (first && first->props == token_for_of) return compile_for_of_copy(value, child, frame, stack, index);
	Buf buf = buf_new();
	int outer_here = loop_here_n;
	int64_t outer_ids[32];
	for (int i = 0; i < loop_here_n; i++) outer_ids[i] = loop_here[i];
	loop_here_n = take_loop_pending(loop_here);
	put_loop_continues(&buf, loop_here, loop_here_n, NULL);
	put(&buf, "while(1){");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_for_epilogue(value, child, frame, stack, 0);emit_sink=emit_inner;}
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, nodes_get(child, 2), frame, stack, index);emit_sink=emit_inner;}
	put(&buf, "}");
	loop_here_n = outer_here;
	for (int i = 0; i < outer_here; i++) loop_here[i] = outer_ids[i];
	return finish(&buf);
}

typedef Text *(*LoopCopy) (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index);

/* The index of an ASCII needle in text, or -1. */
static int text_find (Text *t, size_t from, const char *s) {
	size_t n = strlen(s);
	for (size_t i = from; i + n <= t->length; i++) {
		size_t j = 0;
		while (j < n && text_ch(t, i + j) == (unsigned char)s[j]) j++;
		if (j == n) return (int)i;
	}
	return -1;
}

/* How many times an ASCII needle occurs in text. */
static int text_count (Text *t, const char *s) {
	int c = 0;
	for (int i = text_find(t, 0, s); i >= 0; i = text_find(t, (size_t)i + 1, s)) c++;
	return c;
}

/* t with every s replaced by r */
static Text *text_replace (Text *t, const char *s, Text *r) {
	Buf buf = buf_new();
	size_t n = strlen(s), at = 0;
	for (int i = text_find(t, 0, s); i >= 0; i = text_find(t, at, s)) {
		Text piece = text_slice(t, at, (size_t)i - at);
		put_text(&buf, &piece);
		put_text(&buf, r);
		at = (size_t)i + n;
	}
	Text rest = text_slice(t, at, t->length - at);
	put_text(&buf, &rest);
	return finish(&buf);
}

/* a fast copy that is only element reads and one fitting block keeps the variables it addresses
   directly in C locals: it calls no user code and throws nothing, it leaves only at its end or at a
   jump to the general copy, where they are stored back, and globals are only read in it */
#define VL_SLOTS 32
/* Whether a fast copy calls only the listed helpers, so its locals can stay in C variables. */
static int vl_plain_calls (Text *fast) {
	static const char *plain[] = {"__builtin_expect", "any_is_mem", "any_is_sub", "any_to_bit", "any_to_val", "bits_to_f64",
		"f64_to_bits", "if", "len_to_get", "mem_to_get", "sqrt", "var_to_any", "while", "for", "switch", "int_to_any", "any_to_int",
		"any_is_int", "fun_to_get", "ally_math_sqrt", "poly_match", "poly_any", "poly_pick", "poly_none", NULL};
	for (size_t i = 0; i < fast->length; i++) {
		if (text_ch(fast, i) != '(') continue;
		size_t b = i;
		while (b > 0 && text_ch(fast, b - 1) < 128 && (isalnum(text_ch(fast, b - 1)) || text_ch(fast, b - 1) == '_')) b--;
		if (b == i) continue;
		size_t n = i - b;
		int ok = 0;
		for (int k = 0; plain[k] && !ok; k++) {
			ok = strlen(plain[k]) == n;
			for (size_t c = 0; c < n && ok; c++) ok = text_ch(fast, b + c) == (unsigned char)plain[k][c];
		}
		if (!ok) return 0;
	}
	return 1;
}

/* Keep directly addressed variables of a fast copy in C locals, storing them back on exit. */
static Text *vl_locals (Text *fast, int64_t exit) {
	Buf *emit_saved = emit_sink;
	emit_sink = NULL;
	char jump[48], slot[48], from[48];
	snprintf(jump, sizeof(jump), "if(!_fg)goto _vg%lld;", (long long)exit);
	if (text_find(fast, 0, jump) < 0 || !vl_plain_calls(fast)) return emit_leave(emit_saved, fast);
	char names[VL_SLOTS][32];
	int n = 0;
	for (int i = text_find(fast, 0, "pax=&"); i >= 0 && n < VL_SLOTS; i = text_find(fast, (size_t)i + 1, "pax=&")) {
		size_t j = (size_t)i + 5, len = 0;
		char name[32];
		while (j < fast->length && text_ch(fast, j) != ';' && len + 1 < sizeof(name)) name[len++] = (char)text_ch(fast, j++);
		name[len] = 0;
		if (j >= fast->length || len < 4 || name[len - 1] != ']') continue;
		if (strncmp(name, "ars[", 4) && strncmp(name, "arv[", 4) && !(name[0] == 'f' && name[1] >= '0' && name[1] <= '9')) continue;
		int ok = 1;
		for (size_t c = 0; c < len && ok; c++) if (!strchr("abcdefghijklmnopqrstuvwxyz0123456789[]", name[c])) ok = 0;
		for (int k = 0; k < n && ok; k++) if (!strcmp(names[k], name)) ok = 0;
		if (!ok) continue;
		snprintf(from, sizeof(from), "pax=&%s;", name);
		if (text_count(fast, name) != text_count(fast, from)) continue;
		if (name[0] == 'f') {
			char decl[40];
			size_t b = strcspn(name, "[");
			snprintf(decl, sizeof(decl), "i64 %.*s[", (int)b, name);
			if (text_find(fast, 0, decl) >= 0) continue;
		}
		strcpy(names[n++], name);
	}
	if (!n) return emit_leave(emit_saved, fast);
	Buf store = buf_new();
	for (int k = 0; k < n; k++) {
		if (!strncmp(names[k], "ars[", 4)) continue;
		snprintf(slot, sizeof(slot), "%s=_lc%lld_%d;", names[k], (long long)exit, k);
		put(&store, slot);
	}
	Text *stores = finish(&store);
	for (int k = 0; k < n; k++) {
		snprintf(from, sizeof(from), "pax=&%s;", names[k]);
		snprintf(slot, sizeof(slot), "pax=&_lc%lld_%d;", (long long)exit, k);
		fast = text_replace(fast, from, text_ascii(slot));
	}
	char go[48];
	snprintf(go, sizeof(go), "goto _vg%lld;", (long long)exit);
	Buf leave = buf_new();
	put(&leave, "{");
	put_text(&leave, stores);
	put(&leave, go);
	put(&leave, "}");
	fast = text_replace(fast, go, finish(&leave));
	Buf buf = buf_new();
	for (int k = 0; k < n; k++) {
		snprintf(slot, sizeof(slot), "i64 _lc%lld_%d=%s;", (long long)exit, k, names[k]);
		put(&buf, slot);
	}
	put_text(&buf, fast);
	put_text(&buf, stores);
	return emit_leave(emit_saved, finish(&buf));
}

/* "||c[0]==-1" for each cache c named prefix<digits and _> read as c[0] in t: an empty one */
static void vl_cold (Buf *buf, Text *t, const char *prefix) {
	char seen[16][32];
	int n = 0;
	for (int i = text_find(t, 0, prefix); i >= 0 && n < 16; i = text_find(t, (size_t)i + 1, prefix)) {
		size_t j = (size_t)i + strlen(prefix), len = 0;
		char name[32];
		snprintf(name, sizeof(name), "%s", prefix);
		len = strlen(name);
		while (j < t->length && len + 1 < sizeof(name) && text_ch(t, j) < 128 && (isdigit(text_ch(t, j)) || text_ch(t, j) == '_')) name[len++] = (char)text_ch(t, j++);
		name[len] = 0;
		if (len == strlen(prefix) || j + 3 > t->length || text_ch(t, j) != '[' || text_ch(t, j + 1) != '0' || text_ch(t, j + 2) != ']') continue;
		int dup = 0;
		for (int k = 0; k < n && !dup; k++) dup = !strcmp(seen[k], name);
		if (dup) continue;
		strcpy(seen[n++], name);
		put(buf, "||");
		put(buf, name);
		put(buf, "[0]==-1");
	}
}

/* whether nothing in the loop stores into an indexed element, which could change an array's storage */
static int vl_arrays_stable (Node *n) {
	if (!n) return 1;
	if (n->token == token_expression && n->value == token_operator && n->child_kind == CHILD_NODES && n->child.nodes) {
		Node *x = nodes_get(n->child.nodes, 0);
		while (x && x->token == token_expression && x->value != token_operator && x->child_kind == CHILD_NODES
				&& x->child.nodes && x->child.nodes->length == 1) x = x->child.nodes->items[0];
		if (x && x->token == token_expression && x->value == token_operator
				&& (x->props == token_membership || x->props == token_assignment_membership)) {
			int64_t op = n->props;
			int read = op == token_membership || op == token_properties || op == token_expression || op == token_separator
				|| op == token_addition || op == token_subtract || op == token_multiply || op == token_division
				|| op == token_modulous || op == token_bitwise_or || op == token_bitwise_xor || op == token_bitwise_and
				|| op == token_shift_arithmetic_left || op == token_shift_arithmetic_right || op == token_shift_logical_left
				|| op == token_shift_logical_right || op == token_less_than || op == token_equal_less_than
				|| op == token_greater_than || op == token_equal_greater_than || op == token_compare
				|| op == token_uncompare || op == token_logical_not || op == token_logical_and || op == token_logical_or
				|| op == token_float || op == token_integer;
			if (!read) return 0;
		}
	}
	if (n->child_kind != CHILD_NODES || !n->child.nodes) return 1;
	for (size_t i = 0; i < n->child.nodes->length; i++) if (!vl_arrays_stable(n->child.nodes->items[i])) return 0;
	return 1;
}

/* the loop as its fast copy, when exit names one, in front of its general copy */
static Text *vl_versions (int64_t exit, LoopCopy copy, int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	Buf *emit_saved = emit_sink;
	emit_sink = NULL;
	if (exit < 0) return emit_leave(emit_saved, copy(value, child, frame, stack, index));
	Node *outer_body = vl_body, *outer_loop = vl_loop;
	int outer_pin = vl_pin, outer_pin_direct = vl_pin_direct;
	Node *outer_pin_arr = vl_pin_arr, *outer_pin_idx = vl_pin_idx;
	Text *outer_pin_local = vl_pin_local;
	int64_t outer_exit = vl_body_exit;
	Buf outer_loads = vl_loads;
	int outer_poly = vl_poly, outer_arrays = vl_poly_arrays, outer_narrays = vl_npoly_arrays;
	Text *outer_array[16];
	memcpy(outer_array, vl_poly_array, sizeof outer_array);
	Buf outer_ready = vl_poly_ready;
	vl_poly = 0;
	vl_loop = frame;
	vl_body = nodes_get(child, 1);
	vl_body_exit = exit;
	vl_loads = buf_new();
	NodeList *entries = nodes_get(child, 1)->child.nodes;
	size_t whole = fast_suffix(entries, nodes_get(child, 1)), p = 0;
	while (p < whole && vl_prefix(entries->items[p])) p++;
	vl_pin = 0;
	vl_pin_direct = 0;
	vl_pin_arr = vl_pin_idx = NULL;
	vl_pin_local = NULL;
	if (p == 1 && vl_loop && !fast_chain_write(vl_loop)) {
		Node *st = entries->items[0];
		while (st && st->token == token_expression && st->value != token_operator && st->child_kind == CHILD_NODES
				&& st->child.nodes && st->child.nodes->length == 1) st = st->child.nodes->items[0];
		Node *lhs = st ? nodes_get(st->child.nodes, 0) : NULL;
		Node *rhs = st ? nodes_get(st->child.nodes, 1) : NULL;
		while (rhs && rhs->token == token_expression && rhs->value != token_operator && rhs->child_kind == CHILD_NODES
				&& rhs->child.nodes && rhs->child.nodes->length == 1) rhs = rhs->child.nodes->items[0];
		if (lhs && rhs && lhs->token == token_identifier && rhs->props == token_membership) {
			vl_pin = 1;
			vl_pin_local = lhs->child.str;
			vl_pin_arr = nodes_get(rhs->child.nodes, 0);
			vl_pin_idx = nodes_get(rhs->child.nodes, 1);
		}
	}
	Text *fast = copy(value, child, frame, stack, index);
	if (p == whole) fast = vl_locals(fast, exit);
	Text *loads = finish(&vl_loads);
	Buf cold_buf = buf_new();
	put(&cold_buf, "(0");
	vl_cold(&cold_buf, loads, "_fh");
	vl_cold(&cold_buf, fast, "_lk");
	put(&cold_buf, ")");
	Text *cold = finish(&cold_buf);

	/* a second fast copy for loops whose objects have several cached shapes */
	Text *poly = NULL, *poly_loads = NULL, *ready = NULL;
	if (text_find(loads, 0, "i64 _fc") >= 0) {
		vl_poly = 1;
		vl_poly_arrays = vl_arrays_stable(frame);
		vl_npoly_arrays = 0;
		vl_poly_ready = buf_new();
		put(&vl_poly_ready, "(0");
		vl_loads = buf_new();
		poly = copy(value, child, frame, stack, index);
		if (p == whole) poly = vl_locals(poly, exit);
		poly_loads = finish(&vl_loads);
		put(&vl_poly_ready, ")");
		ready = finish(&vl_poly_ready);
		vl_poly = 0;
		char from[48], to[48];
		snprintf(from, sizeof from, "goto _vg%lld;", (long long)exit);
		snprintf(to, sizeof to, "goto _vpf%lld;", (long long)exit);
		Text *target = text_ascii(to);
		poly = text_replace(poly, from, target);
		poly_loads = text_replace(poly_loads, from, target);
	}

	/* an inner loop warms its caches over its first runs, and going back would make the C of its
	   enclosing loop a loop more, which costs more than it gains */
	int back_to_fast = loop_nest == 1;
	long long e = (long long)exit;
	Buf buf = buf_new();
	put(&buf, "{");
	if (poly) put_fmt(&buf, "i64 _vpr%lld=0,_vpn%lld=0;", e, e);
	if (back_to_fast) {
		put(&buf, "i64 _vr");
		put_i64(&buf, exit);
		put(&buf, "=0;");
		put_vl_label(&buf, "_vt", exit);
	}
	put(&buf, "{");
	put_text(&buf, loads);
	put_text(&buf, fast);
	put(&buf, "}goto _vd");
	put_i64(&buf, exit);
	put(&buf, ";");
	vl_body = outer_body;
	vl_loop = outer_loop;
	vl_pin = outer_pin;
	vl_pin_direct = outer_pin_direct;
	vl_pin_arr = outer_pin_arr;
	vl_pin_idx = outer_pin_idx;
	vl_pin_local = outer_pin_local;
	vl_body_exit = outer_exit;
	vl_loads = outer_loads;
	vl_poly = outer_poly;
	vl_poly_arrays = outer_arrays;
	vl_npoly_arrays = outer_narrays;
	memcpy(vl_poly_array, outer_array, sizeof outer_array);
	vl_poly_ready = outer_ready;
	put_vl_label(&buf, "_vg", exit);
	if (poly) {
		put_fmt(&buf, "if(_vpn%lld<8&&", e);
		put_text(&buf, ready);
		put_fmt(&buf, ")goto _vp%lld;if(_vpn%lld<8)_vpr%lld=2;", e, e, e);
		if (back_to_fast) {
			put_fmt(&buf, "_vr%lld=", e);
			put_text(&buf, cold);
			put_fmt(&buf, ";if(_vr%lld)_vpr%lld=2;", e, e);
		}
	} else if (back_to_fast) {
		put(&buf, "_vr");
		put_i64(&buf, exit);
		put(&buf, "=");
		put_text(&buf, cold);
		put(&buf, "?2:0;");
	}
	if (poly) {
		put_fmt(&buf, "goto _vps%lld;", e);
		put_vl_label(&buf, "_vp", exit);
		put(&buf, "{");
		put_text(&buf, poly_loads);
		put_text(&buf, poly);
		put_fmt(&buf, "}goto _vd%lld;", e);
		put_vl_label(&buf, "_vpf", exit);
		put_fmt(&buf, "_vpn%lld++;_vpr%lld=_vpn%lld<8?2:0;", e, e, e);
		if (back_to_fast) put_fmt(&buf, "_vr%lld=0;", e);
		put_vl_label(&buf, "_vps", exit);
	}
	vl_off++;
	Text *general = copy(value, child, frame, stack, index);
	vl_off--;
	/* the fast copy leaves at its first iteration when a site cache is still empty, so the general copy
	   goes back to it once, at the top of its next iteration, when one iteration has filled them */
	const char *top = "while(1){";
	if ((back_to_fast || poly) && text_find(general, 0, top) == 0) {
		put(&buf, top);
		if (poly) {
			/* one countdown for both fast copies keeps the general loop's check small */
			put_fmt(&buf, "if(_vpr%lld&&!--_vpr%lld){if(_vpn%lld<8&&", e, e, e);
			put_text(&buf, ready);
			put_fmt(&buf, ")goto _vp%lld;", e);
			if (back_to_fast) {
				put_fmt(&buf, "if(_vr%lld&&!", e);
				put_text(&buf, cold);
				put_fmt(&buf, ")goto _vt%lld;", e);
			}
			put(&buf, "}");
		} else if (back_to_fast) {
			char back[80];
			snprintf(back, sizeof(back), "if(_vr%lld&&!--_vr%lld&&!", (long long)exit, (long long)exit);
			put(&buf, back);
			put_text(&buf, cold);
			snprintf(back, sizeof(back), ")goto _vt%lld;", (long long)exit);
			put(&buf, back);
		}
		Text rest = text_slice(general, strlen(top), general->length - strlen(top));
		put_text(&buf, &rest);
	} else {
		put_text(&buf, general);
	}
	put_vl_label(&buf, "_vd", exit);
	put(&buf, "}");
	return emit_leave(emit_saved, finish(&buf));
}

/* Compile a while loop, with a fast copy and a versioned copy when each fits. */
static Text *compile_while (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	Buf *emit_saved = emit_sink;
	emit_sink = NULL;
	int hoisting = hoist_begin(frame);
	int64_t exit = vl_fits(frame, nodes_get(child, 1)) ? vl_counter++ : -1;
	loop_nest++;
	jump_target_push(1);
	lf_stack = stack;
	Text *code = compile_fast_loop(frame, vl_versions(exit, compile_while_copy, value, child, frame, stack, index));
	if (jump_target_n) jump_target_n--;
	loop_nest--;
	return emit_leave(emit_saved, hoisting ? hoist_end(code) : code);
}

/* Compile a for loop, with a fast copy and a versioned copy when each fits. */
static Text *compile_for (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	Buf *emit_saved = emit_sink;
	emit_sink = NULL;
	int hoisting = hoist_begin(frame);
	Node *first = nodes_get(child, 0);
	int64_t exit = first && first->props == token_separator && vl_fits(frame, nodes_get(child, 1)) ? vl_counter++ : -1;
	Buf buf = buf_new();
	put(&buf, "{");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_for_prologue(value, nodes_get(child, 0), frame, stack);emit_sink=emit_inner;}
	if (frame_has(nodes_get(child, 1), token_continue)) put(&buf, "i64 lfg=0;");
	loop_nest++;
	jump_target_push(1);
	put_text(&buf, vl_versions(exit, compile_for_copy, value, child, frame, stack, index));
	if (jump_target_n) jump_target_n--;
	loop_nest--;
	put(&buf, "}");
	lf_stack = stack;
	Text *code = compile_fast_loop(frame, finish(&buf));
	return emit_leave(emit_saved, hoisting ? hoist_end(code) : code);
}

/* Declare loop registers and run a C-style for header's initializers. */
static Text *compile_for_prologue (int64_t value, Node *child, Node *frame, int64_t stack) {
	node_req(child);
	if (child->props == token_for_in || child->props == token_for_of || child->props != token_separator) {
		return emit_done(text_ascii("i64 rsi=0;i64 rdi=0;p64 rbp=0;"));
	}
	Buf buf = buf_new();
	put(&buf, "i64 rsi=0;i64 rdi=0;p64 rbp=0;");
	NodeList *entries = nodes_req(child);
	for (size_t i = 0; i + 2 < entries->length; i++) {
		discard(entries->items[i]);
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, entries->items[i], frame, stack, (int64_t)i);emit_sink=emit_inner;}
	}
	return finish(&buf);
}

/* Run one for iteration: the condition, the body, and the step. */
static Text *compile_for_epilogue (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	Node *first = node_req(nodes_get(child, 0));
	if (first->props == token_for_in || first->props == token_for_of) {
		Buf buf = buf_new();
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, first, frame, stack, index);emit_sink=emit_inner;}
		put(&buf, "{");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, nodes_get(child, 1), frame, stack, index);emit_sink=emit_inner;}
		put(&buf, "}");
		return finish(&buf);
	}
	Buf buf = buf_new();
	int resumes = frame_has(nodes_get(child, 1), token_continue);
	if (resumes) {
		put(&buf, "if(lfg){");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_for_iteration(value, first, frame, stack, index);emit_sink=emit_inner;}
		put(&buf, "}lfg=1;");
	}
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_for_condition(value, first, frame, stack, index);emit_sink=emit_inner;}
	put(&buf, "{");
	Node *outer_body = loop_body;
	loop_body = nodes_get(child, 1);
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, nodes_get(child, 1), frame, stack, index);emit_sink=emit_inner;}
	loop_body = outer_body;
	put(&buf, "}");
	if (!resumes) {Buf *emit_inner=emit_sink;emit_sink=&buf;compile_for_iteration(value, first, frame, stack, index);emit_sink=emit_inner;}
	return finish(&buf);
}

/* Evaluate a for condition and break when it is false. */
static Text *compile_for_condition (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	Node *target = child;
	if (child->props == token_separator) {
		NodeList *entries = nodes_req(child);
		target = nodes_get(entries, (long)entries->length - 2);
	}
	Buf buf = buf_new();
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, target, frame, stack, index);emit_sink=emit_inner;}
	put(&buf, "i64 zfg=any_to_bit(rax,i64);if(!zfg)break;");
	return finish(&buf);
}

/* Compile the step of a C-style for, if the head has one. */
static Text *compile_for_iteration (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	if (child->props != token_separator) return emit_done(text_ascii(""));
	NodeList *entries = nodes_req(child);
	discard(nodes_get(entries, (long)entries->length - 1));
	return compile_dispatch(value, nodes_get(entries, (long)entries->length - 1), frame, stack, index);
}

static LabelOpen *label_find (Text *name) {
	for (int i = label_open_n - 1; i >= 0; i--) {
		if (label_open[i].name && name && text_equal(label_open[i].name, name)) return &label_open[i];
	}
	return NULL;
}

/* Jump to a label, leaving each enclosing try so finally still runs. */
static void put_label_jump (Buf *buf, LabelOpen *lab, int cont) {
	if (state_try_depth > lab->try_depth) {
		put(buf, "ljc=");
		put_i64(buf, lab->id * 2 + cont);
		put(buf, ";ljt=");
		put_i64(buf, lab->try_depth);
		put(buf, ";ally_longjmp(tj");
		put_i64(buf, state_try_depth);
		put(buf, ",2);");
	} else {
		put(buf, cont ? "goto _ljc" : "goto _ljb");
		put_i64(buf, lab->id);
		put(buf, ";");
	}
}

/* Unlabeled break or continue that leaves a try still runs finally. */
static void put_plain_jump (Buf *buf, int cont) {
	JumpTarget *target = jump_target_find(cont);
	if (target && state_try_depth > target->try_depth) {
		put(buf, "ljc=");
		put_i64(buf, cont ? 4 : 3);
		put(buf, ";ljt=");
		put_i64(buf, target->try_depth);
		put(buf, ";ally_longjmp(tj");
		put_i64(buf, state_try_depth);
		put(buf, cont ? ",4);" : ",3);");
	} else {
		put(buf, cont ? "continue;" : "break;");
	}
}

static int take_loop_pending (int64_t *out) {
	int n = loop_pending_n;
	for (int i = 0; i < n; i++) out[i] = loop_pending[i];
	loop_pending_n = 0;
	return n;
}

static void put_loop_continues (Buf *buf, int64_t *ids, int n, const char *suffix) {
	for (int i = 0; i < n; i++) {
		put(buf, "_ljc");
		put_i64(buf, ids[i]);
		if (suffix) put(buf, suffix);
		put(buf, ":;");
	}
}

/* Compile a labeled statement and place its break label after the body. */
static Text *compile_label (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	(void)value;
	Node *name = nodes_get(child, 0);
	Node *stmt = nodes_get(child, 1);
	int64_t id = ++label_serial;
	if (label_open_n < 64) {
		label_open[label_open_n].name = name ? name->child.str : NULL;
		label_open[label_open_n].id = id;
		label_open[label_open_n].try_depth = state_try_depth;
		label_open[label_open_n].loop = frame && frame->declared;
		label_open_n++;
	}
	int continuable = frame && frame->declared;
	if (continuable && loop_pending_n < 32) loop_pending[loop_pending_n++] = id;
	label_depth++;
	Buf buf = buf_new();
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, stmt, frame, stack, index);emit_sink=emit_inner;}
	label_depth--;
	if (continuable) {
		for (int i = 0; i < loop_pending_n; i++) {
			if (loop_pending[i] == id) {
				loop_pending[i] = loop_pending[--loop_pending_n];
				break;
			}
		}
	}
	put(&buf, "_ljb");
	put_i64(&buf, id);
	put(&buf, ":;");
	if (label_open_n) label_open_n--;
	return finish(&buf);
}

/* Compile an optional break value, then break. */
static Text *compile_break (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	Buf buf = buf_new();
	if (frame && frame->props == token_label) {
		Node *name = nodes_get(child, 0);
		LabelOpen *lab = name ? label_find(name->child.str) : NULL;
		put(&buf, "rax=null;");
		if (lab) put_label_jump(&buf, lab, 0);
		else put_plain_jump(&buf, 0);
		return finish(&buf);
	}
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, nodes_get(child, 0), frame, stack, index);emit_sink=emit_inner;}
	put_plain_jump(&buf, 0);
	return finish(&buf);
}

/* Compile an optional continue value, then continue. */
static Text *compile_continue (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	Buf buf = buf_new();
	if (frame && frame->props == token_label) {
		Node *name = nodes_get(child, 0);
		LabelOpen *lab = name ? label_find(name->child.str) : NULL;
		if (lab) put_label_jump(&buf, lab, 1);
		else put_plain_jump(&buf, 1);
		return finish(&buf);
	}
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, nodes_get(child, 0), frame, stack, index);emit_sink=emit_inner;}
	put_plain_jump(&buf, 1);
	return finish(&buf);
}

/* Compile a return value and return it, or jump to the inline-call exit. */
static Text *compile_return (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	Buf buf = buf_new();
	int saved = tail_here;
	tail_done = 0;
	if (inline_label < 0 && !state_try_depth && tail_fn) tail_here = 1;
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, nodes_get(child, 0), frame, stack, index);emit_sink=emit_inner;}
	tail_here = saved;
	if (tail_done) {
		tail_done = 0;
		return finish(&buf);
	}
	if (inline_label >= 0) {
		put(&buf, "goto _ie");
		put_i64(&buf, inline_label);
		put(&buf, ";");
	} else if (!state_function_depth && !state_try_depth) {
		put(&buf, "goto _mx;");
	} else {
		put(&buf, "return rax;");
	}
	return finish(&buf);
}

/* Compile a throw value and raise it. */
static Text *compile_throw (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	Buf buf = buf_new();
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, nodes_get(child, 0), frame, stack, index);emit_sink=emit_inner;}
	put(&buf, "ally_throw(rax);");
	return finish(&buf);
}

/* Make return inside a try longjmp to that try, or restore a plain return. */
static void put_try_return (Buf *buf, int64_t depth) {
	put(buf, "\n#undef return\n");
	if (depth) {
		put(buf, "#define return rcx=rax;ally_longjmp(tj");
		put_i64(buf, depth);
		put(buf, ",-1);\n");
	}
}

/* Compile a try with setjmp, then its catch or finally, and rethrow or return as needed. */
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
	put(&buf, "i64 tcr");
	put_i64(&buf, depth);
	put(&buf, "=call_recv_get();switch(ally_setjmp(tj");
	put_i64(&buf, depth);
	put(&buf, ")){case -1:tfg=-1;break;case 0:tfg=0;break;case 1:tfg=1;");
	if (label_live) put(&buf, "case 2:tfg=2;break;case 3:tfg=3;break;case 4:tfg=4;break;");
	put(&buf, "}if(tfg)call_recv_set(tcr");
	put_i64(&buf, depth);
	put(&buf, ");if(!tst){tst=1;if(!tfg){");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, nodes_get(child, 0), frame, stack, index);emit_sink=emit_inner;}
	put(&buf, "}}");
	if (catches) {
		put(&buf, "if(tst==1){tst=2;");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, handler, frame, stack, index);emit_sink=emit_inner;}
		put(&buf, "}");
	}
	state_try_depth--;
	put_try_return(&buf, depth - 1);
	put(&buf, "ally_jmp=tjp;");
	if (!catches) {Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, handler, frame, stack, index);emit_sink=emit_inner;}
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, nodes_get(child, 2), frame, stack, index);emit_sink=emit_inner;}
	if (label_live) {
		put(&buf, "if(tfg==2){if(ljt<");
		put_i64(&buf, state_try_depth);
		put(&buf, ")ally_longjmp(*ally_jmp,2);else switch(ljc){");
		for (int i = 0; i < label_open_n; i++) {
			put(&buf, "case ");
			put_i64(&buf, label_open[i].id * 2);
			put(&buf, ":goto _ljb");
			put_i64(&buf, label_open[i].id);
			put(&buf, ";");
			if (label_open[i].loop) {
				put(&buf, "case ");
				put_i64(&buf, label_open[i].id * 2 + 1);
				put(&buf, ":goto _ljc");
				put_i64(&buf, label_open[i].id);
				put(&buf, ";");
			}
		}
		put(&buf, "}}");
		put(&buf, "if(tfg==3){if(ljt<");
		put_i64(&buf, state_try_depth);
		put(&buf, ")ally_longjmp(*ally_jmp,3);else break;}");
		put(&buf, "if(tfg==4){if(ljt<");
		put_i64(&buf, state_try_depth);
		put(&buf, ")ally_longjmp(*ally_jmp,4);else continue;}");
	}
	put(&buf, "if(tfg>0)ally_throw(ally_err);if(tfg<0){rax=rcx;");
	if (!state_function_depth && state_main_return) put(&buf, "goto _mx;");
	else put(&buf, "return rax;");
	put(&buf, "}}");
	return finish(&buf);
}

/* Bind the thrown value when the try failed, then run the catch body. */
static Text *compile_catch (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	Buf buf = buf_new();
	put(&buf, "if(tfg>0){");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_catch_binding(value, nodes_get(child, 0), frame, stack, index);emit_sink=emit_inner;}
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_catch_body(value, nodes_get(child, 1), frame, stack, index);emit_sink=emit_inner;}
	put(&buf, "}");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, nodes_get(child, 2), frame, stack, index);emit_sink=emit_inner;}
	return finish(&buf);
}

/* Store the thrown value in the catch binding, using a default when the throw is null. */
static Text *compile_catch_binding (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	if (child && child->token == token_expression && child->props == token_assignment) {
		Buf buf = buf_new();
		put(&buf, "if(ally_err==null){");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, child, frame, stack, index);emit_sink=emit_inner;}
		put(&buf, "}else{rax=ally_err;");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, node_at(child, 0), frame, stack, index);emit_sink=emit_inner;}
		put(&buf, "}");
		return finish(&buf);
	}
	Buf buf = buf_new();
	put(&buf, "rax=ally_err;");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, child, frame, stack, index);emit_sink=emit_inner;}
	return finish(&buf);
}

/* Run a catch body, or only when its guard is true, and clear the throw flag. */
static Text *compile_catch_body (int64_t value, Node *child, Node *frame, int64_t stack, int64_t index) {
	Node *guard = NULL;
	if (child && child->props == token_if && child->child_kind == CHILD_NODES && child->child.nodes && child->child.nodes->length == 1) {
		guard = child->child.nodes->items[0];
	}
	if (guard && guard->child_kind == CHILD_NODES && guard->child.nodes && !nodes_get(guard->child.nodes, 2)) {
		Buf buf = buf_new();
		put(&buf, "{");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_children_prologue(child->value, child, stack, child->count);emit_sink=emit_inner;}
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, nodes_get(guard->child.nodes, 0), frame, stack, index);emit_sink=emit_inner;}
		put(&buf, "if(any_to_bit(rax,i64)){tfg=0;");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, nodes_get(guard->child.nodes, 1), frame, stack, index);emit_sink=emit_inner;}
		put(&buf, "}}");
		return finish(&buf);
	}
	Buf buf = buf_new();
	put(&buf, "tfg=0;");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, child, frame, stack, index);emit_sink=emit_inner;}
	return finish(&buf);
}

/* Compile the two parts of a finally clause. */
static Text *compile_finally (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	Buf buf = buf_new();
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, nodes_get(child, 0), frame, stack, index);emit_sink=emit_inner;}
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, nodes_get(child, 1), frame, stack, index);emit_sink=emit_inner;}
	return finish(&buf);
}

/* Load a module and bind the imported names. */
static Text *compile_imports (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	Buf *emit_saved = emit_sink;
	emit_sink = NULL;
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
			{Buf *emit_inner=emit_sink;emit_sink=&load;compile_dispatch(value, frame->module, frame, stack, index);emit_sink=emit_inner;}
		}
	}
	Buf buf = buf_new();
	put(&buf, "{");
	put_text(&buf, finish(&load));
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_imports_binding(value, nodes_get(child, 1), frame, stack);emit_sink=emit_inner;}
	put(&buf, "}");
	return emit_leave(emit_saved, finish(&buf));
}

/* Bind one imported name, or each named import, from the module in pbx. */
static Text *compile_imports_binding (int64_t value, Node *child, Node *frame, int64_t stack) {
	if (node_req(child)->token == token_identifier) {
		Buf buf = buf_new();
		put(&buf, "rax=*pbx;");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_identifier(value, child, frame, stack, child->index);emit_sink=emit_inner;}
		return finish(&buf);
	}
	Buf buf = buf_new();
	NodeList *entries = nodes_req(child);
	for (size_t i = 0; i < entries->length; i++) {
		Node *entry = node_req(entries->items[i]);
		put(&buf, "{p64 mod=any_to_obj(*pbx,1);");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_key(entry->child_kind == CHILD_STR ? entry->child.str : text_ascii(""));emit_sink=emit_inner;}
		put(&buf, "static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;");
		{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_identifier(value, entry, frame, stack, entry->index);emit_sink=emit_inner;}
		put(&buf, "}");
	}
	return finish(&buf);
}

/* Evaluate an export and store it when pbx names a slot. */
static Text *compile_export (int64_t value, NodeList *child, Node *frame, int64_t stack, int64_t index) {
	Buf buf = buf_new();
	put(&buf, "{");
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, nodes_get(child, 0), frame, stack, index);emit_sink=emit_inner;}
	{Buf *emit_inner=emit_sink;emit_sink=&buf;compile_dispatch(value, nodes_get(child, 1), frame, stack, index);emit_sink=emit_inner;}
	put(&buf, "if(pbx)*pbx=rax;}");
	return finish(&buf);
}

/* ------------------------------------------------------------------ assemble */

/* The globals and string objects, then main. linkage is "static " for one file, or "" when the
 * program is split into parts and other parts refer to them. */
static void put_shape_decls (Buf *buf, const char *linkage) {
	for (int i = 0; i < shape_count; i++) {
		put(buf, linkage);
		put(buf, "i64 _ls");
		put_i64(buf, shape_id[i]);
		put(buf, ";");
	}
}

/* Emit each interned string as a static character array and string object. */
static void put_strings (Buf *buf, const char *linkage) {
	for (size_t i = 0; state_strings && i < state_strings->length; i++) {
		put(buf, linkage);
		put(buf, "unsigned char _c");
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
		put(buf, ")-1),(i64)&fun_of_str};\n");
	}
}

/* Emit each compiled regex as its source, flags, bytecode and object. */
static void put_regexes (Buf *buf, const char *linkage) {
	for (size_t i = 0; state_regex_source && i < state_regex_source->length; i++) {
		put(buf, linkage);
		put(buf, "unsigned char _rc");
		put_i64(buf, (int64_t)i);
		put(buf, "[]=");
		put_raw_units(buf, state_regex_source->items[i]);
		put(buf, ";");
		put(buf, linkage);
		put(buf, "unsigned char _rk");
		put_i64(buf, (int64_t)i);
		put(buf, "[]=");
		put_raw_units(buf, state_regex_flags->items[i]);
		put(buf, ";");
		put(buf, linkage);
		put(buf, "i64 _rb");
		put_i64(buf, (int64_t)i);
		put(buf, "[]={");
		for (size_t k = 0; k < state_regex_code_len[i]; k++) {
			put_i64(buf, state_regex_code[i][k]);
			put(buf, ",");
		}
		put(buf, "0};\n");
		put(buf, linkage);
		put(buf, "i64 _rm");
		put_i64(buf, (int64_t)i);
		put(buf, "[]={");
		for (size_t k = 0; k < state_regex_meta_len[i]; k++) {
			put_i64(buf, state_regex_meta[i][k]);
			put(buf, ",");
		}
		put(buf, "0};\n");
		put(buf, linkage);
		put(buf, "i64 _r");
		put_i64(buf, (int64_t)i);
		put(buf, "[10]={(i64)_rc");
		put_i64(buf, (int64_t)i);
		put(buf, ",(i64)(sizeof(_rc");
		put_i64(buf, (int64_t)i);
		put(buf, ")-1),(i64)_rk");
		put_i64(buf, (int64_t)i);
		put(buf, ",(i64)(sizeof(_rk");
		put_i64(buf, (int64_t)i);
		put(buf, ")-1),(i64)_rb");
		put_i64(buf, (int64_t)i);
		put(buf, ",");
		put_i64(buf, (int64_t)state_regex_code_len[i]);
		put(buf, ",");
		put_i64(buf, state_regex_ncap[i]);
		put(buf, ",");
		put_i64(buf, state_regex_bits[i]);
		put(buf, ",");
		put_i64(buf, state_regex_nquant[i]);
		put(buf, ",(i64)_rm");
		put_i64(buf, (int64_t)i);
		put(buf, "};\n");
		put(buf, linkage);
		put(buf, "i64 _ri");
		put_i64(buf, (int64_t)i);
		put(buf, ";\n");
	}
}

/* Emit each proven static regex or object, with a heap-style header before the payload. */
static void put_statics (Buf *buf, const char *linkage) {
	static_setup = buf_new();
	for (int s = 0; s < stat_emit; s++) {
		if (!stat_node[s] || !stat_node[s]->statik) continue;
		put(buf, linkage);
		put(buf, "i64 _st");
		put_i64(buf, s);
		put(buf, "[");
		put_i64(buf, static_words(s));
		put(buf, "] __attribute__((section(\"__DATA,__allyst\"), aligned(16)));\n");
		if (stat_regex[s]) {
			put(&static_setup, "rex_static_fill(_st");
			put_i64(&static_setup, s);
			put(&static_setup, ",_r");
			put_i64(&static_setup, stat_rex[s] < 0 ? 0 : stat_rex[s]);
			put(&static_setup, ",str_to_any(_s");
			put_i64(&static_setup, stat_src[s] < 0 ? 0 : stat_src[s]);
			put(&static_setup, "),str_to_any(_s");
			put_i64(&static_setup, stat_flg[s] < 0 ? 0 : stat_flg[s]);
			put(&static_setup, "),str_to_any(_s");
			put_i64(&static_setup, stat_sk[s] < 0 ? 0 : stat_sk[s]);
			put(&static_setup, "),str_to_any(_s");
			put_i64(&static_setup, stat_fk[s] < 0 ? 0 : stat_fk[s]);
			put(&static_setup, "));");
		} else {
			put(&static_setup, "sub_static_obj(_st");
			put_i64(&static_setup, s);
			put(&static_setup, ",");
			put_i64(&static_setup, stat_nfields[s]);
			put(&static_setup, ");");
		}
	}
}

/* Declare static sites in a part that does not define them. */
static void put_static_externs (Buf *buf) {
	for (int s = 0; s < stat_emit; s++) {
		if (!stat_node[s] || !stat_node[s]->statik) continue;
		put(buf, "extern i64 _st");
		put_i64(buf, s);
		put(buf, "[");
		put_i64(buf, static_words(s));
		put(buf, "] __attribute__((section(\"__DATA,__allyst\"), aligned(16)));");
	}
}

/* Emit main, which sets the runtime pointers and runs the program body. */
static void put_main (Buf *buf, Text *body) {
	put(buf, "\n#include \"runtime-noinline.h\"\n");
	put(buf, "int main(int argc, char** argv){");
	if (!state_try) put(buf, local_registers);
	if (label_live) put(buf, "i64 ljc=0;i64 ljt=0;");
	put(buf, "_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+");
	put_i64(buf, state_count);
	put(buf, ";");
	put_text(buf, &(Text){.length = shape_setup.length, .bytes = shape_setup.bytes});
	put_text(buf, &(Text){.length = static_setup.length, .bytes = static_setup.bytes});
	put(buf, "do{");
	put_text(buf, body);
	put(buf, "}while(0);");
	if (state_main_return) put(buf, "_mx:;");
	put(buf, "ally_loop_drain();return 0;}");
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
		put_regexes(&buf, "");
		put_statics(&buf, "");
		put_scalars(&buf, "");
		put_shape_decls(&buf, "");
	} else {
		for (size_t i = 0; state_strings && i < state_strings->length; i++) {
			put(&buf, "extern i64 _s");
			put_i64(&buf, (int64_t)i);
			put(&buf, "[4];");
		}
		for (size_t i = 0; state_regex_source && i < state_regex_source->length; i++) {
			put(&buf, "extern i64 _r");
			put_i64(&buf, (int64_t)i);
			put(&buf, "[10];");
			put(&buf, "extern i64 _ri");
			put_i64(&buf, (int64_t)i);
			put(&buf, ";");
		}
		put(&buf, "\n");
		put_static_externs(&buf);
		put_scalar_externs(&buf);
		put_shape_decls(&buf, "extern ");
	}
	for (size_t i = 0; i < state_stack->length; i++) {
		put(&buf, "i64 fun");
		put_i64(&buf, (int64_t)i);
		put(&buf, "(i64,p64,p64);i64 fun");
		put_i64(&buf, (int64_t)i);
		put(&buf, "_i(i64,p64,p64);");
	}
	for (int d = 0; d < direct_count; d++) {
		put(&buf, "i64 fun");
		put_i64(&buf, direct_name[d]);
		put(&buf, "_ri(i64,p64,p64);");
	}
	put(&buf, "\n");
	for (size_t i = 0; i < state_stack->length; i++) {
		if (part_of_function(i, parts) != part) continue;
		Text *body = state_stack->items[i];
		/* "static i64 funN" entries become external so other parts can call the wrapper and the tail body */
		Buf exported = buf_new();
		for (size_t k = 0; k < body->length; k++) {
			if (k + 14 <= body->length && text_ch(body, k) == 's' && text_ch(body, k + 1) == 't' && text_ch(body, k + 2) == 'a'
					&& text_ch(body, k + 3) == 't' && text_ch(body, k + 4) == 'i' && text_ch(body, k + 5) == 'c'
					&& text_ch(body, k + 6) == ' ' && text_ch(body, k + 7) == 'i' && text_ch(body, k + 8) == '6'
					&& text_ch(body, k + 9) == '4' && text_ch(body, k + 10) == ' ' && text_ch(body, k + 11) == 'f'
					&& text_ch(body, k + 12) == 'u' && text_ch(body, k + 13) == 'n') k += 7;
			char one[2] = {(char)text_ch(body, k), 0};
			put(&exported, one);
		}
		put_text(&buf, finish(&exported));
	}
	if (part == 0) put_main(&buf, state_body);
	return finish(&buf);
}

/* Assemble one C file: runtime, strings, regexes, functions and main. */
static Text *compile_assemble (Text *body) {
	Buf buf = buf_new();
	put(&buf, "#include \"runtime.h\"\nstatic i64 _re[");
	put_i64(&buf, state_files->length ? (int64_t)state_files->length : 1);
	put(&buf, "];\nstatic i64 _rs[8388608];\n");
	put_strings(&buf, "static ");
	put_regexes(&buf, "static ");
	put_statics(&buf, "static ");
	put_scalars(&buf, "static ");
	for (size_t i = 0; i < state_stack->length; i++) {
		put(&buf, "static i64 fun");
		put_i64(&buf, (int64_t)i);
		put(&buf, "(i64,p64,p64);static i64 fun");
		put_i64(&buf, (int64_t)i);
		put(&buf, "_i(i64,p64,p64);");
	}
	for (int d = 0; d < direct_count; d++) {
		put(&buf, "static i64 fun");
		put_i64(&buf, direct_name[d]);
		put(&buf, "_r(i64,p64,p64);static i64 fun");
		put_i64(&buf, direct_name[d]);
		put(&buf, "_ri(i64,p64,p64);");
	}
	put_text(&buf, finish(&fast_statics));
	put_shape_decls(&buf, "static ");
	for (size_t i = 0; i < state_stack->length; i++) {
		put_text(&buf, state_stack->items[i]);
	}
	put_main(&buf, body);
	return finish(&buf);
}
