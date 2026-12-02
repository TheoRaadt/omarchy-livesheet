---
name: error-result-display
description: Visible "⚠ <message>" widget for a failed "=" evaluation (appendErrorResult/appendErrorResultInline) — the fourth result-widget kind, and the --error CSS custom property convention
metadata:
  type: project
---

Shipped 2026-12-02: every evaluation failure (`evaluateLatex()`,
`differentiate()`, `integrate()`, `runProgram()`) used to be silently
swallowed — the line just kept its typed `"="` with nothing after it,
indistinguishable from "nothing happened." Now the three existing
silent `catch` blocks (`evaluateAndAppend()`, `evaluateAndAppendInline()`,
`evaluateProgramAndAppend()`) append a styled `⚠ <thrown message>` span
instead, reusing the thrown `Error.message` verbatim — no new message
wording or validation added anywhere.

**Why:** a user hit `A*B` on incompatible matrix shapes, which threw a
correct, specific message internally, but saw nothing — reported as a
real UX gap, not a bug in the throw logic itself.

**How to apply:**
- The four result-widget kinds (matrix/formula/quantity/error) now all
  share the same `.has-result` CSS mechanism (`appendMatrixResult()`/
  `appendFormulaResult()`/`appendQuantityResult()`/`appendErrorResult()`)
  that makes `mathquill.css`'s `.mq-root-block { width: 100% }` shrink
  back to content width so a sibling widget has room beside the field
  instead of wrapping to a second line. Any FIFTH kind added later needs
  the same three things: add it to `convertToMath()`'s `edit` handler's
  clearing list, add it to the `has-result`-removal condition, and it's
  covered by the existing generic `.has-result .mq-root-block` CSS rule
  for free.
- `--error` is a new CSS custom property, added following the exact
  convention `--bg`/`--ink` already use: an explicit value inside
  `html.paper` (light mode) and a different literal fallback at the
  `var(--error, ...)` use site for the dark-mode default — never one
  color meant to work unmodified in both themes. Picked `#b3261e` for
  light paper and `#ff6b6b` for dark sheet, confirmed legible in both via
  live screenshot.
- For the text-field/inline case, the error widget reuses the SAME
  `seg.resultEl` field every other inline result kind already shares
  (not a new `seg.resultErrorEl`) — a segment only ever shows one result
  widget at a time, and `createTextMathField()`'s `edit` handler already
  clears `seg.resultEl` generically, so no inline-specific cleanup code
  was needed at all.
- **Found, not fixed (flagged to manager)**: `createProgramField()`'s own
  `edit` handler has never cleared a stale `progLine.resultMatrixEl` (or
  now `resultErrorEl`) — unlike `convertToMath()`'s handler, it only
  calls `completionOnFieldEdited()`. A program block that shows a matrix
  or error result and then gets edited keeps the stale widget forever.
  Pre-existing gap, out of scope for this task (which only touched the
  three named silent catches), and fixing it for errors alone would
  leave the identical matrix-result version unaddressed — needs its own
  decision.

See [[feedback_live_verification]] for the live-verification gotcha
this task hit (building a named matrix test fixture can't go through
`insertChar("[")`).
