---
title: JSON Parse and URL Imports - Plan
type: feat
date: 2026-12-25
topic: json-parse-url-imports
artifact_contract: ce-unified-plan/v1
product_contract_source: ce-brainstorm
execution: code
deepened: 2026-12-26
---

# JSON Parse and URL Imports - Plan

## Goal Capsule

- **Objective:** An Ally program can turn JSON text into Ally values, and the compiler can load Ally source from `http` and `https` URLs with the same import forms local files already use.
- **Means:** Add `net.parse`, then compile-time URL loading through the existing import loader (KTD1–KTD11).
- **Product authority:** The Product Contract below. Surrounding stdlib and language candidates from the opening request are not active scope.
- **Open blockers:** None.
- **Stop:** Do not start URL-import work until `net.parse` is available. Do not put fetch in generated programs. Do not change `stringify`.
- **Execution profile:** Parse first (R1), then the compiler fetch helper, then URL specifier handling, then fixtures and README. Verification includes `npm test` and `node tests/parity/check.mjs`.
- **Finish:** The implementing agent lands the units, regenerates goldens only after intended diffs, and leaves abandoned fetch experiments out of the tree.

---

## Product Contract

### Summary

Ally programs parse JSON through `net`, then the compiler loads Ally modules from `http` and `https` URLs. A built program does not need the network. Invalid JSON raises a catchable error. A remote module may import other URLs and builtins, not local files.

### Problem Frame

`net.stringify` already writes JSON, and `sys.read` already returns file text, but nothing turns that text back into values. `import 'https://...'` is rejected at compile time with `URL imports are not supported`. Local file imports and host I/O already work, so the remaining gap for bringing structured data and remote source in is parse, then URL modules.

### Key Decisions

- **JSON parse first, then URL imports.** Governs R1, R9. (session-settled: user-directed — chosen over shipping URL imports first, or treating both as one unordered slice: parse is the smaller missing ingest piece, and URL imports follow immediately after.)
- **Parse lives on `net` as `parse`, next to `stringify`.** Governs R2. (session-settled: user-approved — chosen over a global `JSON.parse`: `net` is already the JSON API.)
- **Invalid JSON throws a catchable error.** Governs R8. (session-settled: user-approved — chosen over returning `null`: `sys.read` already uses `null` for a missing file, so bad text must stay distinct.)
- **URL imports fetch Ally source at compile time.** Governs R9, R16. (session-settled: user-approved — chosen over runtime fetch or download-then-import-as-file: local imports already resolve at compile time, and a built program should stay offline.)
- **Remote modules stay on the URL graph.** Governs R13, R14. (session-settled: user-approved — chosen over letting a URL module import a local filesystem path.)

### Actors

- A1. Ally programmer writing a `.ally` program.
- A2. The `ally` compiler, which resolves imports while compiling.
- A3. The compiled program, which runs after a successful build.

### Requirements

**JSON parse**

- R1. JSON parse is available before URL imports are treated as supported.
- R2. Named and namespace imports of `net` expose `parse` beside `stringify`.
- R3. `parse` takes one string and returns the Ally value that JSON text describes.
- R4. JSON objects become plain objects with string keys, arrays become arrays, and JSON strings, numbers, `true`, `false`, and `null` become the matching Ally values, with numbers as `dec`. A JSON number that DEC64 cannot represent becomes `null`.
- R5. `parse` accepts one RFC 8259 JSON value with surrounding JSON whitespace and treats any other leftover text as invalid. Comments, trailing commas, single quotes, `NaN`, and `Infinity` are invalid.
- R6. A non-string argument to `parse` is invalid, including a missing argument and `null` from a failed `sys.read`.
- R7. `parse(stringify(value))` recovers values that `stringify` writes without dropping functions or rewriting dictionary keys.
- R8. Invalid JSON, leftover text, or a non-string argument throws a value that `try`/`catch` can catch, with no partial result.

**URL imports**

