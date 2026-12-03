---
name: mathquill-end-home-parent-scoped
description: MathQuill's built-in plain End/Home keystroke only moves to the cursor's immediate parent block's edge, not the field's true root end/start — only visible once the cursor is nested (fraction/sqrt/exponent), and Ctrl-End/Ctrl-Home already target the true root
metadata:
  type: project
---

Fixed 2026-12-03 in `src/notebook.html`'s document-level capture-phase
`keydown` listener (the block right after the F1/help-overlay checks,
before the `mod` Ctrl+S/Ctrl+Q/Ctrl+L block).

**The trap**: MathQuill's own built-in keystroke handling for a plain
(unmodified) `"End"`/`"Home"` resolves to
`cursor.insAtRightEnd(i.parent)` / `insAtLeftEnd(i.parent)` (see
`mathquill.min.js`'s `keystroke()` switch) — the cursor's IMMEDIATE
PARENT block, not the field's outermost root block. For a flat
expression with no nested structure (`"1+2+3+4+5"`), the parent IS the
root block, so plain End/Home look correct — this is exactly why a
quick first test on a simple line can wrongly conclude "not
reproducible." The bug only shows once the cursor is inside ANY nested
sub-block — a fraction's numerator/denominator, a sqrt's radicand, an
exponent, a subscript — which is most real formulas a user actually
types. Confirmed live: typing `"1+23/4+5"`, moving the cursor into the
numerator between "2" and "3", then pressing End landed right after
the "3" (still inside the fraction), not after the "5" at the real end
of the line.

**Already-correct counterpart, worth checking before patching
anything**: `Ctrl-End`/`Ctrl-Home` are ALREADY bound to
`cursor.insAtRightEnd(n.root)`/`insAtLeftEnd(n.root)` in the same
keystroke switch — the true outermost root, by design. This is a real,
intentional MathQuill convention (plain End/Home = current sub-block,
Ctrl+End/Home = whole field), not an oversight to also fix. Confirming
this in the minified source (`grep -o 'case"End"[^}]\{0,600\}'
mathquill.min.js`) is what made it safe to leave Ctrl/Shift variants
completely untouched in the fix, rather than guessing whether they
needed patching too.

**The fix**: resolve the actual MathQuill field under the cursor via
the already-existing `resolveMathField(e.target)` helper (same one
Greek-letter insertion/the integral trigger/code-completion already
use — it transparently covers a plain math/graph line's field, a
matrix cell's own field, a program field, and a text-field line's
embedded math region, all for free, no per-line-type special-casing
needed), then call its public `.moveToRightEnd()`/`.moveToLeftEnd()`
API instead of letting MathQuill's default run. Those go through
`moveToDirEnd()`, which targets `this.__controller.root` — already
used elsewhere in this file (program-field/text-segment `"="`
handling) for the identical "jump to the true end of this field" need.
Guard the new branch on no modifier keys so Ctrl/Shift variants fall
through untouched to MathQuill's already-correct handling.

**Deliberately NOT fixed/changed**: `Shift-End`/`Shift-Home`
(selection) still select only within the current sub-block — same
scoping convention, not reported as broken, left alone. A plain
contenteditable line (pending/heading, or a text-field line's own
plain-text segment) isn't a MathQuill field at all —
`resolveMathField()` returns `null` there — so the browser's native,
already-correct Home/End handling runs completely unaffected for those
line types; confirmed live rather than assumed.

See [[mq-root-block-width-trap]] for another MathQuill-integration trap
in this same codebase caught by live verification rather than code
review.
