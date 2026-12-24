import {Parser} from './Parser.js'

export class Compiler extends Parser {
	compile_program (value, child, frame, stack, index) {
		var body = this.compile_dispatch(value, child, null, stack, index)
		// top-level variables occupy the first slots of the global stack, the frame for calls starts after them
		this.state_count += child.count
		return this.compile_assemble('main', body, frame, stack, index)
	}
	/*
	 * Dispatch
	 */
	compile_dispatch (value, child, frame, stack, index) {
		switch (child?.token) {
			case this.token_literal:
				return this.compile_literal(child.value, child, frame, stack, index)
			// an operator node keeps its operator in props, i.e a unary - is compiled as a literal placeholder
			case this.token_operator:
				return this.compile_literal(child.props, child, frame, stack, index)
			case this.token_statement:
				return this.compile_statement(child.value, child.child, child, stack, index)
			case this.token_subroutine:
				return this.compile_subroutine(child.token, child, frame, stack, index)
			case this.token_membership:
				return this.compile_membership(child.token, child, frame, stack, index)
			case this.token_expression:
				return this.compile_expression(child.value, child, frame, stack, index)
			case this.token_identifier:
				return this.compile_identifier(value, child, frame, stack, child.index)
			default:
				return ''
		}
	}
	compile_statement (value, child, frame, stack, index) {
		switch (value) {
			case this.token_else: return this.compile_else(value, child, frame, stack, index)
			case this.token_if: return this.compile_if(value, child, frame, stack, index)
			case this.token_switch: return this.compile_switch(value, child, frame, stack, index)
			case this.token_case: return this.compile_case(value, child, frame, stack, index)
			case this.token_do: return this.compile_do(value, child, frame, stack, index)
			case this.token_while: return this.compile_while(value, child, frame, stack, index)
			case this.token_for: return this.compile_for(value, child, frame, stack, index)
			case this.token_break: return this.compile_break(value, child, frame, stack, index)
			case this.token_continue: return this.compile_continue(value, child, frame, stack, index)
			case this.token_return: return this.compile_return(value, child, frame, stack, index)
			case this.token_throw: return this.compile_throw(value, child, frame, stack, index)
			case this.token_try: return this.compile_try(value, child, frame, stack, index)
			case this.token_catch: return this.compile_catch(value, child, frame, stack, index)
			case this.token_finally: return this.compile_finally(value, child, frame, stack, index)
			case this.token_import: return this.compile_imports(value, child, frame, stack, index)
			case this.token_export: return this.compile_export(value, child, frame, stack, index)
			default: return ''
		}
	}
	compile_expression (value, child, frame, stack, index) {
		switch (value) {
			case this.token_operator:
				return this.compile_operator(child.props, child.child, frame, stack, index)
			case this.token_expression:
				// a call's arguments or an array's elements are counted by their children, declarations do not add to the count
				return this.compile_children(child.props, child, frame, stack, child.props == this.token_membership ? child.child.length : child.count - child.stack)
			default:
				return this.compile_destruct(value, child, frame, stack, index)
		}
	}
	compile_subroutine (value, child, frame, stack, index) {
		return this.compile_children(value, child, frame, stack, child.count)
	}
	compile_membership (value, child, frame, stack, index) {
		return this.compile_children(value, child, frame, stack, child.count = child.child.length)
	}
	/*
	 * Identifier
	 */
	compile_identifier (value, child, frame, stack, index) {
		if (child.self) {
			return this.compile_identifier_iterator(value, child, frame, stack, index) + 'rax=sub_to_any(pax);'
		}
		return this.compile_identifier_prologue(value, child, frame, stack, index) + this.compile_identifier_epilogue(value, child, frame, stack, index)
	}
	compile_identifier_prologue (value, child, frame, stack, index) {
		// global variable reference from any scope
		if (child.global) {
			return 'pax=&ars[' + child.value + '];'
		}
		var scope = child.frame || frame
		// closure/object scope: either the defining frame (target) is heap-allocated, or the current scope is
		var target = child.target || scope
		if (target?.types) {
			if (child.types) {
				if (scope?.types == this.token_subroutine) {
					if (scope.props == this.token_iterable) {
						return this.compile_identifier_iterator(value, child, scope, stack, index) + this.compile_identifier_iterable(value, child, scope, stack, index)
					}
				}
			}

			return this.compile_identifier_iterator(value, child, scope, stack, index) + 'pax=&mem_to_get(pax,p64)[' + index + '];'
		} else if (scope?.state || child.state) {
			// non closure function scope
			return 'pax=&arv[' + index + '];'
		} else {
			// global scope
			return 'pax=&ars[' + child.value + '];'
		}
	}
	compile_identifier_epilogue (value, child, frame, stack, index) {
		if (child.types) {
			if (frame.types == this.token_subroutine || (value == this.token_parameters && child.frame?.types == this.token_subroutine)) {
				if (frame.props == this.token_iterable) {
					return this.compile_identifier_iterable(value, child, frame, stack, index)
				} else {
					return this.compile_identifier_property(value, child, frame, stack, index)
				}
			} else {
				return '*pax=rax;'
			}
		} else {
			return 'rax=*pax;'
		}
	}
	compile_identifier_iterator (value, child, frame, stack, index) {
		// count heap-allocated frames between child.frame and child.target (0 for declarations or same frame)
		var hops = 0
		if (!child.types && child.target) {
			var s = child.frame
			while (s && s !== child.target) {
				if (s.types) hops++
				s = s.frame
			}
		}
		return 'pax=art;eax=' + hops + ';while(eax--)pax=env_to_get(pax,p64);'
	}
	compile_identifier_iterable (value, child, frame, stack, index) {
		return 'any_to_key(rax,IS_SUB,&pax,pax,&nop,0,rdi-rsi-' + index + ');' + this.compile_identifier_property(value, child, frame, stack, index)
	}
	compile_identifier_property (value, child, frame, stack, index) {
		return (child.child === 'super' ? 'rax=_sup;' : '') + '*pax=rax;' + this.compile_key(child.child) + 'pax[rdi]=rax;'
	}
	/*
	 * Literal
	 */
	compile_literal (value, child, frame, stack, index) {
		// true, false and null are identifiers the parser marks as literals, the keyword is in props
		if (value == this.token_identifier || value == this.token_variable) {
			value = child.props
		}
		switch (value) {
			case this.token_number:
				return this.compile_literal_number(child.props, child.child, frame, stack, index)
			case this.token_string:
				return this.compile_literal_string(value, child.child.join(''), frame, stack, index) + this.compile_literal_string_object(child.props, child, frame, stack, index)
			case this.token_function:
				// reserve the function's name before compiling its body, so nested functions get their own names
				var name = this.state_stack.length
				this.state_stack.push('')
				this.state_stack[name] = this.compile_function_iterator(child.types, child, frame, 0, index, name)
				return this.compile_function(child.props, child, frame, stack, name)
			default:
				switch (value) {
					case this.token_null:
						return 'rax=null;'
					case this.token_true:
						return 'rax=true;'
					case this.token_false:
						return 'rax=false;'
					// unary operators take a placeholder for the left operand, the operand is the right child
					case this.token_subtract:
					case this.token_addition:
					case this.token_bitwise_not:
					case this.token_logical_not:
						return 'rax=0;'
					default:
						return ''
				}
		}
	}
	compile_literal_number (value, child, frame, stack, index) {
		return 'rax=any_to_dec(' + child + ',' + value + ');'
	}
	// a property name as a string value, so that keys compare by content
	compile_key (name) {
		return this.compile_literal_string(this.token_string, name, null, null, 0) + this.compile_literal_string_object(name.length, null, null, null, 0)
	}
	compile_literal_string (value, child, frame, stack, index) {
		return '{static s32 rbp=U"' + child + '";rax=any_to_i64(rbp);}'
	}
	compile_literal_string_object (value, child, frame, stack, index) {
		return '{static i64 rbp[4];fun_to_set(rbp,&fun_of_str);len_to_set(rbp,' + value + ');env_to_set(rbp,art);mem_to_set(rbp,rax);rax=str_to_any(rbp);}'
	}
	/*
	 * Function
	 */
	compile_function (value, child, frame, stack, index) {
		return '{' + this.compile_function_prologue(value, child, frame, stack, index) + this.compile_function_epilogue(value, child, frame, stack, index) + '}'
	}
	compile_function_prologue (value, child, frame, stack, index) {
		// heap-allocate the function object when it may capture a dynamic environment
		return (child.types || child.state) ? 'p64 rbp=new_to_get(0,8);' : 'static i64 rbp[4];'
	}
	compile_function_epilogue (value, child, frame, stack, index) {
		// the length of a function is its parameter count i.e sizeof fun var a, var b {} is 2
		return 'fun_to_set(rbp,&fun' + index + ');len_to_set(rbp,' + (child.child[0]?.child?.length || 0) + ');env_to_set(rbp,art);rax=fun_to_any(rbp);'
	}
	compile_function_iterator (value, child, frame, stack, index, name) {
		switch (value) {
			case this.token_subroutine:
				if (child.superclass) {
					return 'static i64 fun' + name + '(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);do{{' + this.compile_dispatch(value, child.superclass, frame, stack, index) + 'p64 _sp=any_to_obj(rax,1);i64 _sup=fun_to_get(_sp,x64)(arc,arv,_sp);' + this.compile_children_prologue(value, child, frame, stack, child.count) + '{rax=_sup;' + this.compile_children_iterator(value, child, frame, stack, child.count) + 'fun_to_set(rbp,&fun' + name + ');any_to_ext(rbp,_sup);rax=sub_to_any(rbp);}}}while(0);return rax;}'
				}
				return 'static i64 fun' + name + '(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);do{' + this.compile_children(value, child, frame, stack, child.count) + 'fun_to_set(rbp,&fun' + name + ');}while(0);return rax;}'
			default:
				return 'static i64 fun' + name + '(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);do{' + this.compile_children(value, child, frame, stack, child.count) + '}while(0);return rax;}'
		}
	}
	/*
	 * Children
	 */
	compile_children (value, child, frame, stack, index) {
		var next = value == this.token_membership && !child.types ? Math.max(child.index, stack || 0) + index : stack
		return this.compile_children_prologue(value, child, frame, stack, index) + '{' + this.compile_children_iterator(value, child, frame, next, index) + this.compile_children_epilogue(value, child, frame, stack, index) + '}'
	}
	compile_children_prologue (value, child, frame, stack, index) {
		switch (value) {
			case this.token_enviroment:
				return child.types ? this.compile_children_allocate(value, child, frame, stack, index) : this.compile_children_relocate(value, child, frame, child.index, index)
			case this.token_subroutine:
				// a block whose variables are captured is a heap environment, not an object
				return child.types ? this.compile_children_allocate(child.types == this.token_enviroment ? child.types : value, child, frame, stack, index) : this.compile_children_relocate(value, child, frame, child.index, index)
			case this.token_membership:
				return child.types ? this.compile_children_allocate(value, child, frame, stack, index) : this.compile_children_relocate(value, child, frame, Math.max(child.index, stack || 0), index)
			case this.token_parameters:
				return 'i64 agn=arc>' + child.child.length + '?arc:' + child.child.length + ';i64 ags[agn+1];for(i64 i=0;i<agn;i++)ags[i]=i<arc?arv[i]:null;'
			default:
				return ''
		}
	}
	compile_children_epilogue (value, child, frame, stack, index) {
		switch (value) {
			case this.token_subroutine:
				return child.types && child.types != this.token_enviroment ? 'rax=sub_to_any(rbp);' : ''
			case this.token_membership:
				return child.types ? 'rax=mem_to_any(rbp);' : ''
			default:
				return ''
		}
	}
	compile_children_iterator (value, child, frame, stack, index) {
		return child.child.reduce((state, entry, index) => state + '{' + this.compile_children_dispatch(value, entry, child, stack, index) + '}', '{') + '}'
	}
	compile_children_dispatch (value, child, frame, stack, index) {
		switch (value) {
			// arguments are read from a copy, a pattern binds locals that overlap the argument slots
			// parameters after a rest parameter take the last arguments i.e (var ...args, var a)
			case this.token_parameters:
				var rest = frame.child.findIndex(entry => entry.props == this.token_iterable)
				var after = frame.child.length - index
				this.state_after = after - 1
				if (rest > -1 && index > rest) {
					return 'rax=arc-' + after + '>=' + rest + '?ags[arc-' + after + ']:null;' + this.compile_dispatch(value, child, frame, stack, index)
				}
				return 'rax=ags[' + index + '];' + this.compile_dispatch(value, child, frame, stack, index)
			case this.token_membership:
				return '{' + this.compile_dispatch(value, child, frame, stack, index) + '}' + (child.value == this.token_operator && child.props == this.token_iterable ? '' : 'rsp[' + index + (frame.props == this.token_iterable ? '+rsi' : '') + ']=rax;')
			// dictionary entry i.e {[key, value]}
			case this.token_subroutine:
				if (frame.types == this.token_subroutine && child.token == this.token_membership) {
					child.types = this.token_membership
					return '{' + this.compile_dispatch(value, child, frame, stack, index) + '}rdi=any_to_dic(rbp,rax);'
				}
				return this.compile_dispatch(value, child, frame, stack, index)
			default:
				return this.compile_dispatch(value, child, frame, stack, index)
		}
	}
	compile_children_allocate (value, child, frame, stack, index) {
		switch (value) {
			case this.token_enviroment:
				return 'i64 rsi=0;i64 rdi=' + index + ';p64 rbp=new_to_get(0,8);' + (index ? 'p64 rsp=new_to_get(rdi*1,8);mem_to_set(rbp,rsp);' : '') + 'len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;'
			case this.token_subroutine:
				return 'i64 rsi=0;i64 rdi=' + index + ';p64 rbp=new_to_get(0,8);' + (index ? 'p64 rsp=new_to_get(rdi*2,8);mem_to_set(rbp,rsp);' : '') + 'len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;'
			case this.token_membership:
				return 'i64 rsi=0;i64 rdi=' + index + ';p64 rbp=new_to_get(0,8);' + (index ? 'p64 rsp=new_to_get(rdi*1,8);mem_to_set(rbp,rsp);' : '') + 'len_to_set(rbp,rdi);'
			default:
				return ''
		}
	}
	compile_children_relocate (value, child, frame, stack, index) {
		switch (value) {
			case this.token_membership:
				return 'i64 rsi=0;i64 rdi=' + index + ';p64 rbp=0;p64 rsp=arv+' + stack + ';'
			default:
				return ''
		}
	}
	/*
	 * Destructure
	 */
	compile_destruct (value, child, frame, stack, index) {
		switch (value) {
			case this.token_for_in:
			case this.token_for_of:
			case this.token_initialize:
			case this.token_assignment:
				return '{' + this.compile_dispatch(value, child.child[1], frame, stack, index) + this.compile_dispatch(value, child.child[0], frame, stack, index) + '}'
			case this.token_assignment_optional:
				return 'if(rax==null)' + this.compile_destruct_prologue(this.token_assignment, child, frame, stack, index) + ';'
			case this.token_subroutine:
			case this.token_membership:
				return this.compile_destruct_iterator(value, child, frame, stack, index)
			default:
				return ''
		}
	}
	compile_destruct_iterator (value, child, frame, stack, index) {
		return child.child.reduce((state, entry, index) => state + '{' + this.compile_destruct_dispatch(value, entry, child, stack, index) + '}', '{p64 dsv=any_to_obj(rax,1);i64 dsc=len_to_get(dsv,i64);i64 rbx=rax;p64 pbx=dsv;') + '}'
	}
	compile_destruct_dispatch (value, child, frame, stack, index) {
		switch (child.token == this.token_expression && child.value == this.token_operator ? child.value : child.token) {
			case this.token_identifier:
				switch (value) {
					case this.token_subroutine:
						return this.compile_operator_epilogue(value, child, frame, stack, index) + this.compile_dispatch(value, child, frame, stack, index)
					case this.token_membership:
						return this.compile_literal_number(0, index, frame, stack, index) + this.compile_operator_dispatch(value, child, frame, stack, index) + this.compile_dispatch(value, child, frame, stack, index)
				}
				break
			case this.token_operator:
				switch (child.props) {
					case this.token_iterable:
						switch (value) {
							// the rest of an object without the keys named in the pattern i.e {a, ...rest} = o
							case this.token_subroutine:
								var keys = frame.child.filter(entry => entry != child).map(entry => entry.token == this.token_identifier ? entry.child : entry.child?.[0]?.child).filter(key => typeof key == 'string')
								return this.compile_dispatch(value, child, frame, stack, index) + '{i64 kys[' + (keys.length + 1) + '];' + keys.map((key, index) => this.compile_key(key) + 'kys[' + index + ']=rax;').join('') + 'rax=*pax=any_to_rst(rbx,kys,' + keys.length + ');}'
							case this.token_membership:
								return this.compile_dispatch(value, child, frame, stack, index) + 'rbx=any_to_pat(' + index + ',dsc,dsv);rax=*pax=rbx;'
						}
						break
					default:
						for (var entry of child.child) {
							switch (entry.token) {
								case this.token_identifier:
									return this.compile_destruct_dispatch(value, entry, frame, stack, index) + this.compile_dispatch(value, child, frame, stack, index)
							}
						}
				}
			default:
				return this.compile_dispatch(value, child, frame, stack, index)
		}
	}
	/*
	 * Operator
	 */
	compile_operator (value, child, frame, stack, index) {
		// the right operand gets its own block, both operands may declare locals i.e [1] === [1]
		return '{' + this.compile_operator_prologue(value, child[0], frame, stack, index) + 'i64 rbx=rax;p64 pbx=pax;{' + this.compile_operator_epilogue(value, child[1], frame, stack, index) + '}}'
	}
	compile_operator_prologue (value, child, frame, stack, index) {
		return this.compile_dispatch(value, child, frame, stack, index)
	}
	compile_operator_epilogue (value, child, frame, stack, index) {
		switch (value) {
			case this.token_for_in:
				return 'if(rbp==0){{' + this.compile_dispatch(value, child, frame, stack, index) + '}rsi=rax;rbp=any_to_obj(rax,1);}if(rdi<len_to_get(rbp,i64)){rax=*pbx=key_in_obj(rbp,rdi++,rsi);}else{break;}'
			case this.token_for_of:
				return 'if(rbp==0){{' + this.compile_dispatch(value, child, frame, stack, index) + '}rsi=rax;rbp=any_to_obj(rax,1);}if(rdi<len_to_get(rbp,i64)){rax=*pbx=key_of_obj(rbp,rdi++,rsi);}else{break;}'
			case this.token_logical_if:
				return this.compile_if(value, child.props == this.token_initialize ? [, ...child.child] : [, child], frame, stack, index)
			case this.token_logical_or:
			case this.token_logical_and:
			case this.token_logical_null:
				return this.compile_operator_dispatch(value, child, frame, stack, index) + this.compile_dispatch(value, child, frame, stack, index)
			case this.token_assignment_optional:
				return this.compile_operator_dispatch(value, child, frame, stack, index) + '{' + this.compile_dispatch(value, child, frame, stack, index) + this.compile_operator_dispatch(this.token_assignment, child, frame, stack, index) + '}'
			case this.token_properties:
			case this.token_properties_optional:
			case this.token_assignment_properties:
			case this.token_assignment_properties_optional:
			case this.token_subroutine:
				return this.compile_operator_property(value, child, frame, stack, index) + this.compile_operator_dispatch(value, child, frame, stack, index)
			default:
				return this.compile_dispatch(value, child, frame, stack, index) + this.compile_operator_dispatch(value, child, frame, stack, index)
		}
	}
	compile_operator_dispatch (value, child, frame, stack, index) {
		switch (value) {
			// int(x) chr(x) dec(x) flt(x) str(x) obj(x) var(x)
			case this.token_integer: return 'rax=any_to_cast(rax,1);'
			case this.token_character: return 'rax=any_to_cast(rax,2);'
			case this.token_decimal: return 'rax=any_to_cast(rax,3);'
			case this.token_float: return 'rax=any_to_cast(rax,4);'
			case this.token_string: return 'rax=any_to_cast(rax,5);'
			case this.token_object: return 'rax=any_to_cast(rax,6);'
			case this.token_variable: return 'rax=any_to_cast(rax,7);'
			// () []
			case this.token_expression:
				return 'pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);'
			case this.token_membership:
				return 'pax=&pbx;rax=any_to_idx(rax,rbx,&pax,0);'
			case this.token_assignment_membership:
				return 'pax=&pbx;rax=any_to_idx(rax,rbx,&pax,pbx);'
			// =>
			case this.token_direction:
				return 'break;'
			// .. ...
			case this.token_generate:
				return this.compile_operator_generate(value, child, frame, stack, index)
			// call arguments are not heap allocated, they spread like an array i.e f(...a)
			case this.token_iterable:
				// object spread inserts the entries, the declared slots keep their positions
				if (frame.types == this.token_subroutine) {
					return this.compile_operator_iterable(this.token_subroutine, child, frame, stack, index)
				}
				return this.compile_operator_iterable(frame.props == this.token_parameters ? this.token_parameters : frame.types || (frame.props == this.token_membership || frame.props == this.token_iterable ? this.token_membership : 0), child, frame.props == this.token_parameters ? frame.props : (frame.props = value), stack, index)
			// :
			case this.token_initialize:
			// =
			case this.token_assignment:
				return '*pbx=rax;'
			// ?=
			case this.token_assignment_optional:
				return 'if(rax==null)'
			// += -= /= %=
			case this.token_assignment_addition:
				return this.compile_operator_dispatch(this.token_addition, child, frame, stack, index) + this.compile_operator_dispatch(this.token_assignment, child, frame, stack, index)
			case this.token_assignment_subtract:
				return this.compile_operator_dispatch(this.token_subtract, child, frame, stack, index) + this.compile_operator_dispatch(this.token_assignment, child, frame, stack, index)
			case this.token_assignment_division:
				return this.compile_operator_dispatch(this.token_division, child, frame, stack, index) + this.compile_operator_dispatch(this.token_assignment, child, frame, stack, index)
			case this.token_assignment_modulous:
				return this.compile_operator_dispatch(this.token_modulous, child, frame, stack, index) + this.compile_operator_dispatch(this.token_assignment, child, frame, stack, index)
			// &= ^= |=
			case this.token_assignment_bitwise_and:
				return this.compile_operator_dispatch(this.token_bitwise_and, child, frame, stack, index) + this.compile_operator_dispatch(this.token_assignment, child, frame, stack, index)
			case this.token_assignment_bitwise_xor:
				return this.compile_operator_dispatch(this.token_bitwise_xor, child, frame, stack, index) + this.compile_operator_dispatch(this.token_assignment, child, frame, stack, index)
			case this.token_assignment_bitwise_or:
				return this.compile_operator_dispatch(this.token_bitwise_or, child, frame, stack, index) + this.compile_operator_dispatch(this.token_assignment, child, frame, stack, index)
			// *= **=
			case this.token_assignment_multiply:
				return this.compile_operator_dispatch(this.token_multiply, child, frame, stack, index) + this.compile_operator_dispatch(this.token_assignment, child, frame, stack, index)
			case this.token_assignment_exponent:
				return this.compile_operator_dispatch(this.token_exponent, child, frame, stack, index) + this.compile_operator_dispatch(this.token_assignment, child, frame, stack, index)
			// <<= >>= <<<= >>>=
			case this.token_assignment_shift_arithmetic_left:
				return this.compile_operator_dispatch(this.token_shift_arithmetic_left, child, frame, stack, index) + this.compile_operator_dispatch(this.token_assignment, child, frame, stack, index)
			case this.token_assignment_shift_arithmetic_right:
				return this.compile_operator_dispatch(this.token_shift_arithmetic_right, child, frame, stack, index) + this.compile_operator_dispatch(this.token_assignment, child, frame, stack, index)
			case this.token_assignment_shift_logical_left:
				return this.compile_operator_dispatch(this.token_shift_logical_left, child, frame, stack, index) + this.compile_operator_dispatch(this.token_assignment, child, frame, stack, index)
			case this.token_assignment_shift_logical_right:
				return this.compile_operator_dispatch(this.token_shift_logical_right, child, frame, stack, index) + this.compile_operator_dispatch(this.token_assignment, child, frame, stack, index)
			// ||
			case this.token_logical_or:
				return 'if(!any_to_bit(rax,i64))'
			// &&
			case this.token_logical_and:
				return 'if(any_to_bit(rax,i64))'
			// ??
			case this.token_logical_null:
				return 'if(rax==null)'
			// == != === !==
			case this.token_compare:
				return 'rax=any_to_cmp(rbx,rax);'
			case this.token_uncompare:
				return 'rax=any_to_ump(rbx,rax);'
			case this.token_deep_compare:
				return 'rax=any_to_cmq(rbx,rax);'
			case this.token_deep_uncompare:
				return 'rax=any_to_umq(rbx,rax);'
			// < > <= >=
			case this.token_less_than:
				return 'rax=any_to_ltn(rbx,rax);'
			case this.token_greater_than:
				return 'rax=any_to_gtn(rbx,rax);'
			case this.token_equal_less_than:
				return 'rax=any_to_lte(rbx,rax);'
			case this.token_equal_greater_than:
				return 'rax=any_to_gte(rbx,rax);'
			// in of instanceof
			case this.token_in:
				return '{i64 rsi;pax=&nop;any_to_key(rbx,rax,&pax,0,&rsi,0,0);rax=var_to_any(rsi!=-1);}'
			case this.token_of:
				return 'rax=any_to_has(rbx,rax);'
			case this.token_instanceof:
				return 'rax=any_to_iof(rbx,rax);'
			// + -
			case this.token_addition:
				return 'rax=any_to_add(rbx,rax);'
			case this.token_subtract:
				return 'rax=any_to_sub(rbx,rax);'
			// % / *
			case this.token_modulous:
				return 'rax=any_to_mod(rbx,rax);'
			case this.token_division:
				return 'rax=any_to_div(rbx,rax);'
			case this.token_multiply:
				return 'rax=any_to_mul(rbx,rax);'
			// **
			case this.token_exponent:
				return 'rax=any_to_pow(rbx,rax);'
			// |
			case this.token_bitwise_or:
				return 'rax=any_to_nor(rbx,rax);'
			// ^
			case this.token_bitwise_xor:
				return 'rax=any_to_xor(rbx,rax);'
			// &
			case this.token_bitwise_and:
				return 'rax=any_to_and(rbx,rax);'
			// << >> <<< >>>
			case this.token_shift_arithmetic_left:
				return 'rax=any_to_sal(rbx,rax);'
			case this.token_shift_arithmetic_right:
				return 'rax=any_to_sar(rbx,rax);'
			case this.token_shift_logical_left:
				return 'rax=any_to_sll(rbx,rax);'
			case this.token_shift_logical_right:
				return 'rax=any_to_slr(rbx,rax);'
			// keyword operators
			case this.token_void:
				return 'rax=null;'
			case this.token_yield:
				return 'rax=any_to_jmp(rax,1);'
			case this.token_await:
				return 'rax=any_to_jmp(rax,0);'
			case this.token_keyof:
				return 'rax=any_to_map(rax,0);'
			case this.token_typeof:
				return 'rax=any_to_tof(rax,0);'
			case this.token_sizeof:
				return 'rax=any_to_len(rbx,rax);'
			// ! ~ ++ --
			case this.token_logical_not:
				return 'rax=var_to_any(!any_to_bit(rax,i64));'
			case this.token_bitwise_not:
				return 'rax=any_to_not(rbx,rax);'
			case this.token_increment:
				return child.token == this.token_operator ? 'rbx=*pax=any_to_add(rbx,any_to_dec(1,0));' : 'rax=*pbx=any_to_add(rax,any_to_dec(1,0));'
			case this.token_decrement:
				return child.token == this.token_operator ? 'rbx=*pax=any_to_sub(rbx,any_to_dec(1,0));' : 'rax=*pbx=any_to_sub(rax,any_to_dec(1,0));'
			// . ?.
			case this.token_properties:
			case this.token_properties_optional:
			case this.token_assignment_properties:
			case this.token_assignment_properties_optional:
				return 'pbx=any_to_obj(rbx,1);' + this.compile_operator_dispatch(this.token_subroutine, child, frame, stack, index)
			// {}
			case this.token_subroutine:
				return 'static i64 rsi;pax=&nop;rax=any_to_key(rax,rbx,&pax,pbx,&rsi,rsi,0);'
			default:
				return ''
		}
	}
	compile_operator_iterable (value, child, frame, stack, index) {
		switch (value) {
			case this.token_parameters:
				return 'rbx=any_to_pat(' + index + ',arc-' + this.state_after + ',ags);rax=*pax=rbx;'
			case this.token_subroutine:
				return 'rdi=any_to_sat(rax,rbp);rsp=mem_to_get(rbp,p64);'
			case this.token_membership:
				return 'rbx=any_to_mat(rax,rax,rbp,rsp,rsi+' + index + ',rdi);if(rbx){rsi+=rbx-1;rdi+=rbx-1;if(rbp)rsp=mem_to_get(rbp,p64);}'
			default:
				return ''
		}
	}
	compile_operator_generate (value, child, frame, stack, index) {
		switch (frame.props) {
			case this.token_case:
				return 'rax=any_to_gen(rbx,rax);' + this.compile_range(value, child, frame, stack, index)
			default:
				return 'rax=any_to_gen(rbx,rax);'
		}
	}
	compile_operator_property (value, child, frame, stack, index) {
		switch (child.token) {
			case this.token_identifier:
				return this.compile_key(child.child)
			default:
				return ''
		}
	}
	/*
	 * Statement
	 */
	compile_else (value, child, frame, stack, index) {
		return child ? 'if(!zfg){' + this.compile_dispatch(value, child[0] || child, frame, stack, index) + 'zfg=1;}' : ''
	}
	compile_if (value, child, frame, stack, index) {
		return this.compile_if_prologue(value, child[0], frame, stack, index) + this.compile_if_epilogue(value, child[1], frame, stack, index) + this.compile_else(value, child[2], frame, stack, index)
	}
	compile_if_prologue (value, child, frame, stack, index) {
		return this.compile_dispatch(value, child, frame, stack, index) + 'i64 zfg=any_to_bit(rax,i64);'
	}
	compile_if_epilogue (value, child, frame, stack, index) {
		return 'if(zfg){' + this.compile_dispatch(value, child, frame, stack, index) + '}'
	}
	compile_switch (value, child, frame, stack, index) {
		return 'switch(0){default:' + this.compile_switch_prologue(value, child[0], frame, stack, index) + this.compile_switch_epilogue(value, child[1], frame, stack, index) + 'if(!zfg)rax=null;' + this.compile_dispatch(value, child[2], frame, stack, index) + '}'
	}
	compile_switch_prologue (value, child, frame, stack, index) {
		return this.compile_dispatch(value, child, frame, stack, index) + 'i64 zfg=0;i64 cfg=0;i64 sfg=rax;'
	}
	compile_switch_epilogue (value, child, frame, stack, index) {
		return this.compile_dispatch(value, child, frame, stack, index)
	}
	compile_case (value, child, frame, stack, index) {
		return this.compile_case_prologue(value, child[0], frame, stack, index) + this.compile_case_epilogue(value, child[1], frame, stack, index) + this.compile_dispatch(value, child[2], frame, stack, index)
	}
	compile_case_prologue (value, child, frame, stack, index) {
		return 'if(!cfg){' + this.compile_dispatch(value, child, frame, stack, index) + 'i64 rbx=sfg;' + this.compile_operator_dispatch(this.token_compare, child, frame, stack, index) + 'if(rax==true)zfg=cfg=1;' + '}'
	}
	// cases do not fall through, a block case leaves the switch with the value of its last statement
	compile_case_epilogue (value, child, frame, stack, index) {
		// each value of case a, b {} is a case without a body before the shared body
		return child ? 'if(cfg){' + this.compile_dispatch(value, child, frame, stack, index) + 'break;}' : ''
	}
	compile_range (value, child, frame, stack, index) {
		return 'if(!cfg){' + this.compile_range_prologue(value, child, frame, stack, index) + this.compile_range_epilogue(value, child, frame, stack, index) + '}'
	}
	compile_range_prologue (value, child, frame, stack, index) {
		return 'i64 rbp=any_to_obj(rax,1);p64 rsp=mem_to_get(rbp,p64);i64 rdi=len_to_get(rbp,i64);i64 rbx=sfg;'
	}
	compile_range_epilogue (value, child, frame, stack, index) {
		return 'for(i64 rsi=0;rsi<rdi;rsi++){if(cfg)break;rax=rsp[rsi];' + this.compile_operator_dispatch(this.token_compare, child, frame, stack, index) + 'if(rax==true)zfg=cfg=1;' + '}'
	}
	compile_do (value, child, frame, stack, index) {
		return 'while(1){' + this.compile_do_prologue(value, child[0], frame, stack, index) + this.compile_do_epilogue(value, child[1], frame, stack, index) + this.compile_dispatch(value, child[2], frame, stack, index) + '}'
	}
	compile_do_prologue (value, child, frame, stack, index) {
		return this.compile_dispatch(value, child, frame, stack, index)
	}
	compile_do_epilogue (value, child, frame, stack, index) {
		return this.compile_dispatch(value, child, frame, stack, index) + 'i64 zfg=any_to_bit(rax,i64);if(!zfg)break;'
	}
	compile_while (value, child, frame, stack, index) {
		return 'while(1){' + this.compile_while_prologue(value, child[0], frame, stack, index) + this.compile_while_epilogue(value, child[1], frame, stack, index) + this.compile_dispatch(value, child[2], frame, stack, index) + '}'
	}
	compile_while_prologue (value, child, frame, stack, index) {
		return this.compile_dispatch(value, child, frame, stack, index) + 'i64 zfg=any_to_bit(rax,i64);if(!zfg)break;'
	}
	compile_while_epilogue (value, child, frame, stack, index) {
		return this.compile_dispatch(value, child, frame, stack, index)
	}
	compile_for (value, child, frame, stack, index) {
		return '{' + this.compile_for_prologue(value, child[0], frame, stack, 0) + 'while(1){' + this.compile_for_epilogue(value, child, frame, stack, 0) + this.compile_dispatch(value, child[2], frame, stack, index) + '}' + '}'
	}
	compile_for_prologue (value, child, frame, stack, index) {
		if (child.props == this.token_for_in || child.props == this.token_for_of) {
			return 'i64 rsi=0;i64 rdi=0;p64 rbp=0;'
		}
		// a single condition i.e for step < 100 {} is a while loop
		if (child.props != this.token_separator) {
			return 'i64 rsi=0;i64 rdi=0;p64 rbp=0;'
		}
		return child.child.reduce((state, entry, index, array) => index < array.length - 2 ? state + this.compile_dispatch(value, entry, frame, stack, index) : state, 'i64 rsi=0;i64 rdi=0;p64 rbp=0;')
	}
	compile_for_epilogue (value, child, frame, stack, index) {
		if (child[0].props == this.token_for_in || child[0].props == this.token_for_of) {
			return this.compile_dispatch(value, child[0], frame, stack, index) + this.compile_dispatch(value, child[1], frame, stack, index)
		}
		return this.compile_for_condition(value, child[0], frame, stack, index) + this.compile_dispatch(value, child[1], frame, stack, index) + this.compile_for_iteration(value, child[0], frame, stack, index)
	}
	compile_for_condition (value, child, frame, stack, index) {
		return this.compile_dispatch(value, child.props != this.token_separator ? child : child.child[child.child.length - 2], frame, stack, index) + 'i64 zfg=any_to_bit(rax,i64);if(!zfg)break;'
	}
	compile_for_iteration (value, child, frame, stack, index) {
		return child.props != this.token_separator ? '' : this.compile_dispatch(value, child.child[child.child.length - 1], frame, stack, index)
	}
	compile_break (value, child, frame, stack, index) {
		return this.compile_dispatch(value, child[0], frame, stack, index) + 'break;'
	}
	compile_continue (value, child, frame, stack, index) {
		return this.compile_dispatch(value, child[0], frame, stack, index) + 'continue;'
	}
	compile_return (value, child, frame, stack, index) {
		return this.compile_dispatch(value, child[0], frame, stack, index) + 'return rax;'
	}
	compile_throw (value, child, frame, stack, index) {
		return this.compile_dispatch(value, child[0], frame, stack, index) + 'ally_throw(rax);'
	}
	compile_try (value, child, frame, stack, index) {
		return '{i64 tfg;j64 rsi;j64 *rdi=ally_jmp;ally_jmp=&rsi;' + this.compile_try_prologue(value, child, frame, stack, index) + this.compile_try_epilogue(value, child, frame, stack, index) + '}'
	}
	compile_try_prologue (value, child, frame, stack, index) {
		return '\n#undef return\n#define return rcx=rax;longjmp(rsi,-1);\nswitch(setjmp(rsi)){case -1:tfg=-1;break;case 0:tfg=0;break;case 1:tfg=1;}if(!tfg){' + this.compile_dispatch(value, child[0], frame, stack, index) + '}\n#undef return\n' + 'ally_jmp=rdi;'
	}
	compile_try_epilogue (value, child, frame, stack, index) {
		return this.compile_dispatch(value, child[1], frame, stack, index) + this.compile_dispatch(value, child[2], frame, stack, index) + 'if(tfg>0)ally_throw(ally_err);'
	}
	compile_catch (value, child, frame, stack, index) {
		return 'if(tfg>0){' + this.compile_catch_binding(value, child[0], frame, stack, index) + this.compile_catch_body(value, child[1], frame, stack, index) + '}' + this.compile_dispatch(value, child[2], frame, stack, index)
	}
	// catch b = 1 {} binds 1 when the thrown value is null
	compile_catch_binding (value, child, frame, stack, index) {
		if (child?.token == this.token_expression && child.props == this.token_assignment) {
			return 'if(ally_err==null){' + this.compile_dispatch(value, child, frame, stack, index) + '}else{rax=ally_err;' + this.compile_dispatch(value, child.child[0], frame, stack, index) + '}'
		}
		return 'rax=ally_err;' + this.compile_dispatch(value, child, frame, stack, index)
	}
	// catch c if c > 1 {} only handles the error when the guard holds, otherwise the next catch is tried
	compile_catch_body (value, child, frame, stack, index) {
		var guard = child?.props == this.token_if && child.child?.length == 1 ? child.child[0] : null
		if (guard && guard.child && !guard.child[2]) {
			return '{' + this.compile_children_prologue(child.value, child, frame, stack, child.count) + this.compile_dispatch(value, guard.child[0], frame, stack, index) + 'if(any_to_bit(rax,i64)){tfg=0;' + this.compile_dispatch(value, guard.child[1], frame, stack, index) + '}}'
		}
		return 'tfg=0;' + this.compile_dispatch(value, child, frame, stack, index)
	}
	compile_finally (value, child, frame, stack, index) {
		return this.compile_dispatch(value, child[0], frame, stack, index) + this.compile_dispatch(value, child[1], frame, stack, index) + 'if(tfg<0)return rcx;'
	}
	// *pbx holds the module object: a builtin module X comes from mod_X(), a file module runs on first load and its export sets *pbx
	compile_imports (value, child, frame, stack, index) {
		var load = child[0].types == this.token_builtin
			? 'i64 mod_v=mod_' + child[0].child.join('') + '();p64 pbx=&mod_v;'
			: 'p64 pbx=&are[' + frame.module_index + '];' + (frame.first_load ? this.compile_dispatch(value, frame.module, frame, stack, index) : '')
		return '{' + load + this.compile_imports_binding(value, child[1], frame, stack, index) + '}'
	}
	// import x as name binds the module object, import x as {a, b} binds each member by name
	compile_imports_binding (value, child, frame, stack, index) {
		if (child.token == this.token_identifier) {
			return 'rax=*pbx;' + this.compile_identifier(value, child, frame, stack, child.index)
		}
		return child.child.reduce((state, entry) => {
			return state + '{p64 mod=any_to_obj(*pbx,1);' + this.compile_key(entry.child) + 'static i64 rsi;pax=&nop;rax=any_to_key(rax,*pbx,&pax,mod,&rsi,rsi,0);' + this.compile_identifier(value, entry, frame, stack, entry.index) + '}'
		}, '')
	}
	compile_export (value, child, frame, stack, index) {
		return '{' + this.compile_export_prologue(value, child, frame, stack, index) + this.compile_export_epilogue(value, child, frame, stack, index) + '}'
	}
	compile_export_prologue (value, child, frame, stack, index) {
		return this.compile_dispatch(value, child[0], frame, stack, index) + this.compile_dispatch(value, child[1], frame, stack, index)
	}
	compile_export_epilogue (value, child, frame, stack, index) {
		return 'if(pbx)*pbx=rax;'
	}
	compile_await () {
		// var a = await foo;
		// var b = await bar;
		// -->
		// rax = await(foo, v => {
		// 	var a = val;
		// 	rax = await(bar, val => {
		// 		var b = val;
		// 	});
		// 	return rax;
		// });

		// return rax;
	}
	/*
	 * Assemble
	 */
	compile_assemble (value, child, frame, stack, index) {
		return this.compile_assemble_prologue(value, child, frame, stack, index) + this.compile_assemble_epilogue(value, child, frame, stack, index)
	}
	compile_assemble_prologue (value, child, frame, stack, index) {
		var protos = this.state_stack.map((_, i) => 'static i64 fun' + i + '(i64,p64,p64);').join('')
		return '#include "runtime.c"\nstatic i64 _re[' + (this.state_files.length || 1) + '];\nstatic i64 _rs[8388608];\n' + protos + this.state_stack.join('')
	}
	compile_assemble_epilogue (value, child, frame, stack, index) {
		return 'int main(int argc, char** argv){art=(p64)_re;ars=(p64)_rs;are=(p64)_re;arv=ars+' + this.state_count + ';do{' + child + '}while(0);return 0;}'
	}
}