- R9. A quoted import specifier that starts with `http://` or `https://` loads Ally source from that URL at compile time. Prefix matching stays case-sensitive, matching today's `starts_with` check.
- R10. URL imports use the same named and namespace forms as local file imports.
- R11. A local file may import a URL.
- R12. A URL module may import a builtin module.
- R13. A URL module may import another `http` or `https` URL, including a relative URL resolved against the importing module's URL. Relative resolution follows RFC 3986. A specifier that does not end in `.ally` is fetched as written, then retried with `.ally` if that fetch fails.
- R14. A URL module that imports a local filesystem path fails to compile. From a URL importer, `./`, `../`, a bare name, and a leading `/` stay on the URL graph. Specifiers that resolve to a non-`http`/`https` scheme, including `file:`, fail.
- R15. The same URL is compiled once per program, matching local files. Identity is the final URL after redirects, with fragment stripped, scheme and host lowercased, and default ports removed.
- R16. After a successful build, running the program does not fetch those URL modules again.
- R17. A failed fetch, a non-success HTTP response, or URL source that does not compile is a compile error, like a missing local module.
- R18. `import` and `export` remain invalid inside a nested frame, including for URL specifiers.

**Docs and tests**

- R19. The README documents `parse` beside `stringify` and documents URL import specifiers, including relative URL resolution, the `.ally` retry, the local-path ban, compile-time fetch with `/usr/bin/curl`, refetch on a later `ally` or `--emit`, and offline run of the built program. Compiling a URL import trusts that origin as native code with host I/O.
- R20. The existing test suite gains fixtures for R3 through R8 and R9 through R18.

### Key Flows

- F1. Parse JSON text
  - **Trigger:** A1 calls `parse` with a string.
  - **Actors:** A1, A3
  - **Steps:** The program obtains JSON text, often from `sys.read` or a literal. `parse` returns the Ally value, or throws if the text is invalid. A missing file makes `sys.read` return `null`, and `parse(null)` throws.
  - **Outcome:** The program uses objects, arrays, and scalars from that text.
  - **Covered by:** R2, R3, R4, R5, R6, R8

- F2. Compile a program that imports a URL
  - **Trigger:** A1 compiles a file whose import specifier is an `http` or `https` URL.
  - **Actors:** A1, A2
  - **Steps:** A2 fetches the URL, compiles the Ally source into the same program, and follows nested imports under R12 and R13. A2 rejects a local-path import from a URL module per R14.
  - **Outcome:** Compile succeeds and A3 can run without the network, or compile fails per R14 or R17.
  - **Covered by:** R9, R10, R11, R12, R13, R14, R15, R16, R17, R18

```mermaid
flowchart TB
  src[Local Ally file] --> compile[Compile]
  compile --> fetch{Import specifier}
  fetch -->|local path| disk[Read local Ally source]
  fetch -->|http or https| net[Fetch Ally source]
  fetch -->|builtin| builtin[Bind builtin module]
  net --> nested{Nested import in URL module}
  nested -->|relative URL, absolute URL, or builtin| compile
  nested -->|file or other non-http scheme| fail[Compile error]
  disk --> bin[Native program]
  builtin --> bin
  compile --> bin
  bin --> run[Run offline]
```

### Acceptance Examples

- AE1. **Covers R3, R4.** Given `parse('{"a":[1,true,null]}')`, the result is a plain object whose `a` is the array `[1, true, null]`.
- AE2. **Covers R5, R8.** Given `parse('{"a":1} trailing')`, the call throws and `catch` receives the thrown value.
- AE3. **Covers R6, R8.** Given `parse(1)`, the call throws.
- AE4. **Covers R7.** Given a value with no functions, `parse(stringify(value))` is deep-equal to that value for objects with string keys, arrays, strings, numbers, booleans, and `null`.
- AE5. **Covers R9, R10, R11, R16.** Given a local file that imports a reachable `https` URL exporting `add`, compile succeeds, the program prints the imported result, and a later run of the binary does not need that URL to be reachable.
- AE6. **Covers R13.** Given a URL module that imports `./util` relative to its own URL, and that relative URL exports `add` at `./util.ally`, the importer can call `add`.
- AE7. **Covers R14.** Given a URL module that imports `file:///tmp/local.ally`, compile fails.
- AE8. **Covers R17.** Given a local file that imports a loopback `https` URL the test server answers with 404, compile fails.
- AE9. **Covers R18.** Given `import 'https://127.0.0.1:18781/mod.ally' as {x}` inside a function, compile fails as an invalid import.

