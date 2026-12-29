---
title: Regular Expressions - Plan
type: feat
date: 2026-12-28
topic: regular-expressions
artifact_contract: ce-unified-plan/v1
product_contract_source: ce-plan-bootstrap
execution: code
deepened: 2026-12-28
---

# Regular Expressions - Plan

## Goal Capsule

- **Objective:** An Ally program can write a regular expression as `#/pattern/flag` and use that value to test, search, split, and replace strings.
- **Means:** Add a `rex` literal and a runtime bytecode matcher with JavaScript-style backtracking (KTD1–KTD8).
- **Product authority:** The Product Contract below. Native-code regex compilation and a full JavaScript `RegExp` object are not active scope.
- **Open blockers:** None.
- **Stop:** Do not link PCRE, Oniguruma, or a POSIX regex library. Do not add a regex JIT. Do not change string-needle `split` / `replace` / `replaceAll` results.
- **Execution profile:** Lexer first, then the regex value, then the matcher and `rex.test`, then search, split, and replace, then README and goldens. Verification includes `npm test` and `node tests/parity/check.mjs`.
- **Finish:** The implementing agent lands the units, regenerates goldens only after intended diffs, and leaves abandoned matcher experiments out of the tree.

---

## Product Contract

### Summary

Ally programs write a regular expression as `#/pattern/flag`. The pattern language follows JavaScript without Unicode mode, using core ECMA-262 grammar without Annex B (R4). A literal is a `rex` value. The regex stays a primitive until it is observed by property access or printing. Programs test it, search with it, and pass it to `str.split`, `str.replace`, and `str.replaceAll`. `#` plus hex digits stays a number. `/` stays division.

### Problem Frame

Ally strings already have JavaScript-shaped helpers, but every needle is a plain string. `str.includes`, `str.split`, and `str.replace` cannot express a character class, a repeated run, or a capture. `#` already starts a hex literal, and `/` already means division or a comment, so a regex literal needs a prefix that does not collide with those forms. Today `#/` is not a syntax error: the lexer reads `#` as hex `0` and leaves `/` as division. No current fixture uses `#/`.

### Key Decisions

