/* Certified float and independent-loop parallelization.
   Included from compiler.c after the loop helpers it uses. The paths key off program
   structure only: a renamed copy of the same logic takes the same path. */

static Node *cf_core (Node *n) {
	while (n && n->token == token_subroutine && n->child_kind == CHILD_NODES && n->child.nodes
			&& n->child.nodes->length == 1 && n->child.nodes->items[0]
			&& n->child.nodes->items[0]->token == token_statement)
		n = n->child.nodes->items[0];
	return n;
}

static Node *cf_unwrap_expr (Node *n) {
	while (n && n->token == token_expression && n->value != token_operator && n->child_kind == CHILD_NODES
			&& n->child.nodes && n->child.nodes->length == 1)
		n = n->child.nodes->items[0];
	return n;
}

static int cf_num_expr (Node *n) {
	n = cf_unwrap_expr(n);
	if (!n) return 0;
	if (n->token == token_literal) return n->value == token_number && n->literal_exact == 1;
	if (n->token == token_identifier) return n->declared != token_integer && n->declared != token_float;
	if (n->token != token_expression || n->value != token_operator || n->child_kind != CHILD_NODES || !n->child.nodes) return 0;
	if (n->props == token_subtract && n->child.nodes->length == 1) return cf_num_expr(n->child.nodes->items[0]);
	if (n->props != token_addition && n->props != token_subtract && n->props != token_multiply && n->props != token_division) return 0;
	return n->child.nodes->length == 2 && cf_num_expr(n->child.nodes->items[0]) && cf_num_expr(n->child.nodes->items[1]);
}

static int cf_compare_expr (Node *n) {
	n = cf_unwrap_expr(n);
	if (!n || n->token != token_expression || n->value != token_operator || !n->child.nodes || n->child.nodes->length != 2) return 0;
	if (n->props == token_logical_and || n->props == token_logical_or)
		return cf_compare_expr(n->child.nodes->items[0]) && cf_compare_expr(n->child.nodes->items[1]);
	if (!lf_compare(n->props) || n->props == token_compare || n->props == token_uncompare) return 0;
	return cf_num_expr(n->child.nodes->items[0]) && cf_num_expr(n->child.nodes->items[1]);
}

static int cf_assign_num (Node *n) {
	n = cf_unwrap_expr(n);
	if (!n || n->token != token_expression || n->value != token_operator || !n->child.nodes) return 0;
	Node *lhs = nodes_get(n->child.nodes, 0);
	if (!lhs || lhs->token != token_identifier || lhs->declared == token_integer || lhs->declared == token_float) return 0;
	if (n->props == token_increment || n->props == token_decrement) return 1;
	if (n->props == token_assignment || n->props == token_initialize) return cf_num_expr(nodes_get(n->child.nodes, 1));
	if (n->props == token_assignment_addition || n->props == token_assignment_subtract
			|| n->props == token_assignment_multiply || n->props == token_assignment_division)
		return cf_num_expr(nodes_get(n->child.nodes, 1));
	return 0;
}

static int cf_while_ok (Node *n) {
	n = cf_core(n);
	if (!n || n->token != token_statement || n->value != token_while || !n->child.nodes || n->child.nodes->length < 2) return 0;
	if (!cf_compare_expr(n->child.nodes->items[0])) return 0;
	Node *body = cf_core(n->child.nodes->items[1]);
	if (!body || body->token != token_subroutine || !body->child.nodes) return 0;
	for (size_t i = 0; i < body->child.nodes->length; i++) if (!cf_assign_num(body->child.nodes->items[i])) return 0;
	return body->child.nodes->length > 0;
}

#define CF_NAMES 24
static Text *cf_slot[CF_NAMES];
static Text *cf_name[CF_NAMES];
static int cf_shadow[CF_NAMES];
static int cf_written[CF_NAMES];
static int cf_n;

static int cf_find_name (Text *name) {
	for (int i = 0; i < cf_n; i++) if (text_equal(cf_name[i], name)) return i;
	return -1;
}

static int cf_add_id (Node *id, Node *frame) {
	if (!id || id->token != token_identifier || !id->child.str) return -1;
	int at = cf_find_name(id->child.str);
	if (at >= 0) return at;
	int64_t frame_name = 0;
	Text *slot = lf_slot(id, frame, &frame_name);
	if (!slot || cf_n == CF_NAMES) return -1;
	cf_name[cf_n] = id->child.str;
	cf_slot[cf_n] = slot;
	cf_shadow[cf_n] = 0;
	cf_written[cf_n] = 0;
	return cf_n++;
}

static void cf_walk_ids (Node *n, Node *frame, int mark_write) {
	if (!n) return;
	if (n->token == token_identifier) {
		cf_add_id(n, frame);
		return;
	}
	if (n->token == token_expression && n->value == token_operator && n->child_kind == CHILD_NODES && n->child.nodes) {
		Node *lhs = nodes_get(n->child.nodes, 0);
		int writes = n->props == token_assignment || n->props == token_initialize || n->props == token_increment
			|| n->props == token_decrement || n->props == token_assignment_addition || n->props == token_assignment_subtract
			|| n->props == token_assignment_multiply || n->props == token_assignment_division
			|| n->props == token_assignment_bitwise_or || n->props == token_assignment_bitwise_and
			|| n->props == token_shift_arithmetic_right || n->props == token_assignment_shift_arithmetic_right;
		if (writes && lhs && lhs->token == token_identifier) {
			int at = cf_add_id(lhs, frame);
			if (at >= 0 && mark_write) cf_written[at] = 1;
			if (n->child.nodes->length > 1) cf_walk_ids(n->child.nodes->items[1], frame, 0);
			return;
		}
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes)
		for (size_t i = 0; i < n->child.nodes->length; i++) cf_walk_ids(n->child.nodes->items[i], frame, mark_write);
}

static int cf_mentions_shadow (Node *n) {
	if (!n) return 0;
	if (n->token == token_identifier && n->child.str) {
		int at = cf_find_name(n->child.str);
		if (at >= 0 && cf_shadow[at]) return 1;
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes)
		for (size_t i = 0; i < n->child.nodes->length; i++) if (cf_mentions_shadow(n->child.nodes->items[i])) return 1;
	return 0;
}

static int cf_exact_expr (Node *n) {
	n = cf_unwrap_expr(n);
	if (!n) return 0;
	if (n->token == token_literal) return n->value == token_number && n->literal_exact == 1;
	if (n->token == token_identifier) {
		int at = n->child.str ? cf_find_name(n->child.str) : -1;
		return at < 0 || !cf_shadow[at];
	}
	if (n->token != token_expression || n->value != token_operator || !n->child.nodes) return 0;
	if (cf_mentions_shadow(n)) return 0;
	return 1;
}

