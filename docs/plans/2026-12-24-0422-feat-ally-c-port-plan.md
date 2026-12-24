---
title: Ally Compiler in C - Plan
type: feat
date: 2026-12-24
topic: ally-c-port
execution: code
artifact_contract: ce-unified-plan/v1
product_contract_source: ce-plan-bootstrap
---

# Ally Compiler in C - Plan

## Goal Capsule

- **Objective:** `build/allyc` compiles Ally programs with no JavaScript in the compile path, and produces the same output as the current JavaScript compiler.
- **Means:** Port `src/Lexer.js`, `src/Parser.js`, and `src/Compiler.js` to C one file at a time, with each stage checked against the JavaScript output before the next stage starts (KTD1, KTD2).
- **Authority:** Parity with the JavaScript compiler is the reference. Where the README and the JavaScript disagree, the JavaScript wins, as in the core-language plan. A known JavaScript defect is ported as-is and fixed after parity (KTD6).
- **Stop conditions:** Stop and ask if a port requires changing the generated C format, the runtime in `etc/lib.c`, or the language. Stop if parity cannot be reached without a behavior change.
- **Execution profile:** One unit at a time, in dependency order. Each unit's parity gate must pass before the next unit starts.
- **Who finishes and ships:** The implementer finishes all units. The user decides when to open a pull request.

---

## Product Contract

### Summary

Rewrite the lexer, parser, and code generator in C. The C program reads an `.ally` file and writes the same C that `src/Compiler.js` writes today. The runtime in `etc/lib.c` and the generated-program format are unchanged. The JavaScript sources stay in the tree as the frozen reference and the browser harness.

### Problem Frame

The compiler runs on Node, so a compile needs Node installed and takes the JavaScript path. Ally is meant to compile itself later, and a C compiler is the natural base for that. Porting in small verified steps keeps the working compiler usable while the port is in progress.

### Requirements

**Output parity**

- R1. For every program under `tests/` (excluding the parity fixtures), the C compiler's generated C is byte-identical to the JavaScript compiler's output. For every error fixture, the error message and exit code match. The reference is generated once, before porting starts, and committed (U1).
- R2. The C lexer emits the same token stream as the JavaScript lexer for every fixture (U3). **Amended 2026-12-24:** no separate token or tree gate. The final golden output (R1) is the only check for the lexer and parser.
- R3. The C parser produces the same tree as the JavaScript parser, checked by a dump of each tree (U4). **Amended 2026-12-24:** no tree dump gate. The final golden output (R1) is the only check.

**Build and runtime**

- R4. `build/allyc <file.ally>` compiles the program and builds the executable with `cc`, with no Node process in that path (U6).
- R5. The C code builds with the stock Apple toolchain and default flags. It uses no `-w`, `-fpermissive`, or GCC-only flags.
- R6. Compiled programs behave as they do now, including dec64 numbers and the fixed 64 MB heap. The runtime `etc/lib.c` is not changed by this port.

**Compatibility**

- R7. `npm test` continues to run every `tests/**/*.ally` program outside `tests/parity/`, and it runs them through the C compiler.
- R8. `src/*.js` and `index.js` are not deleted or changed. The browser harness keeps working.
- R9. Compile errors print the same message as the JavaScript compiler and exit nonzero (U6).

**Scope limits**

- R10. Self-hosting, language changes, and the deferred items below are not part of this port.

### Key Decisions

- **Translate, don't redesign.** Each JavaScript function maps to a C function with the same name and the same logic. Bugs can then be traced back to their JavaScript source. Governs R1, R2, R3. (session-settled: user-approved — proposed with the tradeoff shown; chosen over redesigning the compiler while porting, which would make parity impossible to verify step by step.)
- **Output parity is the acceptance test, not passing tests.** Governs R1, R7. (session-settled: user-approved — proposed with the tradeoff shown; chosen over a passing test suite alone, which would let subtle output differences through.)
- **The JavaScript stays as a frozen reference and for the browser harness.** Governs R8. (session-settled: user-approved — proposed with the tradeoff shown; chosen over deleting `src/*.js` at cutover, since `index.js` imports them.)
- **Node stays for the test runner only.** Governs R4, R7. (session-settled: user-approved — proposed with the tradeoff shown; chosen over rewriting the test runner in C, which is not needed for the compiler to run without Node.)
- **Memory is one allocation, never freed.** Governs R6. (session-settled: user-approved — proposed with the tradeoff shown; chosen over a freeing allocator, since each compile is one short run.)
- **Deferred:** the self-hosting gaps, console.yield, static types, await and yield, URL imports, and README rewrite. Listed in Scope Boundaries.

