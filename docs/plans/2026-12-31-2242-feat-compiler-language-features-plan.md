---
title: Compiler Language Features - Plan
type: feat
date: 2026-12-31
topic: compiler-language-features
artifact_contract: ce-unified-plan/v1
product_contract_source: ce-plan-bootstrap
execution: code
---

# Compiler Language Features - Plan

## Goal Capsule

- **Objective:** An Ally program can use the JavaScript-shaped forms `{[expr]: value}`, nested and renamed destructuring, array rest, optional call and index, logical assignment, labeled `break` / `continue`, and `\u{...}` plus identifier `\u` escapes, with JavaScript control flow mapped onto Ally values: `null` where JavaScript uses `undefined`, Ally key identity, Ally truthiness, existing Ally destructuring defaults, and Ally’s existing result when a non-function is called.
- **Means:** Extend the lexer, parser, compiler, README, editor highlighting, tests, and goldens. Reuse existing runtime helpers `any_to_key`, `any_to_idx`, `any_to_obj`, `any_to_pat`, and `mem_to_get`. Compiler-only means no runtime source changes (KTD1–KTD8).
- **Product authority:** The Product Contract below. Runtime language gaps stay later work.
- **Open blockers:** None.
- **Stop:** Do not change `src/runtime.c` or `src/runtime.h`. Do not add regex flags, named groups, `\p{...}`, thenable `await`, or generator `next(value)`. Do not stringify object keys. Do not repair template literals.
- **Execution profile:** Unicode first, then computed keys, destructuring, optional chaining, logical assignment, labels, then README, highlighting, `npm test`, and parity goldens. Ad-hoc binaries go under `builds/cache/`.
- **Finish:** The implementing agent lands the units, regenerates goldens only after intended diffs, and leaves abandoned experiments out of the tree.

---

## Product Contract

### Summary

Ally already has objects, arrays, destructuring of flat names, `?.` properties, `??`, `?=`, unlabeled `break` / `continue`, and `\uXXXX` in strings. This work adds the remaining compiler-only JavaScript forms the session kept in scope. Behavior follows JavaScript mapped onto Ally values.

### Problem Frame

Programs that copy JavaScript object, call, assignment, loop, and string syntax currently fail, crash the compiler, or print the wrong value. `{[k]: 27}` builds `{}`. `{a: {b}}` and `{a: b}` report an undefined variable. `[head, ...tail]` binds garbage. `f?.()` crashes the compiler. `arr?.[1]` is `null`. `a ||= 5` leaves `a` unchanged. `continue outer` treats `outer` as a value. `"\u{41}"` keeps the braces. A name written `\u0061` is rejected. Those gaps sit in the lexer, parser, and compiler. The runtime already has the lookup, index, call, and rest helpers the compiler can emit.

### Key Decisions

- **JavaScript behavior mapped onto Ally values.** Governs R1, R2, R3, R4, R5, R6, R7, R8, R9, R10, R11, R12. (session-settled: user-directed — chosen over smaller Ally-only variants: the request named the JavaScript forms, and Ally already maps missing values to `null`.)
- **Compiler-only slice.** Governs R13. (session-settled: user-directed — chosen over also taking thenable `await`, regex flags, named groups, sticky matching, and generator `next(value)`: those need runtime work.)
- **Unicode escapes apply to strings and names.** Governs R11, R12. (session-settled: user-directed — chosen over also changing regex pattern escapes: regex `\u{...}` stays as it is today.)
- **Computed keys keep Ally key identity.** Governs R1. A later write `o[1] = 2` already stores key `1`, and `o['1']` stays a different key. JavaScript `ToPropertyKey` stringification would be an object-model change.
- **Dictionary pairs stay `{[key, value]}`.** Governs R1. The colon form `{[expr]: value}` is the computed-key form.

### Requirements

**Objects and bindings**

- R1. An object literal entry `{[expr]: value}` evaluates `expr` and stores `value` under that key, using the same key identity as `obj[expr] = value`.
- R2. A destructuring pattern may rename (`{a: b}`), nest (`{a: {b}}`, `[{c}]`, `[a, [b]]`), and use existing shorthand and defaults, including `{a: b = 1}`. A missing or `null` source still binds `null`, matching current Ally destructuring. Assignment patterns such as `({a: b} = obj)` stay as they are today.
- R3. An array pattern may end with rest (`[head, ...tail]`). Rest binds a new array of the remaining elements. Rest that is not last is a compile error.

