---
title: Dynamic Import - Future Research
type: research
date: 2027-01-01
topic: dynamic-import
execution: research
---

# Dynamic Import - Future Research

## Goal

Record later research for runtime module loading. This is not an implementation plan.

## Scope

- `import(specifier)` evaluated at runtime
- `import.meta`
- import attributes, such as `import(path, { with: { type: 'json' } })`

## Why this waits

Ally imports are compile-time. The compiler reads the module graph, compiles it to C, and a built program does not load new Ally source. A runtime `import()` has to parse and run a module after the program is already executing.

That needs an interpreter or a JIT. The current ahead-of-time compiler cannot add a new module to a finished binary.

## Research questions

- Whether a runtime module is interpreted, JIT-compiled, or compiled by invoking `ally` again
- How a runtime module shares the existing heap, fibers, and builtins with AOT code
- How `import.meta` names the current module when some modules were compiled ahead of time and others were loaded later
- How import attributes choose a loader without opening arbitrary host execution
- How URL imports, already compile-time, relate to a later runtime `import()` of the same URL

## Out of scope for this note

Sticky regex matching, thenable assimilation, named regex groups, Unicode property escapes, async generators, `eval`, and JavaScript object-model features the language is not taking.