AE7 originally used `./local.ally`. That specifier is a relative URL under R13 and AE6, so the acceptance example now uses `file:`. AE8 originally used `https://example.invalid/missing.ally`. Automated tests stay on the loopback server.

### Scope Boundaries

- Runtime `fetch`, dynamic import, package registries, and `net.get` / `net.set`.
- Array methods, `await` / `yield`, `console.yield`, and static type checking.
- Changing `stringify` behavior, including how it treats functions and dictionary keys.
- A full README rewrite beyond documenting `parse` and URL imports.
- Compiling a URL as the program entry. The CLI still takes a local file.
- Linking libcurl, calling SecureTransport, or disabling TLS verification.
- Public-internet URLs in automated tests and goldens.

<!-- ce-section: work-relationships -->
### How This Work Fits Together

This plan covers JSON parse on `net`, then compile-time URL imports. The broader breakdown below is the current understanding, not a committed roadmap.

- Array and collection methods
  - Can proceed independently of this plan
  - Still to decide: which methods ship first
- `await` / `yield` and `console.yield`
  - Can proceed independently of this plan
- `net.get` / `net.set` and other Network APIs beyond JSON
  - Still to decide: whether those APIs wait until URL imports exist
- Host I/O on `sys`
  - Already present: `args`, `read`, `write`, `exit`, `exists`, `mkdir`, `run`
  - Enables R3 by supplying JSON text from files, but is not work in this plan

### Dependencies / Assumptions

- The compile machine can reach the imported URLs. The machine that runs a successfully built program does not need that network.
- JSON text is Unicode text in an Ally string. Byte-oriented encodings other than that string are out of scope.
- Existing tests still treat a missing local module as a compile error. URL fetch failure follows that same class of failure.
- Compile still parses before the rebuild-key check, so a later `ally program.ally` or `--emit` fetches URL modules again.

### Outstanding Questions

#### Deferred to Planning

Resolved in the Planning Contract: HTTP client, timeouts, redirects, per-compile fetch memo, graph budget, `.ally` retry, specifier classifier, JSON dialect, DEC64 overflow, and `parse(null)`.

#### Deferred to Implementation

- The exact thrown string for invalid JSON, provided `catch` receives a value (AE2, AE3).
- The exact compile-error text for URL failures, provided compile exits non-zero (AE7, AE8).

### Sources / Research

- `README.md` Network section documents only `stringify`.
- `src/parser.c` currently rejects `http://` and `https://` specifiers and lists `net` members as `stringify` only.
- `etc/runtime.c` implements `net.stringify` and `sys` host I/O, including `sys.read` returning null when a file cannot be read.
- `tests/modules/stdlib_math_net.ally` covers `stringify`, including dictionary keys rewritten to strings.
- `docs/plans/2026-12-23-1848-feat-ally-compiler-core-plan.md` deferred URL imports and kept local imports as the compile-time loader path.
- `.archive/EXAMPLE` sketches `import 'https://example.com' as {print}`.

---

## Planning Contract

### Key Technical Decisions