static int cf_consumer_if (Node *n) {
	n = cf_core(n);
	if (!n || n->token != token_statement || n->value != token_if || !n->child.nodes || n->child.nodes->length < 2) return 0;
	if (n->child.nodes->length > 2 && nodes_get(n->child.nodes, 2)) return 0;
	Node *cond = n->child.nodes->items[0];
	if (!cf_compare_expr(cond) && !cf_exact_expr(cond)) return 0;
	Node *body = cf_core(n->child.nodes->items[1]);
	if (!body || !body->child.nodes) return 0;
	for (size_t i = 0; i < body->child.nodes->length; i++) {
		Node *s = cf_unwrap_expr(body->child.nodes->items[i]);
		if (!s || s->token != token_expression || s->value != token_operator || !s->child.nodes) return 0;
		Node *lhs = nodes_get(s->child.nodes, 0);
		if (!lhs || lhs->token != token_identifier) return 0;
		int at = lhs->child.str ? cf_find_name(lhs->child.str) : -1;
		if (at >= 0 && cf_shadow[at]) return 0;
		if (s->child.nodes->length > 1 && cf_mentions_shadow(s->child.nodes->items[1])) return 0;
	}
	return 1;
}

static int cf_read_before_write (Node *n, int *seen_write) {
	if (!n) return 0;
	if (n->token == token_expression && n->value == token_operator && n->child_kind == CHILD_NODES && n->child.nodes) {
		Node *lhs = nodes_get(n->child.nodes, 0);
		int writes = n->props == token_assignment || n->props == token_initialize;
		if (n->child.nodes->length > 1 && cf_read_before_write(n->child.nodes->items[1], seen_write)) return 1;
		if (writes && lhs && lhs->token == token_identifier && lhs->child.str) {
			int at = cf_find_name(lhs->child.str);
			if (at >= 0 && cf_shadow[at]) seen_write[at] = 1;
			return 0;
		}
	}
	if (n->token == token_identifier && n->child.str) {
		int at = cf_find_name(n->child.str);
		if (at >= 0 && cf_shadow[at] && !seen_write[at]) return 1;
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes)
		for (size_t i = 0; i < n->child.nodes->length; i++) if (cf_read_before_write(n->child.nodes->items[i], seen_write)) return 1;
	return 0;
}

static void cf_put_slot (Buf *buf, int at) { put_text(buf, cf_slot[at]); }

static void cf_emit_num (Buf *buf, Node *n, Node *frame) {
	n = cf_unwrap_expr(n);
	if (n->token == token_literal) {
		put(buf, "cf_dec(any_to_dec(");
		put_i64(buf, n->literal_coef);
		put(buf, ",");
		put_i64(buf, n->props);
		put(buf, "))");
		return;
	}
	if (n->token == token_identifier) {
		int at = cf_add_id(n, frame);
		put(buf, "_cfv");
		put_i64(buf, at);
		return;
	}
	if (n->props == token_subtract && n->child.nodes->length == 1) {
		put(buf, "cf_neg(");
		cf_emit_num(buf, n->child.nodes->items[0], frame);
		put(buf, ")");
		return;
	}
	const char *fn = n->props == token_addition ? "cf_add" : n->props == token_subtract ? "cf_sub"
		: n->props == token_multiply ? "cf_mul" : "cf_div";
	put(buf, fn);
	put(buf, "(");
	cf_emit_num(buf, n->child.nodes->items[0], frame);
	put(buf, ",");
	cf_emit_num(buf, n->child.nodes->items[1], frame);
	put(buf, ")");
}

static void cf_emit_cmp (Buf *buf, Node *n, Node *frame);

/* C treats -1 as true, so each comparison is checked before it is combined. */
static void cf_emit_loop_cond (Buf *buf, Node *n, Node *frame) {
	n = cf_unwrap_expr(n);
	if (n->props == token_logical_and) {
		cf_emit_loop_cond(buf, n->child.nodes->items[0], frame);
		cf_emit_loop_cond(buf, n->child.nodes->items[1], frame);
		return;
	}
	if (n->props == token_logical_or) {
		put(buf, "{int _cfl=");
		cf_emit_cmp(buf, n->child.nodes->items[0], frame);
		put(buf, ",_cfr=");
		cf_emit_cmp(buf, n->child.nodes->items[1], frame);
		put(buf, ";if(_cfl<0||_cfr<0){_cfok=0;break;}if(!_cfl&&!_cfr)break;}");
		return;
	}
	put(buf, "{int _cfc=");
	cf_emit_cmp(buf, n, frame);
	put(buf, ";if(_cfc<0){_cfok=0;break;}if(!_cfc)break;}");
}

static void cf_emit_cmp (Buf *buf, Node *n, Node *frame) {
	n = cf_unwrap_expr(n);
	if (n->props == token_logical_and || n->props == token_logical_or) {
		put(buf, "(");
		cf_emit_cmp(buf, n->child.nodes->items[0], frame);
		put(buf, n->props == token_logical_and ? "&&" : "||");
		cf_emit_cmp(buf, n->child.nodes->items[1], frame);
		put(buf, ")");
		return;
	}
	const char *fn = n->props == token_less_than ? "cf_lt" : n->props == token_equal_less_than ? "cf_le"
		: n->props == token_greater_than ? "cf_gt" : "cf_ge";
	put(buf, fn);
	put(buf, "(");
	cf_emit_num(buf, n->child.nodes->items[0], frame);
	put(buf, ",");
	cf_emit_num(buf, n->child.nodes->items[1], frame);
	put(buf, ")");
}

/* decimal expression on exact locals, using the inlined runtime operators */
static void cf_emit_exact (Buf *buf, Node *n, Node *frame) {
	n = cf_unwrap_expr(n);
	if (!n) { put(buf, "0"); return; }
	if (n->token == token_literal) {
		put(buf, "any_to_dec(");
		put_i64(buf, n->literal_coef);
		put(buf, ",");
		put_i64(buf, n->props);
		put(buf, ")");
		return;
	}
	if (n->token == token_identifier) {
		int at = cf_add_id(n, frame);
		if (at >= 0) cf_put_slot(buf, at);
		else put(buf, "0");
		return;
	}
	if (n->token != token_expression || n->value != token_operator || !n->child.nodes) { put(buf, "0"); return; }
	const char *op = lf_operator(n->props);
	if (!op || n->child.nodes->length < 2) { put(buf, "0"); return; }
	put(buf, op);
	put(buf, "(");
	cf_emit_exact(buf, n->child.nodes->items[0], frame);
	put(buf, ",");
	cf_emit_exact(buf, n->child.nodes->items[1], frame);
	put(buf, ")");
}

static void cf_emit_assign_num (Buf *buf, Node *n, Node *frame) {
	n = cf_unwrap_expr(n);
	Node *lhs = n->child.nodes->items[0];
	int at = cf_add_id(lhs, frame);
	put(buf, "_cfv");
	put_i64(buf, at);
	put(buf, "=");
	if (n->props == token_increment || n->props == token_decrement) {
		put(buf, n->props == token_increment ? "cf_add(_cfv" : "cf_sub(_cfv");
		put_i64(buf, at);
		put(buf, ",cf_dec(any_to_dec(1,0)))");
	} else if (n->props == token_assignment_addition || n->props == token_assignment_subtract
			|| n->props == token_assignment_multiply || n->props == token_assignment_division) {
		const char *fn = n->props == token_assignment_addition ? "cf_add" : n->props == token_assignment_subtract ? "cf_sub"
			: n->props == token_assignment_multiply ? "cf_mul" : "cf_div";
		put(buf, fn);
		put(buf, "(_cfv");
		put_i64(buf, at);
		put(buf, ",");
		cf_emit_num(buf, n->child.nodes->items[1], frame);
		put(buf, ")");
	} else cf_emit_num(buf, n->child.nodes->items[1], frame);
	put(buf, ";");
}

