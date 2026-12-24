/* Port of src/Lexer.js. Function names and the order of side effects follow the JavaScript,
 * including the sticky state_token: once a lookup reads past the end, state_token stays 0. */
#include <math.h>
#include <string.h>

#include "js.h"

Text state_value;
Value state_child;
double state_token = 1;
long state_index = 0;
double state_caret = 0;
double state_count = 0;
Text *state_path = NULL;
Arr *state_files = NULL;
Loaded (*state_loader) (Text *spec, Text *from) = NULL;

/* charCodeAt(i): NaN past either end, like JavaScript. */
static double raw_char (long i) {
	if (i < 0 || (size_t)i >= state_value.length) return NAN;
	return state_value.units[i];
}

/* lexer_code() uses charCodeAt(i) | 0, so out-of-range reads become 0. */
static double code_or_zero (long i) {
	double c = raw_char(i);
	return isnan(c) ? 0 : c;
}

/* Index arithmetic: the JavaScript indexes are integers, so truncation is exact. */
static long ix (double value) {
	return (long)value;
}

double lexer_jump (double value) {
	state_index = ix(value);
	return value;
}

double lexer_move (double value) {
	lexer_jump((double)(state_index + 1));
	return value;
}

double lexer_back (double value) {
	lexer_jump((double)(state_index - 1));
	return value;
}

double lexer_code (double value) {
	if (state_token) {
		state_token = code_or_zero(ix(value));
	}
	return state_token;
}

double lexer_char (double value) {
	state_token = lexer_look(value);
	return state_token;
}

double lexer_scan (void) {
	return state_token;
}

double lexer_look (double value) {
	return lexer_code((double)state_index + value);
}

/* lexer_hash: the hash step, with ToInt32 for the << operands (KTD3). */
double lexer_hash (double value, double index) {
	if (!(value != 0 && !isnan(value))) {
		value = 2166136261.0;
	}
	int32_t low = to_int32(value);
	double shifted6 = (double)(int32_t)((uint32_t)low << 6);
	double shifted16 = (double)(int32_t)((uint32_t)to_int32(value) << 16);
	return lexer_scan() + shifted6 + shifted16 - value + index;
}

Text *lexer_subs (double value, double index) {
	long start = ix(value);
	long end = ix(index);
	long length = (long)state_value.length;
	if (start < 0) start = 0;
	if (end < 0) end = 0;
	if (start > length) start = length;
	if (end > length) end = length;
	if (start > end) {
		long swap = start;
		start = end;
		end = swap;
	}
	return text_make(state_value.units + start, (size_t)(end - start));
}

double lexer_numb (double value) {
	return (value > 47 && value < 58) ? 1 : 0;
}

double lexer_word (double value) {
	return ((value == 95 || value > 127) || (value > 64 && value < 91) || (value > 96 && value < 123)) ? 1 : 0;
}

double lexer_sign (double value) {
	return ((value == 33 || value == 37 || value == 38 || value == 94 || value == 124 || value == 126) || (value > 41 && value < 48) || (value > 57 && value < 65)) ? 1 : 0;
}

Value lexer_next_get (void) {
	return state_child;
}

Value lexer_next_set (Value value) {
	state_child = value;
	return value;
}

void lexer_open (Text *value) {
	state_value = *value;
	state_child = V_null();
	state_token = 1;
	state_index = 0;
}

double lexer_whitespace (double value) {
	while (lexer_char(0)) {
		if (lexer_scan() > 32) {
			break;
		}
		/* JavaScript evaluates lexer_scan() before lexer_move(10) in the comparison */
		double scanned = lexer_scan();
		lexer_move(10);
		if (scanned == 10) {
			value = 10;
		}
	}
	return value;
}

double lexer_comment (double value) {
	if (value == 47) {
		/* // */
		lexer_move(lexer_move(0));
		while (lexer_char(0)) {
			if (lexer_move(lexer_scan()) == 10) {
				break;
			}
		}
		return 1;
	}
	if (value == 42) {
		/* block comment */
		lexer_move(lexer_move(0));
		while (lexer_char(0)) {
			if (lexer_move(lexer_scan()) == value) {
				if (lexer_char(0) == 47) {
					return lexer_move(1);
				}
			} else {
				lexer_move(0);
			}
		}
		return 1;
	}
	lexer_look(0);
	return 0;
}

double lexer_number (double value) {
	if (lexer_scan() > 48) {
		return lexer_decimal(0, 0);
	} else if (lexer_scan() == 48 && raw_char(state_index + 1) == 46) {
		/* 0.4 is a decimal, not an octal prefix */
		return lexer_decimal(0, 0);
	} else if (lexer_scan() == 35) {
		return lexer_hexadecimal(lexer_move(0));
	} else if (lexer_char(1) == 120) {
		return lexer_hexadecimal(lexer_move(lexer_move(0)));
	} else if (lexer_char(1) == 98) {
		return lexer_binary(lexer_move(lexer_move(0)), 1);
	} else if (lexer_char(1) == 111) {
		lexer_move(lexer_move(0));
		/* lexer_scan reads the last lexer_char, so refresh it past the prefix. JavaScript's `& 0` is always 0. */
		lexer_char(0);
		return lexer_octal(0);
	} else if (lexer_numb(lexer_scan())) {
		return lexer_octal(lexer_move(0));
	} else {
		return lexer_move(value);
	}
}