- KTD1. **Parse is a runtime native on `mod_net`.** Add `parse` to `net_members` and `mod_net`. Compiler codegen already binds named members from the runtime module object. Do not change `src/compiler.c` for parse. Instantiates the session-settled Key Decision that parse lives on `net` (R2).
- KTD2. **JSON parse is RFC 8259 / `JSON.parse` strict.** One value, JSON whitespace only (`SP`, `HT`, `LF`, `CR`), leftover throws. Reject BOM, comments, trailing commas, leading zeros, leading `+`, `NaN`, and `Infinity`. Duplicate object keys keep the last value. Depth above 512 throws. JSON strings use the same UTF-16 units as `mkutf8` and Ally literals: each `\uXXXX` is one unit, a valid surrogate pair stays two units, and a lone surrogate stays one unit. Do not combine pairs into a single UTF-32 code point. Invalid JSON throws a string through `ally_throw`, matching `integer division by zero`.
- KTD3. **JSON numbers pack with existing DEC64.** Parse the JSON number grammar, then convert with the same packing `dec` already uses. Overflow becomes `null` because `dec_pack` returns `IS_NIL` when the exponent stays above 127. Extra precision rounds. Do not throw on overflow. R8 lists invalid JSON, leftover text, and non-string arguments.
- KTD4. **Fetch is `/usr/bin/curl` spawned from the compiler.** Use `posix_spawn` with an absolute path, not `posix_spawnp` and not `PATH`. First argv after the binary is `-q`. Pass `--globoff --silent --show-error --fail --location --proto =http,https --max-redirs 10 --connect-timeout 10 --max-time 30 --max-filesize 1048576 --disallow-username-in-url --tlsv1.2`. An `https` request uses `--proto-redir =https` and rejects a final URL whose scheme is not `https`. An `http` request uses `--proto-redir =http,https`. Write the body to a process-unique exclusive temp file. Pipe curl stdout and read exactly one `--write-out` record of `%{url_effective}` and `%{http_code}` from that pipe. Do not copy `run_cc`'s stdout-to-`/dev/null` redirect. Accept source only when curl exits 0, status is 2xx, the final scheme matches the request rule, and size is within the cap. Unlink the temp file on every path. TLS verification stays on. Never pass `-k`. Inherit proxy env and `CURL_CA_BUNDLE` / `SSL_CERT_FILE` on real compiles so corporate CAs keep working. Tests set loopback `NO_PROXY` and may set `CURL_CA_BUNDLE` to the test CA. Do not set `CURL_SSL_BACKEND`. Do not link libcurl, call SecureTransport, or use `system()`. Instantiates compile-time fetch (R9, R16) and keeps `src/Makefile` free of extra libraries.
- KTD5. **Module identity is the canonical final URL.** Strip fragments before fetch. After a successful fetch, `Loaded.path` is the canonical final URL, never the temp body path. Lowercase scheme and host and drop default ports. Keep query strings. Use that final URL as the RFC 3986 base for nested imports. Re-validate the final scheme in the compiler. Two specifiers that redirect to the same final URL compile once (R15).
- KTD6. **`load_module` classifies every quoted import.** `parse_import` still rejects nested frames first, binds builtin identifiers, then calls `state_loader`. Local `from` plus `http://` or `https://` fetches. Local `from` plus any other quoted specifier keeps today's filesystem rules. URL `from` resolves with RFC 3986 and never enters `dirname_of` / filesystem `resolve_path`. After resolution, only `http` and `https` load. Programmer-specified hosts, including loopback and private addresses, are allowed because that is the import feature. `file:` and any other scheme fail (R14). Nested `import` still fails first as `invalid import` (R18).
- KTD7. **URL modules reuse the local `.ally` suffix retry.** If the resolved specifier does not end in `.ally`, fetch it, and only when that GET fails fetch the same URL with `.ally` appended. A 200 body, including HTML or empty text, is module source and does not retry. AE6's `./util` matches `tests/modules/main.ally` importing `'./util'`. Absolute URLs that already end in `.ally` are fetched once. Intern the successful request's canonical final URL, including the `.ally` URL when the retry succeeded. This is chosen over exact URL paths, which would 404 AE6 unless the host served an extensionless resource.
- KTD8. **URL source uses the same decode and trim as local files.** After a successful fetch, run `text_from_utf8` and `text_trim`. Empty HTTP 200 compiles as an empty module. A 200 HTML body is Ally source and fails as a syntax error naming the entry file, matching local imports. Recompile and `--emit` fetch again. Compile-error text is Ally-owned and does not dump raw curl stderr into goldens.
- KTD9. **Automated URL tests use a loopback server on reserved ports.** Bind HTTP `127.0.0.1:18780` and HTTPS `127.0.0.1:18781` so committed fixtures and error goldens can name a stable URL. HTTPS uses an ephemeral test CA and `CURL_CA_BUNDLE` scoped to those compiles. Do not install the CA in the keychain. Do not use public URLs in fixtures or goldens. Loopback tests set `NO_PROXY` for `127.0.0.1` and `localhost`. Compile-fail entries live only in `tests/parity/errors/`. Served remote modules live outside the `.ally` scans. Runtime parse throws are caught in `tests/run.mjs` programs. If a reserved port is taken, the suite fails instead of rewriting fixtures.
- KTD10. **One compile memoizes successful fetches.** R15 compiles a URL once. Local `load_module` re-reads disk on every import site because that read is cheap. HTTP is not. Memoize a successful body under the canonical final URL after redirects. A second import of that identity does not GET again. There is no on-disk URL cache. A later `ally` or `--emit` still fetches.
- KTD11. **A compile has a URL-graph budget.** Cap unique URL modules at 32, nested URL depth at 16, total fetched bytes at 8 MiB, and total fetch wall time at 120 seconds. Unique-module identity is the canonical final URL. Nested URL depth counts import nesting, not redirect hops. `.ally` retries and redirect hops add fetched bytes and wall time only. Exceeding a cap is a compile error. Per-GET `--max-time` does not bound a chain of unique URLs. U3 enforces this budget in `load_module`. U2 enforces only per-GET bounds.