static void cf_emit_consumer (Buf *buf, Node *n, Node *frame) {
	n = cf_core(n);
	put(buf, "if(");
	Node *cond = n->child.nodes->items[0];
	if (cf_mentions_shadow(cond)) {
		put(buf, "({int _cfc=");
		cf_emit_cmp(buf, cond, frame);
		put(buf, ";if(_cfc<0)_cfok=0;_cfc>0;})");
	} else {
		cf_emit_exact(buf, cond, frame);
	}
	put(buf, "){");
	Node *body = cf_core(n->child.nodes->items[1]);
	for (size_t i = 0; i < body->child.nodes->length; i++) {
		Node *s = cf_unwrap_expr(body->child.nodes->items[i]);
		Node *lhs = s->child.nodes->items[0];
		int at = cf_add_id(lhs, frame);
		cf_put_slot(buf, at);
		put(buf, "=");
		if (s->props == token_increment || s->props == token_decrement) {
			put(buf, s->props == token_increment ? "any_to_add(" : "any_to_sub(");
			cf_put_slot(buf, at);
			put(buf, ",any_to_dec(1,0))");
		} else if (s->props == token_assignment || s->props == token_initialize) {
			cf_emit_exact(buf, s->child.nodes->items[1], frame);
		} else {
			const char *op = lf_operator(s->props == token_assignment_bitwise_or ? token_bitwise_or
				: s->props == token_assignment_addition ? token_addition
				: s->props == token_assignment_subtract ? token_subtract
				: s->props == token_assignment_multiply ? token_multiply
				: s->props == token_assignment_bitwise_and ? token_bitwise_and
				: token_addition);
			put(buf, op);
			put(buf, "(");
			cf_put_slot(buf, at);
			put(buf, ",");
			cf_emit_exact(buf, s->child.nodes->items[1], frame);
			put(buf, ")");
		}
		put(buf, ";");
	}
	put(buf, "}");
}

static size_t cf_region (Buf *buf, NodeList *entries, size_t at, Node *block, int64_t value, int64_t stack, int in_loop) {
	if (!entries || at >= entries->length || !cf_while_ok(entries->items[at])) return 0;
	cf_n = 0;
	Node *loop = cf_core(entries->items[at]);
	cf_walk_ids(loop, block, 1);
	for (int k = 0; k < cf_n; k++) if (cf_written[k]) cf_shadow[k] = 1;
	size_t end = at + 1;
	while (end < entries->length && cf_consumer_if(entries->items[end])) {
		cf_walk_ids(entries->items[end], block, 1);
		end++;
	}
	if (end == at + 1) return 0;
	int shadows = 0;
	for (int k = 0; k < cf_n; k++) shadows += cf_shadow[k];
	if (!shadows) return 0;
	for (size_t i = end; i < entries->length; i++) if (cf_mentions_shadow(entries->items[i])) return 0;
	if (in_loop) {
		int seen[CF_NAMES];
		memset(seen, 0, sizeof seen);
		for (size_t i = 0; i < at; i++) cf_read_before_write(entries->items[i], seen);
		for (size_t i = 0; i < at; i++) if (cf_read_before_write(entries->items[i], seen)) return 0;
	}
	for (int k = 0; k < cf_n; k++) if (!cf_slot[k]) return 0;

	put(buf, "{int _cfok=1;");
	for (int k = 0; k < cf_n; k++) {
		put(buf, "i64 _cfs");
		put_i64(buf, k);
		put(buf, "=");
		cf_put_slot(buf, k);
		put(buf, ";");
		put(buf, "if((signed char)");
		cf_put_slot(buf, k);
		put(buf, "==-128)_cfok=0;");
		put(buf, "cfv _cfv");
		put_i64(buf, k);
		put(buf, "=cf_dec(");
		cf_put_slot(buf, k);
		put(buf, ");");
	}
	put(buf, "if(_cfok){");
	Node *body = cf_core(loop->child.nodes->items[1]);
	put(buf, "while(_cfok){");
	cf_emit_loop_cond(buf, loop->child.nodes->items[0], block);
	for (size_t i = 0; i < body->child.nodes->length; i++) cf_emit_assign_num(buf, body->child.nodes->items[i], block);
	put(buf, "}");
	for (size_t i = at + 1; i < end; i++) cf_emit_consumer(buf, entries->items[i], block);
	put(buf, "}");
	/* shadows stay unobserved; restore them so a later collection never sees a stale slot.
	   exact locals written by a consumer keep the certified updates. */
	put(buf, "if(_cfok){");
	for (int k = 0; k < cf_n; k++) if (cf_shadow[k]) {
		cf_put_slot(buf, k);
		put(buf, "=_cfs");
		put_i64(buf, k);
		put(buf, ";");
	}
	put(buf, "}else{");
	for (int k = 0; k < cf_n; k++) {
		cf_put_slot(buf, k);
		put(buf, "=_cfs");
		put_i64(buf, k);
		put(buf, ";");
	}
	cf_plain_fallback = 1;
	for (size_t i = at; i < end; i++) {
		if (in_loop || i + 1 < entries->length) discard(entries->items[i]);
		put(buf, "{");
		put_text(buf, compile_dispatch(value, entries->items[i], block, stack, (int64_t)i));
		put(buf, "}");
	}
	cf_plain_fallback = 0;
	put(buf, "}");
	put(buf, "}");
	(void)block;
	return end - at;
}

/* ------------------------------------------------------------------ whole numeric program

   A program whose only observation is one numeric print, and whose other statements are decimal
   arithmetic, arrays, and calls to its own functions, can run in certified float. Independent
   iterations of a counted loop run in parallel. Any bound that cannot prove the printed text falls
   back to the decimal program. */

#define CP_NAMES 64
#define CP_FUNS 16
static Text *cp_name[CP_NAMES];
static int cp_array[CP_NAMES];
static int cp_n;
static Node *cp_fun[CP_FUNS];
static Text *cp_fun_name[CP_FUNS];
static int cp_nf;
static int cp_prints;
static int cp_bad;
static int64_t cp_par;

static int cp_id (Node *n) {
	if (!n || n->token != token_identifier || !n->child.str) return -1;
	for (int i = 0; i < cp_n; i++) if (text_equal(cp_name[i], n->child.str)) return i;
	if (cp_n == CP_NAMES) { cp_bad = 1; return -1; }
	cp_name[cp_n] = n->child.str;
	cp_array[cp_n] = 0;
	return cp_n++;
}

static int cp_fun_of (Node *n) {
	if (!n || n->token != token_identifier || !n->child.str) return -1;
	for (int i = 0; i < cp_nf; i++) if (text_equal(cp_fun_name[i], n->child.str)) return i;
	return -1;
}

static Node *cp_call_prop (Node *n, const char *obj, const char *prop) {
	n = cf_unwrap_expr(n);
	if (!n || n->token != token_expression || n->props != token_expression || !n->child.nodes || n->child.nodes->length < 2) return NULL;
	Node *callee = n->child.nodes->items[0];
	if (!callee || callee->token != token_expression || callee->props != token_properties || !callee->child.nodes) return NULL;
	Node *a = callee->child.nodes->items[0], *b = nodes_get(callee->child.nodes, 1);
	if (!a || a->token != token_identifier || !b || b->token != token_identifier) return NULL;
	if (!text_eq(a->child.str, obj) || !text_eq(b->child.str, prop)) return NULL;
	return n->child.nodes->items[1];
}

