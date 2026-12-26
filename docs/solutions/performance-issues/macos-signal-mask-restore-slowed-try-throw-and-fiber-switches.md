---
title: "macOS signal-mask save and restore made Ally try/throw and fiber switches slow"
date: 2026-12-26
category: performance-issues
module: ally runtime
problem_type: performance_issue
component: runtime
symptoms:
  - "Warm --lto on Apple M1 Pro: 1,000,000 try-with-no-throw took 276 ms versus 3 ms for a plain call"
  - "The same run of 1,000,000 throw/catch iterations took 570 ms"
  - "1,000,000 generator yields took 1165 ms"
  - "C checks on the same machine showed setjmp plus longjmp at about 557 ms versus _setjmp plus _longjmp at about 12 ms"
  - "C checks showed swapcontext round trips at about 1141-1215 ms versus a register-only switch at about 14 ms"
root_cause: wrong_api
resolution_type: code_fix
severity: high
related_components:
  - compiler
tags:
  - macos
  - setjmp
  - longjmp
  - swapcontext
  - signal-mask
  - try-throw
  - fibers
  - performance
framework_version: "macOS, Apple M1 Pro"
---

# macOS signal-mask save and restore made Ally try/throw and fiber switches slow

## Problem

Ally compiles to C, so `try`/`throw` and the fiber switches behind `yield` and `await` have to move control with a C primitive. Before this change, `try`/`throw` used `setjmp`/`longjmp`. During this session the fiber path used `swapcontext` until it was replaced with a register switch. Git history of the commit that added fibers already contains that register switch, so the committed tree never stored a `swapcontext` call. On this Mac both `setjmp`/`longjmp` and `swapcontext` also save and restore the thread signal mask, and this session's measurements showed that mask traffic dominating the cost of a `try` that never throws, a caught throw, and a generator `yield`.

## Symptoms

Session measurements on Apple M1 Pro, macOS, warm `--lto`, 1,000,000 iterations:

- plain call: 3 ms
- `try` with no throw: 276 ms before, 8 ms after
- throw/catch: 570 ms before, 18 ms after
- generator `yield`: 1165 ms before, 43 ms after

The after numbers still sit above a plain call. A `try` still snapshots callee-saved state, and a `yield` still saves Ally registers, switches stacks, and restores them (`etc/runtime.c:3943-3952`, `etc/runtime.c:3954-3963`, `etc/runtime.c:4145-4154`). They no longer track the old `setjmp` and `swapcontext` costs from this session.

A function that contains a `try` still keeps `rax`, `pax`, and `eax` as shared globals, because values in registers do not survive a `setjmp`-family jump (`src/compiler.c:663-666`, `src/compiler.c:717`). A frame that contains a `try` also stays on the frame chain (`src/compiler.c:1110-1111`, `src/compiler.c:1126`). Those constraints belong to any `setjmp`-family jump. They are independent of the signal mask.

## What Didn't Work

Treating `throw` as inherently too expensive for coroutine-like control flow missed the real cost. A C loop of 1,000,000 transfers on the same machine measured `setjmp` plus `longjmp` at about 557 ms and `_setjmp` plus `_longjmp` at about 12 ms. The jump itself is cheap. On this Mac, `setjmp`/`longjmp` also save and restore the signal mask, and this session measured that restore as the dominant cost. POSIX does not require `setjmp`/`longjmp` to save the mask.

The same split showed up for fibers in this session. `swapcontext` switches stacks and, on this Mac, also restores the signal mask. It is deprecated on macOS. Session C `swapcontext` round trips measured about 1141-1215 ms, next to the generator `yield` before-cost of 1165 ms. A register-only switch measured about 14 ms.

Using the standard APIs for portability recreates the slow path. `setjmp`/`longjmp` and `swapcontext` are the right choice when a program blocks signals or jumps out of a handler. They are the wrong default when every `try` and every `yield` pays for that mask restore on this Mac.

## Solution

Keep the language control-flow shape. Change only the primitive that saves and restores it.

`ally_setjmp` and `ally_longjmp` map to `_setjmp` and `_longjmp` (`etc/runtime.h:38-40`). The jump buffer type is still `jmp_buf` (`etc/runtime.h:37`). Generated `try` code installs that buffer, switches on `ally_setjmp`, and uses `ally_longjmp` for a `return` inside the `try` so `finally` still runs (`src/compiler.c:4604-4640`). `ally_throw` stores the thrown value in `ally_err` and jumps to the live pad (`etc/runtime.c:2700-2704`). Promise reactions, fiber bodies, and the HTTP serve callback catch with `ally_setjmp` (`etc/runtime.c:3691`, `etc/runtime.c:4053`, `etc/runtime.c:4699`). A buffer filled by `_setjmp` must be restored by `_longjmp`, never by `longjmp`.

