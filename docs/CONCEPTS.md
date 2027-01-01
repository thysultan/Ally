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

## Fiber

A paused Ally call stack that `await` or `yield` can suspend and later resume on the same thread.

A generator and a function that awaits both run on a fiber. Suspending saves that stack and returns to the resumer. The next pull, or the awaited value becoming ready, switches back. A `yield` outside a generator fails. A pending `await` with no live fiber fails. `await` of a thenable assimilates it through `then` into a runtime promise and waits for that promise. `await` of any other non-promise returns that value.

## Regex

### regex

An object with `source` and `flags` properties, a shared `test` method, and a compiled regular expression. Programs write one as `#/pattern/flag`.
*Avoid:* RegExp, regex string

A regex is an object, not a separate type. `typeof` returns `'object'`. A regex literal is a new object on each evaluation when the object can be written, escape, or overlap another live use of the same site; otherwise that site reuses one static object. `#` followed by hex digits stays a number. Matching uses UTF-8 scalars. The first-slice flags are `g`, `i`, `m`, and `s`. Programs match with `test`, `str.search`, `str.split`, `str.replace`, and `str.replaceAll`. Named groups and Annex B legacy octal are compile errors. A match that exceeds 100000 backtrack steps or a backtrack stack of 16384 throws.

### Regex bytecode

The instruction list a regex literal compiles to before a program runs.

The runtime interprets that bytecode with JavaScript-style backtracking and a step limit. A later engine may compile a hot pattern to native code. The first engine does not.

## Object

### Scalar replacement

Keeping a non-escaping object or regex literal as one C slot per field, with no object allocated.

The compiler does this when every use is a known-key field read or a local field write, the holder is never reassigned, and the object is never used as a value. A write of a new key adds a slot for that key. Identity, printing the object, storing it, a method call, or a dynamic key keeps a real object. A field value that names a key of the same literal also keeps a real object, because that name reads the object frame. A pure function that returns one fresh literal can be inlined, and each inlined call is then a use of that literal in the caller, so a caller that only reads fields can still scalar-replace it. Returning a name whose only stores in that straight-line function are that same literal counts as returning the literal, including a global kept only so the allocation stays live. Returning the object from a caller that is not inlined keeps a real object. A static object is the fallback when the object is observed but still cannot escape, including when two results of the same returned site are not live together.

## Generator

A function whose body contains `yield`. Calling it returns a generator and does not run the body.

The generator object has `next`, `return`, and `throw`. `next(value)` starts or resumes the body and returns `{value, done}`. A waiting `yield` evaluates to the value passed to `next`, or to `null` when `next` is called with no argument. `return(value)` completes the generator with `value` and runs `finally` at a waiting `yield`. `throw(error)` raises `error` at a waiting `yield`. `for ... of` pulls each yielded value with `next` and resumes until the function returns. A bare `yield` produces `null`. A nested function that contains `yield` is its own generator.