static int cp_is_print (Node *n) { return cp_call_prop(n, "console", "print") != NULL; }

static int cp_fixed_digits (Node *n, Node **value) {
	n = cf_unwrap_expr(n);
	if (!n || n->token != token_expression || n->props != token_expression || !n->child.nodes) return -1;
	Node *callee = n->child.nodes->items[0];
	Node *args = nodes_get(n->child.nodes, 1);
	if (!callee || callee->token != token_method || !callee->child.str || !text_eq(callee->child.str, "toFixed")) return -1;
	if (!args || !args->child.nodes || args->child.nodes->length != 2) return -1;
	Node *d = cf_unwrap_expr(args->child.nodes->items[1]);
	if (!d || d->token != token_literal || d->literal_exact != 1 || d->props != 0) return -1;
	*value = args->child.nodes->items[0];
	return (int)d->literal_coef;
}

static Node *cp_sqrt_arg (Node *n) {
	Node *args = cp_call_prop(n, "math", "sqrt");
	if (!args || !args->child.nodes || args->child.nodes->length != 1) return NULL;
	return args->child.nodes->items[0];
}

static int cp_expr_ok (Node *n);

static int cp_args_ok (Node *args) {
	if (!args || !args->child.nodes) return 0;
	for (size_t i = 0; i < args->child.nodes->length; i++) if (!cp_expr_ok(args->child.nodes->items[i])) return 0;
	return 1;
}

static int cp_expr_ok (Node *n) {
	n = cf_unwrap_expr(n);
	if (!n || cp_bad) return 0;
	if (n->token == token_literal) return n->value == token_number && n->literal_exact == 1;
	if (n->token == token_identifier) return cp_id(n) >= 0;
	if (n->token == token_membership) return 1;
	if (n->token != token_expression || n->child_kind != CHILD_NODES || !n->child.nodes) return 0;
	if (n->value != token_operator) return n->child.nodes->length == 1 && cp_expr_ok(n->child.nodes->items[0]);
	if (n->props == token_membership) {
		Node *a = n->child.nodes->items[0];
		int id = a && a->token == token_identifier ? cp_id(a) : -1;
		if (id >= 0) cp_array[id] = 1;
		return id >= 0 && n->child.nodes->length == 2 && cp_expr_ok(n->child.nodes->items[1]);
	}
	if (n->props == token_expression) {
		if (cp_sqrt_arg(n)) return cp_expr_ok(cp_sqrt_arg(n));
		Node *fixed = NULL;
		if (cp_fixed_digits(n, &fixed) >= 0) return cp_expr_ok(fixed);
		Node *callee = n->child.nodes->items[0];
		Node *args = nodes_get(n->child.nodes, 1);
		if (callee && callee->token == token_identifier && cp_fun_of(callee) >= 0) return cp_args_ok(args);
		return 0;
	}
	if (n->props == token_subtract && n->child.nodes->length == 1) return cp_expr_ok(n->child.nodes->items[0]);
	if (n->props == token_addition || n->props == token_subtract || n->props == token_multiply || n->props == token_division)
		return n->child.nodes->length == 2 && cp_expr_ok(n->child.nodes->items[0]) && cp_expr_ok(n->child.nodes->items[1]);
	if (n->props == token_logical_and || n->props == token_logical_or)
		return n->child.nodes->length == 2 && cp_expr_ok(n->child.nodes->items[0]) && cp_expr_ok(n->child.nodes->items[1]);
	if (lf_compare(n->props) && n->props != token_compare && n->props != token_uncompare)
		return n->child.nodes->length == 2 && cp_expr_ok(n->child.nodes->items[0]) && cp_expr_ok(n->child.nodes->items[1]);
	return 0;
}

static int cp_empty_array (Node *n) {
	n = cf_unwrap_expr(n);
	return n && n->token == token_membership && n->child.nodes && n->child.nodes->length == 0;
}

static int cp_stmt_ok (Node *n);

static int cp_body_ok (Node *body) {
	body = cf_core(body);
	if (!body) return 0;
	if (body->token == token_expression && body->child.nodes && body->child.nodes->length == 1) {
		Node *ch = body->child.nodes->items[0];
		return cp_body_ok(ch);
	}
	if (body->token == token_expression && body->child.nodes) {
		for (size_t i = 0; i < body->child.nodes->length; i++) if (!cp_stmt_ok(body->child.nodes->items[i])) return 0;
		return 1;
	}
	if (body->token != token_subroutine || !body->child.nodes) return cp_stmt_ok(body);
	for (size_t i = 0; i < body->child.nodes->length; i++) if (!cp_stmt_ok(body->child.nodes->items[i])) {
		return 0;
	}
	return 1;
}

static int cp_stmt_ok (Node *n) {
	if (!n || cp_bad) return 0;
	if (n->token == token_subroutine || (n->token == token_expression && n->value != token_operator)) return cp_body_ok(n);
	Node *core = cf_core(n);
	if (core && core->token == token_statement && core->value == token_import) return 1;
	if (core && core->token == token_statement && core->value == token_return) {
		Node *v = core->child.nodes && core->child.nodes->length ? core->child.nodes->items[0] : NULL;
		return !v || cp_expr_ok(v);
	}
	if (core && core->token == token_statement && core->value == token_if) {
		if (!core->child.nodes || core->child.nodes->length < 2 || nodes_get(core->child.nodes, 2)) return 0;
		return cp_expr_ok(core->child.nodes->items[0]) && cp_body_ok(core->child.nodes->items[1]);
	}
	if (core && core->token == token_statement && core->value == token_for) {
		if (!core->child.nodes || core->child.nodes->length < 2) return 0;
		Node *head = core->child.nodes->items[0];
		if (!head || !head->child.nodes || head->child.nodes->length != 3) {
			return 0;
		}
		return cp_stmt_ok(head->child.nodes->items[0]) && cp_expr_ok(head->child.nodes->items[1])
			&& cp_stmt_ok(head->child.nodes->items[2]) && cp_body_ok(core->child.nodes->items[1]);
	}
	if (core && core->token == token_statement && core->value == token_while) {
		if (!core->child.nodes || core->child.nodes->length < 2) return 0;
		return cp_expr_ok(core->child.nodes->items[0]) && cp_body_ok(core->child.nodes->items[1]);
	}
	n = cf_unwrap_expr(n);
	if (cp_is_print(n)) {
		cp_prints++;
		Node *args = cp_call_prop(n, "console", "print");
		return args && args->child.nodes && args->child.nodes->length == 1 && cp_expr_ok(args->child.nodes->items[0]);
	}
	if (n && n->token == token_expression && n->props == token_expression) {
		Node *callee = n->child.nodes ? n->child.nodes->items[0] : NULL;
		if (callee && callee->token == token_identifier && cp_fun_of(callee) >= 0)
			return cp_args_ok(nodes_get(n->child.nodes, 1));
		return 0;
	}
	if (!n || n->token != token_expression || n->value != token_operator || !n->child.nodes) return 0;
	Node *lhs = nodes_get(n->child.nodes, 0);
	if (n->props == token_assignment || n->props == token_initialize) {
		if (lhs && lhs->token == token_identifier) {
			int id = cp_id(lhs);
			Node *rhs = nodes_get(n->child.nodes, 1);
			if (cp_empty_array(rhs)) { if (id >= 0) cp_array[id] = 1; return 1; }
			if (rhs && rhs->token == token_literal && rhs->value == token_function) return 1;
			return id >= 0 && cp_expr_ok(rhs);
		}
		if (lhs && lhs->token == token_expression && (lhs->props == token_membership || lhs->props == token_assignment_membership)) {
			Node *a = lhs->child.nodes->items[0];
			int id = a && a->token == token_identifier ? cp_id(a) : -1;
			if (id >= 0) cp_array[id] = 1;
			return id >= 0 && cp_expr_ok(lhs->child.nodes->items[1]) && cp_expr_ok(nodes_get(n->child.nodes, 1));
		}
	}
	if ((n->props == token_increment || n->props == token_decrement) && lhs && lhs->token == token_identifier) return cp_id(lhs) >= 0;
	if (n->props == token_assignment_addition || n->props == token_assignment_subtract
			|| n->props == token_assignment_multiply || n->props == token_assignment_division) {
		if (lhs && lhs->token == token_identifier) return cp_id(lhs) >= 0 && cp_expr_ok(nodes_get(n->child.nodes, 1));
	}
	return 0;
}