### Scope Boundaries

- Self-hosting: writing the lexer and parser in Ally. The gap list is in the Deferred section below.
- Changes to the Ally language, `etc/lib.c`, or the generated-program format.
- Deleting or rewriting `src/*.js`, `index.js`, or the README.
- Freeing memory, and static type checks.

#### Deferred to Follow-Up Work

These were identified while planning self-hosting. They are not part of this port. Each needs its own plan.

- **Calls to inherited methods by bare name.** A subclass method calling an inherited method as `twice()` fails at compile time with `undefined variable`. `super.next()` works. Parser-to-lexer style code needs this.
- **Input from the outside.** The language has no way to read a source file or command-line arguments. `sys` exposes only `console`.
- **Dynamic node fields.** Objects are fixed size: writing to a missing key is silently ignored. The parser adds fields such as `superclass`, `declared`, `target`, `global`, `self`, and `after` to nodes. Either predeclare them, or make writes to unknown keys an error.
- **32-bit integer arithmetic.** Ally's `<<` does not wrap to 32 bits. Hash code written in Ally would need either a wrap or a different hash.
- **Error locations.** Compile errors show no line or column, and an unclosed `{` compiles without any error.
- **String and array helpers.** `substring`, `join`, `push`, `indexOf`, `includes`, `map`, `filter`, and `reduce` are missing and need to be written or added as builtins.
- **Deferred language items from the core plan:** `console.yield` with concurrency, static type checking, `await` and `yield`, URL imports.
- **Known JavaScript defects found during parity work** are fixed after parity, in a separate step. None are fixed during the port.

### Dependencies / Assumptions

- The Apple command-line tools provide `cc` (clang 21 is installed).
- The Lexer's hash function uses JavaScript's 32-bit shift semantics. The C port must match that exactly (KTD3).
- The JavaScript lexer reads strings as UTF-16 code units. The C port must do the same to match byte for byte (KTD4).
- The fixture count is 74 programs under `tests/`, plus error fixtures added in U1.
- Source file extension: Ally source files are named `file.ly`, not `file.ally`. The extension is a naming note for this plan; the code and fixtures still use `.ally` until the change is made.

---

## Planning Contract

### Key Technical Decisions

- **KTD1. Port one file at a time, in pipeline order.** Lexer first, then parser, then compiler. Each stage gets its own parity gate before the next starts, because a mismatch in an earlier stage would otherwise look like a bug in a later one.
- **KTD2. Golden output comes from the JavaScript compiler, generated once and committed.** The golden files are produced with the same settings `ally.mjs` uses (`state_count = 1024`, `state_path`, and the loader). They are not regenerated during the port, so the reference cannot drift. Governs R1.
- **KTD3. The hash matches JavaScript's 32-bit semantics.** In `lexer_hash` and `token_hash`, `<<` converts its operand to a signed 32-bit integer, but `+` and `-` use exact arithmetic. The C version keeps the running value in 64 bits, and at each shift truncates to 32 bits with wraparound. The gate is the 114 token constants from the JavaScript table, which must match exactly. Governs R2.
- **KTD4. Source text is handled as UTF-16 code units.** The JavaScript reads source through `charCodeAt`, so `lexer_word` treats any unit above 127 as a word character, and `substring` counts code units. The C driver decodes UTF-8 to a `uint16_t` array, and the generated output is encoded back to UTF-8. Lone surrogates are not tested. An emoji fixture checks the round trip. Governs R1, R2.
- **KTD5. A tagged value type replaces JavaScript's dynamic fields.** The JavaScript stores a number, a string, an array, a node, or null in the same field (for example `props`, `value`, and `child`). The C version uses one tagged `Value` type for these fields, and a fixed `Node` struct that lists every field the JavaScript sets. The field list comes from the parser's code; the parity dump will show any missing field. Governs R3.
- **KTD6. Known JavaScript defects are ported unchanged.** A parity gate can only pass if the C version does the same thing as the JavaScript, including its bugs. The fix comes after cutover in its own change, with its own fixture. Any defect found during U4 or U5 is recorded in the unit's notes before porting it unchanged. Governs R1.
- **KTD7. Memory is one arena.** A single allocation of a few hundred MB holds all nodes, strings, and arrays. Nothing is freed. The generated program has its own fixed 64 MB heap, which stays as it is. Governs R6.
- **KTD8. Number output matches JavaScript's `String(number)`.** Wherever the compiler turns a number into text (`lexer_number`, literal emission, and any `String()` or `+` on a number), the C version must print the same digits. The gate includes fixtures with fractions, large values, and exponents. Governs R1.
- **KTD9. `build/allyc` does the whole build.** `allyc` compiles and then calls `cc`, so it needs no Node process. `ally.mjs` stays as a Node convenience wrapper that calls `allyc`, and `tests/run.mjs` still imports `build` from it. Governs R4, R7.
- **KTD10. The C source lives in `c/`.** The layout is `c/Makefile`, `c/ally.h` for shared types and the tagged value, `c/lexer.c`, `c/parser.c`, `c/compiler.c`, and `c/main.c`. Governs R5.
- **KTD11. Errors exit through one handler.** The JavaScript reports errors by throwing: `parse_report` throws a `SyntaxError`, and malformed input can also raise a JavaScript `TypeError` (for example `var x =`), which `build()` reports as `ally: syntax error in <file>`. The C port uses `setjmp`/`longjmp` to a single handler in `main.c`. That handler prints `ally: <message>` for parser errors and `ally: syntax error in <file>` for any other failure, then exits 1. Field reads on nodes that may be null go through a checked accessor that takes the same path, so no input segfaults. Governs R9.

