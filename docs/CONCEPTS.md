# Concepts

Shared domain vocabulary for this project — entities, named processes, and status concepts with project-specific meaning. Seeded with core domain vocabulary, then accretes as ce-compound and ce-compound-refresh process learnings; direct edits are fine. Glossary only, not a spec or catch-all.

## Fiber

A paused Ally call stack that `await` or `yield` can suspend and later resume on the same thread.

A generator and a function that awaits both run on a fiber. Suspending saves that stack and returns to the resumer. The next pull, or the awaited value becoming ready, switches back. A `yield` outside a generator fails. A pending `await` with no live fiber fails. `await` of a non-promise returns that value.

## Generator

A function whose body contains `yield`. Calling it returns a generator and does not run the body.

`for ... of` pulls each yielded value and resumes the generator until the function returns. A bare `yield` produces `null`. A nested function that contains `yield` is its own generator.
