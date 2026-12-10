---
name: filed-hypothesis-not-verified-fact
description: a bug report's own filed root-cause hypothesis (even a specific, plausible-sounding, code-citing one written into TODO.md) is a guess, not a confirmed fact — read the actual code and reproduce live before trusting it
metadata:
  type: feedback
---

A bug report's filed hypothesis about WHY something is broken can be
wrong even when it cites specific function names and sounds
technically precise — treat it exactly like any other unverified
claim, not as a shortcut past reading the code and reproducing live.

**Why:** livesheet's TODO.md (2026-12-09) filed a "can't insert a line
above a first-line graph" bug with the hypothesis "a graph line has no
text-field/MathQuill root for `cursorAtFieldRoot()`/
`cursorAtLineLeftEdge()` to recognize." Reading the actual function
showed `cursorAtLineLeftEdge()` has handled `line.type === "graph"`
identically to `"math"` since the function was introduced — and this
same project's own PROGRESS.md already had a prior entry recording
graph explicitly among the types tested and confirmed working for
this exact scenario. Four independent, realistic live reproductions
through the real compiled app (typed content + Home + Enter; empty
field + Enter; real ArrowUp navigation into the field + Home + Enter;
a `loadDocumentFromJson()`-restored document) all produced the
correct, already-working result — no defect existed to fix. This
happened in the same session as [[bug-1-dirty-tracking-red-herring]]-
shaped Bug 1 investigation (the manager's own hypothesis there was
also wrong, for a different reason) — two for two in one session, not
a coincidence worth dismissing.

**How to apply:** always read the actual function the hypothesis cites
and reproduce the reported symptom live before accepting a filed
hypothesis — even one as specific as "function X doesn't handle case
Y." When live reproduction consistently fails to show the symptom
across several realistic variants, say so plainly to whoever filed the
report rather than inventing a change just to make the ticket feel
resolved — a fabricated "fix" for a non-existent bug is itself a risk
(unnecessary code churn, or worse, the kind of over-aggressive change
that breaks an adjacent working case).