static void cp_collect_funs (Node *program) {
	if (!program || !program->child.nodes) return;
	for (size_t i = 0; i < program->child.nodes->length; i++) {
		Node *n = cf_unwrap_expr(program->child.nodes->items[i]);
		if (!n || n->token != token_expression || n->props != token_assignment || !n->child.nodes) continue;
		Node *lhs = n->child.nodes->items[0], *rhs = nodes_get(n->child.nodes, 1);
		if (!lhs || lhs->token != token_identifier || !rhs || rhs->token != token_literal || rhs->value != token_function) continue;
		if (cp_nf == CP_FUNS) { cp_bad = 1; return; }
		cp_fun[cp_nf] = rhs;
		cp_fun_name[cp_nf] = lhs->child.str;
		cp_nf++;
	}
}

static int cf_program_ready (Node *program);

static void cp_emit_expr (Buf *buf, Node *n);
static void cp_emit_stmt (Buf *buf, Node *n);
static void cp_emit_body (Buf *buf, Node *body);

static Node *cp_here;
static int cp_local[CP_NAMES];
static int cp_fn_ix;
static int cp_jobs;
static int cp_in_par, cp_job_emit;
static Node *cp_job_loop[32];
static Node *cp_job_fn[32];
static int cp_job_fn_ix[32];
static int cp_param (Node *n);

static void cp_mark_locals (Node *n) {
	if (!n) return;
	Node *core = cf_core(n);
	if (core && core->token == token_statement && core->value == token_for && core->child.nodes) {
		cp_mark_locals(core->child.nodes->items[0]);
		if (core->child.nodes->length > 1) cp_mark_locals(core->child.nodes->items[1]);
		return;
	}
	Node *e = cf_unwrap_expr(n);
	if (e && e->token == token_expression && e->value == token_operator && e->child.nodes) {
		Node *lhs = e->child.nodes->items[0];
		int writes = e->props == token_assignment || e->props == token_initialize || e->props == token_increment
			|| e->props == token_decrement || e->props == token_assignment_addition || e->props == token_assignment_subtract
			|| e->props == token_assignment_multiply || e->props == token_assignment_division;
		if (writes && lhs && lhs->token == token_identifier && cp_param(lhs) < 0) {
			int id = cp_id(lhs);
			if (id >= 0 && !cp_array[id]) cp_local[id] = 1;
		}
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes)
		for (size_t i = 0; i < n->child.nodes->length; i++) cp_mark_locals(n->child.nodes->items[i]);
}

static int cp_param (Node *n) {
	if (!cp_here || !n || n->token != token_identifier || !n->child.str) return -1;
	Node *params = cp_here->child.nodes ? cp_here->child.nodes->items[0] : NULL;
	if (!params || !params->child.nodes) return -1;
	for (size_t i = 0; i < params->child.nodes->length; i++) {
		Node *p = params->child.nodes->items[i];
		if (p && p->child.str && text_equal(p->child.str, n->child.str)) return (int)i;
	}
	return -1;
}

static void cp_put_scalar (Buf *buf, Node *n) {
	int p = cp_param(n);
	if (p >= 0) {
		put(buf, "cp_p");
		put_i64(buf, p);
		return;
	}
	int id = cp_id(n);
	if (cp_here && id >= 0 && cp_local[id]) {
		put(buf, "cp_TL[");
		put_i64(buf, cp_fn_ix);
		put(buf, "][");
		put_i64(buf, id);
		put(buf, "]");
		return;
	}
	put(buf, "cp_s[");
	put_i64(buf, id);
	put(buf, "]");
}

static void cp_emit_expr (Buf *buf, Node *n) {
	n = cf_unwrap_expr(n);
	if (n->token == token_literal) {
		put(buf, "cf_dec(any_to_dec(");
		put_i64(buf, n->literal_coef);
		put(buf, ",");
		put_i64(buf, n->props);
		put(buf, "))");
		return;
	}
	if (n->token == token_identifier) {
		int id = cp_id(n);
		if (cp_array[id] && cp_param(n) < 0) { put(buf, "cf_make(0,1e300)"); return; }
		if (cp_array[id]) { put(buf, "cf_make(0,1e300)"); return; }
		cp_put_scalar(buf, n);
		return;
	}
	if (n->props == token_membership) {
		Node *arr = n->child.nodes->items[0];
		int p = cp_param(arr);
		put(buf, "cp_get(");
		if (p >= 0 && cp_array[cp_id(arr)]) {
			if (cp_job_emit) { put(buf, "((int*)cp_ctx)["); put_i64(buf, p); put(buf, "]"); }
			else { put(buf, "cp_r"); put_i64(buf, p); }
		} else put_i64(buf, cp_id(arr));
		put(buf, ",");
		cp_emit_expr(buf, n->child.nodes->items[1]);
		put(buf, ")");
		return;
	}
	if (n->props == token_expression) {
		Node *sqrt_arg = cp_sqrt_arg(n);
		if (sqrt_arg) {
			put(buf, "cf_sqrt(");
			cp_emit_expr(buf, sqrt_arg);
			put(buf, ")");
			return;
		}
		Node *callee = n->child.nodes->items[0];
		Node *args = nodes_get(n->child.nodes, 1);
		int f = callee && callee->token == token_identifier ? cp_fun_of(callee) : -1;
		put(buf, "cp_f");
		put_i64(buf, f);
		put(buf, "(");
		if (args && args->child.nodes) for (size_t i = 0; i < args->child.nodes->length; i++) {
			if (i) put(buf, ",");
			Node *a = cf_unwrap_expr(args->child.nodes->items[i]);
			int id = a && a->token == token_identifier ? cp_id(a) : -1;
			int p = cp_param(a);
			if (id >= 0 && cp_array[id]) {
				if (p >= 0) {
					put(buf, "cp_r");
					put_i64(buf, p);
				} else {
					put(buf, "cp_ref(");
					put_i64(buf, id);
					put(buf, ")");
				}
			} else cp_emit_expr(buf, args->child.nodes->items[i]);
		}
		put(buf, ")");
		return;
	}
	if (n->props == token_subtract && n->child.nodes->length == 1) {
		put(buf, "cf_neg(");
		cp_emit_expr(buf, n->child.nodes->items[0]);
		put(buf, ")");
		return;
	}
	const char *fn = n->props == token_addition ? "cf_add" : n->props == token_subtract ? "cf_sub"
		: n->props == token_multiply ? "cf_mul" : "cf_div";
	put(buf, fn);
	put(buf, "(");
	cp_emit_expr(buf, n->child.nodes->items[0]);
	put(buf, ",");
	cp_emit_expr(buf, n->child.nodes->items[1]);
	put(buf, ")");
}