---

## Implementation Units

### Unit Index

| U-ID | Title | Files touched | Depends on |
|---|---|---|---|
| U1 | Golden corpus and parity tools | `tests/parity/`, `tests/run.mjs` | none |
| U2 | C skeleton, build, and arena | `c/Makefile`, `c/ally.h`, `c/main.c` | U1 |
| U3 | Lexer in C | `c/lexer.c`, `c/ally.h` | U2 |
| U4 | Parser in C | `c/parser.c`, `c/ally.h` | U3 |
| U5 | Compiler in C | `c/compiler.c` | U4 |
| U6 | Driver and error parity | `c/main.c`, `ally.mjs` | U5 |
| U7 | Cutover and clean build | `package.json`, `ally.mjs`, `README.md` (not edited) | U6 |

### U1. Golden corpus and parity tools

- **Goal:** Commit the JavaScript output that the C port must reproduce, plus the scripts that compare against it.
- **Requirements:** R1, R2, R3.
- **Dependencies:** none.
- **Files:** `tests/parity/` (create): `golden/<area>/<name>.c` for every program, `tokens/<name>.txt` and `ast/<name>.txt` from the JavaScript lexer and parser, `dump-tokens.mjs`, `dump-ast.mjs`, `check.mjs`, and `errors/` for error fixtures. `tests/run.mjs` (modify): its `find()` skips the `tests/parity/` directory, so parity fixtures are not run as test programs.
- **Approach:** Generate the successful golden files with the settings in KTD2. Generate error goldens by running `node ally.mjs <repo-relative path>` and recording stderr and the exit code, so the golden matches what a user sees (`ally: ...` message and exit 1). Add error fixtures for each parse-time error the JavaScript reports, including a `var x =` program that triggers the `TypeError` path (KTD11 in the Planning Contract). An unclosed `{` is not an error fixture, since the JavaScript compiles it without error. It goes in the regular golden corpus, and records the known defect (KTD6). Add fixtures for literals (hex, octal, binary, decimals, large values, emoji in strings) to cover KTD4 and KTD8. The dump scripts use the JavaScript classes directly and do not change `src/`.
- **Patterns to follow:** `ally.mjs` `compile()` for the settings. `tests/run.mjs` for the script shape.
- **Test scenarios:**
  - Happy path: `check.mjs` run against the JavaScript output reports every file as matching.
  - Error path: an error fixture whose golden output is the error message and exit code.
  - Edge case: an emoji in a string literal round-trips into the golden C unchanged.
  - Edge case: `0.4`, `0x1F`, `0o17`, `0b101`, and a value above 2^53 all have stable golden output.
- **Verification:** `node tests/parity/check.mjs` reports all golden files as matching the JavaScript output, run twice in a row with the same result.