- **Literal syntax is `#/pattern/flag`.** Governs R1, R2. (session-settled: user-directed — chosen over `/pattern/flag` and `\pattern\flag`: `#/` keeps `/` as division and keeps `\` free for JavaScript regex escapes.)
- **Pattern language follows JavaScript without Unicode mode.** Governs R4, R5, R6. (session-settled: user-approved — chosen over a smaller Ally-only subset: Ally strings and helpers already follow JavaScript.) Conflict call-out: browser Unicode-unaware matching also applies Annex B. The first slice uses core §22.2.1 and defers Annex B, the same way named groups and `u` are deferred. Match results for ordinary first-slice patterns stay JavaScript-shaped.
- **First surface is the literal plus test, search, split, and replace.** Governs R10, R11, R12, R13, R14. (session-settled: user-approved — chosen over a full JavaScript `RegExp` object with `lastIndex`, sticky matching, and Unicode property escapes.)
- **Matching is JavaScript-style backtracking with a step limit.** Governs R19, R20. (session-settled: user-approved — chosen over a linear-time engine: captures and lookaround need backtracking.)
- **The runtime owns the matcher.** Governs R21. (session-settled: user-approved — chosen over PCRE, Oniguruma, or another C library: those dialects are not JavaScript.)
- **A regex is a primitive, and it is an object only when observed.** Governs R8, R9. (session-settled: user-directed — chosen over treating every regex value as an object: property access and printing are the observations that box it. The observed object shows `source` and `flags`, and printing writes Ally's object form.)
- **The first slice follows core ECMA-262 pattern grammar without Annex B.** Governs R4, R7. Chosen over browser Annex B legacy octal and Annex-B-only atoms: those forms change legality in Unicode-unaware mode and are larger than the settled first slice. Named groups stay deferred even though the default ECMA parse goal includes them.

### Actors

- A1. Ally programmer writing a `.ally` program.
- A2. The `ally` compiler, which lexes the literal and rejects a bad pattern or flag.
- A3. The compiled program, which matches strings at runtime.

### Requirements

**Literal**

- R1. `#` followed by `/` starts a regex literal. `#` followed by hex digits remains a hex number, including the forms in `tests/numbers/hex_hash.ally`.
- R2. A regex literal is `#/pattern/flag`. The pattern scanner follows JavaScript RegularExpressionLiteral rules: an unescaped `/` closes the pattern only when it is not inside a character class. `\/` is a slash in the pattern, and a `/` inside `[...]` stays in the pattern. Letters immediately after the closing slash are flags. `#//` is an empty pattern.
- R3. A regex literal cannot contain a raw line terminator. An unterminated literal, a line break in the pattern, an invalid pattern, an unknown flag, or a duplicate flag is a compile error. The lexer consumes the closing `/` and the flag letters as part of that one literal.

**Pattern and flags**

- R4. The pattern language is ECMA-262 regular-expression syntax with Unicode mode off and without Annex B. The first slice includes literals, escapes, character classes, the shorthands `\d` `\D` `\w` `\W` `\s` `\S`, `.`, anchors, word boundaries, quantifiers, alternation, capturing and non-capturing groups, backreferences, lookahead, and lookbehind. Legacy octal escapes and other Annex-B-only atoms are compile errors.
- R5. The first-slice flags are `g`, `i`, `m`, and `s`. `i` uses Unicode-unaware case folding. `m` changes `^` and `$`. `s` lets `.` match line terminators. `g` makes `str.replace` replace every match. For `rex.test`, `str.search`, and `str.split`, `g` does not change which match is found.
- R6. Matching uses UTF-16 code units, the same alphabet as Ally strings and `sizeof`. Without Unicode mode, an astral character is two units. An empty match advances the search index by one code unit.
- R7. Named groups, `\k<...>`, `\p{...}`, `\u{...}` as a code-point escape, the `u` `y` `d` `v` flags, and modifier groups are outside this slice. Using one of those forms is a compile error. A `$<...>` sequence in a string-literal regex replacement is also a compile error. When the replacement is not a string literal, `$<` is copied literally because this slice has no named captures.

**Value**

- R8. A regex literal produces a regex primitive. `typeof` of that primitive is `'regex'`. The type keyword is `rex`, so a binding may be written `rex re = #/a/i`. `rex` cannot be used as a name. The primitive becomes an object only when it is observed: property access boxes it the same way Ally boxes other primitives, and printing also observes it as an object. The observed object has `source`, the pattern text, and `flags`, the flag letters that were written. A missing property returns `null`. Matching still recognizes the primitive regex.
- R9. Printing a regex observes it as an object and writes Ally's object form, so `#/ell/i` prints `{source:ell,flags:i}` and `#/ell/` prints `{source:ell,flags:}`. `==` and `===` compare regex values by identity.
- R10. `rex.test(pattern, text)` returns `true` when the pattern matches anywhere in `text`, and `false` when it does not. `str.search(text, pattern)` returns the start index of the first match, or `-1` when there is no match. Both calls ignore `g` under R5.

**String methods**

- R11. `str.split`, `str.replace`, and `str.replaceAll` accept a regex needle as well as a string needle. A string needle keeps today's behavior, including a literal `$` in the replacement.
- R12. `str.split` with a regex splits on every match and inserts capturing groups into the result array. An unmatched capture is `null`. Regex split ignores `g`. From each UTF-16 index it uses the leftmost match. If the separator can match the empty string, split follows ECMA-262 `@@split` empty-match advancement. The existing limit argument still caps the result length.
- R13. `str.replace` with a regex replaces the first match, or every match when the regex has `g`. A string replacement follows ECMA-262 `GetSubstitution` for `$$`, `$&`, `` $` ``, `$'`, and `$n`. `$n` is 1–99 and uses the longest valid capture index. If that capture does not exist, the dollar sequence is copied literally. If the group exists but did not match, the replacement inserts an empty string. A `$<` sequence is copied literally, matching JavaScript when the pattern has no named captures. When a global replace matches the empty string, the next attempt advances one UTF-16 code unit.
- R14. `str.replaceAll` with a regex replaces every match whether or not the regex has `g`. An empty match advances one code unit so replacement cannot loop.
- R15. Each test, search, split, or replace call starts at the beginning of the subject. There is no user-visible `lastIndex`.
- R16. For `rex.test`, `str.search`, `str.replace`, and `str.replaceAll`, a non-string subject, a missing argument, a non-string replacement, or a needle that is neither a string nor a regex returns `null`. `str.split` with a non-string subject returns `null`. `str.split` with a missing separator, or a separator that is neither a string nor a regex, keeps today's one-piece result.
- R17. Exceeding the match step limit or the backtrack-stack limit throws the string `regex match step limit exceeded`, which `try` / `catch` can catch.

**Engine, docs, and tests**

- R18. The matcher is Ally runtime code. Pattern compilation and matching do not call a host regex library.
- R19. Matching is JavaScript-style backtracking.
- R20. The matcher has a finite backtrack budget and a finite backtrack-stack cap for the whole test, search, split, or replace call. The budget does not reset at each start index. Straight-line character advances do not consume the backtrack budget. Empty-match advancement happens before the next match attempt, so a global empty match cannot skip that budget or loop forever.
- R21. The first engine interprets regex bytecode. Compiling a hot pattern to native code is later work.
- R22. The README documents the literal, the `rex` type, that a regex is an object only when observed, the flags, the methods, the step-limit throw, the current meaning of `#/`, and the Annex B and named-group rejections.
- R23. The test suite gains fixtures for R1 through R17, including compile-error fixtures for R3, R4, and R7, and the acceptance examples AE1 through AE12.

### Key Flows

- F1. Match with a literal
  - **Trigger:** A1 writes `#/pattern/flag` and calls `rex.test`, `str.search`, `str.split`, `str.replace`, or `str.replaceAll`.
  - **Actors:** A1, A2, A3
  - **Steps:** A2 accepts the literal or fails compile under R3 or R7. A3 runs the method from the start of the subject. A step-limit overrun throws under R17.
  - **Outcome:** The program receives a boolean, index, array, string, or `null`, or `catch` receives the thrown value.
  - **Covered by:** R1, R2, R8, R10, R11, R12, R13, R14, R15, R16, R17

- F2. Keep hex and division
  - **Trigger:** A1 writes `#0366d6` or `a / b`.
  - **Actors:** A1, A2
  - **Steps:** A2 lexes hex when `/` does not follow `#`, and lexes division when `/` is not the closer of an open regex literal.
  - **Outcome:** Existing number and division programs keep their current meaning.
  - **Covered by:** R1

### Acceptance Examples

- AE1. **Covers R1, R8, R10.** Given `rex.test(#/ell/, 'hello')`, the result is `true`. Given `#0366d6`, the value is still the hex number `0x0366d6`.
- AE2. **Covers R2, R10.** Given `str.search('a/b', #/a\/b/)`, the result is `0`.
- AE3. **Covers R3.** Given an unterminated literal `#/abc`, compile fails.
- AE4. **Covers R5, R13.** Given `str.replace('a-b-c', #/-/g, '+')`, the result is `'a+b+c'`. Given the same call without `g`, the result is `'a+b-c'`.
- AE5. **Covers R12.** Given `str.split('a1b2', #/(\d)/)`, the result is `['a', '1', 'b', '2', '']`.
- AE6. **Covers R13.** Given `str.replace('ab', #/(a)/, '$1$&')`, the result is `'aab'`. Given `str.replace('a$b', '$', '-')`, the result stays `'a-b'`.
- AE7. **Covers R17.** Given a nested-quantifier pattern and a long non-matching subject that exceeds the step limit, the call throws and `catch` receives the thrown value.
- AE8. **Covers R7.** Given `#/a/u`, compile fails.
- AE9. **Covers R7.** Given `#/(?<a>a)/`, compile fails.
- AE10. **Covers R13.** Given `str.replace('abcdefghij', #/(.)(.)(.)(.)(.)(.)(.)(.)(.)(.)/, '$10')`, the result is `'j'`. Given `str.replace('foo', #/(f)/, '$2')`, the result is `'$2oo'`.
- AE11. **Covers R13, R14.** Given `str.replace('ab', #//g, '-')`, the result is `'-a-b-'`. Given `str.replaceAll('ab', #//, '-')`, the result is also `'-a-b-'`.
- AE12. **Covers R12.** Given `str.split('ab', #//)`, the result is `['a', 'b']`. Given `str.split('ab', #/a*/)`, the result is `['', 'b']`.

### Scope Boundaries

- `rex` instance methods such as `re.test(text)`.
- A `RegExp` constructor, user-visible `lastIndex`, `exec`, `match`, and `matchAll`.
- Function replacements.
- `str.includes` and `str.indexOf` accepting a regex.
- Unicode mode, named groups, Annex B legacy forms, and the `u` `y` `d` `v` flags.
- Native-code regex compilation and V8-style tier-up.
- Changing string-needle `split`, `replace`, or `replaceAll`.

#### Deferred to Follow-Up Work

- Peephole bytecode after the interpreter matches the first-slice fixtures.
- Compiling a hot regex to native code, using the V8 tier-up article as the later design input.
- A constructor that compiles a pattern string at runtime, reusing the same compiler the literals already use.

### Success Criteria

- The acceptance examples pass as Ally fixtures or compile-error goldens.
- `tests/numbers/hex_hash.ally` and the current string-method fixtures still match their `.out` files.
- A regex call that exceeds the step limit finishes by throwing, within the suite timeout.

### Sources / Research

- [Improving V8 regular expressions](https://v8.dev/blog/regexp-tier-up): interpret bytecode first; threaded dispatch; count backtracks; tier up later.
- [MDN regular expressions](https://developer.mozilla.org/en-US/docs/Web/JavaScript/Reference/Regular_expressions), [MDN `String.prototype.replace`](https://developer.mozilla.org/en-US/docs/Web/JavaScript/Reference/Global_Objects/String/replace), and [MDN `String.prototype.split`](https://developer.mozilla.org/en-US/docs/Web/JavaScript/Reference/Global_Objects/String/split): flags, Unicode-unaware matching, `$` replacements, and capture insertion.
- ECMA-262 §22.2.1 is the first-slice grammar. Annex B is deferred. `GetSubstitution` and `@@split` pin replacement and split.
- `src/parser.c` `parse_scan` sends every `#` to `lexer_number`. `src/lexer.c` `lexer_hexadecimal` stops at `/`, so `#/` currently becomes the number `0`.
- `etc/runtime.h` tags run through `IS_FLT` at `0x680` and `IS_FKY` at `0x780`. `0x880` is free.
- `etc/runtime.c` `typ_str_replace` and `typ_str_replaceAll` require string needles and return `null` otherwise. `typ_str_split` returns `null` for a non-string subject, and returns the whole subject as one piece when the separator is missing or not a string.
- `src/compile.c` emits string literals as static `_sN` objects. `builds/ally` already links `builds/obj/runtime.o`.
- `src/main.c` rebuilds the runtime only when `etc/runtime.c` or `etc/runtime.h` is newer than `runtime.o`.

---

## Planning Contract

### Key Technical Decisions

- KTD1. **`parse_scan` treats `#/` as a regex and every other `#` as hex.** After `#`, a following `/` starts the literal; otherwise the current hex path runs. The literal scanner tracks escapes and character classes, so `/` inside `[...]` stays in the pattern, and consumes the closing `/` and the flag letters, so that closer is not re-lexed as division or a comment. Instantiates the settled literal syntax (R1, R2).
- KTD2. **The type keyword is `rex`, and `typeof` of the primitive is `'regex'`.** `rex` joins `token_identity` as a type keyword. Property access goes through `any_to_obj`, which boxes a regex the way it boxes a number or boolean. The box exposes `source` and `flags`. Printing also observes the regex as that object. `rex.test` enters the type-method table only after `typ_rex_test` exists.
- KTD3. **A regex is a new nan-boxed tag `0x880` whose payload points at a static `_rN` object.** The static holds source, flags, and bytecode, the same lifetime as string literals `_sN`. Equal spellings share one slot. The tag is a primitive: `any_to_tof` reports `'regex'`, and `any_to_obj` boxes it on property access with `source` and `flags`. `sb_value` prints that observed object, and identity equality learns the tag. Conservative GC already scans generated `__DATA` statics. Per-match temporaries such as the backtrack stack are invocation-local. Do not reuse `IS_FKY`. If a matcher temporary holds a heap pointer, that pointer stays reachable for the conservative collector.
- KTD4. **The pattern compiler is a compile-safe helper, and `ally` calls it while compiling a literal.** `builds/ally` already links `runtime.o`. Follow `src/compile-decimal.c`: a translation unit that includes `etc/runtime.h` exposes a helper declared in `src/shared.h`. The helper returns bytecode or an error string. It does not call `ally_throw`. `ally` reports a bad pattern or flag with `ally_error_at`. The compiler emits the bytecode as static data, the way string literals emit `_sN`. Generated programs do not reparse the pattern.
- KTD5. **The first engine is a bytecode interpreter in `etc/runtime.c`.** Keep the matcher there so `src/main.c` `runtime_object` still rebuilds when the matcher changes. Use computed-goto dispatch when the compiler supports it, with a `switch` fallback. Do not add a regex JIT in this plan. (session-settled: user-approved — chosen over native-code regex compilation first: the V8 article's first tier is the interpreter, and Ally has no JIT.)
- KTD6. **The step limit counts backtracks and also caps backtrack-stack depth.** R20 owns which events consume the budget, and the budget covers the whole call. Exceeding either limit throws through `ally_throw` with the R17 string. The exact numeric caps are chosen during implementation and then documented; the fixtures must include AE7. Do not use `throw` as the matcher's backtracking mechanism.
- KTD7. **String methods branch on a regex needle; `rex.test` and `str.search` are new helpers.** `str.split`, `str.replace`, and `str.replaceAll` keep string-needle behavior and add a regex path. Unknown `rex` methods stay compile errors, matching `str`.
- KTD8. **Each match starts at index 0.** R5 and R15 own how `g` and the start index work. This keeps the deferred `lastIndex` object from leaking into the first slice.

### High-Level Technical Design

The compiler owns the literal. The runtime owns the value and the matcher. Generated code only loads a precompiled regex.

```mermaid
flowchart TB
  src[Ally source] --> scan{next after hash}
  scan -->|slash| lit[regex literal]
  scan -->|hex digit| hex[hex number]
  lit --> check[runtime pattern compiler]
  check -->|invalid| fail[compile error]
  check -->|valid| emit[static bytecode in generated C]
  emit --> val[rex value]
  val --> api{call}
  api -->|rex.test or str.search| match[interpreter]
  api -->|str.split replace replaceAll| match
  match -->|ok| result[boolean index array or string]
  match -->|budget exceeded| thrown[catchable throw]
```

Literal scanning is one token. Hex and division stay on their current paths.

```mermaid
flowchart TB
  hash[sees hash] --> look{following unit}
  look -->|slash| body[scan pattern; unescaped slash closes only outside a class]
  look -->|otherwise| hex[lexer_hexadecimal]
  body -->|line end or EOF| err[compile error]
  body -->|closed| flags[read flag letters]
  flags -->|bad flag or pattern| err
  flags -->|ok| node[regex AST node]
```

Match execution stays inside the interpreter until a later plan adds native tier-up.

```mermaid
flowchart TB
  call[method call] --> start[index 0]
  start --> step[interpret bytecode]
  step --> hit{match}
  hit -->|yes| out[return result]
  hit -->|backtrack| budget{budget and stack remain}
  budget -->|yes| step
  budget -->|no| thrown[throw]
  hit -->|advance and retry| step
  hit -->|exhausted subject| miss[false minus one or original string]
```

### Assumptions

- Unmatched captures in `str.split` are `null`, because Ally has no `undefined`.
- `str.search` and `rex.test` require a regex. A string needle stays on `str.indexOf` and `str.includes`.
- Replacement functions wait with the deferred `RegExp` object.
- Printing a regex writes the observed object `{source:...,flags:...}`, with string values unquoted the way other Ally objects print.
- A later constructor can call the same runtime compiler. This plan does not add that constructor.

### Sequencing

1. U1 lexes `#/pattern/flag`, keeps hex working, and rejects bad delimiters, flags, and named groups. Compilable `#/` programs wait for U2.
2. U2 adds the `rex` value, static `_rN` emission, `typeof`, printing, and identity equality.
3. U3 compiles patterns to bytecode, emits that bytecode, interprets it under the step limit, and exposes `rex.test` for match fixtures.
4. U4 adds `str.search` and regex needles on split and replace.
5. U5 documents the feature and regenerates goldens after the fixtures pass.

### System-Wide Impact

`#/` changes meaning from `0 / ...` to a regex literal. No current fixture uses `#/`. Hex fixtures must keep passing.

Every generated program links the runtime, so the matcher ships with every binary. `src/Makefile` and `src/main.c` rebuild `runtime.o` from `etc/runtime.c` and `etc/runtime.h`.

`npm test` does not run parity. A literal or method change that alters emitted C also needs `node tests/parity/check.mjs`.

`try` / `catch` around a step-limit throw uses the existing `_setjmp` path. The matcher itself must not `longjmp` for backtracking.

### Risks & Dependencies

- JavaScript regex is large. The first slice must reject deferred syntax instead of silently accepting a partial dialect.
- Catastrophic backtracking can hang the suite if the step limit is missing or counted on the wrong events.
- `runtime_object` will not rebuild a matcher placed in a new `etc` file unless that file is added to the timestamp check. `build_key` also hashes `runtime.h`, `cold.h`, and `hot.h` for generated-program freshness.
- A `--parts` build defines string statics on part 0 and emits `extern` elsewhere. Regex statics that skip that split fail at link time.
- `compile_method` emits a direct `typ_*` call. Registering `rex.test` before the runtime helper exists leaves a missing symbol in every generated program.
- Invalid `rex` methods must stay compile errors. A missing type-method row would otherwise compile to a bad call.
- Existing `sb_value` prints an unknown tag as `function`, and `any_to_tof` reports an unknown tag as `number`. Both need an explicit regex case.

### Alternative Approaches Considered

- **Slash literals `/pattern/flag`.** Rejected by the settled syntax. Ally would need JavaScript's divide-versus-regex lexical goals.
- **Backslash delimiters `\pattern\flag`.** Rejected by the settled syntax. `\` is already the regex escape character.
- **Host regex library.** Rejected by the settled matcher decision. PCRE and POSIX do not implement JavaScript captures, flags, or replacement.
- **Compile every literal to C matching functions.** Rejected for the first engine. The settled path is bytecode interpretation, with native compilation left for later.
- **Browser Annex B for Unicode-unaware patterns.** Rejected for the first slice. Core §22.2.1 with Unicode mode off is the documented dialect. Annex B stays follow-up work if browser-identical non-`u` matching is required.

### Sources / Research

- Single-pass trace: `#` always enters `parse_number`; `/` ends hex; `val_eq` is identity except for numbers, floats, and strings; string helpers return `null` on a bad needle; `runtime_object` watches only `runtime.c` and `runtime.h`.
- V8 counts backtracks, caps interpreter stack size, and uses threaded dispatch. Ally copies those interpreter choices and leaves tier-up deferred.
- ECMA-262 does not specify a match timeout. Ally adds the step limit as product behavior (R17, R20).

---

## Implementation Units

### U1. Regex literal lexing

- **Goal:** `#/pattern/flag` becomes one literal, and `#` hex plus `/` division keep their current meaning.
- **Requirements:** R1, R2, R3, R7, R23. F2. AE3, AE8, AE9. KTD1. Session-settled: literal syntax `#/pattern/flag`.
- **Dependencies:** None.
- **Files:** `src/parser.c`, `src/lexer.c`, `src/shared.h`, `tests/numbers/hex_hash.ally`, `tests/parity/errors/regex_unterminated.ally`, `tests/parity/errors/regex_unicode_flag.ally`, `tests/parity/errors/regex_named_group.ally`, `tests/parity/golden/errors/regex_unterminated.error`, `tests/parity/golden/errors/regex_unicode_flag.error`, `tests/parity/golden/errors/regex_named_group.error`
- **Approach:**
  1. In `parse_scan`, if `#` is followed by `/`, scan a regex literal instead of a number.
  2. Consume the pattern with JavaScript RegularExpressionLiteral rules: track escapes and character classes, and close only on an unescaped `/` outside a class. Then read the flag letters.
  3. Reject a missing closer, a line terminator in the pattern, a deferred flag, and a named-group form `(?<name`. Do not treat lookbehind `(?<=` or `(?<!`, or `(?<` inside a character class, as a named group.
  4. Keep `tests/numbers/hex_hash.ally` passing. A program that contains `#/ell/` does not compile until U2 emits the value.
- **Execution note:** Add the hex regression and the unterminated-literal golden before changing `#/` handling.
- **Patterns to follow:** `parse_scan` string and comment cases; `ally_error_at` for semantic compile errors.
- **Test scenarios:**
  - Covers AE3. `#/abc` fails compile.
  - Covers AE8. `#/a/u` fails compile.
  - Covers AE9. `#/(?<a>a)/` fails compile.
  - `#0366d6` is still the hex number. `a / b` is still division. `//` is still a comment.
  - A raw newline in the pattern fails compile. A duplicate flag fails compile.
  - `#/a\/b/` keeps the escaped slash in the scanned pattern text.
  - `#/[/]/` keeps the slash inside the class; the literal is not closed at that slash.
  - `#/(?<=a)/` is not rejected as a named group. `#/[(?<]/` is not rejected as a named group.
- **Verification:** Hex fixtures still match. New error goldens match the compiler output. Compilable `#/` programs wait for U2.

### U2. Regex value

- **Goal:** A regex literal is a first-class value with type, printing, and identity equality.
- **Requirements:** R1, R2, R8, R9, R23. AE1, AE2. KTD2, KTD3.
- **Dependencies:** U1.
- **Files:** `src/lexer.c`, `src/parser.c`, `src/compile.c`, `src/shared.h`, `etc/runtime.h`, `etc/runtime.c`, `tests/regex/literal.ally`, `tests/regex/literal.out`, `tests/regex/value.ally`, `tests/regex/value.out`
- **Approach:**
  1. Add `rex` as a type keyword. Unknown `rex` names fail compile. Do not register `rex.test` until U3.
  2. Add tag `0x880` and a static `_rN` object that holds the source spelling and flags. Placeholder bytecode is allowed until U3.
  3. Teach `typeof` to report the primitive as `'regex'`. Teach `any_to_obj` to box a regex on property access with `source` and `flags`. Teach printing to write that observed object, and teach equality about the new tag.
  4. Emit each literal as a static regex object, following `_sN` including `compile_part` define-or-extern.
- **Patterns to follow:** `token_string` typing; `_sN` string slots; `put_strings`; `any_to_tof` and `sb_value`.
- **Test scenarios:**
  - Covers AE1. `typeof #/ell/` is `'regex'`. `#0366d6` is still the hex number.
  - `(#/ell/).source` is `'ell'`. `(#/a/i).flags` is `'i'`. A missing property on that box returns `null`.
  - Covers AE2. Printing `#/a\/b/` writes `{source:a\/b,flags:}`.
  - `rex re = #/a/i` compiles. Using `rex` as a variable name fails compile.
  - Printing `#/a/i` writes `{source:a,flags:i}`.
  - Two evaluations of the same literal spelling may be identical if they share a static slot. Two different literals are not equal.
  - `console.print` of a regex does not print `function`.
- **Verification:** Literal and value fixtures match stdout. Existing `typeof` fixtures still pass.

### U3. Bytecode matcher

- **Goal:** A compiled pattern matches a UTF-16 subject with JavaScript backtracking and a hard step limit.
- **Requirements:** R3, R4, R5, R6, R10, R17, R18, R19, R20, R21. AE7. KTD2, KTD4, KTD5, KTD6. Session-settled: runtime-owned backtracking matcher; interpreter first.
- **Dependencies:** U2.
- **Files:** `etc/runtime.c`, `etc/runtime.h`, `src/compile.c`, `src/parser.c`, `src/shared.h`, `src/Makefile`, `tests/regex/match.ally`, `tests/regex/match.out`, `tests/regex/limit.ally`, `tests/regex/limit.out`, `tests/parity/errors/regex_invalid_pattern.ally`, `tests/parity/golden/errors/regex_invalid_pattern.error`
- **Approach:**
  1. Add the compile-safe pattern helper from KTD4. Reject an invalid pattern as a compile error.
  2. Emit bytecode into the static `_rN` object, including `compile_part` define-or-extern.
  3. Interpret that bytecode on UTF-16 units with backtracking.
  4. Count backtracks across the whole call, cap the backtrack stack, and throw when either limit is exceeded. Do not reset the budget at each start index.
  5. Implement `typ_rex_test` and register `rex.test` so match fixtures can call the matcher. Do not `longjmp` to implement backtracking. Keep matcher sources in `etc/runtime.c` and `etc/runtime.h`, or extend `src/Makefile` and `runtime_object` if a new `etc` file is added.
- **Patterns to follow:** `src/compile-decimal.c` compile-time helpers; `mkstr` UTF-16 storage; `ally_throw` string errors as in `net.parse`; computed gotos allowed by the unsafe-C rule.
- **Test scenarios:**
  - `rex.test(#/\d+/, 'a12')` is `true`. `rex.test(#/^a/, 'ab')` is `true` and `rex.test(#/^a/, 'ba')` is `false`. `rex.test(#/a/i, 'A')` is `true`.
  - `rex.test(#/^b/m, 'a\nb')` is `true`. `rex.test(#/a.b/s, 'a\nb')` is `true`. `rex.test(#/a.b/, 'a\nb')` is `false`.
  - `rex.test(#/(a)\1/, 'aa')` is `true`. `rex.test(#/a(?=b)/, 'ab')` is `true` and `rex.test(#/a(?=b)/, 'ac')` is `false`.
  - `rex.test(#/(?<=a)b/, 'ab')` is `true`. `rex.test(#/(?<!a)b/, 'cb')` is `true`.
  - `rex.test(#/[/]/, '/')` is `true`.
  - A lone surrogate unit can match a pattern for that unit. `sizeof` of `'😀'` stays 2.
  - Covers AE7. A nested-quantifier pattern on a long non-matching subject throws `regex match step limit exceeded` and is caught.
  - An invalid pattern such as `#/(/` fails compile.
  - An Annex B legacy octal such as `#/\8/` fails compile.
- **Verification:** Match and limit fixtures compile, exit 0, and match stdout. The invalid-pattern golden matches. The limit fixture finishes inside the suite timeout.

### U4. Test, search, split, and replace

- **Goal:** Programs can test, search, split, and replace with a regex value.
- **Requirements:** R5, R10, R11, R12, R13, R14, R15, R16, R23. F1. AE1, AE4, AE5, AE6, AE10, AE11, AE12. KTD7, KTD8. Session-settled: first surface is test, search, split, and replace.
- **Dependencies:** U3.
- **Files:** `src/compile.c`, `src/parser.c`, `etc/runtime.c`, `etc/runtime.h`, `tests/regex/methods.ally`, `tests/regex/methods.out`, `tests/types/string_methods_full.ally`, `tests/parity/errors/regex_named_replacement.ally`, `tests/parity/golden/errors/regex_named_replacement.error`
- **Approach:**
  1. Add `str.search`. `rex.test` already exists from U3.
  2. Let `str.split`, `str.replace`, and `str.replaceAll` accept a regex needle.
  3. Keep string-needle behavior unchanged, including `tests/types/string_methods_full.ally`.
  4. Start every call at index 0. Apply R5, R12, R13, and R14 for `g`, split captures, `$` replacement, and empty matches.
- **Patterns to follow:** `type_methods` rows and `typ_str_*` helpers; bad-argument `null` returns, except today's `str.split` one-piece path when the separator is missing or not a string.
- **Test scenarios:**
  - Covers AE1. `rex.test(#/ell/, 'hello')` is `true`. `rex.test(#/z/, 'hello')` is `false`.
  - `str.search('hello', #/l/)` is `2`. A missing match returns `-1`.
  - Covers AE4. Global replace changes every hyphen. Non-global replace changes the first hyphen.
  - Covers AE5. Split on `#/(\d)/` inserts the captures.
  - Covers AE6. Regex replace expands `$1` and `$&`. String replace still treats `$` as a literal.
  - Covers AE10. `$10` selects capture 10. A missing capture copies `$2` literally.
  - Covers AE11. Empty global replace and `replaceAll` write `'-a-b-'`.
  - Covers AE12. Empty split yields `['a', 'b']`. `#/a*/` on `'ab'` yields `['', 'b']`.
  - `str.replaceAll('aaa', #/a/, 'b')` is `'bbb'` without requiring `g`.
  - `str.search('aba', #/a/g)` is `0`.
  - `rex.test(#/a/, 1)` returns `null`. `str.split('a,b', ',')` still returns `['a', 'b']`. `str.split('abc')` still returns one piece.
  - A non-string replacement on a regex needle returns `null`.
  - `str.replace('ab', #/(a)/, '$<a>')` is a compile error. A non-literal replacement containing `$<` copies that sequence.
  - `str.split('/usr/bin', #/[/]/)` returns `['', 'usr', 'bin']`.
- **Verification:** Method fixtures match stdout. Existing string-method fixtures still match. The named-replacement error golden matches.

### U5. README and goldens

- **Goal:** The language spec and parity goldens describe the shipped regex surface.
- **Requirements:** R22, R23.
- **Dependencies:** U1, U2, U3, U4.
- **Files:** `README.md`, `docs/CONCEPTS.md`, `tests/parity/golden/regex/literal.c`, `tests/parity/golden/regex/value.c`, `tests/parity/golden/regex/match.c`, `tests/parity/golden/regex/limit.c`, `tests/parity/golden/regex/methods.c`
- **Approach:**
  1. Add a README section for the literal, `rex`, that a regex is an object only when observed, `source` and `flags`, methods, the step-limit throw, and the Annex B / named-group rejections.
  2. Keep the Concepts entries for `rex` and regex bytecode aligned with the README.
  3. Regenerate goldens only after reviewing the emitted C, including a `--parts` emission if that path is in the golden set.
- **Test scenarios:**
  - README examples compile and print the documented results.
  - `node tests/parity/check.mjs` passes after the new fixtures exist.
- **Verification:** README, Concepts, fixtures, and goldens agree. `npm test` and the parity check both pass.

---

## Verification Contract

| Gate | Applies to | Done signal |
| --- | --- | --- |
| `npm test` | U1–U5 | New regex fixtures and existing fixtures match `.out` files |
| `node tests/parity/check.mjs` | U1–U5 | Generated C and compile-error goldens match |
| `tests/numbers/hex_hash.ally` | U1 | Hex literals still print the current values |
| `tests/types/string_methods_full.ally` | U4 | String-needle split and replace are unchanged |
| `tests/regex/limit.ally` | U3 | The step-limit throw is caught and the program exits 0 |

---

## Definition of Done

- R1 through R23 hold.
- U1 through U5 meet their verification notes.
- `npm test` and `node tests/parity/check.mjs` pass.
- Abandoned matcher or library experiments are removed from the tree.
- Goldens were regenerated only for intended regex output.

---

## Appendix

### First-slice pattern checklist

Include: literal characters, `\/`, character classes, ranges, `\d` `\w` `\s` and their negations, `.`, `^`, `$`, `\b`, `\B`, `*`, `+`, `?`, `{n}`, `{n,}`, `{n,m}`, `|`, `(...)`, `(?:...)`, `\1`, `(?=...)`, `(?!...)`, `(?<=...)`, `(?<!...)`, flags `g` `i` `m` `s`.

Reject in this slice: `u`, `y`, `d`, `v`, named groups `(?<name>...)`, `\k<name>`, `$<name>` in regex replacements, `\p{...}`, Annex B legacy octal, and `(?ims-ims:...)`.

### Deferred numeric caps

The backtrack budget and stack cap stay implementation-chosen until AE7 is written. After that fixture exists, README records the two limits.
