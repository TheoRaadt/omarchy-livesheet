---
name: mq-root-block-width-trap
description: Why a DOM sibling appended right after a MathQuill field (result-matrix/result-formula/result-quantity) can wrap to a new line even though it's inline-flex and there's visually tons of room
metadata:
  type: feedback
---

mathquill.css ships `.mq-root-block { width: 100%; overflow: hidden;
white-space: nowrap; }`. That's harmless in MathQuill's own intended
usage (a small bordered field div that should fill ITS OWN wrapper),
but in livesheet `convertToMath()` makes the LINE's own container
(`line.el`, a full-width `display: block` element — no separate inner
wrapper) double as the MathQuill field container. So the root-block
stretches to the entire line's width (e.g. 684px) regardless of how
few characters are actually rendered — it just looks fine on its own
because the glyphs stay left-anchored under `overflow: hidden`. The
problem only shows up when something else is appended as a plain DOM
sibling right after it (`line.el.appendChild(wrap)`): that sibling has
zero room left in the one inline formatting context the stretched
root-block already consumed, so the browser pushes it down to a
wrapped second line — looks exactly like "result appears below,
indented a couple px," which is just the sibling's own margin-left on
the wrapped line.

This bit `appendQuantityResult()`, `appendMatrixResult()`, and
`appendFormulaResult()` identically (all three use the exact same
`line.el.appendChild(wrap)` pattern) — confirmed live via CDP for all
three, not just the one originally reported. A plain scalar result
never hits this because `evaluateAndAppend()`'s numeric branch uses
`line.mathField.typedText(...)`, which writes the result INTO the
root-block's own content instead of appending an external sibling.

**Why the "obvious" fix (just force `width: auto` on `.mq-root-block`
everywhere) would have been wrong**: mathquill.css's 100%-width +
`overflow: hidden` is load-bearing for a genuinely long typed
expression — confirmed live that typing 250 raw digits produces a
root-block with `scrollWidth` ~2650px clipped inside a 684px box
(`clientWidth` stays 684px), with the page's own horizontal width
unaffected. `width: auto` unconditionally would have let that same
line grow unbounded and spill the page horizontally instead — a
currently-working case nobody was looking at.

**The actual fix**: scope the width override to a `.has-result` class,
added by the three `append*Result()` functions and removed by
`convertToMath()`'s `edit` handler once every result widget is
cleared (`.line.math-line.has-result .mq-root-block { width: auto;
max-width: 100%; }`). This only kicks in on the exact lines that
actually have a sibling needing room, leaves every other math line's
mathquill.css-default clipping/scrolling behavior completely untouched,
and still degrades gracefully (normal CSS wrap, not the forced bug) at
window widths too narrow to fit field+result on one line — confirmed
live at container widths of 150px/200px/120px.

Also worth knowing: the same `append*Result()` functions are reused
for a bare PROGRAM block's final-statement result
(`evaluateProgramAndAppend()`, appending to `progLine.el` whose class
is `line program-line`, a flex row, not `line math-line`). The
`.has-result` class gets added there too (harmless no-op) but the
`.line.math-line.has-result` CSS selector doesn't match it, so that
case is untouched by this fix — confirmed live
(`getComputedStyle(...).display` stayed `"flex"`). Whether program
blocks have their OWN, unrelated result-placement issue was out of
scope for this bug and wasn't checked.