### High-Level Technical Design

Parse stays in the runtime. `parse_import` still only classifies nested frames and builtins, then calls `state_loader`. `load_module` in `src/main.c` owns fetch, next to `run_cc`. Generated C keeps embedding module bodies the way local imports already do. `src/compiler.c` stays unchanged for URL loading.

```mermaid
flowchart TB
  parseImport[parse_import] --> nested{nested frame?}
  nested -->|yes| invalid[invalid import]
  nested -->|no| kind{specifier}
  kind -->|builtin identifier| builtin[bind sys net date math]
  kind -->|quoted| loader[load_module]
  loader --> fromKind{importer}
  fromKind -->|local file, http or https| fetch[curl fetch]
  fromKind -->|local file, other quoted| disk[filesystem load]
  fromKind -->|URL module| resolve[RFC 3986 resolve]
  resolve --> scheme{http or https?}
  scheme -->|yes| fetch
  scheme -->|no| localFail[compile error]
  fetch --> intern[intern canonical final URL]
  disk --> internPath[intern absolute path]
  intern --> parseMod[parse Ally source once]
  internPath --> parseMod
  parseMod --> codegen[compile_imports inlines module AST]
```

Fetch argv is directional. Flag order keeps `-q` first so a user `.curlrc` cannot change compiler policy.

```text
/usr/bin/curl -q --globoff --silent --show-error --fail --location
  --proto =http,https --proto-redir =<https or http,https> --max-redirs 10
  --connect-timeout 10 --max-time 30 --max-filesize 1048576
  --disallow-username-in-url --tlsv1.2
  --output <unique-temp-body>
  --write-out %{url_effective} %{http_code}
  --url <canonical-http-or-https-url>
```

Any non-zero curl exit is a compile error. HTTP 4xx/5xx must not become module source. `--fail` is required because curl otherwise exits 0 on 404. A failed fetch returns no source. The temp path is never interned.

### Assumptions

These remaining bets were not confirmed in a scoping checkpoint. Product-backed rules already live on R4, R6, R9, R13, R15, AE7, and AE8.

- Duplicate JSON keys keep the last value.
- Circular URL imports follow local file modules, including current init-order quirks.
- Missing named exports from a URL module bind `null`, matching local files.
- Programmer-specified `http`/`https` hosts are fetched, including loopback. Host deny-lists are out of this slice.
- Production compiles inherit `CURL_CA_BUNDLE` and `SSL_CERT_FILE` so corporate CA bundles keep working.

### Sequencing

1. U1 ships `net.parse` and its runtime tests (R1).
2. U2 adds the compiler fetch helper with no language syntax yet.
3. U3 lifts the parser reject and loads URL modules through the helper.
4. U4 adds the loopback harness, compile-fail fixtures, goldens, and README.

### System-Wide Impact

Three artifacts stay distinct. `ally <file>`, `--rebuild`, and `--emit` all parse and fetch before any rebuild-key reuse. The executable printed after a successful build is the offline artifact (R16). A failed later compile leaves the previous binary on disk.

`run.mjs` and `check.mjs` each start their own loopback servers. `check.mjs` needs them for default, `--golden`, `--errors`, and `--generate`. `npm test` success does not prove goldens or error output. Every new happy-path URL entry `.ally` under `tests/`, excluding `tests/url-fixtures/`, is also an `--emit` golden. `--generate` is valid only while those compiles succeed.