static int cp_index_write (Node *n, Node *index) {
	n = cf_unwrap_expr(n);
	if (!n || n->props != token_assignment || !n->child.nodes) return 0;
	Node *lhs = n->child.nodes->items[0];
	if (!lhs || (lhs->props != token_membership && lhs->props != token_assignment_membership) || !lhs->child.nodes) return 0;
	Node *ix = cf_unwrap_expr(lhs->child.nodes->items[1]);
	return ix && index && ix->token == token_identifier && index->token == token_identifier
		&& text_equal(ix->child.str, index->child.str);
}

static int cp_body_writes_only_index (Node *body, Node *index) {
	body = cf_core(body);
	if (!body || !body->child.nodes) return 0;
	int writes = 0;
	for (size_t i = 0; i < body->child.nodes->length; i++) {
		Node *s = cf_unwrap_expr(body->child.nodes->items[i]);
		Node *core = cf_core(body->child.nodes->items[i]);
		if (core && core->token == token_statement && core->value == token_for) {
			if (!cp_body_writes_only_index(core->child.nodes->items[1], index)
					&& core->child.nodes->items[1]) {
				/* inner loop may use its own index; accept if it writes no array, or writes only the outer index */
			}
			Node *inner = cf_core(core->child.nodes->items[1]);
			if (inner && inner->child.nodes) for (size_t k = 0; k < inner->child.nodes->length; k++) {
				Node *t = cf_unwrap_expr(inner->child.nodes->items[k]);
				if (t && t->props == token_assignment && t->child.nodes && t->child.nodes->items[0]
						&& (t->child.nodes->items[0]->props == token_membership
							|| t->child.nodes->items[0]->props == token_assignment_membership)) return 0;
			}
			continue;
		}
		if (s && (s->props == token_assignment || s->props == token_initialize) && s->child.nodes
				&& s->child.nodes->items[0] && s->child.nodes->items[0]->token == token_identifier) continue;
		if (cp_index_write(s, index)) { writes++; continue; }
		if (s && s->props == token_assignment_addition) continue;
		return 0;
	}
	return writes > 0;
}

static void cp_put_arr (Buf *buf, Node *arr) {
	int p = cp_param(arr);
	int id = arr && arr->token == token_identifier ? cp_id(arr) : -1;
	if (p >= 0 && id >= 0 && cp_array[id]) { put(buf, "cp_r"); put_i64(buf, p); }
	else put_i64(buf, id);
}

static int cp_alias_walk (Buf *buf, Node *n, int *writes, int *reads, Node **wn, Node **rn) {
	if (!n) return 1;
	Node *e = cf_unwrap_expr(n);
	if (e && e->token == token_expression && e->child.nodes && (e->props == token_membership || e->props == token_assignment_membership)) {
		Node *arr = e->child.nodes->items[0];
		if (e->props == token_assignment_membership) {
			if (*writes < 8) wn[(*writes)++] = arr;
		} else if (*reads < 8) rn[(*reads)++] = arr;
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes)
		for (size_t i = 0; i < n->child.nodes->length; i++)
			if (!cp_alias_walk(buf, n->child.nodes->items[i], writes, reads, wn, rn)) return 0;
	return 1;
}

static void cp_emit_alias (Buf *buf, Node *body) {
	int writes = 0, reads = 0;
	Node *wn[8], *rn[8];
	cp_alias_walk(buf, body, &writes, &reads, wn, rn);
	put(buf, "1");
	for (int w = 0; w < writes; w++) for (int r = 0; r < reads; r++) {
		put(buf, "&&");
		cp_put_arr(buf, wn[w]);
		put(buf, "!=");
		cp_put_arr(buf, rn[r]);
	}
}

