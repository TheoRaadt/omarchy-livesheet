---
name: boundary-element-neighbor-equivalence-check
description: Before treating a "the first/last X is broken" report as a bug in the general mechanism, check whether every OTHER element already has an equivalent workaround via its neighbor that the boundary element structurally lacks
metadata:
  type: feedback
---

A report shaped like "the first line/item/element doesn't do what I
expect when I do X" can look like it needs either (a) a redesign of
the general mechanism to make it position-aware everywhere, or (b) a
narrow, index-gated special case just for the boundary element. The
live-reproduction step that tells these apart: check whether every
OTHER (non-boundary) element already has an equivalent way to achieve
the same end result via its NEIGHBOR, which the boundary element
structurally cannot use because it has no neighbor on that side.

**Why:** confirmed 2026-12-07 on livesheet's "Enter at the start of the
first line doesn't push it down" report. Reproducing it live showed
`onEnter()` ignores cursor position and always inserts a new blank
line AFTER the current line, for literally every line in the document
— not a first-line-specific bug at all; this is actually the app's own
documented design (README.md: "Enter starts a new line"). The reason
this is still fine for lines 2..N: any of them already has an
equivalent path to "a blank line appears above me" — move to the END
of the line just before it, press Enter there. The first line has no
previous line, so that workaround doesn't exist for it — making
"cursor at the first line's own absolute left edge" the one genuinely
missing case, not evidence the general mechanism needed to become
cursor-position-aware everywhere.

**How to apply:** when a report singles out a document/list boundary
element ("the first X", "the last Y") behaving unexpectedly under some
action, before redesigning the action's general mechanism: (1)
reproduce the SAME action on a non-boundary element in the same
position/state, confirm whether it "works" the way the user expects or
whether it actually behaves identically to the boundary case (i.e. the
report's implicit premise — "elsewhere this works as I'd expect" — may
itself be wrong); (2) if non-boundary elements really do behave
differently, check whether that's because they have an alternate path
available to them specifically via their neighbor. If so, the correct
fix is a narrow guard scoped to exactly the boundary condition that
lacks the neighbor — not a general redesign — and the fix should be
verified to leave the neighbor-having cases completely untouched.

See [[cdp-stale-cache-tab-reuse]] for a tooling gotcha from the same
session.