Hang bounds are per GET, then per compile via KTD11. Suite stall remains possible if curl does not exit. Parallel `run.mjs` compiles need unique fetch temps and a server that accepts concurrent GETs.

Generated programs and the runtime gain no fetch. Remote source is a compile-time snapshot. Later remote changes affect only a networked recompile. Built programs still link only the runtime and `-lm`.

### Risks & Dependencies

- `/usr/bin/curl` 8.7.1 is older than current upstream curl. Spawn the OS binary so Apple updates apply. Do not vendor curl.
- `http://` imports are interceptable by product requirement. Keep TLS verification on for `https://`. Do not enable curl HSTS.
- Compiling a URL import trusts that origin as native code. A URL module may import `sys`, including `sys.run`. Fetch hardening is not runtime isolation. README states that trust (R19).
- Programmer-specified hosts can include loopback and private addresses. Scheme revalidation and the `file:` ban close filesystem reads. Full SSRF host filtering is out of this slice.
- Inherited `http_proxy` can retarget a fetch. Tests set loopback `NO_PROXY`. Production compiles keep proxy env.
- Apple curl man text says not to set `--cacert` on SecureTransport. Measurement on this Mac showed `CURL_CA_BUNDLE` verifying a test CA without `-k`. HTTPS tests fail closed if a future curl ignores that env var. Do not add `-k` to recover.
- `tests/run.mjs` and `check.mjs` compile with no timeout. KTD4 bounds one GET. KTD11 bounds one compile's fetch budget. Neither is a suite watchdog if curl hangs past its flags.
- Golden `--emit` of a URL fixture fetches. Goldens must target the reserved loopback ports, not a public host. Error goldens must not depend on an ephemeral port or raw curl stderr.

### Sources / Research

- Repo: `src/main.c` `load_module` and `posix_spawnp` of `cc`/`tcc`; `src/parser.c` `parse_import`; `etc/runtime.c` `net_stringify`, `dec_pack`, `ally_throw`; `tests/run.mjs`; `tests/parity/check.mjs`.
- Single-pass trace: local identity is the absolute path; `.ally` is appended only when the bare path is missing; nested import is rejected before the URL check; `read_source` UTF-8-decodes and trims, including BOM; `dec_pack` overflow returns `IS_NIL`; uncaught throw exits 1.
- RFC 8259, RFC 3986 §§5.2–5.4 and 6.2, RFC 9110 redirects.
- Local `/usr/bin/curl` 8.7.1: `-q` must be argv[1]; without `--fail` a 404 exits 0; `--proto-redir` must block `file:`; `--max-filesize` aborts during transfer.
- Best-practices guidance to keep URL paths exact was rejected for AE6. Local Ally imports already omit `.ally`, and AE6 copies that form.

---

## Implementation Units

### U1. JSON parse on `net`

- **Goal:** `net.parse` turns JSON text into Ally values and throws on invalid input.
- **Requirements:** R1, R2, R3, R4, R5, R6, R7, R8. F1. AE1, AE2, AE3, AE4. KTD1, KTD2, KTD3. Session-settled: parse on `net`; invalid JSON throws.
- **Dependencies:** None.
- **Files:** `src/parser.c`, `etc/runtime.c`, `tests/net/parse.ally`, `tests/net/parse.out`, `tests/parity/golden/net/parse.c`
- **Approach:**
  1. Add `parse` to `net_members` and to `mod_net`.
  2. Implement a strict RFC 8259 reader in the runtime. Reuse `mkstr`, `mkarr_obj`, plain objects with string keys, `true` / `false` / `IS_NIL`, and DEC64 packing.
  3. Throw through `ally_throw` with no partial result.
  4. Leave `stringify` unchanged.
