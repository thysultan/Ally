# Concepts

Shared domain vocabulary for this project — entities, named processes, and status concepts with project-specific meaning. Seeded with core domain vocabulary, then accretes as ce-compound and ce-compound-refresh process learnings; direct edits are fine. Glossary only, not a spec or catch-all.

## Number

### dec

Ally's general number: a DEC64 value stored as a signed coefficient times ten to an exponent.
*Avoid:* float, double, as the default number type

Decimal fractions such as `0.1` are exact. A whole number uses exponent zero, so the coefficient is the integer itself. Overflow, division by zero, and domain errors produce nan. The coefficient occupies the high bits of the word and the exponent occupies the low byte, so two numbers with the same exponent can be added and compared as integers.

### Equal-exponent arithmetic

The cheap dec path that runs when two numbers already share an exponent.

On that path, addition, subtraction, and comparison work on the coefficients as integers, because both values count units of the same power of ten. Unequal exponents first align by multiplying by a power of ten, and the result may need packing and rounding. Integer multiply, exact divide, and remainder are the exponent-zero case of the same idea.

### Fused multiply

A decimal multiply whose product stays unrounded until the following divide, add, or subtract.

The expression rounds once, half away from zero. That value can differ from packing the product and then dividing or adding.

## Fiber

A paused Ally call stack that `await` or `yield` can suspend and later resume on the same thread.

A generator and a function that awaits both run on a fiber. Suspending saves that stack and returns to the resumer. The next pull, or the awaited value becoming ready, switches back. A `yield` outside a generator fails. A pending `await` with no live fiber fails. `await` of a non-promise returns that value.

## Regex

### regex

An object with `source` and `flags` properties, a shared `test` method, and a compiled regular expression. Programs write one as `#/pattern/flag`.
*Avoid:* RegExp, regex string

A regex is an object, not a separate type. Each evaluation of a regex literal creates a new object, and `typeof` returns `'object'`. `#` followed by hex digits stays a number. Matching uses UTF-16 code units. The first-slice flags are `g`, `i`, `m`, and `s`. Programs match with `test`, `str.search`, `str.split`, `str.replace`, and `str.replaceAll`. Named groups and Annex B legacy octal are compile errors. A match that exceeds 100000 backtrack steps or a backtrack stack of 16384 throws.

### Regex bytecode

The instruction list a regex literal compiles to before a program runs.

The runtime interprets that bytecode with JavaScript-style backtracking and a step limit. A later engine may compile a hot pattern to native code. The first engine does not.

## Generator

A function whose body contains `yield`. Calling it returns a generator and does not run the body.

`for ... of` pulls each yielded value and resumes the generator until the function returns. A bare `yield` produces `null`. A nested function that contains `yield` is its own generator.