**Calls, assignment, and control**

- R4. `f?.()` calls `f` when `f` is not `null`, and yields `null` when `f` is `null`. Arguments are evaluated only when the call runs.
- R5. `a?.[i]` reads index `i` when `a` is not `null`, and yields `null` when `a` is `null`. The index expression is evaluated only when the read runs.
- R6. An optional chain that starts with `?.`, `?.()`, or `?.[]` skips every later access, call, and index in that same chain when the receiver is `null`. A parenthesized subexpression starts a new chain.
- R7. `lhs &&= rhs` stores `rhs` only when `lhs` is truthy under Ally `&&`. `lhs ||= rhs` stores `rhs` only when `lhs` is falsy under Ally `||`. `null`, `false`, and zero are falsy. `''` stays truthy. `lhs ??= rhs` stores `rhs` only when `lhs` is `null`. The expression value is the value of `lhs` after that decision. `rhs` is evaluated only when the store happens.
- R8. `label: statement` names a statement. `break ident` and `continue ident` are labeled jumps only when `ident` is a visible label in the current function. Otherwise the operand stays a value, so `break 20`, `break console.print(3)`, and `break outer` with a live `outer` keep today’s result. `continue ident` of a visible non-loop label, a duplicate label in the same function, and a labeled jump to a name that is not in scope as a label or a value are compile errors. A labeled `break` used as a loop or switch result yields `null`.
- R9. A labeled jump that leaves a `try` with `finally` runs that `finally` before the jump completes.

**Text**

- R10. Existing `"\uXXXX"` strings keep working, including a surrogate pair.
- R11. A string may write `\u{H}` with one to six hex digits and a code point at most `U+10FFFF`. Invalid forms are compile errors.
- R12. A name, including a property name after `.` or `?.`, may contain `\uXXXX` or `\u{H}`. The decoded name is classified as a keyword or identifier after decoding.

**Boundary**

- R13. The change stays in the lexer, parser, compiler, README, editor highlighting, tests, and goldens. Runtime sources stay unchanged. Regex pattern escapes stay unchanged.

### Acceptance Examples

- AE1. Covers R1. `var k = 'age'; {[k]: 27}` prints an object whose `age` is `27`. `{['x', 1]}` remains a dictionary with key `'x'`.
- AE2. Covers R2. `var {a: {b}} = {a: {b: 3}}` binds `b` to `3`. `var {a: b} = {a: 6}` binds `b` to `6`. `var [a, [b]] = [1, [2]]` binds `a` to `1` and `b` to `2`.
- AE3. Covers R3. `var [head, ...tail] = [1, 2, 3]` binds `head` to `1` and `tail` to `[2, 3]`.
- AE4. Covers R4, R5, R6. `null?.()` is `null` and does not evaluate arguments. `[10, 20]?.[1]` is `20`. `null?.x[side()]` does not call `side`.
- AE5. Covers R7. `var a = 0; a ||= 5` leaves `a` as `5`. `var n = null; n ??= 7` leaves `n` as `7`. `var s = ''; s ||= 'x'` leaves `s` as `''`. `var t = ''; t &&= 'x'` stores `'x'`. A skipped right-hand side is not evaluated.
- AE6. Covers R8. `outer: for ... { continue outer }` skips the rest of the inner body and starts the next outer iteration. `var outer = 20; while true { break outer }` still yields `20` when `outer` is not a label.
- AE7. Covers R11, R12. `"\u{41}"` is `"A"`. `var \u0061 = 11` binds `a`.

### Scope Boundaries

In scope:

- Computed literal keys `{[expr]: value}`
- Destructuring with rename, nest, and array rest
- Optional call, optional index, and chain short-circuit
- Logical assignment `&&=`, `||=`, `??=`
- Labeled statements and labeled `break` / `continue`
- `\u{...}` in strings and `\u` escapes in names

#### Deferred to Follow-Up Work