- **Patterns to follow:** `net_stringify` / `mod_net`; `int_div_zero` throw string; `tests/exceptions/try_catch.ally` catch-and-print.
- **Test scenarios:**
  - Covers AE1. `parse('{"a":[1,true,null]}')` yields object `a` equal to `[1, true, null]`.
  - Covers AE2. `parse('{"a":1} trailing')` is caught.
  - Covers AE3. `parse(1)` is caught.
  - Covers AE4. `parse(stringify(value)) === value` for a stringify-safe object, array, string, number, boolean, and `null`.
  - Surrounding JSON whitespace is accepted. Empty text, leftover second value, trailing comma, `NaN`, leading zero, and BOM throw.
  - `parse(null)` throws. `parse('null')` returns `null`.
  - Duplicate keys keep the last value.
  - `parse('1e200')` returns `null`.
  - Identifier keys work as `.a` and `['a']`.
  - `parse` of a JSON string containing `😀` or `\uD83D\uDE00` equals the Ally string `'😀'` and has `sizeof` 2.
- **Verification:** Named import of `parse` compiles. Runtime fixtures compile, exit 0, and match stdout. `tests/parity/golden/net/parse.c` is generated with the new fixture. Stringify-only goldens stay valid.

### U2. Compiler HTTP(S) fetch helper

- **Goal:** The compiler can GET Ally source from an `http` or `https` URL and fail closed.
- **Requirements:** R9, R16, R17. KTD4, KTD5, KTD10.
- **Dependencies:** U1.
- **Files:** `src/main.c`, `src/shared.h`
- **Approach:**
  1. Add a fetch helper beside `run_cc`. Spawn `/usr/bin/curl` with the KTD4 argv and `posix_spawn`.
  2. Reject non-`http`/`https` URLs and URLs with userinfo before spawn.
  3. Pipe curl stdout, read exactly one `--write-out` record, and return body bytes plus the canonical final URL only on the KTD4 success predicate.
  4. Memoize successful fetches under the canonical final URL (KTD10). Leave graph-budget accounting to U3.
  5. Do not call the helper from generated programs.
- **Patterns to follow:** `run_cc` `waitpid` only. Do not copy `posix_spawnp`, `PATH` lookup, or stdout-to-`/dev/null` from `run_cc`.
- **Execution note:** The current suite cannot call the helper without URL syntax. Prove the helper through U3/U4 Ally fixtures after U3 lands. U2 itself is complete when the compiler builds with the helper present.
- **Test scenarios:**
  - HTTP 200, 404, 401, and 500 are covered after U3 by loopback fixtures.
  - A 302 to another loopback URL follows. A 302 to `file:` fails and does not intern a `file:` identity. An `https` request that redirects to `http` fails.
  - A specifier containing curl glob syntax such as `{a,b}` does not issue multiple transfers.
  - A hung response fails within `--max-time`. An oversized body returns no source.
  - `-q` first ignores a decoy curlrc. A decoy `PATH` does not select another curl.
- **Verification:** The compiler builds. No new Makefile libraries. Generated programs contain no curl invocation. Helper failure modes become compile errors in U3.

### U3. URL import loading

- **Goal:** Quoted `http`/`https` specifiers load remote Ally modules, and URL modules stay on the URL graph.
- **Requirements:** R9, R10, R11, R12, R13, R14, R15, R16, R17, R18. F2. AE5, AE6, AE7, AE8, AE9. KTD5, KTD6, KTD7, KTD8, KTD10, KTD11. Session-settled: compile-time fetch; URL modules cannot import local paths.
- **Dependencies:** U2.
- **Files:** `src/parser.c`, `src/main.c`, `src/shared.h`
- **Approach:**
  1. Keep the nested-import check first.
  2. Stop rejecting `http://` and `https://`. Pass every quoted specifier to `load_module`.
  3. Classify in `load_module` per KTD6, including a local importer fetching a URL (R11).
  4. Fetch, apply the KTD7 `.ally` retry, set `loaded.path` to the canonical final URL, and decode/trim like `read_source`.
  5. Reject a resolved non-`http`/`https` URL when the importer is a URL.
  6. Enforce the KTD11 graph budget in `load_module`.
  7. Leave codegen on the existing file-module path.
