---
title: Ally Compiler Core Language - Plan
type: feat
date: 2026-12-23
topic: ally-compiler-core
execution: code
artifact_contract: ce-unified-plan/v1
product_contract_source: ce-brainstorm
---

# Ally Compiler Core Language - Plan

## Goal Capsule

- **Objective:** Ally programs written in the core language compile to native macOS programs that print the output their tests expect.
- **Means:** Get the existing pipeline building first, then finish one feature area at a time, each with its own tests (KTD1, KTD8).
- **Product authority:** The decisions in Key Decisions below. Where the README and the compiler disagree and those decisions are silent, the compiler's current behavior is the reference.
- **Open blockers:** None.

---

## Product Contract

### Summary

Finish the Ally core language so that a `.ally` file compiles to a native binary on macOS and a suite of small programs passes. The core is the feature set listed in Requirements, not the full README.

### Problem Frame

Ally has a parser, a code generator, and a C runtime in `etc/lib.c`, but nothing builds into a working program on macOS yet. A two-line program fails the stock clang build with 20 errors. The README describes a broader language than the compiler implements, and the two disagree in places.

### Key Decisions

- **The compiler's behavior is the reference where it disagrees with the README.** The README gets rewritten later. Governs R4, R5. (session-settled: user-directed — chosen over treating the README as the reference and changing the compiler to match: the compiler is what runs today, and the README rewrite is a separate job.)
- **Finish the core language, not the full README and not a single target program.** Governs R1, R17. (session-settled: user-directed — chosen over the full README or one target program: a bounded finish line that can be tested.)
- **Type annotations are declarations with no compile-time checking.** Governs R10. (session-settled: user-directed — chosen over basic compile-time mismatch checks or full inference: this round covers runtime semantics only.)
- **Console output comes from `import sys as {console}`, not a global `print`.** Governs R11. (session-settled: user-directed — chosen over a built-in global `print`: output is explicit and matches the README's import form.)
- **Use the README's import syntax, `import sys as {console}`.** Governs R11, R12. (session-settled: user-directed — chosen over the compiler's `import {x} from y` form: the README form is the target syntax.)
- **Multi-file import and export are in scope.** Governs R12, R13. (session-settled: user-directed — chosen over built-in `sys` only: programs need to span files this round.)
- **Full classes, including `extends`, `super`, and `instanceof`.** Governs R14, R15, R16. (session-settled: user-directed — chosen over basic classes or no classes: the README examples depend on inheritance.)
- **`instanceof` matches only the exact class, not the inheritance chain.** Governs R16. (session-settled: user-directed — chosen over a chain check: the README example specifies exact matching.)
- **Build first, then add features in slices, each with its own tests.** (session-settled: user-directed — chosen over writing the full test corpus first or cleaning up the code first: a working build shows early whether the current code style blocks progress.)
- **The build uses the stock Apple toolchain, with no GCC install.** (session-settled: user-approved — proposed with the tradeoff shown; chosen over installing GCC: the existing flags are GCC-specific, but the target machine already has clang.)
- **`console` covers only the print family.** Governs R11. (session-settled: user-approved — proposed with the tradeoff shown; chosen over the wider `sys` module: `math`, `net`, and the rest are out of scope.)

### Requirements

**Build and run**

- R1. The `ally` command compiles one `.ally` source file into a native executable on macOS.
- R2. The generated code and `etc/lib.c` build with the stock Apple toolchain, without GCC or GCC-only flags.
- R3. A compiled program writes its output to standard output and exits with status 0 when it completes normally.

**Language core**

- R4. Numbers, strings, booleans, `null`, objects, arrays, and functions behave as the compiler implements them today. Number values use the compiler's dec64 representation, not IEEE 754.
- R5. The operators the compiler implements (arithmetic, comparison, logical, bitwise, assignment and compound assignment, `in`, `typeof`, `sizeof`, `keyof`) behave as the README describes.
- R6. Named functions, lambdas with `=>`, default, rest, and destructuring parameters, and closures over outer variables all work.
- R7. Plain and dictionary objects, array literals, indexing, ranges such as `1..3`, and spread with `...` all work.
- R8. `if`/`else`, `switch`, `while`, `do`/`while`, `for` (C-style and `of`/`in`), `break`, `continue`, and `return` all work.
- R9. `throw`, `try`, `catch`, and `finally` all work.
- R10. Type annotations (`int`, `flt`, `str`, `obj`, `def`, `fun`, `var`) are declarations with no compile-time checking. A value that does not match an annotated binding raises a runtime error.

