---
name: collectdefinitions-equals-bug
description: FIXED 2026-11-29 — a variable's value was read back wrong if its defining line was ever evaluated with "=" before being referenced. stripStaleEvaluatedSuffix()/findLastTopLevelEquals() in src/notebook.html.
metadata:
  type: project
---

**Status: fixed 2026-11-29.** Originally found 2026-11-27 while
live-testing the text-field feature (unrelated to it). See git history
around that date for the exact diff; this memory now documents the
fix design and its own gotcha, not just the original repro.

**Original bug** (kept for context): `collectDefinitionFromLatex()`
re-reads a definition line's raw `.latex()` later to find its RHS.
`insertChar()`'s `"="` branch types a computed result directly into
the same field a plain-number result came from, so `x:=5` then `=`
permanently turns that field's own latex into `"x:=5=5"`. Handing the
leftover `"5=5"` straight to `evaluateLatex()` (whose top-level entry
point is `parseComparisonExpr()`) parsed it as a COMPARISON (`5==5` →
`1`), not "5, plus a stray trailing `=5`" — so a later line reading
`x` silently got `1`, not `5`.

**The fix**: two new shared helpers in `src/notebook.html`, right
before `collectDefinitionFromLatex()`:
- `findLastTopLevelEquals(s)` — bracket-depth-aware scan (same
  `\left(`/`\right)`/bare-`()`/`{}` rules `captureRawArg()` uses) for
  the last depth-0 `"="` in a string.
- `stripStaleEvaluatedSuffix(rhs, vars, funcs)` — only strips a
  trailing `"=<suffix>"` when it's PROVABLY the auto-appended result
  of evaluating what precedes it: an empty suffix (the matrix/
  quantity/range dangling-`"="` case) always strips; a non-empty
  suffix only strips when the prefix evaluates to a plain number (not
  a matrix/quantity) AND the suffix is exactly `formatNumber()` of
  that number. Never strips on suspicion alone, which is what
  correctly leaves `y:=3=4` (typed directly, a legitimate
  comparison-valued definition, `y=0`) unchanged — `"4"` can never
  equal `formatNumber(evaluateLatex("3"))="3"`.
- **Recursion is required, not a flat single pass** — found live, not
  anticipated at design time. A flat "split at the last `=`, evaluate
  the raw prefix once" version fixes exactly ONE stale `"=<result>"`
  pair but breaks on a SECOND one: for `"5=5=5"` (two `"="` presses
  cascaded), splitting at the last `=` gives prefix `"5=5"` — evaluating
  THAT raw, unstripped prefix via plain `evaluateLatex()` misreads it as
  its own comparison (`5==5` → `1`, a valid-looking but spurious
  number) instead of recognizing it as "5 with a stale `=5`", which
  then fails the outer suffix check and aborts the whole strip. Fixed
  by having `stripStaleEvaluatedSuffix()` recurse into `prefix` FIRST
  (strip IT fully) before validating/evaluating it — confirmed live up
  to 4 cascaded `"="` presses on the same line.
- The prefix-validation step uses a new `evaluateDefinitionRhs(s, vars,
  funcs)` helper (range-aware: tries `parseRangeDefinition()` first,
  falls back to `evaluateLatex()`) rather than a plain `evaluateLatex()`
  call — **this is a deliberate deviation from the manager's literal
  design text**, which said "Try evaluating prefix via
  evaluateLatex()". A plain `evaluateLatex()` has no case for
  `"\ldots"` at all (range syntax is only ever handled via
  `parseRangeDefinition()`), so it would throw on a range definition's
  own prefix (e.g. `"0\ldots10"`) and the fix would never apply to the
  range-variable dangling-`"="` case the verification explicitly
  required — confirmed this would fail live before making this change.
- **Wired into three call sites**, not just `collectDefinitionFromLatex()`:
  1. `collectDefinitionFromLatex()` itself (the original bug — a LATER
     line misreading an earlier line's value).
  2. `evaluateAndAppend()`/`evaluateAndAppendInline()` (an ADDITIONAL
     fix beyond the manager's literal ask, found while live-testing
     the required "repeated =" case) — without this, a line's own
     SECOND `"="` press showed the wrong value for ITSELF (e.g.
     `"x:=5=5"` + `"="` showed `1`, not `5`), a narrower variant of the
     exact same bug class, self-contained to that one line. Fixed by
     stripping `exprLatex` before `evaluateLatex()` in both functions.
  3. `runStatement()`'s `"assign"` case (program blocks) — see below.

**Program blocks: same bug class found, same fix applied.**
`evaluateProgramAndAppend()` has the identical "types the result into
the same field" pattern for a program's own top-level LAST statement
(only when it isn't a function body — `"="` is unconditionally left
un-intercepted everywhere else). Traced the two places this could
resurface:
- A function-body program (`l.fnName` set) can **never** go stale this
  way — the `"="` evaluate-trigger is unconditionally blocked for
  every field inside one, by design, specifically because `funcs[l.fnName]
  = {program: l}` means `runStatement()` re-reads that SAME field's raw
  latex on every future call with no override. Confirmed no fix needed
  here; this guard is why.
- A BARE (non-function) program's own last statement CAN go stale on a
  repeated `"="` press of itself — confirmed live: before the fix,
  `"s\leftarrow5=5"` + a second `"="` press showed `1`, not `5`,
  exactly the same misread. But a bare program is never registered in
  `vars`/`funcs` (no name to call it by), so this can only ever affect
  that SAME statement's own self-display on a later press — it can
  never poison any OTHER line the way the original bug did. Fixed
  anyway, by wrapping both branches of `runStatement()`'s `"assign"`
  case (the bare-expression path and the `parsed.exprLatex` path, i.e.
  after `parseProgramAssign()` has already stripped the leading
  `name\leftarrow`) with `stripStaleEvaluatedSuffix()`. Confirmed live
  up to 3 cascaded presses, for both a named-assignment last statement
  and a bare-expression one.

**Accepted gap, by design, not fixed**: `y:=3=3` typed directly (an
intentional, always-true tautological self-comparison) is misread as
`y=3` instead of `y=1`, because the self-verification coincidentally
matches. Nobody meaningfully writes a self-comparison like this —
accepted tradeoff, explicitly called out in `stripStaleEvaluatedSuffix()`'s
own comment in the code.

**Verified live** (CDP via claude-in-chrome against `src/` served over
`python3 -m http.server`, driving the real internal functions
directly — `createPendingLine`/`convertToMath`/`insertChar`/
`evaluateAndAppend`/`evaluateProgramAndAppend`/`convertToText`/
`insertMathRegionInTextSegment`/`convertToProgram`, per this file's own
no-IIFE-globals pattern): the original bug (`x+1` now correctly reads
`6`, not `2`), cascaded repeated `"="` up to 4 presses deep (self-
display AND later references both stay correct), a named matrix's
transpose (`B:=A^T`) referenced correctly by a later line (`C:=B`)
even after `B` was evaluated twice, a range variable's dangling
`"="` referenced correctly by a later line even after being pressed
twice, the legitimate `y:=3=4` comparison-definition case unchanged
(`y=0`), a text-field line's embedded math regions (one region
defining+cascading, a LATER region in the same line correctly reading
it), a function-body program called from a later line (regression,
unaffected), and a units/stats regression pass (`2kg\cdot9.8(m/s^2)=`
→ `19.6N`, `mean(k)=3` over a `1\ldots5` range, `choose(5,2)=10`).

See [[text-fields-line-type]] (where this was originally found) and
[[program-blocks]] (for the program-block interpreter this also
touches).