double lexer_octal (double value) {
	do {
		if (lexer_numb(lexer_scan())) {
			double digit = lexer_scan();
			value = lexer_move(value * 8 + digit - 48);
		} else if (lexer_word(lexer_scan())) {
			lexer_move(0);
		} else {
			break;
		}
	} while (lexer_char(0));
	return value;
}

double lexer_binary (double value, double index) {
	(void)index;
	while (lexer_char(0)) {
		if (lexer_numb(lexer_scan())) {
			double digit = lexer_scan() == 49 ? 1 : 0;
			value = lexer_move(value * 2 + digit);
		} else if (lexer_word(lexer_scan())) {
			lexer_move(0);
		} else {
			break;
		}
	}
	return value;
}

double lexer_decimal (double value, double index) {
	do {
		if (lexer_numb(lexer_scan())) {
			double digit = lexer_scan();
			value = lexer_move(value * 10 + digit - 48);
		} else if (lexer_scan() == 46 && lexer_numb(lexer_look(1))) {
			index = lexer_move((double)(state_index + 1));
		} else if (lexer_scan() == 95) {
			lexer_move(0);
			if (index) index++;
		} else if (lexer_word(lexer_scan())) {
			if (lexer_move(lexer_scan()) == 101) {
				if (lexer_numb(lexer_char(0)) || lexer_scan() == 45) {
					/* the JavaScript try/finally always returns value here */
					double before = state_caret;
					double offset = (index ? index - state_index + 1 : 0);
					double exponent = lexer_number(0);
					state_caret = before + (offset + exponent);
					return value;
				}
			} else {
				state_caret += 1;
			}
		} else {
			break;
		}
	} while (lexer_char(0));

	/* state_caret += index ? index - state_index : index  (the right side reads before the store) */
	double before = state_caret;
	double tail = index ? index - (double)state_index : index;
	state_caret = before + tail;
	return value;
}

double lexer_hexadecimal (double value) {
	while (lexer_char(0)) {
		if (lexer_scan() == 95) {
			lexer_move(0);
		} else if (lexer_numb(lexer_scan()) || lexer_word(lexer_scan())) {
			double digit = (double)(((int)lexer_scan()) & 15);
			double letter = lexer_scan() >= 65 ? 9 : 0;
			value = lexer_move(value * 16 + digit + letter);
		} else {
			break;
		}
	}
	return value;
}

double lexer_template (double value, double index_start, Arr *props) {
	double index = index_start;
	while (lexer_char(0)) {
		if (lexer_scan() == value || value < 0) {
			break;
		}
		double scanned = lexer_scan();
		if (scanned == 34 || scanned == 39) {
			/* " and ' : the JavaScript reads index before reassigning it to state_index */
			double start = index;
			index = (double)state_index;
			Text *head = lexer_subs(start, lexer_move(index));
			arr_push(props, V_str(text_concat(head, text_ascii("\\"))));
		} else if (scanned == 10) {
			/* \n */
			double start = index;
			index = (double)state_index;
			Text *head = lexer_subs(start, lexer_move(index));
			arr_push(props, V_str(text_concat(head, text_ascii("\\n\\"))));
		} else if (scanned == 64) {
			/* @ */
			if (lexer_look(1) == 40) {
				value = -value;
			} else {
				lexer_move(value);
			}
		} else if (scanned == 92) {
			/* a backslash moves twice: the JavaScript case 92 falls through to default */
			lexer_move(value);
			lexer_move(value);
		} else {
			lexer_move(value);
		}
	}

	double end = lexer_move((double)state_index);
	arr_push(props, V_str(lexer_subs(index, end)));
	index = end;
	return value;
}

double lexer_identity (double value, double index, double props) {
	do {
		if (lexer_word(lexer_scan()) || lexer_numb(lexer_scan())) {
			props = value;
			value = lexer_hash(props, (double)state_index - index);
			lexer_move(value);
		} else {
			break;
		}
	} while (lexer_char(0));

	return value;
}

double lexer_operator (double value, double index, double props) {
	do {
		if (lexer_sign(lexer_scan())) {
			props = value;
			value = lexer_hash(props, (double)state_index - index);
			lexer_move(value);
			if (token_argument(value) < 2) {
				if (value != token_logical_not || lexer_look(0) != 61) {
					return value;
				}
			}
		} else {
			break;
		}
	} while (lexer_char(0));

	return value;
}

