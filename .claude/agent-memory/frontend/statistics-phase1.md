---
name: statistics-phase1
description: Phase 1 statistical functions (mode/min/max/range/quantile/percentile/skewness/kurtosis) — dispatch shape, \min/\max MathQuill tokenization, conventions chosen
metadata:
  type: project
---

Implemented 2026-11-29: `mode(A)`, `\min(A)`/`\max(A)`, `range(A)`,
`quantile(A,p)`, `percentile(A,p)`, `skewness(A)`, `kurtosis(A)` in
`src/notebook.html` — TODO.md's "statistical functions" Phase 1 item
(delegated by the manager with two open decisions already resolved:
mode's tie-break = smallest tied value; kurtosis = excess, not raw).

**Why the dispatch is two different shapes, not one:** every function
except quantile/percentile reuses the existing `callStatFn()` wrapper
(one `(...)` argument, either collection shape via
`flattenCollection()`). `quantile`/`percentile` take a second scalar
argument (`p`), so they needed a new `callStatFn2()` helper — the
two-argument counterpart of `callStatFn()`, modeled on
`callMatrixIndexFn()`'s own two-argument shape (row/col) but using
`flattenCollection()` instead of requiring a matrix.

**`\min`/`\max` are NOT `NATIVE_BUILTINS` entries** — that table is for
single-scalar math functions dispatched through `broadcastUnary()`,
wrong shape for a collection-reducing stat function. Confirmed
empirically (both in a throwaway MathQuill harness AND in the real live
app via `claude-in-chrome`) that typing "min("/"max(" literal characters
auto-tokenizes into the atomic commands `\min`/`\max` the instant the
3rd letter lands — there is no way to type three literal "m-i-n"
characters into a field. Dispatch matches the literal token
(`src.startsWith("\\min", pos)`), not substring text. This was already
flagged in the units-Phase-2-era `UNIT_TABLE` comment (why "min" was
dropped as a unit symbol) — this session's work is the thing that
comment said would need a `parseAtom` special case.

The other six names (`mode`, `range`, `quantile`, `percentile`,
`skewness`, `kurtosis`) were each individually verified empirically to
NOT collide with MathQuill's `autoOperatorNames` table — all render as
plain typed letters, confirmed via the jquery+mathquill.min.js
throwaway-harness method documented in the [[livesheet-live-verify]]
skill, not assumed from "they're not famous trig/log names."

Also updated `BUILTIN_FUNCTION_NAMES` (the inline code-completion
candidate list, ~line 5744) to include all 8 new names, including
`min`/`max` despite their auto-tokenization — same reasoning as why
`NATIVE_BUILTINS` entries (also auto-tokenized, e.g. "sin") are already
in that list: completion helps with the partial buffer before the
3rd letter lands.

Verified live end-to-end (real MathQuill fields, via `claude-in-chrome`
driving a served copy of `src/`, using `insertChar()`/`convertToMath()`
exactly per the live-verify skill): `mode` tie resolves to smallest
value, `\min`/`\max` literally tokenize and dispatch correctly on a
range variable, `range = max - min`, `quantile(A,0.5)` and
`percentile(A,50)` both agree with `median(A)`, `skewness` of a
symmetric range is 0, zero-variance collections correctly throw
("skewness: zero variance"/"kurtosis: zero variance") leaving the line
as just `"...="` with no result appended (same try/catch-swallow
behavior every other evaluator error already uses), and out-of-range
`p` for quantile/percentile also correctly throws instead of silently
clamping.

**2026-11-29, follow-up — `sum(A)` added**, closing the one remaining
gap this Phase 1 batch had left out (user-reported: `c:=[a,b]` then
`sum(c)=` silently parsed as three undefined single-letter variables
`s*u*m` instead of calling a builtin, since there was no `sum` at all).
Same `callStatFn()`/`flattenCollection()` shape as every other single-
collection stat function here. Unlike `min`/`max`, confirmed empirically
(the jquery+mathquill.min.js throwaway-harness method, `claude-in-chrome`
not connected that session so the DevTools-Protocol fallback was used
instead) that typing "sum(" does NOT auto-tokenize into MathQuill's
native `\sum` command — it stays plain typed letters — so dispatch is
the ordinary literal-substring-gated-on-"(" form, not a token match.
`sumOf([])` deliberately returns `0` (fold identity), unlike every
other stat function here which throws on an empty collection — a
deliberate, narrow exception, not an oversight. `BUILTIN_FUNCTION_NAMES`
updated in the same change (per this file's own dated lesson about not
repeating the `row`/`col` omission).
