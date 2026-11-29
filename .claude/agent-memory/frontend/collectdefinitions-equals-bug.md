---
name: collectdefinitions-equals-bug
description: Pre-existing, unfixed correctness bug — a variable's value is read back wrong if its defining line was ever evaluated with "=" before being referenced
metadata:
  type: project
---

Found 2026-11-27 while live-testing the text-field feature (unrelated
to it — reproduced on an ordinary, pre-existing top-level math line
with no text-field involvement at all). Not fixed yet; this is a
standalone correctness bug worth a dedicated session.

**Repro** (plain math lines, no text-field needed):
1. Line 1: type `x:=5`, then `=` → the field's own `.latex()` becomes
   `"x:=5=5"` (`insertChar()`'s `"="` branch types the result directly
   into the same field — this part is correct, existing, intentional
   behavior).
2. Line 2: type `x+1`, then `=` → gives `x+1=2` (reading `x` as `1`),
   not the correct `x+1=6` (reading `x` as `5`).

**Root cause**: `collectDefinitionFromLatex()` strips the `"x:="`
prefix and hands the REST of the field's latex (`"5=5"`, now including
the leftover `"=5"` from step 1's own evaluation) to
`parseRangeDefinition`/`evaluateLatex` as the definition's RHS.
`evaluateLatex()`'s top-level entry point is `parseComparisonExpr()`
(added 2026-11-25 for program blocks' condition fields), so `"5=5"`
parses as a COMPARISON (`5 equals 5` → true → `1`), not "5, with a
stray trailing `=5`" — so `vars.x` silently becomes `1`, not `5`.

**Why this is real, reachable, everyday-use territory**: define a
variable, press `=` once to sanity-check its value (a completely
normal thing to do), then reference that variable on a later line —
exactly the sequence above. It does NOT trigger for a definition line
that's never had `=` pressed on it directly (the common "just define
and move on" pattern), which is likely why it's gone unnoticed — and
is exactly why the text-field feature's own spec example (`r:=5` never
gets its own `=`) didn't hit it, letting that feature ship clean.

**Not fixed as part of the text-field feature** — out of scope, and
this is evaluator-core, not text-field-specific. A plausible fix:
before treating the rest of a definition line's latex as its RHS,
strip a trailing literal `"=<anything>"` the line's own `"="` branch
may have appended — the same kind of stripping `collectDefinitions()`'s
caller-side logic (`insertChar()`'s own `"="` handling) already does
for the LHS `"name:="` prefix, just mirrored for the tail instead.
Needs its own live-testing pass per this project's verification
standard before landing, including against program blocks' own
`parseProgramAssign()` (a similar "assign"-statement shape) in case it
has the same latent issue.

See [[text-fields-line-type]] for the feature whose testing surfaced
this.
