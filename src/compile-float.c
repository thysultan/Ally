/* Certified float and independent-loop parallelization.
   Included from compile.c after the loop helpers it uses. The paths key off program
   structure only: a renamed copy of the same logic takes the same path. */

/* Unwrap a one-statement block down to that statement. */
static Node *cf_core (Node *n) {
	while (n && n->token == token_subroutine && n->child_kind == CHILD_NODES && n->child.nodes
			&& n->child.nodes->length == 1 && n->child.nodes->items[0]
			&& n->child.nodes->items[0]->token == token_statement)
		n = n->child.nodes->items[0];
	return n;
}

/* Drop expression wrappers that only hold one child. */
static Node *cf_unwrap_expr (Node *n) {
	while (n && n->token == token_expression && n->value != token_operator && n->child_kind == CHILD_NODES
			&& n->child.nodes && n->child.nodes->length == 1)
		n = n->child.nodes->items[0];
	return n;
}

/* Operand of a prefix + or -, or NULL. The parser stores the operator token as the left child. */
static Node *cf_prefix_arg (Node *n) {
	n = cf_unwrap_expr(n);
	if (!n || n->token != token_expression || n->value != token_operator || !n->child.nodes) return NULL;
	if (n->props != token_subtract && n->props != token_addition) return NULL;
	if (n->child.nodes->length == 1) return n->child.nodes->items[0];
	if (n->child.nodes->length == 2) {
		Node *left = n->child.nodes->items[0];
		if (left && left->token == token_operator && left->props == n->props)
			return n->child.nodes->items[1];
	}
	return NULL;
}

/* Decimal arithmetic on exact literals and non-int, non-float names. */
static int cf_num_expr (Node *n) {
	n = cf_unwrap_expr(n);
	if (!n) return 0;
	if (n->token == token_literal) return n->value == token_number && n->literal_exact == 1;
	if (n->token == token_identifier) return n->declared != token_integer && n->declared != token_float;
	if (n->token != token_expression || n->value != token_operator || n->child_kind != CHILD_NODES || !n->child.nodes) return 0;
	if (cf_prefix_arg(n)) return cf_num_expr(cf_prefix_arg(n));
	if (n->props != token_addition && n->props != token_subtract && n->props != token_multiply && n->props != token_division) return 0;
	return n->child.nodes->length == 2 && cf_num_expr(n->child.nodes->items[0]) && cf_num_expr(n->child.nodes->items[1]);
}

/* Numeric comparison, including && and || of comparisons. Equality is excluded. */
static int cf_compare_expr (Node *n) {
	n = cf_unwrap_expr(n);
	if (!n || n->token != token_expression || n->value != token_operator || !n->child.nodes || n->child.nodes->length != 2) return 0;
	if (n->props == token_logical_and || n->props == token_logical_or)
		return cf_compare_expr(n->child.nodes->items[0]) && cf_compare_expr(n->child.nodes->items[1]);
	if (!lf_compare(n->props) || n->props == token_compare || n->props == token_uncompare) return 0;
	return cf_num_expr(n->child.nodes->items[0]) && cf_num_expr(n->child.nodes->items[1]);
}

/* Assignment, increment, or compound update of a decimal local. */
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

/* A while loop whose condition and body the certified float path can run. */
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
static int cf_int[CF_NAMES];
static int cf_n;

/* Emit a certified literal. Whole numbers that fit in f64 keep a zero bound. */
static void cf_put_lit (Buf *buf, Node *n) {
	if (n && n->literal_exact == 1 && n->props == 0
			&& n->literal_coef >= -9007199254740991LL && n->literal_coef <= 9007199254740991LL) {
		put(buf, "cf_make(");
		put_i64(buf, n->literal_coef);
		put(buf, ",0)");
		return;
	}
	put(buf, "cf_num(any_to_dec(");
	put_i64(buf, n->literal_coef);
	put(buf, ",");
	put_i64(buf, n->props);
	put(buf, "))");
}

/* Whether n is a whole-number literal. */
static int cf_int_lit (Node *n);
/* Whether n is a proven integer expression in the certified while. */
static int cf_int_expr (Node *n, Node *frame);
/* Emit a proven integer expression in the certified while. */
static void cf_emit_i64 (Buf *buf, Node *n, Node *frame);
/* Mark names the certified while keeps as whole numbers. */
static void cf_analyze_ints (Node *loop, Node *frame);

/* Index of a collected name, or -1. */
static int cf_find_name (Text *name) {
	for (int i = 0; i < cf_n; i++) if (text_equal(cf_name[i], name)) return i;
	return -1;
}

/* Record an identifier and the slot it lives in. */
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
	cf_int[cf_n] = 0;
	return cf_n++;
}

/* Collect identifiers in n. mark_write records names the tree assigns. */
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

/* Whether n reads a name whose certified updates later code must not observe. */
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

/* Expression that does not read a shadowed name. */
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

/* An if after the loop that only writes non-shadowed locals from certified values. */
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

/* Whether n reads a shadowed name before the loop has written it. */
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

/* Emit the C name of a collected slot. */
static void cf_put_slot (Buf *buf, int at) { put_text(buf, cf_slot[at]); }

/* Lane suffix for a paired certified region: 0 for the ordinary copy, 'A' or 'B' when two run together. */
static char cf_lane;
/* 1 while a paired while is being emitted, so a failed compare stops only that lane. */
static int cf_pair_step;

/* Emit a certified local name, with the current lane suffix when two regions share a loop. */
static void cf_put_nm (Buf *buf, const char *base, int at) {
	put(buf, base);
	if (cf_lane) {
		char lane[2] = { cf_lane, 0 };
		put(buf, lane);
	}
	if (at >= 0) put_i64(buf, at);
}

/* Whether n is a whole-number literal. */
static int cf_int_lit (Node *n) {
	n = cf_unwrap_expr(n);
	return n && n->token == token_literal && n->value == token_number && n->literal_exact == 1 && n->props == 0;
}

/* Whether n is a proven integer expression in the certified while. */
static int cf_int_expr (Node *n, Node *frame) {
	n = cf_unwrap_expr(n);
	if (!n) return 0;
	if (cf_int_lit(n)) return 1;
	if (n->token == token_identifier) {
		int at = cf_add_id(n, frame);
		return at >= 0 && cf_int[at];
	}
	if (n->token != token_expression || n->child_kind != CHILD_NODES || !n->child.nodes) return 0;
	if (n->value != token_operator) return n->child.nodes->length == 1 && cf_int_expr(n->child.nodes->items[0], frame);
	if (cf_prefix_arg(n)) return cf_int_expr(cf_prefix_arg(n), frame);
	if (n->props == token_addition || n->props == token_subtract || n->props == token_multiply)
		return n->child.nodes->length == 2 && cf_int_expr(n->child.nodes->items[0], frame) && cf_int_expr(n->child.nodes->items[1], frame);
	return 0;
}

/* Emit a proven integer expression in the certified while. */
static void cf_emit_i64 (Buf *buf, Node *n, Node *frame) {
	n = cf_unwrap_expr(n);
	if (cf_int_lit(n)) {
		put_i64(buf, n->literal_coef);
		put(buf, "LL");
		return;
	}
	if (n->token == token_identifier) {
		int at = cf_add_id(n, frame);
		cf_put_nm(buf, "_cfi", at);
		return;
	}
	if (n->value != token_operator) {
		cf_emit_i64(buf, n->child.nodes->items[0], frame);
		return;
	}
	if (cf_prefix_arg(n)) {
		if (n->props == token_subtract) {
			put(buf, "(-");
			cf_emit_i64(buf, cf_prefix_arg(n), frame);
			put(buf, ")");
		} else cf_emit_i64(buf, cf_prefix_arg(n), frame);
		return;
	}
	put(buf, "(");
	cf_emit_i64(buf, n->child.nodes->items[0], frame);
	put(buf, n->props == token_addition ? "+" : n->props == token_subtract ? "-" : "*");
	cf_emit_i64(buf, n->child.nodes->items[1], frame);
	put(buf, ")");
}

/* Drop integer marks for names the certified while writes with a non-integer value. */
static int cf_int_kill (Node *n, Node *frame) {
	if (!n) return 0;
	int changed = 0;
	Node *e = cf_unwrap_expr(n);
	if (e && e->token == token_expression && e->value == token_operator && e->child.nodes) {
		Node *lhs = e->child.nodes->items[0];
		int write = e->props == token_assignment || e->props == token_initialize
			|| e->props == token_increment || e->props == token_decrement
			|| e->props == token_assignment_addition || e->props == token_assignment_subtract
			|| e->props == token_assignment_multiply || e->props == token_assignment_division;
		if (write && lhs && lhs->token == token_identifier) {
			int at = cf_add_id(lhs, frame);
			if (at >= 0 && cf_int[at]) {
				int keep = 0;
				if (e->props == token_increment || e->props == token_decrement) keep = 1;
				else if (e->props == token_assignment || e->props == token_initialize)
					keep = cf_int_expr(nodes_get(e->child.nodes, 1), frame);
				else if (e->props == token_assignment_addition || e->props == token_assignment_subtract
						|| e->props == token_assignment_multiply)
					keep = cf_int_expr(nodes_get(e->child.nodes, 1), frame);
				if (!keep) { cf_int[at] = 0; changed = 1; }
			}
		}
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes)
		for (size_t i = 0; i < n->child.nodes->length; i++) changed |= cf_int_kill(n->child.nodes->items[i], frame);
	return changed;
}

/* Mark names the certified while keeps as whole numbers. */
static void cf_analyze_ints (Node *loop, Node *frame) {
	for (int k = 0; k < cf_n; k++) cf_int[k] = cf_written[k] ? 1 : 0;
	for (int pass = 0; pass < CF_NAMES + 2; pass++) if (!cf_int_kill(loop, frame)) break;
}

/* Emit a certified float expression. */
static void cf_emit_num (Buf *buf, Node *n, Node *frame) {
	n = cf_unwrap_expr(n);
	if (n->token == token_literal) {
		cf_put_lit(buf, n);
		return;
	}
	if (n->token == token_identifier) {
		int at = cf_add_id(n, frame);
		if (at >= 0 && cf_int[at]) {
			put(buf, "cf_from_i(");
			cf_put_nm(buf, "_cfi", at);
			put(buf, ")");
			return;
		}
		cf_put_nm(buf, "_cfv", at);
		return;
	}
	if (cf_prefix_arg(n)) {
		if (n->props == token_subtract) {
			put(buf, "cf_neg(");
			cf_emit_num(buf, cf_prefix_arg(n), frame);
			put(buf, ")");
		} else cf_emit_num(buf, cf_prefix_arg(n), frame);
		return;
	}
	if (cf_int_expr(n, frame)) {
		put(buf, "cf_from_i(");
		cf_emit_i64(buf, n, frame);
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

/* Emit a certified comparison. */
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
		put(buf, ";if(_cfl<0||_cfr<0){");
		cf_put_nm(buf, "_cfok", -1);
		put(buf, "=0;");
		if (cf_pair_step) {
			put(buf, "_cflive");
			if (cf_lane) {
				char lane[2] = { cf_lane, 0 };
				put(buf, lane);
			}
			put(buf, "=0;}else if(!_cfl&&!_cfr)");
			put(buf, "_cflive");
			if (cf_lane) {
				char lane[2] = { cf_lane, 0 };
				put(buf, lane);
			}
			put(buf, "=0;}");
		} else {
			cf_put_nm(buf, "_cfok", -1);
			put(buf, "=0;break;}if(!_cfl&&!_cfr)break;}");
		}
		return;
	}
	put(buf, "{int _cfc=");
	cf_emit_cmp(buf, n, frame);
	put(buf, ";if(_cfc<0){");
	cf_put_nm(buf, "_cfok", -1);
	put(buf, "=0;");
	if (cf_pair_step) {
		put(buf, "_cflive");
		if (cf_lane) {
			char lane[2] = { cf_lane, 0 };
			put(buf, lane);
		}
		put(buf, "=0;}else if(!_cfc)");
		put(buf, "_cflive");
		if (cf_lane) {
			char lane[2] = { cf_lane, 0 };
			put(buf, lane);
		}
		put(buf, "=0;}");
	} else {
		cf_put_nm(buf, "_cfok", -1);
		put(buf, "=0;break;}if(!_cfc)break;}");
	}
}

