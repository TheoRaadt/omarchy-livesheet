---
name: roots-real-roots-interval
description: roots(expr,x,a,b) real-roots-only interval root-finder — sign-change bracketing + bisection, grid-coincidence test gotcha, TODO.md's General polynomial root-finding scope split
metadata:
  type: project
---

Shipped 2026-12-06: `roots(expr,x,a,b)` finds every REAL root of `expr`
(as a function of `x`, same generality `solve(expr,x)` has) within the
closed interval `[a,b]`, via sign-change bracketing across
`ROOTS_SAMPLES=2000` samples + bisection refinement (not Newton's
method). This is the scoped-down, real-roots-only half of TODO.md's
"General polynomial root-finding" item; the full general
(complex-inclusive) version remains out of scope, blocked behind lifting
this project's project-wide complex-number exclusion — a much bigger,
separate decision. See `PROGRESS.md`'s 2026-12-06 entry for full
implementation/verification detail.

**Why:** the user wanted real-valued root-finding without reopening the
complex-number-exclusion decision; this was already fully resolved and
handed down as an implementation task, not a design question.

**How to apply:** if asked to extend `roots()` (e.g. multiplicity
detection, complex roots), that's a reopening of the bigger complex-
number-exclusion decision — flag it as such rather than treating it as
a small follow-on.

One finding worth remembering for any FUTURE numeric-sampling feature
over a fixed interval: a required verification case
(`roots((x-2)^2,x,-10,10)`) was specified assuming it would demonstrate
the algorithm's documented even-multiplicity blind spot by throwing "no
real root found" — it doesn't. With `ROOTS_SAMPLES=2000` over
`[-10,10]`, the grid step is exactly `0.01`, and `x=2` is an exact
floating-point multiple of that step (confirmed by direct computation:
`-10 + 20*1200/2000 === 2` with zero FP error) — the sampler lands
dead-on the double root and records it directly via the exact-zero
check, before sign-change detection ever gets a chance to miss it. The
limitation itself is real (confirmed separately with an off-grid double
root, `(x-2.0003)^2`, which does throw) — it's specifically these round
numbers coinciding with this grid resolution. Before trusting that a
spec's own round-number test case demonstrates what its description
claims, check whether the "interesting" value is an exact
floating-point multiple of the sampling grid's step size.

See also [[gamma-distributions-stage1]] for the sibling numeric-builtin
pattern (dispatch gating, dimensionless-quantity guards) this feature
reused unchanged.