- Thenable `await`
- Regex flags `/u` `/v` `/y` `/d`, named groups, `\p{...}`, sticky matching, `lastIndex`
- Generator `next(value)`
- Template-literal compile crash
- Unlabeled `break` skipping `finally`
- JavaScript key stringification
- Quoted keys `{'age': 5}` and unbracketed numeric keys `{1: 'one'}`
- Computed destructuring `{[k]: name}`

#### Outside this product slice

Runtime changes. New object-key coercion.

### Sources

- `README.md` object, string, control, and spread sections
- `docs/CONCEPTS.md` scalar replacement and dynamic keys
- `src/lexer.c`, `src/parser.c`, `src/compile.c`
- `tests/objects/destructuring.ally`, `tests/objects/dictionaries.ally`, `tests/values/operators_lexing.ally`

---

## Planning Contract

### Key Technical Decisions

- KTD1. **Compiler-only emit.** The compiler reuses `any_to_key`, `any_to_idx`, `any_to_obj`, `any_to_pat`, and `mem_to_get`. Array rest already calls `any_to_pat`; the bug is that `compile_destruct_dispatch` passes the object pointer instead of the element memory. (session-settled: user-directed — chosen over new runtime helpers: the request limited this slice to the compiler.)
- KTD2. **Computed keys are dynamic writes on the literal being built.** `{[expr]: value}` is distinct from dictionary pair `{[key, value]}`. A computed key keeps a real object, matching scalar replacement in `docs/CONCEPTS.md`. `lit_sealable` stays limited to `name: value` entries.
- KTD3. **One pattern compiler for rename, nest, rest, defaults, parameters, and `for` bindings.** Verify must bind the target names, not look up a renamed or nested name as a read.
- KTD4. **OptionalChain is one compile-time chain.** After `?.`, the parser continues with a name, `(`, or `[`. Compile skips the rest of that chain when the receiver is `null`, including later non-optional `.name` and `[i]` that still belong to the chain.
- KTD5. **Logical assignment reuses the existing short-circuit and `?=` store path.** New tokens are `&&=`, `||=`, and `??=`. They are assignment operators, right-associative, and rejected on constant bindings.
- KTD6. **Labels emit C `goto` targets.** Unlabeled `break` / `continue` keep C `break;` / `continue;`. An identifier operand is a labeled jump only when that name is a visible label. A labeled jump that leaves any enclosing `try`, including `try` / `catch` with no `finally`, longjmps out of each such `try`, restores `ally_jmp`, runs each `finally`, then continues the jump. Do not emit a raw C `goto` out of a `try` body, and do not reuse the current `return` completion that returns from the function.
- KTD7. **Unicode decoding happens before string emission and name classification.** `put_literal_units` gains `\u{H}`. Identifier scanning decodes escapes into the name text. Regex literals keep their current pattern text. Existing `"\uXXXX"` decoding, including a short hex run, stays. `"\u{D800}"` follows Ally’s current lone-surrogate rule.
- KTD8. **Optional call of a non-null non-function keeps Ally's current call result.** `1()` already prints `1`. `null()` prints `null`. This slice does not add a JavaScript `TypeError`.

### High-Level Technical Design

Computed keys and dictionary pairs share brackets and diverge at the separator:

```mermaid
flowchart TD
  lit["object literal entry"] --> br{"starts with '[' ?"}
  br -->|no| named["name: value or var name = value"]
  br -->|yes| sep{"next separator"}
  sep -->|comma| dict["dictionary pair [key, value]"]
  sep -->|colon after ']'| computed["computed key [expr]: value"]
```

Optional chaining is one chain until parentheses close it:

```mermaid
flowchart TD
  recv["evaluate receiver"] --> nil{"receiver is null?"}
  nil -->|yes| skip["skip the rest of this chain; result null"]
  nil -->|no| step["apply .name, [i], or (args)"]
  step --> more{"more links in this chain?"}
  more -->|yes| recv2["use that result as the next receiver"]
  recv2 --> nil
  more -->|no| done["chain value"]
```

Labeled control uses generated C labels around the named statement:

```mermaid
flowchart TD
  lab["label: statement"] --> body["compile statement"]
  body --> brk["break label jumps to the exit label"]
  body --> cont["continue label jumps to the loop continue label"]
  brk --> fin{"jump leaves try/finally?"}
  cont --> fin
  fin -->|yes| runf["run finally, then jump"]
  fin -->|no| jump["jump"]
```

### Assumptions

- Calling a missing method already yields `null`. Optional method calls keep that result.
- Flat destructuring, object rest, `?.` properties, `??`, `?=`, unlabeled `break` / `continue`, optional property writes, and `"\uXXXX"` stay as they are except where R6 changes chain short-circuit.
- Destructuring `null` keeps binding `null`. Assignment destructuring is unchanged.
- The repo-research dossier never appeared. Inline source reads and probes under `builds/cache/jsfeat/` supplied the current-behavior facts.

### Sequencing

Recommended order: U1 first, because names and strings feed every later fixture. U2 and U3 next, because computed keys and destructuring share object and array lowering. U4 and U5 follow. U5 and U6 have no unit dependencies. U4 depends only on U1. U7 documents and locks the suite.

### Risks

- `f?.()` currently crashes in `parse_bare_function`. A partial parse fix can leave that crash in place.
- Passing the object pointer to `any_to_pat` already compiles and prints garbage. A rest test must check values, not only that the program runs.
- A labeled `goto` that jumps over `finally`, skips `ally_jmp` restore, or reuses `return` completion would violate R9 or return from the function.
- Treating every `break ident` as a missing-label error would reject today’s `break outer` value form.
- Identifier decode that happens after keyword classification would let `\u0069f` become a name for `if`.

### System-Wide Impact

Generated C and parity goldens change for every new fixture. Existing goldens stay unless an in-scope lowering change alters current output. `?.` chain short-circuit can change a current `null?.x[side()]` program that relied on evaluating `side`. No current test does that.

---

## Implementation Units

### U1. Unicode escapes in strings and names

- **Goal:** Strings accept `\u{H}`, and names accept `\uXXXX` and `\u{H}`.
- **Requirements:** R10, R11, R12, R13
- **Dependencies:** None
- **Files:** `src/compile.c`, `src/lexer.c`, `src/parser.c`, `tests/values/unicode_escapes.ally`, `tests/values/unicode_escapes.out`, `tests/parity/errors/`
- **Approach:**
  1. Keep `"\uXXXX"` and surrogate-pair decoding in `put_literal_units`.
  2. Decode `\u{H}` in that same function, with one to six hex digits and a maximum of `U+10FFFF`.
  3. Decode the same escapes while scanning a name, then classify the decoded text.
  4. Apply name decoding to bindings and to property names after `.` and `?.`.
  5. Leave regex pattern text unchanged.
- **Patterns to follow:** `put_literal_units`, `put_utf8_scalar`, `lexer_identity`
- **Test scenarios:**
  - `"\u0041"` and `"\u{41}"` print `A`.
  - `"\u{1F600}"` has UTF-8 byte length 4.
  - `var \u0061 = 11` prints `11` through `a`.
  - `{a: 4}.\u0061` prints `4`.
  - `"\u{}"`, `"\u{110000}"`, and a truncated `\u` in a name fail to compile.
  - `\u0069f` cannot be used as a name.
- **Verification:** The new fixture prints the expected text. Invalid forms stop at compile time.

### U2. Computed literal keys

- **Goal:** `{[expr]: value}` stores `value` under the evaluated key.
- **Requirements:** R1, R13
- **Dependencies:** U1
- **Files:** `src/parser.c`, `src/compile.c`, `tests/objects/computed_keys.ally`, `tests/objects/computed_keys.out`
- **Approach:**
  1. Parse `[expr]: value` inside an object literal as a computed entry.
  2. Keep `{[key, value]}` as a dictionary pair.
  3. Evaluate the key and value, then store with the same path as `obj[key] = value`.
  4. Refuse to seal or scalar-replace a literal that contains a computed key.
- **Patterns to follow:** dictionary-pair compile in `compile_children_dispatch`, dynamic write in `tests/objects/dynamic_keys.ally`
- **Test scenarios:**
  - Covers AE1. `{[k]: 27}` with `k = 'age'` prints `age` `27`.
  - `{[1]: 'one'}` is read back with `[1]`. `['1']` stays a different key.
  - `{[k]: 1, b: 2}` keeps both entries.
  - `{['x', 1]}` still builds a dictionary.