static void cp_emit_stmt (Buf *buf, Node *n) {
	Node *core = cf_core(n);
	if (core && core->token == token_statement && core->value == token_import) return;
	if (core && core->token == token_statement && core->value == token_return) {
		put(buf, "return ");
		if (core->child.nodes && core->child.nodes->length && core->child.nodes->items[0])
			cp_emit_expr(buf, core->child.nodes->items[0]);
		else put(buf, "cf_make(0,0)");
		put(buf, ";");
		return;
	}
	if (core && core->token == token_statement && core->value == token_if) {
		put(buf, "if(cp_cmp(");
		Node *cond = cf_unwrap_expr(core->child.nodes->items[0]);
		if (cond && lf_compare(cond->props)) {
			cp_emit_expr(buf, cond->child.nodes->items[0]);
			put(buf, ",");
			cp_emit_expr(buf, cond->child.nodes->items[1]);
			put(buf, ",");
			put_i64(buf, cond->props == token_less_than ? 0 : cond->props == token_equal_less_than ? 1 : cond->props == token_greater_than ? 2 : 3);
			put(buf, ")){");
		} else {
			put(buf, "cf_make(0,0),cf_make(0,0),0)){");
		}
		cp_emit_body(buf, core->child.nodes->items[1]);
		put(buf, "}");
		return;
	}
	if (core && core->token == token_statement && (core->value == token_for || core->value == token_while)) {
		if (core->value == token_while) {
			put(buf, "while(cp_cmp(");
			Node *cond = cf_unwrap_expr(core->child.nodes->items[0]);
			cp_emit_expr(buf, cond->child.nodes->items[0]);
			put(buf, ",");
			cp_emit_expr(buf, cond->child.nodes->items[1]);
			put(buf, ",0)){");
			cp_emit_body(buf, core->child.nodes->items[1]);
			put(buf, "}");
			return;
		}
		NodeList *head = core->child.nodes->items[0]->child.nodes;
		Node *init = cf_unwrap_expr(head->items[0]);
		Node *cond = cf_unwrap_expr(head->items[1]);
		Node *index = init && init->child.nodes ? init->child.nodes->items[0] : NULL;
		int independent = !cp_in_par && cp_here && index && index->token == token_identifier && cond && cond->props == token_less_than
			&& cp_body_writes_only_index(core->child.nodes->items[1], index) && cp_jobs < 32;
		if (independent) {
			int job = cp_jobs++;
			cp_job_loop[job] = core;
			cp_job_fn[job] = cp_here;
			cp_job_fn_ix[job] = cp_fn_ix;
			put(buf, "{cfv _pl=");
			cp_emit_expr(buf, cond->child.nodes->items[1]);
			put(buf, ";i64 _pn=0;int _pa=cp_whole(_pl,&_pn)&&_pn>=64;");
			Node *params = cp_here->child.nodes->items[0];
			size_t np = params && params->child.nodes ? params->child.nodes->length : 0;
			put(buf, "int _pid[8]={0};");
			for (size_t p = 0; p < np && p < 8; p++) {
				put(buf, "_pid[");
				put_i64(buf, (int64_t)p);
				put(buf, "]=");
				int id = cp_id(params->child.nodes->items[p]);
				if (cp_array[id]) { put(buf, "cp_r"); put_i64(buf, (int64_t)p); }
				else put(buf, "-1");
				put(buf, ";");
			}
			put(buf, "if(_pa&&(");
			cp_emit_alias(buf, core->child.nodes->items[1]);
			put(buf, ")){ally_parallel_for(_pn,cp_job");
			put_i64(buf, job);
			put(buf, ",_pid);}else{");
		}
		put(buf, "for(");
		cp_emit_stmt(buf, head->items[0]);
		if (buf->length && buf->units[buf->length - 1] == ';') buf->length--;
		put(buf, ";cp_cmp(");
		cp_emit_expr(buf, cond->child.nodes->items[0]);
		put(buf, ",");
		cp_emit_expr(buf, cond->child.nodes->items[1]);
		put(buf, ",0);");
		cp_emit_stmt(buf, head->items[2]);
		if (buf->length && buf->units[buf->length - 1] == ';') buf->length--;
		put(buf, "){");
		cp_emit_body(buf, core->child.nodes->items[1]);
		put(buf, "}");
		if (independent) put(buf, "}}");
		return;
	}
	n = cf_unwrap_expr(n);
	if (cp_is_print(n)) {
		Node *args = cp_call_prop(n, "console", "print");
		Node *value = NULL;
		int digits = cp_fixed_digits(args->child.nodes->items[0], &value);
		if (digits < 0) { put(buf, "return 0;"); return; }
		put(buf, "{cfv _cp=");
		cp_emit_expr(buf, value);
		put(buf, ";if(cp_bad||_cp.e>1e-4||!cf_fixed_print(_cp.v-_cp.e,_cp.v+_cp.e,");
		put_i64(buf, digits);
		put(buf, ")){cp_bad=1;return cf_make(0,0);}}");
		return;
	}
	if (n && n->props == token_expression) {
		put(buf, "(void)");
		cp_emit_expr(buf, n);
		put(buf, ";");
		return;
	}
	if (!n || !n->child.nodes) return;
	Node *lhs = n->child.nodes->items[0];
	if ((n->props == token_assignment || n->props == token_initialize) && lhs && lhs->token == token_identifier) {
		Node *rhs = n->child.nodes->items[1];
		if (rhs && rhs->token == token_literal && rhs->value == token_function) return;
		int id = cp_id(lhs);
		if (cp_empty_array(rhs)) {
			put(buf, "cp_reset(");
			put_i64(buf, id);
			put(buf, ");");
			return;
		}
		cp_put_scalar(buf, lhs);
		put(buf, "=");
		cp_emit_expr(buf, rhs);
		put(buf, ";");
		return;
	}
	if ((n->props == token_assignment || n->props == token_initialize) && lhs && (lhs->props == token_membership || lhs->props == token_assignment_membership)) {
		Node *arr = lhs->child.nodes->items[0];
		int p = cp_param(arr);
		put(buf, "cp_set(");
		if (p >= 0 && cp_array[cp_id(arr)]) {
			if (cp_job_emit) { put(buf, "((int*)cp_ctx)["); put_i64(buf, p); put(buf, "]"); }
			else { put(buf, "cp_r"); put_i64(buf, p); }
		} else put_i64(buf, cp_id(arr));
		put(buf, ",");
		cp_emit_expr(buf, lhs->child.nodes->items[1]);
		put(buf, ",");
		cp_emit_expr(buf, n->child.nodes->items[1]);
		put(buf, ");");
		return;
	}
	if (n->props == token_increment || n->props == token_decrement) {
		cp_put_scalar(buf, lhs);
		put(buf, "=");
		put(buf, n->props == token_increment ? "cf_add(" : "cf_sub(");
		cp_put_scalar(buf, lhs);
		put(buf, ",cf_dec(any_to_dec(1,0)));");
		return;
	}
	if (n->props == token_assignment_addition && lhs && lhs->token == token_identifier) {
		cp_put_scalar(buf, lhs);
		put(buf, "=cf_add(");
		cp_put_scalar(buf, lhs);
		put(buf, ",");
		cp_emit_expr(buf, n->child.nodes->items[1]);
		put(buf, ");");
	}
}

static void cp_emit_body (Buf *buf, Node *body) {
	body = cf_core(body);
	if (!body) return;
	if (body->token == token_expression && body->value != token_operator && body->child.nodes && body->child.nodes->length == 1) {
		cp_emit_body(buf, body->child.nodes->items[0]);
		return;
	}
	if (body->token == token_statement || (body->token == token_expression && body->value == token_operator)) {
		cp_emit_stmt(buf, body);
		return;
	}
	if (!body->child.nodes) { cp_emit_stmt(buf, body); return; }
	for (size_t i = 0; i < body->child.nodes->length; i++) cp_emit_stmt(buf, body->child.nodes->items[i]);
}