/* Token table (src/Lexer.js token_priority). Undefined props arrive as NaN and take the default. */
double token_priority (double value) {
	if (isnan(value)) return 32;
	switch ((long long)value) {
		case token_expression:
		case token_membership:
		case token_subroutine:
		case token_enviroment:
		case token_separator:
		case token_terminate:
			return 0;
		case token_direction:
			return 10;
		case token_generate:
			return 19.5;
		case token_iterable:
			return 11;
		case token_logical_if:
		case token_assignment_optional:
		case token_initialize:
		case token_assignment:
			return 12;
		case token_assignment_addition:
		case token_assignment_subtract:
		case token_assignment_division:
		case token_assignment_modulous:
		case token_assignment_bitwise_or:
		case token_assignment_bitwise_xor:
		case token_assignment_bitwise_and:
		case token_assignment_multiply:
		case token_assignment_exponent:
		case token_assignment_shift_arithmetic_left:
		case token_assignment_shift_arithmetic_right:
		case token_assignment_shift_logical_left:
		case token_assignment_shift_logical_right:
			return 13;
		case token_logical_or:
			return 14;
		case token_logical_and:
			return 15;
		case token_logical_null:
			return 16;
		case token_compare:
		case token_uncompare:
		case token_deep_compare:
		case token_deep_uncompare:
			return 17;
		case token_less_than:
		case token_greater_than:
		case token_equal_less_than:
		case token_equal_greater_than:
			return 18;
		case token_as:
		case token_in:
		case token_of:
		case token_instanceof:
			return 19;
		case token_addition:
			return 20;
		case token_subtract:
			return 21;
		case token_modulous:
		case token_division:
		case token_multiply:
			return 22;
		case token_exponent:
			return 23;
		case token_bitwise_or:
			return 24;
		case token_bitwise_xor:
			return 25;
		case token_bitwise_and:
			return 26;
		case token_shift_arithmetic_left:
		case token_shift_arithmetic_right:
		case token_shift_logical_left:
		case token_shift_logical_right:
			return 27;
		case token_void:
		case token_await:
		case token_keyof:
		case token_typeof:
		case token_sizeof:
			return 28;
		case token_logical_not:
		case token_bitwise_not:
		case token_increment:
		case token_decrement:
			return 29;
		case token_properties:
		case token_properties_optional:
			return 30;
		default:
			/* value == token_keyword ? value : 32 */
			return value == token_keyword ? value : 32;
	}
}

/* Right associative operators: a = b = c is a = (b = c). */
int token_rightward (double value) {
	switch ((long long)token_priority(value)) {
		case 10:
		case 11:
		case 12:
		case 13:
		case 23:
			return 1;
		default:
			return 0;
	}
}

double token_identity (double value) {
	if (isnan(value)) return token_identifier;
	switch ((long long)value) {
		case token_integer:
		case token_character:
		case token_decimal:
		case token_float:
		case token_string:
		case token_object:
		case token_definite:
		case token_function:
		case token_variable:
			return token_typings;
		case token_null:
		case token_true:
		case token_false:
			return token_literal;
		case token_do:
		case token_if:
		case token_for:
		case token_try:
		case token_else:
		case token_case:
		case token_catch:
		case token_while:
		case token_switch:
		case token_extends:
		case token_finally:
		case token_throw:
		case token_break:
		case token_return:
		case token_continue:
		case token_import:
		case token_export:
			return token_keyword;
		case token_as:
		case token_in:
		case token_of:
		case token_is:
		case token_or:
		case token_not:
		case token_and:
		case token_void:
		case token_await:
		case token_keyof:
		case token_typeof:
		case token_sizeof:
		case token_instanceof:
			return token_operator;
		default:
			return token_identifier;
	}
}

double token_identify (double value) {
	if (isnan(value)) return value;
	switch ((long long)value) {
		case token_is:
			return token_compare;
		case token_or:
			return token_logical_or;
		case token_not:
			return token_uncompare;
		case token_and:
			return token_logical_and;
		default:
			return value;
	}
}

double token_property (double value) {
	if (isnan(value)) return 0;
	switch ((long long)value) {
		case token_properties:
		case token_properties_optional:
			return 1;
		default:
			return 0;
	}
}

double token_argument (double value) {
	if (isnan(value)) return 2;
	switch ((long long)value) {
		case token_void:
		case token_yield:
		case token_keyof:
		case token_typeof:
		case token_sizeof:
		case token_direction:
		case token_iterable:
		case token_logical_not:
		case token_bitwise_not:
			return 0;
		case token_increment:
		case token_decrement:
			return 1;
		default:
			return 2;
	}
}

/* token_assignee: src/Lexer.js lists token_assignment_bitwise, which is never defined, so
 * JavaScript matches it against undefined. Undefined arrives here as a non-number. */
int token_assignee (Value value) {
	if (value.kind != K_NUM) {
		return value.kind == K_UNDEF;
	}
	switch ((long long)value.as.n) {
		case token_assignment:
		case token_assignment_addition:
		case token_assignment_subtract:
		case token_assignment_division:
		case token_assignment_modulous:
		case token_assignment_bitwise_xor:
		case token_assignment_bitwise_or:
		case token_assignment_multiply:
		case token_assignment_exponent:
		case token_assignment_shift_arithmetic_left:
		case token_assignment_shift_arithmetic_right:
		case token_assignment_shift_logical_left:
		case token_assignment_shift_logical_right:
		case token_assignment_optional:
			return 1;
		default:
			return 0;
	}
}