/* Emit a certified comparison. */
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
	if (lf_compare(n->props) && cf_int_expr(n->child.nodes->items[0], frame) && cf_int_expr(n->child.nodes->items[1], frame)) {
		put(buf, "(");
		cf_emit_i64(buf, n->child.nodes->items[0], frame);
		put(buf, lf_compare(n->props));
		cf_emit_i64(buf, n->child.nodes->items[1], frame);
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

/* Emit one certified assignment in the loop body. */
static void cf_emit_assign_num (Buf *buf, Node *n, Node *frame) {
	n = cf_unwrap_expr(n);
	Node *lhs = n->child.nodes->items[0];
	int at = cf_add_id(lhs, frame);
	if (at >= 0 && cf_int[at]) {
		cf_put_nm(buf, "_cfi", at);
		if (n->props == token_increment || n->props == token_decrement) {
			put(buf, n->props == token_increment ? "++;" : "--;");
			return;
		}
		if (n->props == token_assignment_addition || n->props == token_assignment_subtract
				|| n->props == token_assignment_multiply) {
			put(buf, n->props == token_assignment_addition ? "+=" : n->props == token_assignment_subtract ? "-=" : "*=");
			cf_emit_i64(buf, n->child.nodes->items[1], frame);
			put(buf, ";");
			return;
		}
		put(buf, "=");
		cf_emit_i64(buf, n->child.nodes->items[1], frame);
		put(buf, ";");
		return;
	}
	cf_put_nm(buf, "_cfv", at);
	put(buf, "=");
	if (n->props == token_increment || n->props == token_decrement) {
		put(buf, n->props == token_increment ? "cf_add(" : "cf_sub(");
		cf_put_nm(buf, "_cfv", at);
		put(buf, ",cf_make(1,0))");
	} else if (n->props == token_assignment_addition || n->props == token_assignment_subtract
			|| n->props == token_assignment_multiply || n->props == token_assignment_division) {
		const char *fn = n->props == token_assignment_addition ? "cf_add" : n->props == token_assignment_subtract ? "cf_sub"
			: n->props == token_assignment_multiply ? "cf_mul" : "cf_div";
		put(buf, fn);
		put(buf, "(");
		cf_put_nm(buf, "_cfv", at);
		put(buf, ",");
		cf_emit_num(buf, n->child.nodes->items[1], frame);
		put(buf, ")");
	} else cf_emit_num(buf, n->child.nodes->items[1], frame);
	put(buf, ";");
}

/* Emit one consumer if that follows the loop. */
static void cf_emit_consumer (Buf *buf, Node *n, Node *frame) {
	n = cf_core(n);
	put(buf, "if(");
	Node *cond = n->child.nodes->items[0];
	if (cf_mentions_shadow(cond)) {
		put(buf, "({int _cfc=");
		cf_emit_cmp(buf, cond, frame);
		put(buf, ";if(_cfc<0)");
		cf_put_nm(buf, "_cfok", -1);
		put(buf, "=0;_cfc>0;})");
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

/* Emit one certified region. with_while is 0 when a paired loop already ran the while. */
static void cf_emit_region (Buf *buf, NodeList *entries, size_t at, size_t end, Node *block, int64_t value, int64_t stack, int in_loop, int with_while);

/* Try a certified while plus following consumers. Returns how many statements it took, or 0. */
static size_t cf_region (Buf *buf, NodeList *entries, size_t at, Node *block, int64_t value, int64_t stack, int in_loop) {
	if (!entries || at >= entries->length || !cf_while_ok(entries->items[at])) return 0;
	cf_n = 0;
	Node *loop = cf_core(entries->items[at]);
	cf_walk_ids(loop, block, 1);
	int loop_written[CF_NAMES];
	memcpy(loop_written, cf_written, sizeof loop_written);
	for (int k = 0; k < cf_n; k++) if (cf_written[k]) cf_shadow[k] = 1;
	size_t end = at + 1;
	while (end < entries->length && cf_consumer_if(entries->items[end])) {
		if (block == cp_partial_program && (end == cp_partial_start || end == cp_partial_end + 1)) break;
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
	memcpy(cf_written, loop_written, sizeof loop_written);
	cf_analyze_ints(loop, block);
	cf_lane = 0;
	cf_pair_step = 0;
	cf_emit_region(buf, entries, at, end, block, value, stack, in_loop, 1);
	(void)block;
	return end - at;
}

/* 1 while a paired loop declares certified locals in the iteration block. */
static int cf_flat;

/* Snapshot slots into this lane. */
static void cf_emit_snapshot (Buf *buf) {
	for (int k = 0; k < cf_n; k++) {
		put(buf, "i64 ");
		cf_put_nm(buf, "_cfs", k);
		put(buf, "=");
		cf_put_slot(buf, k);
		put(buf, ";");
		put(buf, "if((signed char)");
		cf_put_slot(buf, k);
		put(buf, "==-128)");
		cf_put_nm(buf, "_cfok", -1);
		put(buf, "=0;");
	}
}

/* Convert the current slots into this lane's certified locals. */
static void cf_emit_convert (Buf *buf) {
	put(buf, "int ");
	cf_put_nm(buf, "_cfok", -1);
	put(buf, "=1;");
	for (int k = 0; k < cf_n; k++) {
		if (cf_int[k]) {
			put(buf, "i64 ");
			cf_put_nm(buf, "_cfi", k);
			put(buf, "=0;if(((");
			cf_put_slot(buf, k);
			put(buf, ")&255)!=0)");
			cf_put_nm(buf, "_cfok", -1);
			put(buf, "=0;else ");
			cf_put_nm(buf, "_cfi", k);
			put(buf, "=(");
			cf_put_slot(buf, k);
			put(buf, ")>>8;");
		} else {
			put(buf, "cfv ");
			cf_put_nm(buf, "_cfv", k);
			put(buf, "=cf_num(");
			cf_put_slot(buf, k);
			put(buf, ");");
		}
	}
}

/* Snapshot slots into this lane and convert them to certified locals. */
static void cf_emit_setup (Buf *buf) {
	if (!cf_flat) put(buf, "{");
	put(buf, "int ");
	cf_put_nm(buf, "_cfok", -1);
	put(buf, "=1;");
	cf_emit_snapshot(buf);
	for (int k = 0; k < cf_n; k++) {
		if (cf_int[k]) {
			put(buf, "i64 ");
			cf_put_nm(buf, "_cfi", k);
			put(buf, "=0;if(((");
			cf_put_slot(buf, k);
			put(buf, ")&255)!=0)");
			cf_put_nm(buf, "_cfok", -1);
			put(buf, "=0;else ");
			cf_put_nm(buf, "_cfi", k);
			put(buf, "=(");
			cf_put_slot(buf, k);
			put(buf, ")>>8;");
		} else {
			put(buf, "cfv ");
			cf_put_nm(buf, "_cfv", k);
			put(buf, "=cf_num(");
			cf_put_slot(buf, k);
			put(buf, ");");
		}
	}
}

/* Emit the certified while body for the current lane. */
static void cf_emit_while_body (Buf *buf, Node *loop, Node *block) {
	Node *body = cf_core(loop->child.nodes->items[1]);
	cf_emit_loop_cond(buf, loop->child.nodes->items[0], block);
	if (cf_pair_step) {
		put(buf, "if(_cflive");
		if (cf_lane) {
			char lane[2] = { cf_lane, 0 };
			put(buf, lane);
		}
		put(buf, "){");
	}
	for (size_t i = 0; i < body->child.nodes->length; i++) cf_emit_assign_num(buf, body->child.nodes->items[i], block);
	if (cf_pair_step) put(buf, "}");
}

/* Restore shadows, or rerun the decimal region when a bound could not decide. */
static void cf_emit_finish (Buf *buf, NodeList *entries, size_t at, size_t end, Node *block, int64_t value, int64_t stack, int in_loop) {
	put(buf, "if(");
	cf_put_nm(buf, "_cfok", -1);
	put(buf, "){");
	for (int k = 0; k < cf_n; k++) if (cf_shadow[k]) {
		cf_put_slot(buf, k);
		put(buf, "=");
		cf_put_nm(buf, "_cfs", k);
		put(buf, ";");
	}
	put(buf, "}else{");
	for (int k = 0; k < cf_n; k++) {
		cf_put_slot(buf, k);
		put(buf, "=");
		cf_put_nm(buf, "_cfs", k);
		put(buf, ";");
	}
	cf_plain_fallback = 1;
	{
		Text *name[CF_NAMES], *slot[CF_NAMES];
		int shadow[CF_NAMES], written[CF_NAMES], ints[CF_NAMES], n = cf_n;
		memcpy(name, cf_name, sizeof name);
		memcpy(slot, cf_slot, sizeof slot);
		memcpy(shadow, cf_shadow, sizeof shadow);
		memcpy(written, cf_written, sizeof written);
		memcpy(ints, cf_int, sizeof ints);
		for (size_t i = at; i < end; i++) {
			if (in_loop || i + 1 < entries->length) discard(entries->items[i]);
			put(buf, "{");
			{Buf *emit_saved=emit_sink;emit_sink=buf;compile_dispatch(value, entries->items[i], block, stack, (int64_t)i);emit_sink=emit_saved;}
			put(buf, "}");
		}
		memcpy(cf_name, name, sizeof name);
		memcpy(cf_slot, slot, sizeof slot);
		memcpy(cf_shadow, shadow, sizeof shadow);
		memcpy(cf_written, written, sizeof written);
		memcpy(cf_int, ints, sizeof ints);
		cf_n = n;
	}
	cf_plain_fallback = 0;
	put(buf, "}");
	if (!cf_flat) put(buf, "}");
}

/* Emit one certified region. with_while is 0 when a paired loop already ran the while. */
static void cf_emit_region (Buf *buf, NodeList *entries, size_t at, size_t end, Node *block, int64_t value, int64_t stack, int in_loop, int with_while) {
	Node *loop = cf_core(entries->items[at]);
	cf_emit_setup(buf);
	put(buf, "if(");
	cf_put_nm(buf, "_cfok", -1);
	put(buf, "){");
	if (with_while) {
		put(buf, "while(");
		cf_put_nm(buf, "_cfok", -1);
		put(buf, "){");
		cf_emit_while_body(buf, loop, block);
		put(buf, "}");
	}
	for (size_t i = at + 1; i < end; i++) cf_emit_consumer(buf, entries->items[i], block);
	put(buf, "}");
	cf_emit_finish(buf, entries, at, end, block, value, stack, in_loop);
}

/* 1 when n reads or writes the name. */
static int cf_mentions_name (Node *n, Text *name) {
	if (!n || !name) return 0;
	if (n->token == token_identifier && n->child.str && text_equal(n->child.str, name)) return 1;
	if (n->child_kind == CHILD_NODES && n->child.nodes)
		for (size_t i = 0; i < n->child.nodes->length; i++) if (cf_mentions_name(n->child.nodes->items[i], name)) return 1;
	return 0;
}

/* Record identifier names that n reads or writes. Returns 0 when the table is full. */
static int cf_gather_names (Node *n, Text **out, int *count, int cap) {
	if (!n) return 1;
	if (n->token == token_identifier && n->child.str) {
		for (int i = 0; i < *count; i++) if (text_equal(out[i], n->child.str)) return 1;
		if (*count >= cap) return 0;
		out[(*count)++] = n->child.str;
		return 1;
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes)
		for (size_t i = 0; i < n->child.nodes->length; i++)
			if (!cf_gather_names(n->child.nodes->items[i], out, count, cap)) return 0;
	return 1;
}

/* 1 when n assigns the name. */
static int cf_assigns_name (Node *n, Text *name) {
	if (!n || !name) return 0;
	if (n->token == token_expression && n->value == token_operator && n->child_kind == CHILD_NODES && n->child.nodes) {
		Node *lhs = nodes_get(n->child.nodes, 0);
		int writes = n->props == token_assignment || n->props == token_initialize || n->props == token_increment
			|| n->props == token_decrement || n->props == token_assignment_addition || n->props == token_assignment_subtract
			|| n->props == token_assignment_multiply || n->props == token_assignment_division
			|| n->props == token_assignment_bitwise_or || n->props == token_assignment_bitwise_and
			|| n->props == token_assignment_shift_arithmetic_right;
		if (writes && lhs && lhs->token == token_identifier && lhs->child.str && text_equal(lhs->child.str, name)) return 1;
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes)
		for (size_t i = 0; i < n->child.nodes->length; i++) if (cf_assigns_name(n->child.nodes->items[i], name)) return 1;
	return 0;
}

/* Analyze a certified while span without emitting it. Returns the span, or 0. */
static size_t cf_region_span (NodeList *entries, size_t at, Node *block, int in_loop) {
	if (!entries || at >= entries->length || !cf_while_ok(entries->items[at])) return 0;
	cf_n = 0;
	Node *loop = cf_core(entries->items[at]);
	cf_walk_ids(loop, block, 1);
	int loop_written[CF_NAMES];
	memcpy(loop_written, cf_written, sizeof loop_written);
	for (int k = 0; k < cf_n; k++) if (cf_written[k]) cf_shadow[k] = 1;
	size_t end = at + 1;
	while (end < entries->length && cf_consumer_if(entries->items[end])) {
		if (block == cp_partial_program && (end == cp_partial_start || end == cp_partial_end + 1)) break;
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
	memcpy(cf_written, loop_written, sizeof loop_written);
	cf_analyze_ints(loop, block);
	return end - at;
}

/* Spill fast-loop locals into the slots the certified region reads. */
static void cf_pair_spill (Buf *buf) {
	for (int k = 0; k < lf_n; k++) {
		if (lf_array[k] == 1) continue;
		put_text(buf, lf_place[k]);
		put_lf_name(buf, "=_lv", k);
		put(buf, ";");
	}
}

/* Reload fast-loop locals from those slots. */
static void cf_pair_reload (Buf *buf) {
	for (int k = 0; k < lf_n; k++) {
		if (lf_array[k] == 1) continue;
		put_lf_name(buf, "_lv", k);
		put(buf, "=");
		put_text(buf, lf_place[k]);
		put(buf, ";");
	}
}

/* Saved pair layout for one counted loop. */
static Node *cf_pair_loop;
static NodeList *cf_pair_entries;
static size_t cf_pair_at, cf_pair_span;

/* Whether a counted fast loop can interleave two certified regions. */
static int cf_pair_for_ok (Node *n) {
	cf_pair_loop = NULL;
	if (!lf_live || !n || n->value != token_for || !n->child.nodes || n->child.nodes->length < 2) return 0;
	NodeList *head = n->child.nodes->items[0] && n->child.nodes->items[0]->child.nodes
		? n->child.nodes->items[0]->child.nodes : NULL;
	if (!head || head->length != 3 || !head->items[2] || head->items[2]->props != token_increment) return 0;
	lf_find_index(n, n);
	if (lf_ix < 0) return 0;
	Node *body = cf_core(n->child.nodes->items[1]);
	if (!body || body->token != token_subroutine || !body->child.nodes) return 0;
	NodeList *entries = body->child.nodes;
	size_t at = entries->length, span = 0;
	int found = 0;
	for (size_t i = 0; i < entries->length; i++) {
		if (!cf_while_ok(entries->items[i])) continue;
		if (found) return 0;
		span = cf_region_span(entries, i, body, 1);
		if (!span) return 0;
		at = i;
		found = 1;
		i += span - 1;
	}
	if (!found) return 0;
	Text *held[64];
	int n_held = 0;
	for (size_t i = at + 1; i < entries->length; i++)
		if (!cf_gather_names(entries->items[i], held, &n_held, 64)) return 0;
	Text *index = head->items[2]->child.nodes->items[0]->child.str;
	for (size_t i = 0; i < at; i++) {
		for (int k = 0; k < n_held; k++) {
			if (text_equal(held[k], index)) continue;
			int at_name = cf_find_name(held[k]);
			if (at_name >= 0 && cf_shadow[at_name]) continue;
			if (cf_assigns_name(entries->items[i], held[k])) return 0;
		}
		for (size_t j = at + span; j < entries->length; j++) {
			Text *tail[64];
			int n_tail = 0;
			if (!cf_gather_names(entries->items[j], tail, &n_tail, 64)) return 0;
			for (int t = 0; t < n_tail; t++)
				if (!text_equal(tail[t], index) && cf_mentions_name(entries->items[i], tail[t])
						&& cf_assigns_name(entries->items[j], tail[t])) return 0;
		}
	}
	cf_pair_loop = n;
	cf_pair_entries = entries;
	cf_pair_at = at;
	cf_pair_span = span;
	return 1;
}

/* Emit prefix statements of the paired loop body. */
static void cf_pair_prefix (Buf *buf, Node *body) {
	for (size_t i = 0; i < cf_pair_at; i++) put_text(buf, lf_statement(cf_pair_entries->items[i], body));
}

/* Emit tail statements of the paired loop body. */
static void cf_pair_tail (Buf *buf, Node *body) {
	for (size_t i = cf_pair_at + cf_pair_span; i < cf_pair_entries->length; i++)
		put_text(buf, lf_statement(cf_pair_entries->items[i], body));
}

/* Consumers and decimal fallback for one lane whose while already ran. */
static void cf_pair_close (Buf *buf, Node *block, char lane) {
	cf_lane = lane;
	cf_pair_step = 0;
	put(buf, "if(");
	cf_put_nm(buf, "_cfok", -1);
	put(buf, "){");
	for (size_t i = cf_pair_at + 1; i < cf_pair_at + cf_pair_span; i++)
		cf_emit_consumer(buf, cf_pair_entries->items[i], block);
	put(buf, "}");
	cf_emit_finish(buf, cf_pair_entries, cf_pair_at, cf_pair_at + cf_pair_span, block, token_subroutine, lf_stack, 1);
	cf_pair_reload(buf);
	cf_lane = 0;
}

/* Ordinary fast-loop body, used when pairing is refused at emit time. */
static Text *cf_pair_plain (Node *n) {
	NodeList *parts = n->child.nodes;
	NodeList *entries = parts->items[0]->child.nodes;
	Buf buf = buf_new();
	put(&buf, "{while(");
	put_text(&buf, lf_condition(entries->items[entries->length - 2], n));
	put(&buf, "){");
	put_text(&buf, lf_body(parts->items[1]));
	put_text(&buf, lf_statement(entries->items[entries->length - 1], n));
	put(&buf, "}}");
	return finish(&buf);
}

/* Emit a counted fast loop that interleaves two certified regions. */
static Text *cf_pair_for (Node *n) {
	if (!cf_pair_for_ok(n) || cf_pair_loop != n) return cf_pair_plain(n);
	NodeList *head = n->child.nodes->items[0]->child.nodes;
	Node *body = cf_core(n->child.nodes->items[1]);
	Node *loop = cf_core(cf_pair_entries->items[cf_pair_at]);
	Buf buf = buf_new();
	cf_flat = 1;
	put(&buf, "{while(");
	put_text(&buf, lf_condition(head->items[1], n));
	put(&buf, "){");
	cf_pair_prefix(&buf, body);
	cf_lane = 'A';
	cf_pair_step = 0;
	cf_pair_spill(&buf);
	cf_emit_setup(&buf);
	cf_pair_reload(&buf);
	put(&buf, "i64 _cfidx=");
	put_lf_name(&buf, "_lv", lf_ix);
	put(&buf, ";");
	put_text(&buf, lf_statement(head->items[2], n));
	put(&buf, "if(");
	put_text(&buf, lf_condition(head->items[1], n));
	put(&buf, "){");
	cf_pair_prefix(&buf, body);
	cf_lane = 'B';
	cf_pair_spill(&buf);
	cf_emit_convert(&buf);
	cf_pair_reload(&buf);
	put(&buf, "int _cfliveA=_cfokA,_cfliveB=_cfokB;while(_cfliveA||_cfliveB){");
	cf_lane = 'A';
	cf_pair_step = 1;
	put(&buf, "if(_cfliveA){");
	cf_emit_while_body(&buf, loop, body);
	put(&buf, "}");
	cf_lane = 'B';
	put(&buf, "if(_cfliveB){");
	cf_emit_while_body(&buf, loop, body);
	put(&buf, "}}");
	put_lf_name(&buf, "_lv", lf_ix);
	put(&buf, "=_cfidx;");
	cf_pair_spill(&buf);
	cf_pair_close(&buf, body, 'A');
	cf_pair_tail(&buf, body);
	put_text(&buf, lf_statement(head->items[2], n));
	cf_pair_prefix(&buf, body);
	cf_lane = 'B';
	cf_pair_spill(&buf);
	cf_emit_snapshot(&buf);
	cf_pair_close(&buf, body, 'B');
	cf_pair_tail(&buf, body);
	put_text(&buf, lf_statement(head->items[2], n));
	put(&buf, "}else{");
	put_lf_name(&buf, "_lv", lf_ix);
	put(&buf, "=_cfidx;");
	cf_lane = 'A';
	cf_pair_step = 0;
	cf_pair_spill(&buf);
	put(&buf, "if(_cfokA){while(_cfokA){");
	cf_emit_while_body(&buf, loop, body);
	put(&buf, "}");
	for (size_t i = cf_pair_at + 1; i < cf_pair_at + cf_pair_span; i++)
		cf_emit_consumer(&buf, cf_pair_entries->items[i], body);
	put(&buf, "}");
	cf_emit_finish(&buf, cf_pair_entries, cf_pair_at, cf_pair_at + cf_pair_span, body, token_subroutine, lf_stack, 1);
	cf_pair_reload(&buf);
	cf_pair_tail(&buf, body);
	put_text(&buf, lf_statement(head->items[2], n));
	put(&buf, "}}}");
	cf_lane = 0;
	cf_pair_step = 0;
	cf_flat = 0;
	return finish(&buf);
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
static int cp_int[CP_NAMES];
static int cp_obj[CP_NAMES];
static int cp_oarr[CP_NAMES];
static int cp_alias[CP_NAMES];
static int cp_shape[CP_NAMES];
static int cp_n;
#define CP_SHAPES 8
#define CP_FIELDS 16
static Text *cp_sh_key[CP_SHAPES][CP_FIELDS];
static int cp_sh_nf[CP_SHAPES];
static int cp_nsh;
static int cp_ret_obj[CP_FUNS];
static int cp_ret_sh[CP_FUNS];
static Node *cp_fun[CP_FUNS];
static Text *cp_fun_name[CP_FUNS];
static int cp_nf;
static int cp_prints;
static int cp_bad;
static int64_t cp_par;

/* Index of a program name, registering it on first sight. */
static int cp_id (Node *n) {
	if (!n || n->token != token_identifier || !n->child.str) return -1;
	for (int i = 0; i < cp_n; i++) if (text_equal(cp_name[i], n->child.str)) return i;
	if (cp_n == CP_NAMES) { cp_bad = 1; return -1; }
	cp_name[cp_n] = n->child.str;
	cp_array[cp_n] = 0;
	cp_int[cp_n] = 0;
	cp_obj[cp_n] = 0;
	cp_oarr[cp_n] = 0;
	cp_alias[cp_n] = -1;
	cp_shape[cp_n] = -1;
	return cp_n++;
}

/* Index of a collected function, or -1. */
static int cp_fun_of (Node *n) {
	if (!n || n->token != token_identifier || !n->child.str) return -1;
	for (int i = 0; i < cp_nf; i++) if (text_equal(cp_fun_name[i], n->child.str)) return i;
	return -1;
}

/* Argument list of obj.prop(...), or NULL. */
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

/* console.print(...) */
static int cp_is_print (Node *n) { return cp_call_prop(n, "console", "print") != NULL; }

/* Digits of value.toFixed(n) when n is an integer literal, else -1. */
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

/* Argument of math.sqrt(...), or NULL. */
static Node *cp_sqrt_arg (Node *n) {
	Node *args = cp_call_prop(n, "math", "sqrt");
	if (!args || !args->child.nodes || args->child.nodes->length != 1) return NULL;
	return args->child.nodes->items[0];
}

/* Expression the certified program path can evaluate. */
static int cp_expr_ok (Node *n);
/* Shape of an object expression, or -1. */
static int cp_obj_shape_expr (Node *n);
/* Array literal whose elements are objects of one shape. */
static int cp_obj_array_lit (Node *n);
/* An array literal node, empty or not. */
static int cp_is_array_lit (Node *n);
/* A sealed object literal with named fields. */
static int cp_is_obj_lit (Node *n);
/* Field index of name in shape, or -1. */
static int cp_field_ix (int sh, Text *name);
/* Intern an object-literal shape. Returns the shape index, or -1. */
static int cp_shape_of_lit (Node *n);
/* Numeric field read obj.name or arr[i].name. */
static int cp_prop_num (Node *n, Node **base, Text **key);

/* Every argument is a certified numeric expression. */
static int cp_args_ok (Node *args) {
	if (!args || !args->child.nodes) return 0;
	for (size_t i = 0; i < args->child.nodes->length; i++) if (!cp_expr_ok(args->child.nodes->items[i])) return 0;
	return 1;
}

/* Shape of an object expression, or -1. */
static int cp_obj_shape_expr (Node *n) {
	n = cf_unwrap_expr(n);
	if (!n) return -1;
	if (cp_is_obj_lit(n)) {
		int sh = cp_shape_of_lit(n);
		if (sh < 0) return -1;
		for (size_t i = 0; i < n->child.nodes->length; i++) {
			Node *e = n->child.nodes->items[i];
			if (!e || !e->child.nodes || e->child.nodes->length != 2 || !cp_expr_ok(e->child.nodes->items[1])) return -1;
		}
		return sh;
	}
	if (n->token == token_identifier) {
		int id = cp_id(n);
		if (id >= 0 && (cp_obj[id] || cp_alias[id] >= 0) && !cp_oarr[id]) return cp_shape[id];
		return -1;
	}
	if (n->token == token_expression && n->props == token_membership && n->child.nodes && n->child.nodes->length == 2) {
		Node *a = n->child.nodes->items[0];
		int id = a && a->token == token_identifier ? cp_id(a) : -1;
		if (id >= 0 && cp_oarr[id] && cp_expr_ok(n->child.nodes->items[1])) return cp_shape[id];
		return -1;
	}
	if (n->token == token_expression && n->props == token_expression && n->child.nodes) {
		Node *callee = n->child.nodes->items[0];
		int f = callee && callee->token == token_identifier ? cp_fun_of(callee) : -1;
		if (f >= 0 && cp_ret_obj[f] && cp_args_ok(nodes_get(n->child.nodes, 1))) return cp_ret_sh[f];
	}
	return -1;
}

/* Array literal whose elements are objects of one shape. */
static int cp_obj_array_lit (Node *n) {
	n = cf_unwrap_expr(n);
	if (!cp_is_array_lit(n) || !n->child.nodes->length) return -1;
	int sh = -1;
	for (size_t i = 0; i < n->child.nodes->length; i++) {
		int s = cp_obj_shape_expr(n->child.nodes->items[i]);
		if (s < 0) return -1;
		if (sh < 0) sh = s;
		else if (s != sh) return -1;
	}
	return sh;
}

/* Expression the certified program path can evaluate. */
static int cp_expr_ok (Node *n) {
	n = cf_unwrap_expr(n);
	if (!n || cp_bad) return 0;
	if (n->token == token_literal) return n->value == token_number && n->literal_exact == 1;
	if (n->token == token_identifier) {
		int id = cp_id(n);
		return id >= 0 && !cp_obj[id] && !cp_oarr[id] && cp_alias[id] < 0;
	}
	if (cp_is_array_lit(n)) return 0;
	if (n->token != token_expression || n->child_kind != CHILD_NODES || !n->child.nodes) return 0;
	if (n->value != token_operator) return n->child.nodes->length == 1 && cp_expr_ok(n->child.nodes->items[0]);
	if (n->props == token_properties) {
		Node *base = NULL;
		Text *key = NULL;
		if (!cp_prop_num(n, &base, &key)) return 0;
		int sh = cp_obj_shape_expr(base);
		return sh >= 0 && cp_field_ix(sh, key) >= 0;
	}
	if (n->props == token_membership) {
		Node *a = n->child.nodes->items[0];
		int id = a && a->token == token_identifier ? cp_id(a) : -1;
		if (id >= 0 && cp_oarr[id]) return 0;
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
	if (cf_prefix_arg(n)) return cp_expr_ok(cf_prefix_arg(n));
	if (n->props == token_addition || n->props == token_subtract || n->props == token_multiply || n->props == token_division)
		return n->child.nodes->length == 2 && cp_expr_ok(n->child.nodes->items[0]) && cp_expr_ok(n->child.nodes->items[1]);
	if (n->props == token_logical_and || n->props == token_logical_or)
		return n->child.nodes->length == 2 && cp_expr_ok(n->child.nodes->items[0]) && cp_expr_ok(n->child.nodes->items[1]);
	if (lf_compare(n->props) && n->props != token_compare && n->props != token_uncompare)
		return n->child.nodes->length == 2 && cp_expr_ok(n->child.nodes->items[0]) && cp_expr_ok(n->child.nodes->items[1]);
	return 0;
}

/* An array literal node, empty or not. */
static int cp_is_array_lit (Node *n) {
	n = cf_unwrap_expr(n);
	return n && n->child_kind == CHILD_NODES && n->child.nodes
		&& (n->token == token_membership || (n->token == token_expression && n->value == token_membership));
}

/* An empty array literal. */
static int cp_empty_array (Node *n) {
	n = cf_unwrap_expr(n);
	return cp_is_array_lit(n) && n->child.nodes->length == 0;
}

/* A sealed object literal with named fields. */
static int cp_is_obj_lit (Node *n) {
	n = cf_unwrap_expr(n);
	return n && n->token == token_subroutine && n->types == token_subroutine && n->child_kind == CHILD_NODES && n->child.nodes && n->child.nodes->length;
}

/* Field index of name in shape, or -1. */
static int cp_field_ix (int sh, Text *name) {
	if (sh < 0 || sh >= cp_nsh || !name) return -1;
	for (int i = 0; i < cp_sh_nf[sh]; i++) if (text_equal(cp_sh_key[sh][i], name)) return i;
	return -1;
}

/* Intern an object-literal shape. Returns the shape index, or -1. */
static int cp_shape_of_lit (Node *n) {
	n = cf_unwrap_expr(n);
	if (!cp_is_obj_lit(n) || n->child.nodes->length > CP_FIELDS) return -1;
	Text *keys[CP_FIELDS];
	int nf = (int)n->child.nodes->length;
	for (int i = 0; i < nf; i++) {
		keys[i] = lit_entry_name(n->child.nodes->items[i]);
		if (!keys[i]) return -1;
	}
	for (int s = 0; s < cp_nsh; s++) {
		if (cp_sh_nf[s] != nf) continue;
		int same = 1;
		for (int i = 0; i < nf; i++) if (!text_equal(cp_sh_key[s][i], keys[i])) { same = 0; break; }
		if (same) return s;
	}
	if (cp_nsh == CP_SHAPES) return -1;
	int s = cp_nsh++;
	cp_sh_nf[s] = nf;
	for (int i = 0; i < nf; i++) cp_sh_key[s][i] = keys[i];
	return s;
}

/* Numeric field read obj.name or arr[i].name. */
static int cp_prop_num (Node *n, Node **base, Text **key) {
	n = cf_unwrap_expr(n);
	if (!n || (n->props != token_properties && n->props != token_assignment_properties) || !n->child.nodes || n->child.nodes->length != 2) return 0;
	Node *k = n->child.nodes->items[1];
	if (!k || k->token != token_identifier || !k->child.str) return 0;
	*base = n->child.nodes->items[0];
	*key = k->child.str;
	return 1;
}

/* Statement the certified program path can run. */
static int cp_stmt_ok (Node *n);

/* Function or loop body the certified program path can run. */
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

/* Auxiliary statements read clocks or print logs. Their output is buffered until the certified
   attempt succeeds, so adding them does not disable the numeric optimization. */
#define CP_AUX 32
static Node *cp_here;
static int cp_fn_ix;
static int cp_aux_enabled;
static int cp_aux_used;
static Text *cp_clock_binding[CP_AUX];
static int cp_clock_kind[CP_AUX]; /* 0 performance, 1 date, 2 named performance.now, 3 named date.now */
static int cp_clock_count;
static Text *cp_aux_name[CP_AUX];
static int cp_aux_owner[CP_AUX]; /* -1 top level, otherwise function index */
static int cp_aux_count;
static int cp_aux_bad;

/* Identifier name, or NULL. */
static Text *cp_aux_id (Node *n) {
	return n && n->token == token_identifier && n->child_kind == CHILD_STR ? n->child.str : NULL;
}

/* Index of name in names, or -1. */
static int cp_aux_find (Text **names, int count, Text *name) {
	if (!name) return -1;
	for (int i = 0; i < count; i++) if (text_equal(names[i], name)) return i;
	return -1;
}

/* String literal text, or NULL. */
static Text *cp_aux_string (Node *n) {
	n = cf_unwrap_expr(n);
	if (!n || n->token != token_literal || n->value != token_string) return NULL;
	if (n->child_kind == CHILD_STR) return n->child.str;
	if (n->child_kind == CHILD_STRS && n->child.strs) return texts_join(n->child.strs);
	return NULL;
}

/* Returns the clock binding used by a direct call, or -1. */
static int cp_aux_clock_call (Node *n) {
	n = cf_unwrap_expr(n);
	if (!n || n->token != token_expression || n->props != token_expression || n->child_kind != CHILD_NODES
			|| !n->child.nodes || n->child.nodes->length != 2) return -1;
	Node *callee = n->child.nodes->items[0], *args = n->child.nodes->items[1];
	if (!callee || !args || args->child_kind != CHILD_NODES || !args->child.nodes || args->child.nodes->length) return -1;
	Text *direct = cp_aux_id(callee);
	if (direct) {
		int k = cp_aux_find(cp_clock_binding, cp_clock_count, direct);
		return k >= 0 && cp_clock_kind[k] >= 2 ? k : -1;
	}
	if (callee->token == token_expression && callee->props == token_properties && callee->child_kind == CHILD_NODES
			&& callee->child.nodes && callee->child.nodes->length == 2) {
		Text *obj = cp_aux_id(callee->child.nodes->items[0]);
		Text *prop = cp_aux_id(callee->child.nodes->items[1]);
		int k = cp_aux_find(cp_clock_binding, cp_clock_count, obj);
		if (k >= 0 && cp_clock_kind[k] < 2 && prop && text_eq(prop, "now")) return k;
	}
	return -1;
}

/* Exact numeric literal. */
static int cp_aux_numeric_literal (Node *n) {
	n = cf_unwrap_expr(n);
	return n && n->token == token_literal && n->value == token_number && n->literal_exact == 1;
}

/* Clock read, an auxiliary name, or arithmetic of those with numeric literals. */
static int cp_aux_clock_expr (Node *n) {
	n = cf_unwrap_expr(n);
	if (!n) return 0;
	if (cp_aux_clock_call(n) >= 0) return 1;
	if (cp_aux_find(cp_aux_name, cp_aux_count, cp_aux_id(n)) >= 0) return 1;
	if (n->token != token_expression || n->value != token_operator || n->child_kind != CHILD_NODES || !n->child.nodes) return 0;
	NodeList *c = n->child.nodes;
	if (cf_prefix_arg(n)) return cp_aux_clock_expr(cf_prefix_arg(n));
	if ((n->props == token_addition || n->props == token_subtract || n->props == token_multiply || n->props == token_division)
			&& c->length == 2) {
		int a = cp_aux_clock_expr(c->items[0]), b = cp_aux_clock_expr(c->items[1]);
		return (a || b) && (a || cp_aux_numeric_literal(c->items[0])) && (b || cp_aux_numeric_literal(c->items[1]));
	}
	return 0;
}

/* Assignment node, with its right side stored to *rhs. */
static Node *cp_aux_assignment (Node *n, Node **rhs) {
	n = cf_unwrap_expr(cf_core(n));
	if (!n || n->token != token_expression || n->value != token_operator
			|| (n->props != token_assignment && n->props != token_initialize)
			|| n->child_kind != CHILD_NODES || !n->child.nodes || n->child.nodes->length != 2) return NULL;
	Node *lhs = n->child.nodes->items[0];
	if (!cp_aux_id(lhs)) return NULL;
	*rhs = n->child.nodes->items[1];
	return lhs;
}

/* The one print the certified program is allowed to observe. */
static int cp_aux_main_print (Node *n) {
	Node *args = cp_call_prop(n, "console", "print");
	Node *value = NULL;
	return args && args->child_kind == CHILD_NODES && args->child.nodes && args->child.nodes->length == 1
		&& cp_fixed_digits(args->child.nodes->items[0], &value) >= 0;
}

/* 1 = clock assignment, 2 = auxiliary print */
static int cp_aux_stmt (Node *n) {
	if (!cp_aux_enabled || !n) return 0;
	n = cf_unwrap_expr(cf_core(n));
	if (!n) return 0;
	Node *rhs = NULL;
	Node *lhs = cp_aux_assignment(n, &rhs);
	if (lhs && cp_aux_find(cp_aux_name, cp_aux_count, cp_aux_id(lhs)) >= 0 && cp_aux_clock_expr(rhs)) return 1;
	Node *args = cp_call_prop(n, "console", "print");
	if (!args || args->child_kind != CHILD_NODES || !args->child.nodes || cp_aux_main_print(n)) return 0;
	for (size_t i = 0; i < args->child.nodes->length; i++) {
		Node *a = args->child.nodes->items[i];
		if (!cp_aux_string(a) && !cp_aux_clock_expr(a) && !cp_aux_numeric_literal(a)) return 0;
	}
	return 2;
}

/* Collect clock bindings and auxiliary names. */
static void cp_aux_discover (Node *n, int owner) {
	if (!n) return;
	Node *rhs = NULL;
	Node *lhs = cp_aux_assignment(n, &rhs);
	if (lhs && lhs->types == TYPE_DECLARED && cp_aux_clock_expr(rhs)) {
		Text *name = cp_aux_id(lhs);
		if (lhs->declared == token_integer || lhs->declared == token_float
				|| cp_aux_find(cp_aux_name, cp_aux_count, name) >= 0 || cp_aux_count == CP_AUX) {
			cp_aux_bad = 1;
		} else {
			cp_aux_name[cp_aux_count] = name;
			cp_aux_owner[cp_aux_count++] = owner;
		}
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes)
		for (size_t i = 0; i < n->child.nodes->length; i++) cp_aux_discover(n->child.nodes->items[i], owner);
}

/* Reject an auxiliary name used outside the print path. */
static void cp_aux_check_refs (Node *n, int owner) {
	if (!n || cp_aux_bad) return;
	Text *id = cp_aux_id(n);
	if (id) {
		int k = cp_aux_find(cp_aux_name, cp_aux_count, id);
		if (k >= 0 && cp_aux_owner[k] != -1 && cp_aux_owner[k] != owner) cp_aux_bad = 1;
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes)
		for (size_t i = 0; i < n->child.nodes->length; i++) cp_aux_check_refs(n->child.nodes->items[i], owner);
}

/* Check that auxiliary statements stay within the clock-and-print rules. */
static void cp_aux_validate (Node *n, int owner) {
	if (!n || cp_aux_bad) return;
	Node *core = cf_core(n);
	if (core && core->token == token_statement && core->value == token_import) return;
	int aux = cp_aux_stmt(n);
	if (aux) {
		cp_aux_used = 1;
		cp_aux_check_refs(n, owner);
		return;
	}
	Text *id = cp_aux_id(n);
	if (id) {
		if (cp_aux_find(cp_aux_name, cp_aux_count, id) >= 0) cp_aux_bad = 1;
		if (n->types == TYPE_DECLARED
				&& (cp_aux_find(cp_clock_binding, cp_clock_count, id) >= 0 || text_eq(id, "console"))) cp_aux_bad = 1;
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		int property = n->token == token_expression && n->props == token_properties && n->child.nodes->length == 2;
		for (size_t i = 0; i < n->child.nodes->length; i++) {
			if (property && i == 1) continue;
			cp_aux_validate(n->child.nodes->items[i], owner);
		}
	}
}

/* Find clock bindings the certified program may print. */
static void cp_aux_prepare (Node *program) {
	cp_clock_count = cp_aux_count = cp_aux_used = cp_aux_bad = 0;
	if (!cp_aux_enabled || !program || !program->child.nodes) return;
	NodeList *list = program->child.nodes;
	int console = 0;
	for (size_t i = 0; i < list->length; i++) {
		Node *n = cf_core(list->items[i]);
		if (!n || n->token != token_statement || n->value != token_import) continue;
		if (n->child_kind != CHILD_NODES || !n->child.nodes) { cp_aux_bad = 1; continue; }
		Node *spec = nodes_get(n->child.nodes, 0), *binding = nodes_get(n->child.nodes, 1);
		if (!spec || !binding) { cp_aux_bad = 1; continue; }
		if (spec->types != token_builtin || spec->child_kind != CHILD_STRS) continue;
		Text *module = texts_join(spec->child.strs);
		int kind = text_eq(module, "performance") ? 0 : text_eq(module, "date") ? 1 : -1;
		Text *direct = cp_aux_id(binding);
		if (direct && kind >= 0) {
			if (cp_clock_count == CP_AUX || cp_aux_find(cp_clock_binding, cp_clock_count, direct) >= 0) cp_aux_bad = 1;
			else { cp_clock_binding[cp_clock_count] = direct; cp_clock_kind[cp_clock_count++] = kind; }
		} else if (binding->child_kind == CHILD_NODES && binding->child.nodes) {
			for (size_t j = 0; j < binding->child.nodes->length; j++) {
				Text *member = cp_aux_id(binding->child.nodes->items[j]);
				if (!member) continue;
				if (text_eq(module, "sys") && text_eq(member, "console")) console = 1;
				if (kind >= 0 && text_eq(member, "now")) {
					if (cp_clock_count == CP_AUX || cp_aux_find(cp_clock_binding, cp_clock_count, member) >= 0) cp_aux_bad = 1;
					else { cp_clock_binding[cp_clock_count] = member; cp_clock_kind[cp_clock_count++] = kind + 2; }
				}
			}
		}
	}
	if (!console) cp_aux_bad = 1;

	/* Clock names are the only source of auxiliary bindings. With none imported, discovery
	   cannot record a name, so the two full-program walks below have nothing to find. */
	if (!cp_aux_bad && cp_clock_count) {
		for (size_t i = 0; i < list->length; i++) {
			Node *n = cf_unwrap_expr(list->items[i]);
			int owner = -1;
			if (n && n->token == token_expression && n->props == token_assignment && n->child_kind == CHILD_NODES && n->child.nodes) {
				Node *lhs = nodes_get(n->child.nodes, 0), *rhs = nodes_get(n->child.nodes, 1);
				if (cp_aux_id(lhs) && rhs && rhs->token == token_literal && rhs->value == token_function)
					owner = cp_fun_of(lhs);
			}
			cp_aux_discover(list->items[i], owner);
		}
		for (size_t i = 0; i < list->length; i++) {
			Node *n = cf_unwrap_expr(list->items[i]);
			int owner = -1;
			if (n && n->token == token_expression && n->props == token_assignment && n->child_kind == CHILD_NODES && n->child.nodes) {
				Node *lhs = nodes_get(n->child.nodes, 0), *rhs = nodes_get(n->child.nodes, 1);
				if (cp_aux_id(lhs) && rhs && rhs->token == token_literal && rhs->value == token_function)
					owner = cp_fun_of(lhs);
			}
			cp_aux_validate(list->items[i], owner);
		}
	}
	for (int i = 0; i < cp_aux_count; i++) {
		if (cp_aux_find(cp_clock_binding, cp_clock_count, cp_aux_name[i]) >= 0) cp_aux_bad = 1;
	}
	if (cp_aux_bad) {
		cp_clock_count = cp_aux_count = cp_aux_used = 0;
		cp_aux_enabled = 0;
	}
}

/* Emit a clock read. */
static void cp_aux_emit_clock (Buf *buf, Node *n, int owner) {
	n = cf_unwrap_expr(n);
	int k = cp_aux_clock_call(n);
	if (k >= 0) {
		put(buf, cp_clock_kind[k] % 2 ? "cf_clock_now(1)" : "cf_clock_now(0)");
		return;
	}
	int v = cp_aux_find(cp_aux_name, cp_aux_count, cp_aux_id(n));
	if (v >= 0) {
		if (cp_aux_owner[v] >= 0 && cp_aux_owner[v] == owner) {
			put(buf, "cp_clock_local");
			put_i64(buf, v);
		} else {
			put(buf, "cf_clock_get(");
			put_i64(buf, v);
			put(buf, ")");
		}
		return;
	}
	if (cp_aux_numeric_literal(n)) {
		put(buf, "any_to_dec(");
		put_i64(buf, n->literal_coef);
		put(buf, ",");
		put_i64(buf, n->props);
		put(buf, ")");
		return;
	}
	NodeList *c = n->child.nodes;
	if (cf_prefix_arg(n)) {
		if (n->props == token_subtract) {
			put(buf, "any_to_sub(any_to_dec(0,0),");
			cp_aux_emit_clock(buf, cf_prefix_arg(n), owner);
			put(buf, ")");
		} else cp_aux_emit_clock(buf, cf_prefix_arg(n), owner);
		return;
	}
	put(buf, n->props == token_addition ? "any_to_add(" : n->props == token_subtract ? "any_to_sub("
		: n->props == token_multiply ? "any_to_mul(" : "any_to_div(");
	cp_aux_emit_clock(buf, c->items[0], owner);
	put(buf, ",");
	cp_aux_emit_clock(buf, c->items[1], owner);
	put(buf, ")");
}

/* Emit an auxiliary statement. */
static int cp_aux_emit (Buf *buf, Node *n) {
	int aux = cp_aux_stmt(n);
	if (!aux) return 0;
	n = cf_unwrap_expr(cf_core(n));
	int owner = cp_here ? cp_fn_ix : -1;
	if (aux == 1) {
		Node *rhs = NULL;
		Node *lhs = cp_aux_assignment(n, &rhs);
		int v = cp_aux_find(cp_aux_name, cp_aux_count, cp_aux_id(lhs));
		put(buf, "{");
		if (cp_aux_owner[v] >= 0) {
			put(buf, "cp_clock_local");
			put_i64(buf, v);
			put(buf, "=");
			cp_aux_emit_clock(buf, rhs, owner);
			put(buf, ";}");
		} else {
			put(buf, "cf_clock_set(");
			put_i64(buf, v);
			put(buf, ",");
			cp_aux_emit_clock(buf, rhs, owner);
			put(buf, ");}");
		}
		return 1;
	}
	Node *args = cp_call_prop(n, "console", "print");
	size_t count = args->child.nodes->length;
	put(buf, "{i64 cp_log[");
	put_i64(buf, (int64_t)(count ? count : 1));
	put(buf, "];");
	for (size_t i = 0; i < count; i++) {
		Node *a = args->child.nodes->items[i];
		put(buf, "cp_log[");
		put_i64(buf, (int64_t)i);
		put(buf, "]=");
		Text *str = cp_aux_string(a);
		if (str) {
			put(buf, "str_to_any(_s");
			put_i64(buf, string_slot(str));
			put(buf, ")");
		} else cp_aux_emit_clock(buf, a, owner);
		put(buf, ";");
	}
	put(buf, "cf_capture_print(");
	put_i64(buf, (int64_t)count);
	put(buf, ",cp_log);}");
	return 1;
}

/* Statement the certified program path can run. */
static int cp_stmt_ok (Node *n) {
	if (!n || cp_bad) return 0;
	if (cp_aux_stmt(n)) return 1;
	if (n->token == token_subroutine || (n->token == token_expression && n->value != token_operator)) return cp_body_ok(n);
	Node *core = cf_core(n);
	if (core && core->token == token_statement && core->value == token_import) return 1;
	if (core && core->token == token_statement && core->value == token_return) {
		Node *v = core->child.nodes && core->child.nodes->length ? core->child.nodes->items[0] : NULL;
		return !v || cp_expr_ok(v) || cp_obj_shape_expr(v) >= 0;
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
			int osh = cp_obj_array_lit(rhs);
			if (osh >= 0) { if (id >= 0) { cp_oarr[id] = 1; cp_shape[id] = osh; } return id >= 0; }
			osh = cp_obj_shape_expr(rhs);
			if (osh >= 0) {
				if (id >= 0) {
					cp_obj[id] = 1;
					cp_shape[id] = osh;
					Node *r = cf_unwrap_expr(rhs);
					if (r && r->props == token_membership && r->child.nodes) {
						Node *a = r->child.nodes->items[0];
						int aid = a && a->token == token_identifier ? cp_id(a) : -1;
						cp_alias[id] = aid;
					} else cp_alias[id] = -1;
				}
				return id >= 0;
			}
			return id >= 0 && cp_expr_ok(rhs);
		}
		if (lhs && lhs->token == token_expression && (lhs->props == token_membership || lhs->props == token_assignment_membership)) {
			Node *a = lhs->child.nodes->items[0];
			int id = a && a->token == token_identifier ? cp_id(a) : -1;
			Node *rhs = nodes_get(n->child.nodes, 1);
			if (id >= 0 && (cp_oarr[id] || cp_obj_shape_expr(rhs) >= 0)) {
				cp_oarr[id] = 1;
				int sh = cp_obj_shape_expr(rhs);
				if (sh >= 0) cp_shape[id] = sh;
				return id >= 0 && cp_expr_ok(lhs->child.nodes->items[1]) && sh >= 0;
			}
			if (id >= 0) cp_array[id] = 1;
			return id >= 0 && cp_expr_ok(lhs->child.nodes->items[1]) && cp_expr_ok(rhs);
		}
		if (lhs && (lhs->props == token_properties || lhs->props == token_assignment_properties)) {
			Node *base = NULL;
			Text *key = NULL;
			if (!cp_prop_num(lhs, &base, &key) && lhs->props == token_assignment_properties) {
				Node *k = lhs->child.nodes ? lhs->child.nodes->items[1] : NULL;
				base = lhs->child.nodes ? lhs->child.nodes->items[0] : NULL;
				key = k && k->token == token_identifier ? k->child.str : NULL;
			}
			int sh = cp_obj_shape_expr(base);
			return sh >= 0 && cp_field_ix(sh, key) >= 0 && cp_expr_ok(nodes_get(n->child.nodes, 1));
		}
	}
	if ((n->props == token_increment || n->props == token_decrement) && lhs && lhs->token == token_identifier) return cp_id(lhs) >= 0;
	if (n->props == token_assignment_addition || n->props == token_assignment_subtract
			|| n->props == token_assignment_multiply || n->props == token_assignment_division) {
		if (lhs && lhs->token == token_identifier) return cp_id(lhs) >= 0 && cp_expr_ok(nodes_get(n->child.nodes, 1));
		if (lhs && (lhs->props == token_properties || lhs->props == token_assignment_properties)) {
			Node *base = lhs->child.nodes ? lhs->child.nodes->items[0] : NULL;
			Node *k = lhs->child.nodes ? lhs->child.nodes->items[1] : NULL;
			Text *key = k && k->token == token_identifier ? k->child.str : NULL;
			int sh = cp_obj_shape_expr(base);
			return sh >= 0 && cp_field_ix(sh, key) >= 0 && cp_expr_ok(nodes_get(n->child.nodes, 1));
		}
	}
	return 0;
}

/* Record object-returning functions before the program walk sees their calls. */
static void cp_prescan_obj_funs (void) {
	for (int f = 0; f < cp_nf; f++) {
		cp_ret_obj[f] = 0;
		cp_ret_sh[f] = -1;
		Node *fn = cp_fun[f];
		if (!fn->child.nodes || fn->child.nodes->length < 2) continue;
		Node *body = cf_core(fn->child.nodes->items[1]);
		if (!body || !body->child.nodes) continue;
		for (size_t i = 0; i < body->child.nodes->length; i++) {
			Node *core = cf_core(body->child.nodes->items[i]);
			if (!core || core->token != token_statement || core->value != token_return) continue;
			Node *v = core->child.nodes && core->child.nodes->length ? core->child.nodes->items[0] : NULL;
			int sh = cp_obj_shape_expr(v);
			if (sh >= 0) { cp_ret_obj[f] = 1; cp_ret_sh[f] = sh; }
		}
	}
}

/* Collect top-level function literals. */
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

/* Whether the certified program path can take over the whole program. */
static int cf_program_ready (Node *program);

/* Emit a certified program expression. */
static void cp_emit_expr (Buf *buf, Node *n);
/* Emit a certified object value. */
static void cp_emit_obj (Buf *buf, Node *n);
/* Emit one certified program statement. */
static void cp_emit_stmt (Buf *buf, Node *n);
/* Emit a statement list. */
static void cp_emit_body (Buf *buf, Node *body);
/* Whether n is a whole-number literal. */
static int cp_int_lit (Node *n);
/* Whether n is a proven integer expression under the current cp_int marks. */
static int cp_int_expr (Node *n);

static int cp_local[CP_NAMES];
static int cp_jobs;
static int cp_in_par, cp_job_emit;
static Node *cp_job_loop[32];
static Node *cp_job_fn[32];
static int cp_job_fn_ix[32];
/* Whether n is a parameter of the function being emitted. */
static int cp_param (Node *n);

/* Mark names assigned in a function as locals. */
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

/* Whether n is a parameter of the function being emitted. */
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

/* Emit a scalar name as a certified local. */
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

/* Emit a proven integer name as an i64 local. */
static void cp_put_int (Buf *buf, Node *n) {
	int p = cp_param(n);
	if (p >= 0) {
		put(buf, "cp_ip");
		put_i64(buf, p);
		return;
	}
	int id = cp_id(n);
	if (cp_here && id >= 0 && cp_local[id]) {
		put(buf, "cp_IL[");
		put_i64(buf, cp_fn_ix);
		put(buf, "][");
		put_i64(buf, id);
		put(buf, "]");
		return;
	}
	put(buf, "cp_si[");
	put_i64(buf, id);
	put(buf, "]");
}

/* Emit a proven integer expression. */
static void cp_emit_i64 (Buf *buf, Node *n) {
	n = cf_unwrap_expr(n);
	if (cp_int_lit(n)) {
		put_i64(buf, n->literal_coef);
		put(buf, "LL");
		return;
	}
	if (n->token == token_identifier) {
		cp_put_int(buf, n);
		return;
	}
	if (n->value != token_operator) {
		cp_emit_i64(buf, n->child.nodes->items[0]);
		return;
	}
	if (cf_prefix_arg(n)) {
		if (n->props == token_subtract) {
			put(buf, "(-");
			cp_emit_i64(buf, cf_prefix_arg(n));
			put(buf, ")");
		} else cp_emit_i64(buf, cf_prefix_arg(n));
		return;
	}
	put(buf, "(");
	cp_emit_i64(buf, n->child.nodes->items[0]);
	put(buf, n->props == token_addition ? "+" : n->props == token_subtract ? "-" : "*");
	cp_emit_i64(buf, n->child.nodes->items[1]);
	put(buf, ")");
}

/* Emit an integer comparison of two proven integer expressions. */
static void cp_emit_icmp (Buf *buf, Node *cond) {
	cond = cf_unwrap_expr(cond);
	cp_emit_i64(buf, cond->child.nodes->items[0]);
	put(buf, lf_compare(cond->props));
	cp_emit_i64(buf, cond->child.nodes->items[1]);
}

/* Emit a pointer to the certified object named by n. */
static void cp_emit_obj_ptr (Buf *buf, Node *n);

/* Emit a certified object value. */
static void cp_emit_obj (Buf *buf, Node *n) {
	n = cf_unwrap_expr(n);
	if (cp_is_obj_lit(n)) {
		int sh = cp_shape_of_lit(n);
		put(buf, "({Cpo _oo={0};");
		for (size_t i = 0; i < n->child.nodes->length; i++) {
			Node *e = n->child.nodes->items[i];
			Text *key = lit_entry_name(e);
			int fi = cp_field_ix(sh, key);
			put(buf, "_oo.f[");
			put_i64(buf, fi);
			put(buf, "]=");
			cp_emit_expr(buf, e->child.nodes->items[1]);
			put(buf, ";");
		}
		put(buf, "_oo;})");
		return;
	}
	if (n && n->token == token_expression && n->props == token_expression && n->child.nodes) {
		Node *callee = n->child.nodes->items[0];
		int f = callee && callee->token == token_identifier ? cp_fun_of(callee) : -1;
		if (f >= 0 && cp_ret_obj[f]) {
			put(buf, "cp_f");
			put_i64(buf, f);
			put(buf, "(");
			Node *args = nodes_get(n->child.nodes, 1);
			if (args && args->child.nodes) for (size_t i = 0; i < args->child.nodes->length; i++) {
				if (i) put(buf, ",");
				cp_emit_expr(buf, args->child.nodes->items[i]);
			}
			put(buf, ")");
			return;
		}
	}
	put(buf, "(*");
	cp_emit_obj_ptr(buf, n);
	put(buf, ")");
}

/* Emit a pointer to the certified object named by n. */
static void cp_emit_obj_ptr (Buf *buf, Node *n) {
	n = cf_unwrap_expr(n);
	if (n && n->token == token_identifier) {
		int id = cp_id(n);
		if (cp_alias[id] >= 0) {
			put(buf, "cp_ap[");
			put_i64(buf, id);
			put(buf, "]");
			return;
		}
		put(buf, "&cp_os[");
		put_i64(buf, id);
		put(buf, "]");
		return;
	}
	if (n && n->props == token_membership && n->child.nodes && n->child.nodes->length == 2) {
		Node *arr = n->child.nodes->items[0];
		int id = arr && arr->token == token_identifier ? cp_id(arr) : -1;
		put(buf, "cp_optr(");
		put_i64(buf, id);
		put(buf, ",");
		if (cp_int_expr(n->child.nodes->items[1])) cp_emit_i64(buf, n->child.nodes->items[1]);
		else {
			put(buf, "({cfv _oi=");
			cp_emit_expr(buf, n->child.nodes->items[1]);
			put(buf, ";i64 _ok;cp_index(_oi,&_ok)?_ok:-1;})");
		}
		put(buf, ")");
		return;
	}
	put(buf, "((Cpo*)0)");
}

/* Emit a certified object field. */
static void cp_emit_field (Buf *buf, Node *n) {
	Node *base = NULL;
	Text *key = NULL;
	cp_prop_num(n, &base, &key);
	int sh = cp_obj_shape_expr(base);
	int fi = cp_field_ix(sh, key);
	cp_emit_obj_ptr(buf, base);
	put(buf, "->f[");
	put_i64(buf, fi);
	put(buf, "]");
}

/* Emit a certified program expression. */
static void cp_emit_expr (Buf *buf, Node *n) {
	n = cf_unwrap_expr(n);
	if (n->token == token_literal) {
		cf_put_lit(buf, n);
		return;
	}
	if (n->props == token_properties) {
		cp_emit_field(buf, n);
		return;
	}
	if (n->token == token_identifier) {
		int id = cp_id(n);
		if (cp_array[id] && cp_param(n) < 0) { put(buf, "cf_make(0,1e300)"); return; }
		if (cp_array[id]) { put(buf, "cf_make(0,1e300)"); return; }
		if (cp_int[id]) {
			put(buf, "cf_from_i(");
			cp_put_int(buf, n);
			put(buf, ")");
			return;
		}
		cp_put_scalar(buf, n);
		return;
	}
	if (n->props == token_membership) {
		Node *arr = n->child.nodes->items[0];
		int p = cp_param(arr);
		int ix_int = cp_int_expr(n->child.nodes->items[1]);
		put(buf, ix_int ? "cp_getk(" : "cp_get(");
		if (p >= 0 && cp_array[cp_id(arr)]) {
			if (cp_job_emit) { put(buf, "((int*)cp_ctx)["); put_i64(buf, p); put(buf, "]"); }
			else { put(buf, "cp_r"); put_i64(buf, p); }
		} else put_i64(buf, cp_id(arr));
		put(buf, ",");
		if (ix_int) cp_emit_i64(buf, n->child.nodes->items[1]);
		else cp_emit_expr(buf, n->child.nodes->items[1]);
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
			} else if (cp_int_expr(args->child.nodes->items[i]) && f >= 0) {
				Node *params = cp_fun[f]->child.nodes ? cp_fun[f]->child.nodes->items[0] : NULL;
				int pid = params && params->child.nodes && i < params->child.nodes->length
					? cp_id(params->child.nodes->items[i]) : -1;
				if (pid >= 0 && cp_int[pid]) cp_emit_i64(buf, args->child.nodes->items[i]);
				else cp_emit_expr(buf, args->child.nodes->items[i]);
			} else cp_emit_expr(buf, args->child.nodes->items[i]);
		}
		put(buf, ")");
		return;
	}
	if (cf_prefix_arg(n)) {
		if (cp_int_expr(n)) {
			put(buf, "cf_from_i(");
			cp_emit_i64(buf, n);
			put(buf, ")");
			return;
		}
		if (n->props == token_subtract) {
			put(buf, "cf_neg(");
			cp_emit_expr(buf, cf_prefix_arg(n));
			put(buf, ")");
		} else cp_emit_expr(buf, cf_prefix_arg(n));
		return;
	}
	if (cp_int_expr(n)) {
		put(buf, "cf_from_i(");
		cp_emit_i64(buf, n);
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

/* Whether n writes the array element at index. */
static int cp_index_write (Node *n, Node *index) {
	n = cf_unwrap_expr(n);
	if (!n || n->props != token_assignment || !n->child.nodes) return 0;
	Node *lhs = n->child.nodes->items[0];
	if (!lhs || (lhs->props != token_membership && lhs->props != token_assignment_membership) || !lhs->child.nodes) return 0;
	Node *ix = cf_unwrap_expr(lhs->child.nodes->items[1]);
	return ix && index && ix->token == token_identifier && index->token == token_identifier
		&& text_equal(ix->child.str, index->child.str);
}

/* Loop body assigns locals and writes array elements only at the counted index. */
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

/* Emit an array name. */
static void cp_put_arr (Buf *buf, Node *arr) {
	int p = cp_param(arr);
	int id = arr && arr->token == token_identifier ? cp_id(arr) : -1;
	if (p >= 0 && id >= 0 && cp_array[id]) { put(buf, "cp_r"); put_i64(buf, p); }
	else put_i64(buf, id);
}

/* See whether a loop only reads one array and writes another. */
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

/* Emit a loop that copies or updates arrays without overlapping aliases. */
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

/* Whether n mentions an auxiliary clock or print name. */
static int cp_aux_contains (Node *n, unsigned *seen) {
	if (!n) return 0;
	if (cp_aux_stmt(n)) return 1;
	Text *id = cp_aux_id(n);
	if (id) {
		int f = cp_fun_of(n);
		if (f >= 0 && !(*seen & (1u << f))) {
			*seen |= 1u << f;
			if (cp_aux_contains(cp_fun[f], seen)) return 1;
		}
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes)
		for (size_t i = 0; i < n->child.nodes->length; i++)
			if (cp_aux_contains(n->child.nodes->items[i], seen)) return 1;
	return 0;
}

/* Emit one certified program statement. */
static void cp_emit_stmt (Buf *buf, Node *n) {
	Node *core = cf_core(n);
	if (cp_aux_emit(buf, n)) return;
	if (core && core->token == token_statement && core->value == token_import) return;
	if (core && core->token == token_statement && core->value == token_return) {
		put(buf, "return ");
		if (core->child.nodes && core->child.nodes->length && core->child.nodes->items[0]) {
			if (cp_here && cp_ret_obj[cp_fn_ix]) cp_emit_obj(buf, core->child.nodes->items[0]);
			else cp_emit_expr(buf, core->child.nodes->items[0]);
		} else put(buf, cp_here && cp_ret_obj[cp_fn_ix] ? "(Cpo){0}" : "cf_make(0,0)");
		put(buf, ";");
		return;
	}
	if (core && core->token == token_statement && core->value == token_if) {
		Node *cond = cf_unwrap_expr(core->child.nodes->items[0]);
		if (cond && lf_compare(cond->props) && cp_int_expr(cond->child.nodes->items[0]) && cp_int_expr(cond->child.nodes->items[1])) {
			put(buf, "if(");
			cp_emit_icmp(buf, cond);
			put(buf, "){");
		} else {
			put(buf, "if(cp_cmp(");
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
		}
		cp_emit_body(buf, core->child.nodes->items[1]);
		put(buf, "}");
		return;
	}
	if (core && core->token == token_statement && (core->value == token_for || core->value == token_while)) {
		if (core->value == token_while) {
			Node *cond = cf_unwrap_expr(core->child.nodes->items[0]);
			if (cond && lf_compare(cond->props) && cp_int_expr(cond->child.nodes->items[0]) && cp_int_expr(cond->child.nodes->items[1])) {
				put(buf, "while(");
				cp_emit_icmp(buf, cond);
				put(buf, "){");
			} else {
				put(buf, "while(cp_cmp(");
				cp_emit_expr(buf, cond->child.nodes->items[0]);
				put(buf, ",");
				cp_emit_expr(buf, cond->child.nodes->items[1]);
				put(buf, ",0)){");
			}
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
		if (independent && cp_aux_used) {
			unsigned seen = 0;
			if (cp_aux_contains(core, &seen)) independent = 0;
		}
		if (independent) {
			int job = cp_jobs++;
			cp_job_loop[job] = core;
			cp_job_fn[job] = cp_here;
			cp_job_fn_ix[job] = cp_fn_ix;
			put(buf, "{i64 _pn=0;int _pa=0;");
			if (cp_int_expr(cond->child.nodes->items[1])) {
				put(buf, "_pn=");
				cp_emit_i64(buf, cond->child.nodes->items[1]);
				put(buf, ";_pa=_pn>=64;");
			} else {
				put(buf, "{cfv _pl=");
				cp_emit_expr(buf, cond->child.nodes->items[1]);
				put(buf, ";_pa=cp_whole(_pl,&_pn)&&_pn>=64;}");
			}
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
		if (buf->length && buf->bytes[buf->length - 1] == ';') buf->length--;
		put(buf, ";");
		if (lf_compare(cond->props) && cp_int_expr(cond->child.nodes->items[0]) && cp_int_expr(cond->child.nodes->items[1]))
			cp_emit_icmp(buf, cond);
		else {
			put(buf, "cp_cmp(");
			cp_emit_expr(buf, cond->child.nodes->items[0]);
			put(buf, ",");
			cp_emit_expr(buf, cond->child.nodes->items[1]);
			put(buf, ",0)");
		}
		put(buf, ";");
		cp_emit_stmt(buf, head->items[2]);
		if (buf->length && buf->bytes[buf->length - 1] == ';') buf->length--;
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
		if (cp_oarr[id]) {
			Node *lit = cf_unwrap_expr(rhs);
			put(buf, "cp_oreset(");
			put_i64(buf, id);
			put(buf, ");");
			if (cp_is_array_lit(lit)) {
				for (size_t i = 0; i < lit->child.nodes->length; i++) {
					put(buf, "cp_osetk(");
					put_i64(buf, id);
					put(buf, ",");
					put_i64(buf, (int64_t)i);
					put(buf, ",");
					cp_emit_obj(buf, lit->child.nodes->items[i]);
					put(buf, ");");
				}
			}
			return;
		}
		if (cp_alias[id] >= 0) {
			put(buf, "cp_ap[");
			put_i64(buf, id);
			put(buf, "]=");
			cp_emit_obj_ptr(buf, rhs);
			put(buf, ";");
			return;
		}
		if (cp_obj[id]) {
			put(buf, "cp_os[");
			put_i64(buf, id);
			put(buf, "]=");
			cp_emit_obj(buf, rhs);
			put(buf, ";");
			return;
		}
		if (cp_int[id] && cp_int_expr(rhs)) {
			cp_put_int(buf, lhs);
			put(buf, "=");
			cp_emit_i64(buf, rhs);
			put(buf, ";");
		} else {
			cp_put_scalar(buf, lhs);
			put(buf, "=");
			cp_emit_expr(buf, rhs);
			put(buf, ";");
		}
		return;
	}
	if ((n->props == token_assignment || n->props == token_initialize) && lhs && (lhs->props == token_properties || lhs->props == token_assignment_properties)) {
		cp_emit_field(buf, lhs);
		put(buf, n->props == token_assignment || n->props == token_initialize ? "=" : n->props == token_assignment_addition ? "=cf_add(" : n->props == token_assignment_subtract ? "=cf_sub(" : n->props == token_assignment_multiply ? "=cf_mul(" : "=cf_div(");
		if (n->props != token_assignment && n->props != token_initialize) {
			cp_emit_field(buf, lhs);
			put(buf, ",");
		}
		cp_emit_expr(buf, n->child.nodes->items[1]);
		if (n->props != token_assignment && n->props != token_initialize) put(buf, ")");
		put(buf, ";");
		return;
	}
	if ((n->props == token_assignment || n->props == token_initialize) && lhs && (lhs->props == token_membership || lhs->props == token_assignment_membership)) {
		Node *arr = lhs->child.nodes->items[0];
		int aid = arr && arr->token == token_identifier ? cp_id(arr) : -1;
		if (aid >= 0 && cp_oarr[aid]) {
			put(buf, "cp_osetk(");
			put_i64(buf, aid);
			put(buf, ",");
			if (cp_int_expr(lhs->child.nodes->items[1])) cp_emit_i64(buf, lhs->child.nodes->items[1]);
			else cp_emit_expr(buf, lhs->child.nodes->items[1]);
			put(buf, ",");
			cp_emit_obj(buf, n->child.nodes->items[1]);
			put(buf, ");");
			return;
		}
		int p = cp_param(arr);
		int ix_int = cp_int_expr(lhs->child.nodes->items[1]);
		put(buf, ix_int ? "cp_setk(" : "cp_set(");
		if (p >= 0 && cp_array[cp_id(arr)]) {
			if (cp_job_emit) { put(buf, "((int*)cp_ctx)["); put_i64(buf, p); put(buf, "]"); }
			else { put(buf, "cp_r"); put_i64(buf, p); }
		} else put_i64(buf, cp_id(arr));
		put(buf, ",");
		if (ix_int) cp_emit_i64(buf, lhs->child.nodes->items[1]);
		else cp_emit_expr(buf, lhs->child.nodes->items[1]);
		put(buf, ",");
		cp_emit_expr(buf, n->child.nodes->items[1]);
		put(buf, ");");
		return;
	}
	if (n->props == token_increment || n->props == token_decrement) {
		int id = lhs && lhs->token == token_identifier ? cp_id(lhs) : -1;
		if (id >= 0 && cp_int[id]) {
			cp_put_int(buf, lhs);
			put(buf, n->props == token_increment ? "++;" : "--;");
			return;
		}
		cp_put_scalar(buf, lhs);
		put(buf, "=");
		put(buf, n->props == token_increment ? "cf_add(" : "cf_sub(");
		cp_put_scalar(buf, lhs);
		put(buf, ",cf_num(any_to_dec(1,0)));");
		return;
	}
	if ((n->props == token_assignment_addition || n->props == token_assignment_subtract
			|| n->props == token_assignment_multiply || n->props == token_assignment_division)
			&& lhs && (lhs->props == token_properties || lhs->props == token_assignment_properties)) {
		cp_emit_field(buf, lhs);
		put(buf, n->props == token_assignment_addition ? "=cf_add(" : n->props == token_assignment_subtract ? "=cf_sub("
			: n->props == token_assignment_multiply ? "=cf_mul(" : "=cf_div(");
		cp_emit_field(buf, lhs);
		put(buf, ",");
		cp_emit_expr(buf, n->child.nodes->items[1]);
		put(buf, ");");
		return;
	}
	if ((n->props == token_assignment_addition || n->props == token_assignment_subtract
			|| n->props == token_assignment_multiply || n->props == token_assignment_division)
			&& lhs && lhs->token == token_identifier) {
		int id = cp_id(lhs);
		if (cp_int[id] && cp_int_expr(n->child.nodes->items[1]) && n->props != token_assignment_division) {
			cp_put_int(buf, lhs);
			put(buf, n->props == token_assignment_addition ? "+=" : n->props == token_assignment_subtract ? "-=" : "*=");
			cp_emit_i64(buf, n->child.nodes->items[1]);
			put(buf, ";");
			return;
		}
		cp_put_scalar(buf, lhs);
		put(buf, n->props == token_assignment_addition ? "=cf_add(" : n->props == token_assignment_subtract ? "=cf_sub("
			: n->props == token_assignment_multiply ? "=cf_mul(" : "=cf_div(");
		cp_put_scalar(buf, lhs);
		put(buf, ",");
		cp_emit_expr(buf, n->child.nodes->items[1]);
		put(buf, ");");
	}
}

/* Emit a statement list. */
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

/* Whether n is a whole-number literal. */
static int cp_int_lit (Node *n) {
	n = cf_unwrap_expr(n);
	return n && n->token == token_literal && n->value == token_number && n->literal_exact == 1 && n->props == 0;
}

/* Whether n is a proven integer expression under the current cp_int marks. */
static int cp_int_expr (Node *n) {
	n = cf_unwrap_expr(n);
	if (!n) return 0;
	if (cp_int_lit(n)) return 1;
	if (n->token == token_identifier) {
		int id = cp_id(n);
		return id >= 0 && cp_int[id] && !cp_array[id] && !cp_obj[id] && !cp_oarr[id] && cp_alias[id] < 0;
	}
	if (n->token != token_expression || n->child_kind != CHILD_NODES || !n->child.nodes) return 0;
	if (n->value != token_operator) return n->child.nodes->length == 1 && cp_int_expr(n->child.nodes->items[0]);
	if (cf_prefix_arg(n)) return cp_int_expr(cf_prefix_arg(n));
	if (n->props == token_addition || n->props == token_subtract || n->props == token_multiply)
		return n->child.nodes->length == 2 && cp_int_expr(n->child.nodes->items[0]) && cp_int_expr(n->child.nodes->items[1]);
	return 0;
}

/* Drop integer marks for names written with a non-integer value. Returns 1 if a mark changed. */
static int cp_int_kill (Node *n) {
	if (!n) return 0;
	int changed = 0;
	Node *e = cf_unwrap_expr(n);
	if (e && e->token == token_expression && e->value == token_operator && e->child.nodes) {
		Node *lhs = e->child.nodes->items[0];
		int write = e->props == token_assignment || e->props == token_initialize
			|| e->props == token_increment || e->props == token_decrement
			|| e->props == token_assignment_addition || e->props == token_assignment_subtract
			|| e->props == token_assignment_multiply || e->props == token_assignment_division;
		if (write && lhs && lhs->token == token_identifier) {
			int id = cp_id(lhs);
			if (id >= 0 && cp_int[id]) {
				int keep = 0;
				if (e->props == token_increment || e->props == token_decrement) keep = 1;
				else if (e->props == token_assignment || e->props == token_initialize)
					keep = cp_int_expr(nodes_get(e->child.nodes, 1));
				else if (e->props == token_assignment_addition || e->props == token_assignment_subtract
						|| e->props == token_assignment_multiply)
					keep = cp_int_expr(nodes_get(e->child.nodes, 1));
				if (!keep) { cp_int[id] = 0; changed = 1; }
			}
		}
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes)
		for (size_t i = 0; i < n->child.nodes->length; i++) changed |= cp_int_kill(n->child.nodes->items[i]);
	return changed;
}

/* Drop a parameter mark when a call passes a non-integer argument. */
static int cp_int_kill_calls (Node *n) {
	if (!n) return 0;
	int changed = 0;
	Node *e = cf_unwrap_expr(n);
	if (e && e->token == token_expression && e->props == token_expression && e->child.nodes) {
		Node *callee = e->child.nodes->items[0];
		Node *args = nodes_get(e->child.nodes, 1);
		int f = callee && callee->token == token_identifier ? cp_fun_of(callee) : -1;
		if (f >= 0 && args && args->child.nodes) {
			Node *params = cp_fun[f]->child.nodes ? cp_fun[f]->child.nodes->items[0] : NULL;
			size_t np = params && params->child.nodes ? params->child.nodes->length : 0;
			for (size_t i = 0; i < args->child.nodes->length && i < np; i++) {
				int id = cp_id(params->child.nodes->items[i]);
				if (id >= 0 && cp_int[id] && !cp_int_expr(args->child.nodes->items[i])) {
					cp_int[id] = 0;
					changed = 1;
				}
			}
		}
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes)
		for (size_t i = 0; i < n->child.nodes->length; i++) changed |= cp_int_kill_calls(n->child.nodes->items[i]);
	return changed;
}

/* Mark names that stay whole numbers: loop counters, limits, and integer arithmetic of those. */
static void cp_analyze_ints (Node *program) {
	for (int i = 0; i < cp_n; i++) cp_int[i] = (cp_array[i] || cp_obj[i] || cp_oarr[i] || cp_alias[i] >= 0) ? 0 : 1;
	for (int pass = 0; pass < CP_NAMES + 2; pass++) {
		int changed = cp_int_kill(program);
		for (int f = 0; f < cp_nf; f++) {
			Node *params = cp_fun[f]->child.nodes ? cp_fun[f]->child.nodes->items[0] : NULL;
			if (params && params->child.nodes)
				for (size_t i = 0; i < params->child.nodes->length; i++) cp_id(params->child.nodes->items[i]);
			changed |= cp_int_kill(cp_fun[f]);
		}
		changed |= cp_int_kill_calls(program);
		for (int f = 0; f < cp_nf; f++) changed |= cp_int_kill_calls(cp_fun[f]);
		if (!changed) break;
	}
	for (int i = 0; i < cp_n; i++) if (cp_array[i] || cp_obj[i] || cp_oarr[i] || cp_alias[i] >= 0) cp_int[i] = 0;
}

/* Try to compile the whole program in certified float. Returns 1 on success. */
static int cf_program_try (Node *program) {
	cp_n = cp_nf = cp_prints = cp_bad = 0;
	cp_nsh = 0;
	cp_par = 0;
	if (!program || program->token != token_subroutine || !program->child.nodes) return 0;
	cp_collect_funs(program);
	cp_prescan_obj_funs();
	cp_aux_prepare(program);
	for (size_t i = 0; i < program->child.nodes->length && !cp_bad; i++) if (!cp_stmt_ok(program->child.nodes->items[i])) cp_bad = 1;
	for (int f = 0; f < cp_nf && !cp_bad; f++) {
		Node *fn = cp_fun[f];
		if (!fn->child.nodes || fn->child.nodes->length < 2) { cp_bad = 1; break; }
		Node *params = fn->child.nodes->items[0];
		if (params && params->child.nodes) for (size_t i = 0; i < params->child.nodes->length; i++) cp_id(params->child.nodes->items[i]);
		if (!cp_body_ok(fn->child.nodes->items[1])) cp_bad = 1;
	}
	if (cp_bad || cp_prints < 1) return 0;
	/* every numeric print has to be a decimal toFixed, the observation this path can certify */
	{
		int fixed = 0;
		for (int f = 0; f < cp_nf; f++) {
			Node *body = cf_core(cp_fun[f]->child.nodes->items[1]);
			if (!body || !body->child.nodes) continue;
			for (size_t i = 0; i < body->child.nodes->length; i++) {
				Node *p = cf_unwrap_expr(body->child.nodes->items[i]);
				if (!cp_is_print(p)) continue;
				if (cp_aux_stmt(p)) continue;
				Node *args = cp_call_prop(p, "console", "print");
				Node *value = NULL;
				if (!args || !args->child.nodes || cp_fixed_digits(args->child.nodes->items[0], &value) < 0) return 0;
				fixed = 1;
			}
		}
		if (!fixed) return 0;
	}
	cp_analyze_ints(program);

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
		"static pthread_key_t cp_tki;static pthread_once_t cp_toi=PTHREAD_ONCE_INIT;"
		"static void cp_tls_idrop(void *p){free(p);}"
		"static void cp_tls_imake(void){pthread_key_create(&cp_tki,cp_tls_idrop);}"
		"static i64 (*cp_tls_i(void))[64]{i64 *p;pthread_once(&cp_toi,cp_tls_imake);p=pthread_getspecific(cp_tki);"
		"if(!p){p=calloc(16*64,sizeof(i64));pthread_setspecific(cp_tki,p);}return (i64 (*)[64])p;}\n"
		"#define cp_IL (cp_tls_i())\n"
		"#else\n"
		"static __thread cfv cp_TL[16][64];\n"
		"static __thread i64 cp_IL[16][64];\n"
		"#endif\n");
	put(out, "static i64 cp_si[64];");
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
	put(out, "static cfv cp_getk(int id,i64 k){if(cp_bad||k<0||k>=cp_an[id]){cp_bad=1;return cf_make(0,1e300);}return cf_make(cp_av[id][k],cp_ae[id][k]);}");
	put(out, "static void cp_setk(int id,i64 k,cfv x){if(k<0){cp_bad=1;return;}cp_grow(id,k+1);if(cp_bad)return;cp_av[id][k]=x.v;cp_ae[id][k]=x.e;}");
	put(out, "static int cp_ref(int id){return id;}");
	put(out, "static int cp_cmp(cfv a,cfv b,int op){i64 ia,ib;if(cp_whole(a,&ia)&&cp_whole(b,&ib))"
		"return op==0?ia<ib:op==1?ia<=ib:op==2?ia>ib:ia>=ib;"
		"int r=op==0?cf_lt(a,b):op==1?cf_le(a,b):op==2?cf_gt(a,b):cf_ge(a,b);"
		"if(r<0)cp_bad=1;return r>0;}");
	put(out, "typedef struct{int id;}CpArr;");
	put(out, "static CpArr cp_a[64];");
	put(out, "typedef struct{cfv f[16];}Cpo;");
	put(out, "static Cpo cp_os[64],*cp_oa[64],*cp_ap[64];static i64 cp_oan[64],cp_oac[64];");
	put(out, "static void cp_oreset(int id){free(cp_oa[id]);cp_oa[id]=0;cp_oan[id]=0;cp_oac[id]=0;}");
	put(out, "static void cp_ogrow(int id,i64 n){if(n<=cp_oac[id]){if(n>cp_oan[id])cp_oan[id]=n;return;}i64 m=cp_oac[id]?cp_oac[id]:8;while(m<n)m*=2;"
		"Cpo *nv=realloc(cp_oa[id],(size_t)m*sizeof(Cpo));if(!nv){cp_bad=1;return;}cp_oa[id]=nv;cp_oac[id]=m;if(n>cp_oan[id])cp_oan[id]=n;}");
	put(out, "static Cpo *cp_optr(int id,i64 k){if(cp_bad||k<0||k>=cp_oan[id]){cp_bad=1;return cp_oa[id]?&cp_oa[id][0]:&cp_os[0];}return &cp_oa[id][k];}");
	put(out, "static void cp_osetk(int id,i64 k,Cpo x){if(k<0){cp_bad=1;return;}cp_ogrow(id,k+1);if(cp_bad)return;cp_oa[id][k]=x;}");

	for (int f = 0; f < cp_nf; f++) {
		Node *fn = cp_fun[f];
		Node *params = fn->child.nodes->items[0];
		put(out, cp_ret_obj[f] ? "static inline __attribute__((always_inline)) Cpo cp_f" : "static inline __attribute__((always_inline)) cfv cp_f");
		put_i64(out, f);
		put(out, "(");
		size_t np = params && params->child.nodes ? params->child.nodes->length : 0;
		if (!np) put(out, "void");
		for (size_t i = 0; i < np; i++) {
			if (i) put(out, ",");
			int id = cp_id(params->child.nodes->items[i]);
			if (cp_array[id]) { put(out, "int cp_r"); put_i64(out, i); }
			else if (cp_int[id]) { put(out, "i64 cp_ip"); put_i64(out, i); }
			else { put(out, "cfv cp_p"); put_i64(out, i); }
		}
		put(out, "){");
		for (int a = 0; a < cp_aux_count; a++) {
			if (cp_aux_owner[a] == f) {
				put(out, "i64 cp_clock_local");
				put_i64(out, a);
				put(out, "=nil_to_any(0);");
			}
		}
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
		put(out, cp_ret_obj[f] ? "return (Cpo){0};}" : "return cf_make(0,0);}");
	}

	int capture = cp_aux_used || cp_prints > 1;
	if (capture) put(out, "static int cf_try_inner(void){cp_bad=0;mod_math();cf_capture_begin();");
	else put(out, "static int cf_try(void){cp_bad=0;mod_math();");
	for (int i = 0; i < cp_n; i++) {
		put(out, "cp_a[");
		put_i64(out, i);
		put(out, "].id=");
		put_i64(out, i);
		put(out, ";");
	}
	cp_emit_body(out, program);
	put(out, "return !cp_bad;}");
	if (capture)
		put(out, "static int cf_try(void){int ok=cf_try_inner();cf_capture_end(ok);return ok;}");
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
		if (index && index->token == token_identifier && cp_int[cp_id(index)]) {
			cp_put_int(out, index);
			put(out, "=cp_ii;");
		} else {
			cp_put_scalar(out, index);
			put(out, "=cf_make((f64)cp_ii,0);");
		}
		cp_emit_body(out, core->child.nodes->items[1]);
		put(out, "}}");
		cp_job_emit = 0;
		cp_in_par = 0;
		cp_here = NULL;
	}
	return 1;
}


/* ------------------------------------------------------------------ independent numeric regions

   When the whole program cannot run in certified float, a contiguous top-level region may still do so.
   Earlier pure declarations are replayed inside the region. Code outside the region runs normally,
   provided it does not share the region's mutable state. */

typedef struct {
	Text **items;
	size_t length;
	size_t capacity;
} CpNames;

/* Whether set contains name. */
static int cp_names_has (CpNames *set, Text *name) {
	if (!name) return 0;
	for (size_t i = 0; i < set->length; i++) if (text_equal(set->items[i], name)) return 1;
	return 0;
}

/* Add name to set. */
static void cp_names_add (CpNames *set, Text *name) {
	if (!name || cp_names_has(set, name)) return;
	if (set->length == set->capacity) {
		size_t cap = set->capacity ? set->capacity * 2 : 16;
		Text **items = realloc(set->items, cap * sizeof(Text *));
		if (!items) ally_fatal("ally: out of memory");
		set->items = items;
		set->capacity = cap;
	}
	set->items[set->length++] = name;
}

/* Named property read. */
static int cp_property_access (Node *n) {
	return n && n->token == token_expression && n->child_kind == CHILD_NODES && n->child.nodes
		&& n->child.nodes->length == 2
		&& (n->props == token_properties || n->props == token_properties_optional
			|| n->props == token_assignment_properties || n->props == token_assignment_properties_optional);
}

/* Identifier text, or NULL. */
static Text *cp_ident (Node *n) {
	return n && n->token == token_identifier && n->child_kind == CHILD_STR ? n->child.str : NULL;
}

/* mode 0: all referenced identifiers; mode 1: declarations only */
static void cp_collect_names (Node *n, CpNames *set, int declarations) {
	if (!n) return;
	Text *id = cp_ident(n);
	if (id && (!declarations || n->types == TYPE_DECLARED)) cp_names_add(set, id);
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		int property = cp_property_access(n);
		for (size_t i = 0; i < n->child.nodes->length; i++) {
			if (property && i == 1) continue;
			cp_collect_names(n->child.nodes->items[i], set, declarations);
		}
	}
	if (n->superclass) cp_collect_names(n->superclass, set, declarations);
}

/* Import statement. */
static int cp_is_import (Node *n) {
	n = cf_core(n);
	return n && n->token == token_statement && n->value == token_import;
}

/* Import of a builtin the certified path can leave in place. */
static int cp_builtin_import (Node *n) {
	if (!cp_is_import(n)) return 0;
	n = cf_core(n);
	if (n->child_kind != CHILD_NODES) return 0;
	Node *spec = nodes_get(n->child.nodes, 0);
	return spec && spec->types == token_builtin && spec->child_kind == CHILD_STRS;
}

/* Declaration, with its initializer stored to *rhs. */
static Node *cp_declaration (Node *n, Node **rhs) {
	n = cf_unwrap_expr(n);
	if (!n || n->token != token_expression || n->value != token_operator
			|| (n->props != token_assignment && n->props != token_initialize)
			|| n->child_kind != CHILD_NODES || !n->child.nodes || n->child.nodes->length != 2) return NULL;
	Node *lhs = n->child.nodes->items[0];
	if (!cp_ident(lhs) || lhs->types != TYPE_DECLARED) return NULL;
	*rhs = cf_unwrap_expr(n->child.nodes->items[1]);
	return lhs;
}

/* Expression built only from constants. */
static int cp_constant_expr (Node *n, CpNames *constants) {
	n = cf_unwrap_expr(n);
	if (!n) return 0;
	if (n->token == token_literal) return n->value == token_number && n->literal_exact == 1;
	if (n->token == token_identifier) return cp_names_has(constants, cp_ident(n));
	if (n->token != token_expression || n->value != token_operator || n->child_kind != CHILD_NODES || !n->child.nodes) return 0;
	if (cf_prefix_arg(n))
		return cp_constant_expr(cf_prefix_arg(n), constants);
	if ((n->props == token_addition || n->props == token_subtract || n->props == token_multiply || n->props == token_division)
			&& n->child.nodes->length == 2)
		return cp_constant_expr(n->child.nodes->items[0], constants) && cp_constant_expr(n->child.nodes->items[1], constants);
	return 0;
}

/* Classify earlier declarations that can be repeated when the region starts.
   1 = builtin import, 2 = function declaration, 3 = numeric constant expression. */
static int cp_replay_kind (Node *n, CpNames *constants) {
	if (cp_builtin_import(n)) return 1;
	Node *rhs = NULL;
	Node *lhs = cp_declaration(n, &rhs);
	if (!lhs || !rhs) return 0;
	if (rhs->token == token_literal && rhs->value == token_function) return lhs->constant ? 2 : 0;
	if ((lhs->declared == token_decimal || lhs->declared == token_variable) && cp_constant_expr(rhs, constants)) return 3;
	return 0;
}

/* Assignment operator. */
static int cp_write_operator (int64_t p) {
	return token_assignee(p) || p == token_initialize || p == token_increment || p == token_decrement
		|| p == token_assignment_membership || p == token_assignment_properties
		|| p == token_assignment_properties_optional;
}

/* Collect names n assigns. */
static void cp_collect_writes (Node *n, CpNames *writes, Node *skip_declaration) {
	if (!n) return;
	Text *id = cp_ident(n);
	if (id && n->types == TYPE_DECLARED && n != skip_declaration) cp_names_add(writes, id);
	if (n->child_kind == CHILD_NODES && n->child.nodes) {
		NodeList *c = n->child.nodes;
		if (n->token == token_expression && c->length > 0) {
			Node *lhs = cf_unwrap_expr(c->items[0]);
			int write = cp_write_operator(n->props);
			if (write && lhs) {
				if (cp_ident(lhs)) cp_names_add(writes, cp_ident(lhs));
				else if (lhs->child_kind == CHILD_NODES) cp_collect_names(lhs, writes, 0);
			}
		}
		if ((n->value == token_for_in || n->value == token_for_of || n->props == token_for_in || n->props == token_for_of)
				&& c->length > 0)
			cp_collect_names(c->items[0], writes, 0);
		for (size_t i = 0; i < c->length; i++) cp_collect_writes(c->items[i], writes, skip_declaration);
	}
	if (n->superclass) cp_collect_writes(n->superclass, writes, skip_declaration);
}

/* Whether the program imports module.member as local before end. */
static int cp_import_binds (Node *program, size_t end, const char *module, const char *member, const char *local) {
	int found = 0;
	for (size_t i = 0; i < end; i++) {
		Node *n = program->child.nodes->items[i];
		if (!cp_builtin_import(n)) continue;
		n = cf_core(n);
		Node *spec = nodes_get(n->child.nodes, 0), *binding = nodes_get(n->child.nodes, 1);
		if (!binding) continue;
		Text *name = texts_join(spec->child.strs);
		if (!text_eq(name, module)) continue;
		if (!member) {
			Text *id = cp_ident(binding);
			if (id && text_eq(id, local)) found = 1;
		} else if (binding->child_kind == CHILD_NODES && binding->child.nodes) {
			for (size_t j = 0; j < binding->child.nodes->length; j++) {
				Text *id = cp_ident(binding->child.nodes->items[j]);
				if (id && text_eq(id, member) && text_eq(id, local)) found = 1;
			}
		}
	}
	return found;
}

/* Whether n prints a toFixed value. */
static int cp_has_fixed_print (Node *n) {
	if (!n || !(n->subtree_flags & HAS_METHOD)) return 0;
	Node *args = cp_call_prop(n, "console", "print");
	Node *value = NULL;
	if (args && args->child_kind == CHILD_NODES && args->child.nodes && args->child.nodes->length == 1
			&& cp_fixed_digits(args->child.nodes->items[0], &value) >= 0) return 1;
	if (n->child_kind == CHILD_NODES && n->child.nodes)
		for (size_t i = 0; i < n->child.nodes->length; i++) if (cp_has_fixed_print(n->child.nodes->items[i])) return 1;
	return 0;
}

/* Try compiling statements [left, right] as a certified region. */
static int cp_region_try (Node *program, size_t left, size_t right) {
	NodeList *list = program->child.nodes;
	size_t len = list->length;
	unsigned char *selected = calloc(len, 1);
	unsigned char *replay = calloc(len, 1);
	Node **items = malloc(len * sizeof(Node *));
	if (!selected || !replay || !items) ally_fatal("ally: out of memory");
	int result = 0;
	CpNames used = {0}, declared = {0}, constants = {0}, replayed_constants = {0};
	CpNames region_writes = {0}, outside_writes = {0};

	for (size_t i = left; i <= right; i++) selected[i] = 1;

	/* Earlier declarations that the region depends on. */
	for (size_t i = 0; i < left; i++) {
		replay[i] = (unsigned char)cp_replay_kind(list->items[i], &constants);
		if (replay[i] == 3) {
			Node *rhs = NULL;
			Node *lhs = cp_declaration(list->items[i], &rhs);
			cp_names_add(&constants, cp_ident(lhs));
		}
	}
	int changed = 1;
	while (changed) {
		changed = 0;
		used.length = 0;
		for (size_t i = 0; i < len; i++) if (selected[i]) cp_collect_names(list->items[i], &used, 0);
		for (size_t i = 0; i < left; i++) {
			if (selected[i] || !replay[i]) continue;
			CpNames binds = {0};
			if (replay[i] == 1) {
				Node *imp = cf_core(list->items[i]);
				cp_collect_names(nodes_get(imp->child.nodes, 1), &binds, 0);
			} else {
				Node *rhs = NULL;
				cp_names_add(&binds, cp_ident(cp_declaration(list->items[i], &rhs)));
			}
			for (size_t j = 0; j < binds.length; j++) {
				if (cp_names_has(&used, binds.items[j])) {
					selected[i] = 1;
					changed = 1;
					break;
				}
			}
			free(binds.items);
		}
	}

	size_t count = 0;
	for (size_t i = 0; i < len; i++) {
		if (!selected[i]) continue;
		Node *n = list->items[i];
		if (cp_is_import(n)) {
			if (!cp_builtin_import(n)) goto done;
			Node *imp = cf_core(n);
			cp_collect_names(nodes_get(imp->child.nodes, 1), &declared, 0);
		} else {
			Node *core = cf_core(n);
			if (core && core->token == token_statement && core->value == token_return) goto done;
			cp_collect_names(n, &declared, 1);
		}
		items[count++] = n;
		if (i < left && replay[i] == 3) {
			Node *rhs = NULL;
			cp_names_add(&replayed_constants, cp_ident(cp_declaration(n, &rhs)));
		}
	}

	int console_ok = cp_import_binds(program, right + 1, "sys", "console", "console");
	int math_ok = cp_import_binds(program, right + 1, "math", NULL, "math");
	if (!console_ok) goto done;

	/* Every value read by the region must originate in the region or its replayed declarations. */
	for (size_t i = 0; i < used.length; i++) {
		Text *name = used.items[i];
		if (cp_names_has(&declared, name)) continue;
		if (text_eq(name, "console") && console_ok) continue;
		if (text_eq(name, "math") && math_ok) continue;
		goto done;
	}

	/* Writes made by the region, excluding the replayed declarations themselves. */
	for (size_t i = left; i <= right; i++) cp_collect_writes(list->items[i], &region_writes, NULL);
	for (size_t i = 0; i < left; i++) {
		if (!selected[i] || replay[i] != 2) continue;
		Node *rhs = NULL;
		Node *lhs = cp_declaration(list->items[i], &rhs);
		cp_collect_writes(rhs, &region_writes, lhs);
	}

	for (size_t i = 0; i < len; i++) {
		if (selected[i]) continue;
		cp_collect_writes(list->items[i], &outside_writes, NULL);
	}

	for (size_t i = 0; i < len; i++) {
		if (selected[i]) continue;
		CpNames outside = {0};
		cp_collect_names(list->items[i], &outside, 0);
		int conflict = 0;
		for (size_t j = 0; j < outside.length && !conflict; j++) {
			Text *name = outside.items[j];
			if (!cp_names_has(&used, name) && !cp_names_has(&declared, name)) continue;

			int clock_builtin = 0;
			for (size_t k = 0; k < len; k++) {
				if (!cp_builtin_import(list->items[k])) continue;
				Node *imp = cf_core(list->items[k]);
				Node *spec = nodes_get(imp->child.nodes, 0), *binding = nodes_get(imp->child.nodes, 1);
				Text *module = texts_join(spec->child.strs);
				if (!text_eq(module, "performance") && !text_eq(module, "date")) continue;
				CpNames binds = {0};
				cp_collect_names(binding, &binds, 0);
				if (cp_names_has(&binds, name)) clock_builtin = 1;
				free(binds.items);
			}
			int builtin = clock_builtin || (text_eq(name, "console") && console_ok) || (text_eq(name, "math") && math_ok);
			if (builtin) {
				/* The import itself declares the builtin; any other declaration or write conflicts. */
				if (cp_builtin_import(list->items[i])) continue;
				if (cp_names_has(&outside_writes, name)) conflict = 1;
				for (size_t k = 0; k < len && !conflict; k++) {
					if (!selected[k] || cp_is_import(list->items[k])) continue;
					CpNames d = {0};
					cp_collect_names(list->items[k], &d, 1);
					if (cp_names_has(&d, name)) conflict = 1;
					free(d.items);
				}
				continue;
			}

			/* An earlier numeric constant may be read outside when neither side changes it. */
			if (cp_names_has(&replayed_constants, name)
					&& !cp_names_has(&region_writes, name)
					&& !cp_names_has(&outside_writes, name)) continue;
			conflict = 1;
		}
		free(outside.items);
		if (conflict) goto done;
	}

	{
		NodeList saved = *list;
		list->items = items;
		list->length = count;
		list->capacity = count;
		cp_aux_enabled = 0;
		result = cf_program_try(program);
		if (!result) {
			cp_aux_enabled = 1;
			result = cf_program_try(program);
		}
		*list = saved;
	}
	if (result) {
		cp_partial_program = program;
		cp_partial_start = left;
		cp_partial_end = right;
	}

done:
	free(selected);
	free(replay);
	free(items);
	free(used.items);
	free(declared.items);
	free(constants.items);
	free(replayed_constants.items);
	free(region_writes.items);
	free(outside_writes.items);
	return result;
}

/* Whether n calls a function that prints. */
static int cp_calls_printing_function (Node *n, CpNames *printers) {
	if (!n) return 0;
	if (n->token == token_expression && n->props == token_expression && n->child_kind == CHILD_NODES && n->child.nodes) {
		Text *callee = cp_ident(nodes_get(n->child.nodes, 0));
		if (cp_names_has(printers, callee)) return 1;
	}
	if (n->child_kind == CHILD_NODES && n->child.nodes)
		for (size_t i = 0; i < n->child.nodes->length; i++)
			if (cp_calls_printing_function(n->child.nodes->items[i], printers)) return 1;
	return 0;
}

/* Entry: whole-program certified float, then independent regions. */
static int cf_program_ready (Node *program) {
	cp_partial_program = NULL;
	cp_aux_enabled = 0;
	/* Whole-program and region paths both observe one toFixed print. Without that print
	   the two program tries and the region search cannot accept. */
	if (!cp_has_fixed_print(program)) return 0;
	if (cf_program_try(program)) return 1;
	cp_aux_enabled = 1;
	if (cf_program_try(program)) return 1;
	if (!program || program->token != token_subroutine || program->child_kind != CHILD_NODES || !program->child.nodes) return 0;
	NodeList *list = program->child.nodes;
	size_t len = list->length;
	if (len < 2) return 0;

	CpNames printers = {0};
	for (size_t i = 0; i < len; i++) {
		Node *n = cf_unwrap_expr(list->items[i]);
		if (!n || n->token != token_expression || n->child_kind != CHILD_NODES || !n->child.nodes || n->child.nodes->length != 2) continue;
		Node *lhs = n->child.nodes->items[0], *rhs = n->child.nodes->items[1];
		if (cp_ident(lhs) && rhs && rhs->token == token_literal && rhs->value == token_function && cp_has_fixed_print(rhs))
			cp_names_add(&printers, cp_ident(lhs));
	}
	if (!printers.length) return 0;

	unsigned char *ok = calloc(len, 1);
	if (!ok) ally_fatal("ally: out of memory");
	cp_n = cp_nf = cp_prints = cp_bad = 0;
	cp_collect_funs(program);
	cp_aux_enabled = 1;
	cp_aux_prepare(program);
	int aux_available = cp_aux_enabled;
	Node *saved_fun[CP_FUNS];
	Text *saved_name[CP_FUNS];
	int saved_nf = 0;
	for (size_t j = 0; j < len; j++) {
		Node *d = cf_unwrap_expr(list->items[j]);
		if (!d || d->token != token_expression || d->props != token_assignment || d->child_kind != CHILD_NODES || !d->child.nodes) continue;
		Node *lhs = nodes_get(d->child.nodes, 0), *rhs = nodes_get(d->child.nodes, 1);
		if (!cp_ident(lhs) || !rhs || rhs->token != token_literal || rhs->value != token_function) continue;
		if (saved_nf == CP_FUNS) break;
		saved_fun[saved_nf] = rhs;
		saved_name[saved_nf++] = cp_ident(lhs);
	}
	for (size_t i = 0; i < len; i++) {
		Node *n = list->items[i];
		if (!n) continue;
		if (cp_is_import(n)) {
			ok[i] = (unsigned char)cp_builtin_import(n);
			continue;
		}
		Node *core = cf_core(n);
		if (core && core->token == token_statement && core->value == token_return) continue;

		/* Collect functions visible here, preferring those nearest to this statement when the
		   certified path's function limit would otherwise be exceeded. */
		cp_n = cp_prints = cp_bad = 0;
		cp_nf = saved_nf;
		memcpy(cp_fun, saved_fun, (size_t)saved_nf * sizeof(Node *));
		memcpy(cp_fun_name, saved_name, (size_t)saved_nf * sizeof(Text *));
		cp_aux_enabled = aux_available;
		ok[i] = (unsigned char)(cp_stmt_ok(n) && !cp_bad);
	}

	int budget = 256;
	for (size_t center = 0; center < len && budget > 0; center++) {
		if (!ok[center]) continue;
		Node *rhs = NULL;
		if (cp_declaration(list->items[center], &rhs) && rhs && rhs->token == token_literal && rhs->value == token_function) continue;
		if (!cp_calls_printing_function(list->items[center], &printers)) continue;

		size_t first = center, last = center;
		while (first > 0 && ok[first - 1]) first--;
		while (last + 1 < len && ok[last + 1]) last++;

		/* Try the largest region first, then remove statements from either edge. */
		size_t max_left = center - first, max_right = last - center;
		for (size_t removed = 0; removed <= max_left + max_right && budget > 0; removed++) {
			for (size_t dl = 0; dl <= removed && budget > 0; dl++) {
				size_t dr = removed - dl;
				if (dl > max_left || dr > max_right) continue;
				size_t left = first + dl, right = last - dr;
				budget--;
				if (cp_region_try(program, left, right)) {
					free(ok);
					free(printers.items);
					return 0;
				}
			}
		}
	}
	free(ok);
	free(printers.items);
	return 0;
}