**Modules and output**

- R11. `import sys as {console}` makes `console` available. `console.print`, `console.write`, and `console.clear` write to standard output.
- R12. `import './file' as {name}` imports named values from a local `.ally` file.
- R13. `export` makes named values available to files that import them.

**Classes**

- R14. `def` classes take constructor parameters, define fields and methods, and are instantiated by calling them.
- R15. `extends` and `super` work for methods and properties.
- R16. `instanceof` returns true only when the value was created directly from the named class.

**Testing**

- R17. A test suite of small Ally programs runs with one command. Each program has expected standard output, and the command exits nonzero if any test fails.
- R18. Each feature area's tests are written as clean examples that read as specification examples.

### Key Flows

- F1. Build and run a program
  - **Trigger:** The author runs `ally` on a `.ally` file.
  - **Steps:** The file compiles to C, the C builds with the stock toolchain against `etc/lib.c`, and the executable runs.
  - **Outcome:** The program's output appears on standard output and the exit status is 0.
  - **Covered by:** R1, R2, R3

- F2. Run the test suite
  - **Trigger:** The author runs the test command.
  - **Steps:** Each test program is built and run, and its standard output is compared to the expected output.
  - **Outcome:** Each test reports pass or fail, and the command's exit status reflects the result.
  - **Covered by:** R17, R18

- F3. Import between files
  - **Trigger:** A program contains `import './util' as {add}`.
  - **Steps:** The compiler resolves the local file, compiles it with the program, and makes its exports available.
  - **Outcome:** The imported names can be used in the importing file.
  - **Covered by:** R12, R13

### Acceptance Examples

- AE1. **Covers R16.** Given `def Person {}` and `def Student extends Person {}`, when `Student()` is checked with `instanceof Person`, the result is `false`. Checked with `instanceof Student`, the result is `true`.
- AE2. **Covers R9.** Given code that throws inside `try`, the `catch` block receives the thrown value, and the `finally` block runs whether or not an error was thrown.
- AE3. **Covers R10.** Given `int n = 'x'`, the program raises a runtime error that `try`/`catch` can catch.
- AE4. **Covers R12, R13.** Given `util.ally` exports `add`, and `main.ally` imports it and calls `add(1, 2)`, then `main.ally` prints `3`.

### Scope Boundaries

- Rewriting `README.md` to match the implementation. This happens after the core is built.
- Compile-time type checking, including inference across functions and objects.
- The `math` and `net` standard library modules, and `sys` beyond `console`.
- `await` and `yield`, including `console.yield`.
- Importing from URLs, such as `import 'https://...'`.
- Freeing memory. Programs run in a fixed 64 MB heap with no reclamation this round (KTD6).
- Cleaning up the dense code style. Only the bugs that block the core features are fixed (KTD3).

### Dependencies / Assumptions

- The build uses clang from the Xcode command line tools, which are already on this Mac.
- Number values follow the compiler's dec64 representation (introduced in commit `1eb3282`), so R4 supersedes the README's 64-bit float wording for this round.
- A runtime type mismatch on an annotated binding raises a catchable error (AE3). This follows from R10 and was not discussed separately.
- The `console` functions are `print`, `write`, and `clear`. The README's `console.yield` is out of scope with `yield`.
- The `ally` command runs on Node (KTD2). Compiled programs do not need Node.

### Outstanding Questions

#### Deferred to Planning