Fibers do not call `swapcontext`. The current tree has no `swapcontext` or `ucontext` call. On arm64, `fiber_ctx` holds `x19` through `x28`, `fp`, `lr`, `sp`, and `d8` through `d15` (`etc/runtime.c:3852-3857`). `ally_ctx_switch` saves those registers from the first argument, loads them from the second, and returns onto the restored link register (`etc/runtime.c:3858-3887`). `fiber_boot` sets a 16-byte-aligned stack pointer at the top of the fiber stack and points the entry at `fiber_run` (`etc/runtime.c:4035-4039`). The x86_64 switch saves `rbx`, `rbp`, `r12` through `r15`, the return address, and `rsp` (`etc/runtime.c:3889-3915`). Ally's own registers, including the live `ally_jmp`, are copied in C around the switch (`etc/runtime.c:3845-3850`, `etc/runtime.c:3943-3952`). `yield` and `await` both suspend through `fiber_suspend`, which saves those registers and calls `ally_ctx_switch` (`etc/runtime.c:4145-4154`, `etc/runtime.c:4242-4248`, `etc/runtime.c:4156-4165`). The runtime comment records why: fibers switch with a register save, because `swapcontext` also restores the signal mask (`etc/runtime.c:22`).

The collector stays on ordinary `setjmp`. `gc_collect` calls `__builtin_unwind_init`, then `setjmp(regs)`, and returns immediately if that `setjmp` returns nonzero (`etc/runtime.c:2259-2262`). Nothing longjmps through that buffer. The call spills callee-saved registers so the conservative scan can see them. That path never restores a jump buffer.

## Why This Works

The expensive part of the old `try` and fiber path was restoring a signal mask that Ally does not currently depend on.

`_setjmp` still records the callee-saved registers and the stack pointer, which is what a same-thread jump to a still-live `try` pad needs. After the change, a no-throw `try` of 1,000,000 iterations went from 276 ms to 8 ms, and throw/catch went from 570 ms to 18 ms. Those after numbers sit near the `_setjmp` C cost of about 12 ms, plus the language pad, rather than the `setjmp` C cost of about 557 ms. Generator `yield` went from 1165 ms to 43 ms, near the register-only switch of about 14 ms plus `fiber_save` and `fiber_load`, rather than `swapcontext` at about 1141-1215 ms. These timings are session measurements on this machine; the tree does not store them.

The change is safe on today's tree because the runtime does not use the mask restore that `_setjmp` and the register switch give up.

The only `signal` call in the runtime is `signal(SIGPIPE, SIG_IGN)` when `net.serve` starts (`etc/runtime.c:5115`). Accepted connections also set `SO_NOSIGPIPE` (`etc/runtime.c:5020`). The tree has no `sigaction`, `sigprocmask`, or `pthread_sigmask`. Fetch cleanup kills a child with `SIGKILL` when kqueue registration fails (`etc/runtime.c:4606`), and `SIGKILL` never enters a handler.

`ally_throw` jumps to a landing pad on the same thread (`etc/runtime.c:2700-2704`). The compiler plants that pad in the `try` (`src/compiler.c:4619-4627`). Nothing in the runtime longjmps out of a signal handler, because the runtime installs no catching handler. Fiber switches stay on the same thread: `any_to_yield` suspends the current fiber (`etc/runtime.c:4242-4248`), and `gen_to_step` resumes it (`etc/runtime.c:4251-4257`).

`_setjmp` and `_longjmp` are paired through the macros (`etc/runtime.h:39-40`). The GC `setjmp` is a different contract: it never longjmps (`etc/runtime.c:2262`).

Portability is a caveat, not something this tree implements. There is no `sigsetjmp` in the repo. POSIX Issue 8 removed `_setjmp` and `_longjmp` and points at `sigsetjmp(buf, 0)` and `siglongjmp`. macOS still provides `_setjmp` and `_longjmp`, which is why the macros compile here. This session did not check whether a given Linux build provides them. A platform that follows Issue 8 strictly would need the `sigsetjmp(..., 0)` form, remeasured, rather than a silent return to `setjmp`.

A later `SIGINT` listener can still work if the C handler records the signal and returns, and the language callback runs later on the ordinary thread. The handler must not jump out. The mask restore given up by `_setjmp` matters if code blocks signals between `try` and `throw`, or jumps out of a handler. Today's runtime does neither. Keeping delivery deferred preserves that.

## Prevention

- Do not switch `try`/`throw` back to `setjmp`/`longjmp`, and do not switch fibers to `swapcontext`, for portability, without remeasuring on the target machine. On this Mac those APIs restore the signal mask, and this session measured that restore dominating 1,000,000 `try` and `yield` iterations.
- If a platform requires a POSIX spelling, prefer `sigsetjmp(buf, 0)` paired with `siglongjmp` over `setjmp`, which on this Mac restores the signal mask, then measure again.
- Keep every `ally_setjmp` paired with `ally_longjmp`. Leave the GC `setjmp` spill alone unless the collector itself starts jumping.
- Keep signal delivery deferred. A catching C handler should record the signal and return. The language callback should run later, on the thread that owns `ally_jmp`. Do not jump out of a handler, and do not block signals across a `try` unless the jump primitive restores the mask again.
- When a `try` or `yield` is slow again, microbenchmark C `setjmp` against `_setjmp` and `swapcontext` against a register switch before changing the language semantics.

## Related Issues

- None. `docs/solutions/` had no earlier learning, and the GitHub issue search for this repo returned no matches.