static int cf_program_ready (Node *program) {
	cp_n = cp_nf = cp_prints = cp_bad = 0;
	cp_par = 0;
	if (!program || program->token != token_subroutine || !program->child.nodes) return 0;
	cp_collect_funs(program);
	for (size_t i = 0; i < program->child.nodes->length && !cp_bad; i++) if (!cp_stmt_ok(program->child.nodes->items[i])) {
		cp_bad = 1;
	}
	for (int f = 0; f < cp_nf && !cp_bad; f++) {
		Node *fn = cp_fun[f];
		if (!fn->child.nodes || fn->child.nodes->length < 2) { cp_bad = 1; break; }
		Node *params = fn->child.nodes->items[0];
		if (params && params->child.nodes) for (size_t i = 0; i < params->child.nodes->length; i++) cp_id(params->child.nodes->items[i]);
		if (!cp_body_ok(fn->child.nodes->items[1])) cp_bad = 1;
	}
	if (cp_bad || cp_prints != 1) return 0;
	/* the one print has to be a decimal toFixed, the observation this path can certify */
	{
		int fixed = 0;
		for (int f = 0; f < cp_nf; f++) {
			Node *body = cf_core(cp_fun[f]->child.nodes->items[1]);
			if (!body || !body->child.nodes) continue;
			for (size_t i = 0; i < body->child.nodes->length; i++) {
				Node *p = cf_unwrap_expr(body->child.nodes->items[i]);
				if (!cp_is_print(p)) continue;
				Node *args = cp_call_prop(p, "console", "print");
				Node *value = NULL;
				if (!args || !args->child.nodes || cp_fixed_digits(args->child.nodes->items[0], &value) < 0) return 0;
				fixed = 1;
			}
		}
		if (!fixed) return 0;
	}

	Buf *out = &fast_statics;
	cp_jobs = 0;
	/* tcc on this target crashes on __thread, so generated tcc builds keep the same
	   per-thread slots through pthread keys. clang keeps __thread. */
	put(out, "static int cp_bad;static cfv cp_s[64];\n"
		"#ifdef __TINYC__\n"
		"#include <pthread.h>\n"
		"static pthread_key_t cp_tk;static pthread_once_t cp_to=PTHREAD_ONCE_INIT;"
		"static void cp_tls_drop(void *p){free(p);}"
		"static void cp_tls_make(void){pthread_key_create(&cp_tk,cp_tls_drop);}"
		"static cfv (*cp_tls(void))[64]{cfv *p;pthread_once(&cp_to,cp_tls_make);p=pthread_getspecific(cp_tk);"
		"if(!p){p=calloc(16*64,sizeof(cfv));pthread_setspecific(cp_tk,p);}return (cfv (*)[64])p;}\n"
		"#define cp_TL (cp_tls())\n"
		"#else\n"
		"static __thread cfv cp_TL[16][64];\n"
		"#endif\n");
	put(out, "static int cp_whole(cfv,i64*);");
	put(out, "static int cp_alias(int *id,int n){for(int i=0;i<n;i++)if(id[i]>=0)for(int j=i+1;j<n;j++)if(id[i]==id[j])return 1;return 0;}");
	for (int j = 0; j < 32; j++) {
		put(out, "static void cp_job");
		put_i64(out, j);
		put(out, "(i64,i64,void*);");
	}
	put(out, "static f64 *cp_av[64],*cp_ae[64];static i64 cp_an[64],cp_cap[64];");
	put(out, "static void cp_reset(int id){free(cp_av[id]);free(cp_ae[id]);cp_av[id]=0;cp_ae[id]=0;cp_an[id]=0;cp_cap[id]=0;}");
	put(out, "\n#include <pthread.h>\nstatic pthread_mutex_t cp_mu=PTHREAD_MUTEX_INITIALIZER;\n");
	put(out, "static void cp_grow(int id,i64 n){pthread_mutex_lock(&cp_mu);if(n<=cp_cap[id]){if(n>cp_an[id])cp_an[id]=n;pthread_mutex_unlock(&cp_mu);return;}i64 m=cp_cap[id]?cp_cap[id]:8;while(m<n)m*=2;"
		"f64 *nv=realloc(cp_av[id],(size_t)m*sizeof(f64)),*ne=realloc(cp_ae[id],(size_t)m*sizeof(f64));"
		"if(!nv||!ne){free(nv);free(ne);cp_bad=1;pthread_mutex_unlock(&cp_mu);return;}cp_av[id]=nv;cp_ae[id]=ne;cp_cap[id]=m;if(n>cp_an[id])cp_an[id]=n;pthread_mutex_unlock(&cp_mu);}");
	put(out, "static int cp_index(cfv i,i64 *k){if(!isfinite(i.v)||!isfinite(i.e)||i.e>0.25)return 0;"
		"f64 lo=i.v-i.e,hi=i.v+i.e;i64 n=(i64)llround(i.v);if((f64)n<lo||(f64)n>hi)return 0;"
		"if((f64)(n-1)>=lo||(f64)(n+1)<=hi)return 0;*k=n;return n>=0;}"
		"static int cp_whole(cfv i,i64 *k){if(!isfinite(i.v)||!isfinite(i.e)||i.e>0.25)return 0;"
		"f64 lo=i.v-i.e,hi=i.v+i.e;i64 n=(i64)llround(i.v);if((f64)n<lo||(f64)n>hi)return 0;"
		"if((f64)(n-1)>=lo||(f64)(n+1)<=hi)return 0;*k=n;return 1;}");
	put(out, "static cfv cp_get(int id,cfv i){i64 k;if(cp_bad||!cp_index(i,&k)||k>=cp_an[id]){cp_bad=1;return cf_make(0,1e300);}return cf_make(cp_av[id][k],cp_ae[id][k]);}");
	put(out, "static void cp_set(int id,cfv i,cfv x){i64 k;if(!cp_index(i,&k)){cp_bad=1;return;}cp_grow(id,k+1);if(cp_bad)return;cp_av[id][k]=x.v;cp_ae[id][k]=x.e;}");
	put(out, "static int cp_ref(int id){return id;}");
	put(out, "static int cp_cmp(cfv a,cfv b,int op){i64 ia,ib;if(cp_whole(a,&ia)&&cp_whole(b,&ib))"
		"return op==0?ia<ib:op==1?ia<=ib:op==2?ia>ib:ia>=ib;"
		"int r=op==0?cf_lt(a,b):op==1?cf_le(a,b):op==2?cf_gt(a,b):cf_ge(a,b);"
		"if(r<0)cp_bad=1;return r>0;}");
	put(out, "typedef struct{int id;}CpArr;");
	put(out, "static CpArr cp_a[64];");

	for (int f = 0; f < cp_nf; f++) {
		Node *fn = cp_fun[f];
		Node *params = fn->child.nodes->items[0];
		put(out, "static inline __attribute__((always_inline)) cfv cp_f");
		put_i64(out, f);
		put(out, "(");
		size_t np = params && params->child.nodes ? params->child.nodes->length : 0;
		if (!np) put(out, "void");
		for (size_t i = 0; i < np; i++) {
			if (i) put(out, ",");
			int id = cp_id(params->child.nodes->items[i]);
			if (cp_array[id]) { put(out, "int cp_r"); put_i64(out, i); }
			else { put(out, "cfv cp_p"); put_i64(out, i); }
		}
		put(out, "){");
		for (size_t i = 0; i < np; i++) {
			int id = cp_id(params->child.nodes->items[i]);
			if (!cp_array[id]) continue;
			/* array arguments name the caller's storage; the body indexes that id directly */
			put(out, "(void)cp_r");
			put_i64(out, i);
			put(out, ";");
		}
		cp_here = fn;
		cp_fn_ix = f;
		memset(cp_local, 0, sizeof cp_local);
		cp_mark_locals(fn->child.nodes->items[1]);
		cp_emit_body(out, fn->child.nodes->items[1]);
		cp_here = NULL;
		put(out, "return cf_make(0,0);}");
	}

	put(out, "static int cf_try(void){cp_bad=0;mod_math();");
	for (int i = 0; i < cp_n; i++) {
		put(out, "cp_a[");
		put_i64(out, i);
		put(out, "].id=");
		put_i64(out, i);
		put(out, ";");
	}
	cp_emit_body(out, program);
	put(out, "return !cp_bad;}");
	for (int job = 0; job < cp_jobs; job++) {
		Node *core = cp_job_loop[job];
		NodeList *head = core->child.nodes->items[0]->child.nodes;
		Node *index = cf_unwrap_expr(head->items[0])->child.nodes->items[0];
		put(out, "static void cp_job");
		put_i64(out, job);
		put(out, "(i64 cp_i0,i64 cp_i1,void *cp_ctx){for(i64 cp_ii=cp_i0;cp_ii<cp_i1;cp_ii++){");
		cp_here = cp_job_fn[job];
		cp_fn_ix = cp_job_fn_ix[job];
		memset(cp_local, 0, sizeof cp_local);
		cp_mark_locals(cp_here->child.nodes->items[1]);
		cp_job_emit = 1;
		cp_in_par = 1;
		cp_put_scalar(out, index);
		put(out, "=cf_make((f64)cp_ii,0);");
		cp_emit_body(out, core->child.nodes->items[1]);
		put(out, "}}");
		cp_job_emit = 0;
		cp_in_par = 0;
		cp_here = NULL;
	}
	return 1;
}