### U2. C skeleton, build, and arena

- **Goal:** A C project that builds with stock `cc` and reads a file into a UTF-16 buffer.
- **Requirements:** R5, R6.
- **Dependencies:** U1.
- **Files:** `c/Makefile`, `c/ally.h`, `c/main.c` (create).
- **Approach:** The Makefile builds `build/allyc` with `cc -std=c11 -Wall` and no warning suppression. `ally.h` defines the arena (one allocation, bump pointer, no free), the growable string buffer, and the growable array. `main.c` reads the file, decodes UTF-8 to UTF-16 (KTD4), and prints the source length.
- **Patterns to follow:** the arena and buffer patterns are new. Follow the naming style of `etc/lib.c` (`snake_case`, `any_to_*`-style prefixes).
- **Test scenarios:**
  - Happy path: `make -C c` exits 0 with no warnings.
  - Edge case: a file with an emoji reports the UTF-16 length (two units for one emoji).
  - Error path: a missing file exits nonzero with the message the JavaScript driver prints.
- **Verification:** `make -C c` exits 0 with no warnings under `-Wall`.

### U3. Lexer in C

- **Goal:** The C lexer emits the same tokens and the same token constants as the JavaScript lexer.
- **Requirements:** R2.
- **Dependencies:** U2.
- **Files:** `c/lexer.c`, `c/ally.h` (create and modify).
- **Approach:** Port `Lexer.js` function by function (KTD1). Port `token_hash` and `lexer_hash` with the 32-bit semantics in KTD3. Keep the token constants as named values computed from their strings. The check reads the JavaScript token table and compares it with the C table.
- **Patterns to follow:** the function names in `src/Lexer.js` (`lexer_*`, `token_*`).
- **Test scenarios:**
  - Happy path: all 114 token constants match the JavaScript values.
  - Happy path: the token stream for every fixture matches `tests/parity/tokens/`.
  - Edge case: `0x`, `0o`, and `0b` prefixes, and `0.4` (a decimal, not octal).
  - Edge case: a comment containing `*/` inside a `//` comment.
  - Error path: an unterminated string produces the same token output as the JavaScript lexer.
- **Verification:** `node tests/parity/check.mjs --tokens` passes with the C lexer.

### U4. Parser in C

- **Goal:** The C parser builds the same tree as the JavaScript parser.
- **Requirements:** R3.
- **Dependencies:** U3.
- **Files:** `c/parser.c`, `c/ally.h` (create and modify).
- **Approach:** Port `Parser.js`. Define the `Node` struct and `Value` type to cover every field the parser sets (KTD5). The field list starts from the JavaScript and is checked by the dump. Port `parse_verify` and `parse_lookup` with their queued-function behavior. Use the same field names so the dump lines up.
- **Patterns to follow:** the JavaScript parser's method names, with `parse_*` as C functions.
- **Test scenarios:**
  - Happy path: the tree dump for every fixture matches `tests/parity/ast/`.
  - Edge case: a class with `extends` and `super`, which sets `superclass`, `self`, and `target`.
  - Edge case: destructured parameters and rest parameters.
  - Error path: each error fixture reports the same error message and stops at the same token.
- **Verification:** `node tests/parity/check.mjs --ast` passes with the C parser.

### U5. Compiler in C

- **Goal:** The C compiler writes byte-identical C output for every golden fixture.
- **Requirements:** R1, R6.
- **Dependencies:** U4.
- **Files:** `c/compiler.c` (create).
- **Approach:** Port `Compiler.js`. Output is built with the growable string buffer. Number-to-text follows KTD8. The `compile_*` functions keep their JavaScript names and their order of output, since the golden file records that order. Known defects are ported unchanged (KTD6).
- **Patterns to follow:** the emitted-string shape of `src/Compiler.js`, including the `i64` register and `sizeof` patterns.
- **Test scenarios:**
  - Happy path: every golden file in `tests/parity/golden/` matches byte for byte.
  - Edge case: literal output for `1e21`, `0.1 + 0.2` as a constant, and `-0`.
  - Edge case: a fixture that imports a second file (the `state_count = 1024` path).
  - Edge case: one module imported through two spellings (`./a/../a.ally` and `./a.ally`) gets one file index, matching `path.resolve` in the JavaScript loader. Module source is trimmed the same way (JavaScript `trim()`, including its Unicode whitespace).
  - Error path: an error fixture reports the same message as the JavaScript compiler.
