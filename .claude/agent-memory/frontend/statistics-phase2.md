---
name: statistics-phase2
description: Phase 2 stats/combinatorics (postfix factorial, choose/permute, covariance/correlation) — precedence placement, two new call-shape helpers, found-but-not-fixed BUILTIN_FUNCTION_NAMES gap
metadata:
  type: project
---

Shipped 2026-11-29, directly on top of [[statistics-phase1]]'s
`callStatFn`/`callStatFn2` machinery (`src/notebook.html`).

- **Postfix `!` is a new precedence level, not a builtin function.**
  `parseFactorial()` sits strictly between `parseUnary()` and
  `parseAtom()` (`parseUnary()`'s final line now returns
  `parseFactorial()`, which calls `parseAtom()` then optionally eats a
  single `!`). This makes `!` bind tighter than both unary minus and
  `^` on either side — confirmed LIVE (not just in the Node-logic
  copy): `-5!` → `-120` (i.e. `-(5!)`, not `(-5)!`, which would throw),
  `2^3!` → `64` (i.e. `2^(3!)`, not `(2^3)!`). Double factorial (`5!!`)
  deliberately isn't special-cased — it just falls through to the
  ordinary "trailing input" error, confirmed live too (`5!!=` leaves
  the line unevaluated).
- **Two new two-argument call-shape helpers**, siblings of
  `callStatFn2()`: `callStatFnPair(fn)` (covariance/correlation — flattens
  BOTH arguments via `flattenCollection()`, unlike `callStatFn2()` which
  only flattens one) and `callScalarFn2(fn)` (choose/permute — flattens
  NEITHER argument; both are plain scalar sub-expressions via
  `parseExpr()`). Picking the wrong one of these three two-argument
  shapes for a new function is the likely mistake a future session
  would make — check which of "two collections," "one collection + one
  scalar," or "two scalars" the new function actually needs before
  reaching for `callStatFn2()` by default.
- **None of `covariance`/`correlation`/`choose`/`permute` collided with
  MathQuill's `autoOperatorNames` table** (confirmed empirically, the
  project's standard jquery+mathquill.min.js headless-Chromium harness —
  all four read back as literal typed text, e.g.
  `"covariance\left(2,3\right)"`, never an auto-recognized command).
  Only `min`/`max` (Phase 1) needed the token-based `\min`/`\max`
  dispatch workaround — this phase needed zero new collision handling.
- **Found, flagged to the manager, NOT fixed (out of scope for this
  delegation)**: `row`/`col` (the matrix-indexing feature, shipped
  2026-11-26) were never added to the `BUILTIN_FUNCTION_NAMES`
  inline-completion candidate list, unlike every other literal-
  substring-gated builtin — so typing `row(`/`col(` gets zero
  completion-dropdown help today, even though both names dispatch
  correctly once fully typed. This is the exact "every dispatcher-like
  list needs a case for the new thing" trap this file's own lessons
  section already documents, just a second occurrence the Phase-1
  statistics session's self-check didn't happen to catch. A one-line
  fix (`names.push("row", "col")` next to the Phase-2 names I added) —
  left alone here strictly because it's a different feature's gap, not
  because it's risky.
- Testing note: a range-variable definition line's `.latex()` always
  keeps a dangling `"...="` suffix if you ever press `=` on it (a
  `\ldots`-based range RHS isn't valid plain `evaluateLatex()` syntax,
  so the eval always fails and leaves the bare `=`) — this ALSO
  corrupts `collectDefinitions()`'s later re-parse of that same line
  (the trailing `=` gets included in the slice `parseRangeDefinition()`
  evaluates), making a later line's reference to that range variable
  fail with "undefined variable" instead of the real error. This is a
  restatement of the already-documented [[collectdefinitions-equals-bug]]
  for range-variable lines specifically, not a new bug — but it means
  "define a range variable, then immediately press `=` on it to sanity-
  check it" quietly poisons every later use of that variable. When
  live-testing anything that consumes a range/collection variable
  (covariance/correlation here), define it and move on WITHOUT pressing
  `=` on the definition line itself.