- **Verification:** The computed-key fixture matches its `.out` file. Dictionary fixtures still pass.

### U3. Nested, renamed, and array-rest destructuring

- **Goal:** Patterns bind renamed names, nested patterns, and a final array rest.
- **Requirements:** R2, R3, R13
- **Dependencies:** U1
- **Files:** `src/parser.c`, `src/compile.c`, `tests/objects/destructuring.ally`, `tests/objects/destructuring.out`, `tests/objects/destructuring_nested.ally`, `tests/objects/destructuring_nested.out`
- **Approach:**
  1. Bind `name: pattern` so the right-hand side is a target, not a read.
  2. Recurse into nested object and array patterns.
  3. Keep existing shorthand `{a}` and default `{a = 1}`.
  4. Emit array rest with `any_to_pat`, passing element memory from `mem_to_get`.
  5. Load the parent slot before a nested array or object pattern, so `[a, [b]]` binds the inner array.
  6. Reject rest that is not last.
  7. Use the same pattern path for parameters and `for` bindings, including `[head, ...tail]` parameters.
- **Execution note:** Start from the failing rest probe: `[1, 2, 3]` must bind `tail` to `[2, 3]`.
- **Patterns to follow:** `compile_destruct`, `compile_destruct_dispatch`, object rest via `any_to_rst`
- **Test scenarios:**
  - Existing flat `{a, b, c}` and `[x, y, z]` still pass.
  - Covers AE2. Nested object, nested array, and rename bind the inner and renamed names.
  - Covers AE3. `[head, ...tail]` and `[...all]` bind the expected arrays. Parameter and `for` rest bind the same values.
  - A missing nested value binds `null`. Existing `{a = 1}` from `{}` still binds `1`.
  - `[...a, b]` fails to compile.
- **Verification:** Nested and rest fixtures print the expected values. Flat destructuring stays unchanged.

### U4. Optional call, optional index, and chain short-circuit

- **Goal:** `f?.()`, `a?.[i]`, and a full optional chain follow JavaScript OptionalChain with Ally `null`.
- **Requirements:** R4, R5, R6, R13
- **Dependencies:** U1
- **Files:** `src/parser.c`, `src/compile.c`, `tests/values/optional_chain.ally`, `tests/values/optional_chain.out`, `tests/values/operators_lexing.ally`
- **Approach:**
  1. After `?.`, accept a property name, `(`, or `[`.
  2. Compile `?.()` as a call of the receiver, skipped when the receiver is `null`.
  3. Compile `?.[]` as an index of the receiver, skipped when the receiver is `null`.
  4. Treat later `.name`, `[i]`, and `(args)` as part of the same chain until parentheses end it.
  5. Keep `rec?.m()` working. Keep Ally's current result when a non-null non-function is called. `1?.()` is `1`.
  6. Keep existing optional property writes. If a new optional index write is added, skip it when the receiver is `null`.
- **Execution note:** Reproduce the `f?.()` compiler crash first, then add the call and index cases.
- **Patterns to follow:** `token_properties_optional`, existing `?.` property tests in `tests/values/operators_lexing.ally`
- **Test scenarios:**
  - Covers AE4. A live function call, a `null` call, a live index, a `null` index, and a skipped `side()` all match.
  - `rec?.m()` still prints the method result. `null?.m()` still prints `null`.
  - `(null?.x).y` follows a new chain after the parentheses.
- **Verification:** The optional-chain fixture prints the expected text. The compiler no longer crashes on `f?.()`.

### U5. Logical assignment

- **Goal:** `&&=`, `||=`, and `??=` store under the same conditions as their short-circuit operators.
- **Requirements:** R7, R13
- **Dependencies:** None
- **Files:** `src/shared.h`, `src/lexer.c`, `src/parser.c`, `src/compile.c`, `tests/values/logical_assignment.ally`, `tests/values/logical_assignment.out`
- **Approach:**
  1. Lex the three new assignment tokens as the longest match.
  2. Treat them as assignment operators with the same precedence and right associativity as `=`.
  3. Lower each form as a read, a condition, a conditional right-hand evaluation, and a store.
  4. Allow identifier, property, and index left-hand sides.
  5. Reject a write to a constant binding.