- **Verification:** `node tests/parity/check.mjs --golden` reports zero differing bytes.

### U6. Driver and error parity

- **Goal:** `build/allyc <file.ally>` produces the executable, and its failures match the JavaScript driver.
- **Requirements:** R4, R9.
- **Dependencies:** U5.
- **Files:** `c/main.c`, `ally.mjs` (modify).
- **Approach:** `main.c` runs the lexer, parser, and compiler, writes `<root>/build/<stem>.c`, and calls `cc -I<root>/etc -O2 <root>/build/<stem>.c -lm -o <root>/build/<stem>`. `<root>` is the parent of the directory containing the `allyc` executable, so the command works from any directory. The naming rule for the stem is the one in `ally.mjs`. `ally.mjs`'s `build()` calls `allyc` and keeps its current return value. Error messages and exit codes match `ally.mjs`.
- **Patterns to follow:** `ally.mjs` `build()` for names, messages, and the cc arguments.
- **Test scenarios:**
  - Happy path: `build/allyc tests/smoke/add.ally && ./build/add` exits 0.
  - Edge case: running `allyc` from a directory other than the repository root produces the same executable.
  - Error path: a missing file prints `ally: no such file: <path>` and exits 1.
  - Error path: a syntax error prints the same message as `ally.mjs` and writes no executable.
  - Edge case: a file name with spaces produces a valid executable name.
- **Verification:** `npm test` passes with `build()` calling `allyc`.

### U7. Cutover and clean build

- **Goal:** The C compiler is the default, and the full suite passes from a clean build directory.
- **Requirements:** R7, R8.
- **Dependencies:** U6.
- **Files:** `package.json` (add a `build:native` step to `test`), `ally.mjs` (already changed in U6). `README.md` is not edited (the README rewrite is deferred).
- **Approach:** Build `allyc` before `npm test` runs. Confirm that `src/*.js` and `index.js` have no changes in the diff. Remove any temporary debugging code from the C sources.
- **Test scenarios:**
  - Happy path: `rm -rf build && npm test` passes all 74 programs.
  - Happy path: `git diff --stat -- src index.js` shows no changes.
  - Error path: deleting `build/allyc` makes `npm test` build it again, not fail.
- **Verification:** the gate commands in the Verification Contract all pass in order.

---

## Verification Contract

| Command | Proves | Units |
|---|---|---|
| `node tests/parity/check.mjs --golden` | The C compiler's output is byte-identical to the golden C for every fixture | U5 |
| `make -C c` | The C sources build with stock `cc` under `-Wall`, with no warning suppression | U2 through U6 |
| `grep -nE -e '-w\b' -e '-fpermissive' c/Makefile ally.mjs` (expects no output) | The build passes no warning-suppression or GCC-only flags | U2, U6 |
| `node tests/parity/check.mjs --errors` | Each error fixture gives the same message and exit code through `build/allyc` as the golden | U6 |
| `rm -rf build && npm test` | The suite passes from a clean build directory, through the C compiler | U7 |
| `git diff --stat -- src index.js etc/lib.c` (expects no output) | The JavaScript reference, browser harness, and runtime are unchanged | U7 |

---

## Definition of Done

**Global:**

- Every R-ID is covered by a gate in the Verification Contract, and the parity checks (`--golden`, `--errors`) report zero differences. (Amended 2026-12-24: `--tokens` and `--ast` are no longer gates.)
- `npm test` passes all 74 programs through the C compiler, from a clean `build/`.
- `src/*.js` and `index.js` have no changes in the diff.
- The build uses stock clang with default flags. `-w`, `-fpermissive`, and GCC are absent.
- Experimental code from abandoned attempts is removed from the diff.

**Per unit:**

- U1: the golden files and error fixtures are committed, `check.mjs` passes against the JavaScript output, and `tests/run.mjs` skips `tests/parity/`.
- U2: `make -C c` builds with no warnings.
- U3 and U4 (merged 2026-12-24, see amendment): the lexer and parser are checked only by the U5 golden output.
- U5: zero differing bytes against the golden output.
- U6: the driver's messages and exit codes match `ally.mjs`.
- U7: the clean-build suite passes, and the unchanged-files check is clean.