- What exit status and error output a program produces when it throws without catching the error. (Planning choice: non-zero exit, message to stderr, following the runtime's existing error path.)

### Sources / Research

- `README.md`: the language spec this work is reconciled against.
- `etc/lib.c:6`: `#include <uchar.h>`. macOS does not ship this header, and the stock clang build fails on it.
- Smoke test on this Mac: the program `int a = 4 + 8` / `var b = a * 2` compiles to C with `src/Compiler.js`. The stock clang build of that C against `etc/lib.c` fails with 20 errors, but clang stops at 20 by default. With no limit there are 159 errors. They come from undeclared identifiers (`rbp`, `s64`), macros called with the wrong argument count (`any_to_tag`), name collisions with `math.h` (`exp`) and `stdlib.h` (`free`), duplicate `switch`-case declarations, and pointer/integer mismatches. A check of every runtime name the generated code calls found one that is truly undefined: `any_to_pow`. Found while reading: `cof_to_dec` masks the low byte, while `compile_literal_number` in `src/Compiler.js` passes raw coefficients to `any_to_dec`, so integer literals evaluate to 0 at runtime (see U5).
- `src/Compiler.js:46` calls `compile_exports`, but the function is defined as `compile_export` (`src/Compiler.js:616`). Any program with an export fails at compile time.
- `src/Parser.js` `parse_export` and `parse_import` report errors with an undefined variable `entry`. Their error paths therefore throw a ReferenceError instead of a message.
- `src/Parser.js` `parse_import` resolves only URLs, through `fetch`. Local file specifiers have no code path yet.
- `src/Compiler.js`, compound shift assignments: `<<<=` and `>>>=` reference `token_assignment_shift_logical_left_unsigned` and `token_assignment_shift_logical_right_unsigned`. `src/Lexer.js` defines these tokens without the `_unsigned` suffix.
- `src/Compiler.js:646`: the generated program has a static 64 MB heap (`_rs[8388608]`). `new_to_del` in `etc/lib.c` is a no-op, so nothing is freed.
- Commit `1eb3282` ("Implement tweaked varient of dec64 ...") is the origin of the number representation in R4.
- Environment: Node v26.11.1 and Apple clang 21.0.0 are installed. `.gitignore` ignores `bin/` and `build/`.

---

## Planning Contract

### Key Technical Decisions

- **KTD1. Build order follows the slices.** The runtime builds first (U1), then the driver (U2) and the test runner (U3), then one feature area per unit. Each unit lands with its own tests before the next starts. (session-settled: user-directed — chosen over writing the full test corpus first or cleaning up the code first: a working build shows early whether the current code style blocks progress.)
- **KTD2. The `ally` command is a Node script at the repository root, `ally.mjs`.** It runs the existing `Compiler`, writes generated C to `build/<name>.c`, and calls `cc` to produce `build/<name>`. `build/` is already gitignored. `bin/` is also gitignored, so the launcher does not go there. Governs R1. (session-settled: user-approved — proposed with the tradeoff shown; chosen over rewriting the compiler outside Node: the compiler already runs there.)
- **KTD3. Runtime fixes are minimal and targeted.** Scope was revised during U1 by user direction: every error that stops stock clang from compiling `etc/lib.c` is fixed, with the smallest change that matches the code's apparent intent. Nothing is restructured beyond that. Later units add or fix only the runtime and compiler code their feature needs. Governs R2. (Original premise, that about 20 errors would be prototype-ordering only, was wrong; see Sources / Research.) (session-settled: user-approved — proposed with the tradeoff shown; chosen over a cleanup pass: this round stays on features.)
- **KTD4. Stock-toolchain fixes use a header in `etc/` and the `-Ietc` include path.** A new `etc/uchar.h` supplies the `char32_t` type. `-I` search paths come before system headers, so `#include <uchar.h>` in `etc/lib.c` picks up the local header. The build does not use `-w` or any GCC-only flag. Governs R2.
- **KTD5. Builtin and local modules are resolved in the parser's import path.** `sys` is a builtin module. Local `.ally` files are read synchronously by a loader function that the driver passes to the parser. The `fetch` path stays for URLs, and URL imports stay unsupported. Governs R11, R12.
- **KTD6. One C translation unit per program.** Imported files are compiled into the same generated C file, using the existing `state_count` offset, so there is one executable per program. Governs R12, R13. The fixed 64 MB heap is kept, and no reclamation is added this round (Scope Boundaries).
- **KTD7. Test layout.** Each program lives at `tests/<area>/<name>.ally` with its expected standard output at `tests/<area>/<name>.out`. `tests/run.mjs` compares stdout exactly and enforces a timeout per program. A missing `.out` file is an error, not a skip. Every fixture begins with `import sys as {console}` and writes its results with `console.print`. Where a scenario says "prints", it means that output. The `tests/smoke/` fixtures are the exception: they have no imports, print nothing, and have an empty `.out` file, because the console import does not exist until U4. Governs R17.
- **KTD8. Project metadata.** A minimal `package.json` with `"type": "module"` and a `test` script (`node tests/run.mjs`) is added. The `.js` files under `src/` load as ES modules with it. Governs R17.

---

## Implementation Units

### Unit Index

| U-ID | Title | Files touched | Depends on |
|---|---|---|---|
| U1 | Build the runtime with stock clang | `etc/lib.c`, `etc/uchar.h` | none |
| U2 | Driver: `ally <file>` builds an executable | `ally.mjs`, `package.json`, `tests/smoke/add.ally` | U1 |
| U3 | Test runner and fixtures | `tests/run.mjs`, `package.json` | U2 |
| U4 | Console output and the builtin `sys` import | `src/Parser.js`, `src/Compiler.js`, `etc/lib.c` | U3 |
| U5 | Values and operators | `src/Compiler.js`, `src/Lexer.js`, `etc/lib.c` | U4 |
| U6 | Functions, closures, objects, and arrays | `src/Compiler.js`, `src/Parser.js`, `etc/lib.c` | U5 |
| U7 | Control flow | `src/Compiler.js`, `src/Parser.js` | U6 |
| U8 | Exceptions | `src/Compiler.js`, `etc/lib.c` | U7 |
| U9 | Runtime type annotations | `src/Compiler.js`, `etc/lib.c` | U8 |
| U10 | Local imports and exports | `src/Parser.js`, `src/Compiler.js`, `ally.mjs` | U4, U6 |
| U11 | Classes | `src/Parser.js`, `src/Compiler.js`, `etc/lib.c` | U6 |

### U1. Build the runtime with stock clang

- **Goal:** `etc/lib.c` and generated code build with Apple clang and default flags.
- **Requirements:** R2.
- **Dependencies:** none.
- **Files:** `etc/lib.c` (modify), `etc/uchar.h` (create).
- **Approach:**
  - Create `etc/uchar.h` with the `char32_t` type the runtime uses (KTD4).
  - Define `any_to_pow`, the only undefined runtime symbol.
  - Move prototypes ahead of their first use for `any_to_fit`, `any_to_sam`, `any_to_sad`, `any_to_div`, and `new_to_get`, and resolve the conflicting declarations.
  - Fix the declarations of `art`, `arv`, and `ars` in `etc/lib.c`. The generated `main` assigns pointers to them, and `-Wint-conversion` is a hard error on stock clang. Remove the duplicate `static p64 ars;` declaration.
- **Patterns to follow:** the existing `any_to_*` naming and the prototype block at the top of `etc/lib.c`.
- **Test scenarios:**
  - Happy path: a generated `main` that calls `any_to_dec(4, 0)` and returns 0 compiles with `cc -Ietc` and reports no errors.
  - Edge case: `U"..."` string literals in `etc/lib.c` compile without warnings that change behavior.
  - Error path: removing `-Ietc` makes the build fail on `uchar.h`, which confirms the shim is the one that resolves.
- **Verification:** `cc -Ietc -c etc/lib.c -o build/lib.o` exits 0 with no errors, and the build command contains no `-w` or `-fpermissive`.

### U2. Driver: `ally <file>` builds an executable

- **Goal:** `node ally.mjs path/to/file.ally` writes `build/<name>` and reports where it went.
- **Requirements:** R1, R3.
- **Dependencies:** U1.
- **Files:** `ally.mjs` (create), `package.json` (create, KTD8), `tests/smoke/add.ally` (create; `int a = 4 + 8`, empty `.out`).
- **Approach:**
  - Read the source as UTF-8, then run `Compiler.parse_program` and `compile_program`, as `index.js` does.
  - Write the output to `build/<name>.c`. The generated `#include "lib.c"` resolves through `-Ietc`.
  - Call `cc -Ietc -O2 build/<name>.c -lm -o build/<name>`. Surface compiler errors and nonzero exit codes.
  - Export a `build(file)` function so the test runner can reuse it (U3).
- **Patterns to follow:** the compile sequence in `index.js`. Do not change `index.js`, which is the browser harness.
- **Test scenarios:**
  - Happy path: a file containing `int a = 4 + 8` builds to `build/<name>`, and running it exits 0.
  - Error path: a missing source file exits nonzero with a message that names the path, and writes no executable.
  - Error path: a source with a syntax error (`int = `) exits nonzero with the parser's message, and writes no executable.
  - Edge case: a source file name with spaces or dots produces a valid executable name.
- **Verification:** `node ally.mjs tests/smoke/add.ally && ./build/add` runs and exits 0.

### U3. Test runner and fixtures

- **Goal:** `npm test` builds and runs every program under `tests/`, then compares output.
- **Requirements:** R17, R18, F2.
- **Dependencies:** U2.
- **Files:** `tests/run.mjs` (create), `tests/smoke/` (add fixtures beyond `add.ally`), `package.json` (the `test` script).
- **Approach:**
  - Walk `tests/**/*.ally`. For each file, call `build` from `ally.mjs`, run the executable with a timeout, and compare its stdout with the matching `.out` file.
  - Print PASS or FAIL per test with a diff on failure. Exit 1 if any test fails.
- **Patterns to follow:** KTD7 for layout.
- **Test scenarios:**
  - Happy path: a fixture with matching `.out` reports PASS and the run exits 0.
  - Error path: a fixture whose `.out` differs reports FAIL with a diff, and the run exits 1.
  - Error path: a fixture that loops forever reports FAIL after the timeout and does not hang the run.
  - Error path: a fixture with no `.out` file reports an error, not a silent skip.
- **Verification:** `npm test` exits 0 on the smoke fixtures. A temporary failing fixture makes it exit 1, then the fixture is removed.

### U4. Console output and the builtin `sys` import

- **Goal:** `import sys as {console}` makes `console.print`, `console.write`, and `console.clear` work.
- **Requirements:** R11, R3.
- **Dependencies:** U3.
- **Files:** `src/Parser.js` (`parse_import`, the builtin branch), `src/Compiler.js` (import compilation), `etc/lib.c` (output functions), `tests/console/*.ally` and `.out` (create).
- **Approach:**
  - Update the `token_import` case in `src/Parser.js` so the statement grammar parses `import <specifier> as <binding>`, with an identifier specifier (`sys`) or a string specifier (`'./file'`). The current grammar parses `import <binding> from <specifier>`, which no fixture uses (R11, R12).
  - Resolve `sys` in the parser's import path as a builtin module. It is not a file and is not fetched (KTD5).
  - Initialize `are` in the generated `main` and give the export table a non-empty backing array. `compile_imports` indexes `are` (`p64 pbx=&are[...]`), so without this the program dereferences null at runtime (`compile_assemble_epilogue` in `src/Compiler.js`).
  - Bind `console` to runtime output functions that write to standard output.
- **Patterns to follow:** the existing `compile_imports` shape. The compiler already calls `compile_imports`, so do not rename that function.
- **Test scenarios:**
  - Happy path: `console.print('hello')` prints `hello` and a newline.
  - Happy path: `console.print(1, 'a')` prints the arguments separated by a space, in order.
  - Edge case: `console.write('no newline')` prints with no trailing newline, and the output file matches exactly.
  - Edge case: `console.clear()` runs without error and produces no output.
  - Error path: `import nope as {console}` reports an unknown builtin module and exits nonzero.
- **Verification:** `npm test` passes all `tests/console` fixtures.

### U5. Values and operators

- **Goal:** Numbers, strings, booleans, `null`, and the operators in R5 behave as the compiler defines them.
- **Requirements:** R4, R5.
- **Dependencies:** U4 (every fixture prints its results).
- **Files:** `src/Compiler.js` (the compound shift cases), `src/Lexer.js` (only if a token name must change), `etc/lib.c`, `tests/values/*.ally` and `.out` (create).
- **Approach:**
  - Fix the compound shift cases in `src/Compiler.js` so they reference the token names the lexer defines (KTD3).
  - Test each operator family separately, using `console.print` for results.
- **Patterns to follow:** the operator table in `src/Compiler.js`.
- **Test scenarios:**
  - Happy path: `2 ** 10` prints `1024`.
  - Happy path: `1 + 2 * 3` prints `7`, and `(1 + 2) * 3` prints `9`.
  - Edge case: `0.4 + 0.1` prints `0.5`, which checks the dec64 representation (R4) rather than IEEE 754 rounding.
  - Edge case: `x <<<= 1` and `x >>>= 1` both run without error and change `x` (the bug fixed in this unit).
  - Happy path: `'Hello' + ' ' + 'World'` prints `Hello World`.
  - Happy path: `typeof 2` prints `number`, and `sizeof 'Hello'` prints `5`.
  - Error path: `1 +` reports a syntax error and exits nonzero.
- **Verification:** `npm test` passes all `tests/values` fixtures.

### U6. Functions, closures, objects, and arrays

- **Goal:** R6 and R7 work, including closures and destructuring parameters.
- **Requirements:** R6, R7.
- **Dependencies:** U5.
- **Files:** `src/Compiler.js`, `src/Parser.js`, `etc/lib.c`, `tests/functions/*.ally` and `tests/objects/*.ally` with `.out` files (create).
- **Approach:** Extend the existing function and object compilation to cover the forms in R6 and R7. Each form is tested in isolation before the next.
- **Patterns to follow:** the function and collection compilation already in `src/Compiler.js` (`compile_function`, `compile_children`).
- **Test scenarios:**
  - Happy path: `fun add var a, var b { return a + b }` called as `add(2, 3)` prints `5`.
  - Happy path: a lambda `(var a) => a * 2` called as `f(4)` prints `8`.
  - Happy path: a closure returns a counter that increments on each call, and three calls print `1`, `2`, `3`.
  - Edge case: a default parameter `fun f var a = 1 { return a }` called as `f()` prints `1`.
  - Edge case: a rest parameter `fun f var ...args { return sizeof args }` called as `f(1, 2, 3)` prints `3`.
  - Happy path: the array `[1, 2, 3]` has `sizeof` 3, and `arr[0]` prints `1`.
  - Happy path: spread `[0, ...arr]` has `sizeof` 4.
  - Happy path: `1..3` produces the array `[1, 2, 3]`.
  - Edge case: an empty object `{}` has `sizeof` 0.
- **Verification:** `npm test` passes all `tests/functions` and `tests/objects` fixtures.

### U7. Control flow

- **Goal:** R8 works for every statement form in the list.
- **Requirements:** R8.
- **Dependencies:** U6.
- **Files:** `src/Compiler.js`, `src/Parser.js`, `tests/control/*.ally` with `.out` files (create).
- **Approach:** Verify each statement form and fix the ones that fail. Test each form on its own.
- **Patterns to follow:** the statement compilers in `src/Compiler.js` (`compile_if`, `compile_switch`, `compile_for`, `compile_while`).
- **Test scenarios:**
  - Happy path: `if 1 > 0 { console.print('yes') } else { console.print('no') }` prints `yes`.
  - Happy path: `switch 2 { case 1 => 'a', case 2 => 'b' }` returns `b`.
  - Happy path: `for int i = 0, i < 3, i++` prints `0`, `1`, `2`.
  - Happy path: `for x of [1, 2]` prints `1`, then `2`.
  - Edge case: `do { ... } while` runs its body once even when the condition is false.
  - Edge case: `break` exits a `while` loop, and `continue` skips to the next iteration.
  - Edge case: `return` inside a loop exits the function early.
- **Verification:** `npm test` passes all `tests/control` fixtures.

### U8. Exceptions

- **Goal:** `throw`, `try`, `catch`, and `finally` behave as AE2 describes.
- **Requirements:** R9.
- **Dependencies:** U7.
- **Files:** `src/Compiler.js` (the `try` family), `etc/lib.c` (the jump buffer use), `tests/exceptions/*.ally` with `.out` files (create).
- **Approach:** Verify the existing `setjmp`/`longjmp` path and fix what fails. AE2 is the acceptance check.
- **Test scenarios:**
  - Happy path (AE2): `try { throw 'boom' } catch e { console.print(e) }` prints `boom`.
  - Happy path: `finally` runs after a normal `try` with no error.
  - Happy path: `finally` runs after a thrown error that was caught.
  - Edge case: a `throw` inside a function called from `try` is caught by the caller's `catch`.
  - Error path: a `throw` with no enclosing `try` ends the program with a nonzero exit and a message on stderr.
- **Verification:** `npm test` passes all `tests/exceptions` fixtures.

### U9. Runtime type annotations

- **Goal:** Annotated bindings check their values at runtime, not at compile time (R10, AE3).
- **Requirements:** R10.
- **Dependencies:** U8 (AE3 is checked with `try`/`catch`).
- **Files:** `src/Compiler.js`, `etc/lib.c`, `tests/types/*.ally` with `.out` files (create).
- **Approach:** Add a runtime check at annotated declarations. A mismatch raises the error that U8 can catch. The mismatch behavior is listed in Dependencies / Assumptions.
- **Test scenarios:**
  - Happy path: `int n = 4` runs and prints `4`.
  - Error path (AE3): `try { int n = 'x' } catch e { console.print('caught') }` prints `caught`.
  - Edge case: `flt f = 1` does not raise (a whole number is a valid float under dec64).
  - Edge case: an unannotated `var x = 'x'` never raises.
- **Verification:** `npm test` passes all `tests/types` fixtures.

### U10. Local imports and exports

- **Goal:** Programs import named values from local files (AE4, F3).
- **Requirements:** R12, R13.
- **Dependencies:** U4 (the import path), U6 (functions to export).
- **Files:** `src/Parser.js` (`parse_import` local branch, `parse_export`), `src/Compiler.js` (`compile_export`, `compile_exports`), `ally.mjs` (the loader), `tests/modules/*.ally` and `.out` files (create).
- **Approach:**
  - Fix the `compile_exports` call so it names the existing `compile_export` function.
  - Fix the undefined `entry` in `parse_export` and `parse_import`.
  - Add the synchronous local loader, passed from `ally.mjs` to the parser (KTD5, KTD6).
- **Test scenarios:**
  - Happy path (AE4): `util.ally` exports `add`, and `main.ally` imports it and prints `add(1, 2)`, which prints `3`.
  - Edge case: importing the same file twice compiles it once.
  - Error path: `import './missing' as {x}` reports the missing file and exits nonzero.
  - Error path: `import 'https://example.com' as {x}` reports that URL imports are unsupported and exits nonzero.
  - Error path: `export` inside a function reports an invalid export (the existing top-level rule).
- **Verification:** `npm test` passes all `tests/modules` fixtures.

### U11. Classes

- **Goal:** `def` classes with `extends`, `super`, and exact `instanceof` work (R14 to R16, AE1).
- **Requirements:** R14, R15, R16.
- **Dependencies:** U6.
- **Files:** `src/Parser.js`, `src/Compiler.js`, `etc/lib.c`, `tests/classes/*.ally` and `.out` files (create).
- **Approach:** Build on the existing class-to-function conversion in `parse_verify`. Add `extends` and `super` resolution and make `instanceof` compare exact class identity.
- **Test scenarios:**
  - Happy path: `def Person (var name) { fun greet => console.print('hi ' + name) }` and `Person('Sultan').greet()` prints `hi Sultan`.
  - Happy path: a method on a subclass that calls `super.greet()` runs the parent's method.
  - Happy path (AE1): `Student() instanceof Person` prints `false`, and `Student() instanceof Student` prints `true`.
  - Edge case: a class with no constructor parameters can be instantiated with `Person()`.
  - Error path: `def Student extends Missing {}` reports the unknown superclass and exits nonzero.
- **Verification:** `npm test` passes all `tests/classes` fixtures.

---

## Verification Contract

| Command | Proves | Units |
|---|---|---|
| `cc -Ietc -c etc/lib.c -o build/lib.o` | The runtime builds with stock clang and no GCC flags | U1 |
| `node ally.mjs tests/smoke/add.ally && ./build/add` | The driver produces a runnable executable | U2 |
| `npm test` | Every fixture under `tests/` compiles, runs, and matches its expected output | U3 through U11 |
| `grep -nE "'-w'\|-fpermissive" ally.mjs` (expects no output) | The driver passes no warning-suppression or GCC-only flags | U2 |
| `rm -rf build && npm test` | The suite passes from a clean build directory | all |

Each unit's gate is its own `tests/<area>` fixtures passing under `npm test`. A unit is not complete while any earlier unit's fixtures fail.

---

## Definition of Done

**Global:**

- Every R-ID in Requirements is covered by at least one passing fixture, and every Acceptance Example (AE1 to AE4) passes as written.
- `npm test` exits 0 from a clean `build/` directory.
- The build uses stock clang with default flags. `-w`, `-fpermissive`, and GCC are absent.
- Experimental code from abandoned attempts is removed from the diff.

**Per unit:**

- U1: the runtime builds with no errors under `cc -Ietc -c etc/lib.c`.
- U2: `ally <file>` writes `build/<name>` and exits nonzero on missing files and syntax errors.
- U3: the runner reports PASS, FAIL, and missing-`.out` cases correctly.
- U4 to U11: every fixture in the unit's `tests/<area>` directory passes, and the unit's named bugs are fixed (U5: compound shifts; U10: `compile_exports` and `entry`).

---

## Product Contract preservation

Changed: Scope Boundaries gained the memory and code-style deferrals. KTD2 records the Node-based driver as a how-level choice. The memory and driver decisions and the bug fixes were confirmed in the plan-level synthesis. R-IDs and Acceptance Examples are unchanged.