- **Technical design:** Directional only. Local importer plus quoted `./util` stays a filesystem path. Local importer plus `https://127.0.0.1:18781/mod.ally` fetches. URL importer plus `./util` becomes a sibling URL, then the `.ally` retry. URL importer plus `/lib.ally` stays on the importer's host. URL importer plus `file:///tmp/local.ally` fails.
- **Patterns to follow:** Intern by `loaded.path`; first load parses the module; later loads reuse `module_index`.
- **Test scenarios:**
  - Covers AE5. Local file imports a reachable `https` module, prints the export, and the binary runs with the server stopped.
  - Covers AE6. URL module imports `./util` and the server's `util.ally` supplies `add`.
  - Covers AE7. URL module imports `file:///tmp/local.ally` and compile fails.
  - Covers AE8. Loopback HTTPS 404 fails compile.
  - Covers AE9. URL import inside a function is `invalid import`.
  - Named and namespace URL imports both bind exports.
  - URL module imports `net` and `sys`.
  - Same final URL imported twice compiles once and does not need a second successful GET after KTD10.
  - Redirected module resolves `./dep.ally` against the final URL.
  - `/lib.ally` from a remote module fetches from that host, not from disk.
  - A graph wider or deeper than KTD11 fails compile.
  - HTTP 404, redirect to `file:`, hang, and oversized body fail compile.
- **Verification:** After U4 fixtures exist, happy-path programs compile and run and compile-fail cases exit non-zero. Built programs contain inlined remote source and do not spawn curl at runtime.

### U4. Fixtures, loopback harness, and README

- **Goal:** Tests and docs prove parse and URL imports without the public internet.
- **Requirements:** R19, R20. AE1–AE9. KTD9.
- **Dependencies:** U1, U3.
- **Files:** `README.md`, `tests/run.mjs`, `tests/parity/check.mjs`, `tests/url-fixtures/`, `tests/modules/url_import.ally`, `tests/parity/errors/`, `tests/parity/golden/`
- **Approach:**
  1. Document `parse` beside `stringify`, including the `sys.read` then `parse` throw on `null`.
  2. Document URL specifiers and the compile-versus-run contract in R19.
  3. Serve remote modules from `tests/url-fixtures/`. Make `tests/run.mjs` and `tests/parity/check.mjs` skip that directory the way `run.mjs` already skips `tests/parity`.
  4. Start HTTP on `127.0.0.1:18780` and HTTPS on `127.0.0.1:18781` in both `run.mjs` and `check.mjs` before any compile, including `--golden`, `--errors`, and `--generate`.
  5. Put runtime programs under `tests/` with `.out` files. Put compile-fail entries only under `tests/parity/errors/` with `.error` goldens.
  6. Scope `CURL_CA_BUNDLE` and loopback `NO_PROXY` to those compiles. Stop the servers after each command.
  7. Regenerate goldens only after checking that each diff is intended.
- **Execution note:** Parse fixtures can land with U1. URL fixtures wait until U3. Compile-fail goldens are checked with the parity error mode, which `npm test` does not run.
- **Test scenarios:**
  - README examples match the shipped names `parse` and `https://`, and they state that compile needs the network while the built program does not.
  - Both runners fail if a reserved loopback port never listens.
  - HTTPS happy path verifies with the test CA. An untrusted cert fails. The tree contains no `-k`.
  - AE8 is the loopback 404 fixture.
  - `tests/url-fixtures/*.ally` are not compiled as suite entries.
- **Verification:** `npm test` passes. `node tests/parity/check.mjs` passes, including error goldens. A built URL-import binary runs after the loopback server is stopped.

---

## Verification Contract

| Gate | Command | Applies to |
|---|---|---|
| Native build | `make -C src` | All units |
| Runtime suite | `npm test` | U1 parse fixtures and U3/U4 happy-path URL programs |
| Golden C and error output | `node tests/parity/check.mjs` | URL `--emit` goldens and compile-fail fixtures |
| Offline run | Run a built AE5 binary after stopping the loopback server | R16 |

`npm test` is `make -C src`, `make -C src tcc`, then `node tests/run.mjs`. It does not run `tests/parity/check.mjs`. Parse throw fixtures must `try`/`catch` and print, because `run.mjs` requires exit 0.

---

## Definition of Done

- U1–U4 meet their verification notes.
- R1–R20 hold.
- AE1–AE9 are observable in tests.
- `stringify` behavior is unchanged.
- Generated programs do not fetch.
- No `-k`, no libcurl link, no public URL goldens.
- Abandoned fetch or parser experiments are removed from the diff.
- README documents `parse` and URL imports at the level R19 names.