- **Patterns to follow:** `token_assignment_optional` / `?=`, `token_logical_and`, `token_logical_or`, `token_logical_null`
- **Test scenarios:**
  - Covers AE5. `0 ||= 5`, truthy `&&=`, `null ??= 7`, empty-string `||=`, and empty-string `&&=` store or keep as Ally `||` / `&&` would.
  - `1 ||= side()` does not call `side`. `0 &&= side()` does not call `side`. `1 ??= side()` does not call `side`.
  - Property and index left-hand sides store on the object or array.
  - A constant binding fails to compile.
- **Verification:** The logical-assignment fixture prints the expected text.

### U6. Labeled statements and labeled jumps

- **Goal:** A statement can carry a label, and `break` / `continue` can name that label.
- **Requirements:** R8, R9, R13
- **Dependencies:** None
- **Files:** `src/parser.c`, `src/compile.c`, `tests/control/labeled_jumps.ally`, `tests/control/labeled_jumps.out`, `tests/parity/errors/`
- **Approach:**
  1. Parse `identifier : statement` as a labeled statement.
  2. Parse `break ident` and `continue ident` as labeled jumps only when `ident` is a visible label. Keep `break value` otherwise.
  3. Emit C labels for the statement exit and, for loops, the continue target.
  4. Keep unlabeled `break` / `continue` on C `break;` / `continue;`.
  5. When a labeled jump leaves any enclosing `try`, unwind that `try`, restore `ally_jmp`, run `finally` when present, then jump.
  6. Reject a duplicate label in one function and `continue` of a visible non-loop label.
- **Patterns to follow:** `compile_break`, `compile_continue`, `compile_try`, `tests/exceptions/return_in_try.ally`
- **Test scenarios:**
  - Covers AE6. Nested loops with `continue outer` and `break outer` print the expected counts. `break outer` with a live variable `outer` still yields that value.
  - `block: { break block }` skips the rest of the block.
  - A labeled `break` out of `try` / `finally` prints the `finally` text and does not return from the function.
  - `continue` of a block label fails to compile.
- **Verification:** The labeled-jump fixture prints the expected text. Existing unlabeled loop fixtures still pass.

### U7. README, highlighting, and suite goldens

- **Goal:** The language spec, editor grammar, tests, and goldens describe the new forms.
- **Requirements:** R1–R13
- **Dependencies:** U1, U2, U3, U4, U5, U6
- **Files:** `README.md`, `editors/vscode/syntaxes/ally.tmLanguage.json`, `tests/`, `tests/parity/`
- **Approach:**
  1. Document each new form in the matching README section.
  2. Highlight `&&=`, `||=`, `??=`, and the new escapes.
  3. Run `npm test` and the parity golden check. Regenerate goldens only after the generated C diffs are the intended lowerings.
- **Test scenarios:**
  - README examples for each new form compile and print the documented result.
  - `npm test` passes.
  - Parity goldens match after regeneration of intended diffs.
- **Verification:** The suite and golden check both pass.

---

## Verification Contract

| Gate | Command | Applies to |
|---|---|---|
| Native compiler | `make` | All units |
| Behavior suite | `npm test` | U7, and each unit's fixtures once they exist |
| Parity goldens | `node tests/parity/check.mjs` | U7 after intended C diffs |
| Ad-hoc probe | `./ally --out builds/cache/<name> <file.ally>` | Local checks during a unit |

Each new fixture has a sibling `.out` file. Invalid forms live under `tests/parity/errors/` when they are compile errors.

---

## Definition of Done

- R1 through R13 hold on the new fixtures and on the existing nearby fixtures.
- `src/runtime.c` and `src/runtime.h` are unchanged.
- Regex pattern escapes are unchanged.
- `npm test` passes.
- `node tests/parity/check.mjs` passes.
- README and editor highlighting describe the new forms.
- Probe files under `builds/cache/jsfeat/` are not required in the tree.
- Abandoned experiments are removed.
