---
name: f2-insertion-menu
description: F2 floating clickable insertion menu (10 categories) — reuse map, pending-line fallback generalization, program/text-field insertChar gap found, inline-literal-on-empty-line nuance
metadata:
  type: project
---

Shipped 2026-12-05: `F2` opens a floating (`position: fixed`, own
border/shadow, never shrinks `#notebook`'s width), independently-
toggleable clickable menu covering every construct the keyboard
shortcuts already reach — TODO.md's fully-resolved "F2" design,
implemented, not redesigned. `F1` and `F2` have no forced mutual
exclusion; `Esc` closes F2 first if both are open.

**Reuse map (no new insertion logic anywhere):**
- Line-type items (headings, matrix, graph, text field, program block)
  → `f2NewLine(buildFn)` creates a fresh line via `insertLineAfter()`/
  `createPendingLine()`, then calls `convertToHeading`/`convertToMatrix`/
  `convertToGraph`/`convertToText`/`convertToProgram` directly — never
  touches whatever line was focused when the item was clicked.
- The six characters `insertChar()` special-cases (`:` `;` `\` `|` `$`
  `#` `=`) → `f2SpecialChar()`, which replicates the keydown listener's
  REAL per-context dispatch (plain math/graph line via `insertChar()`
  directly; program field and text-math-field via the same
  `insertChar({mathField: field}, ch)` synthetic-wrapper pattern those
  contexts already use; matrix cell is a deliberate no-op, matching the
  keyboard exactly).
- Everything else (function-name templates, Greek letters, fraction,
  factorial, `^T`/`^-1`, derivative/integral templates) → generic
  `f2ResolveField()` (wraps `resolveMathField()` plus a pending-line
  fallback) + `field.typedText()`/`field.cmd()`.
- Comparisons (`<` `>` `=` `\leq` `\geq` `\neq`) → gated on
  `resolveProgramField(activeElement).role === "cond"` only — never
  fires outside a for/while/if condition field, by design (avoids
  colliding with the unrelated "= evaluate" trigger).
- `for`/`while`/`if`/`break`/`continue`/`return` → gated on
  `resolveProgramField(activeElement)`, calling `insertStructural()`/
  `insertKeywordStatement()` directly, exactly like Ctrl+Shift+R/W/N/
  B/T/E.

**Design-note correction found while implementing** (see
[[frontend-agent-lessons]] 2026-12-05 entry for the full writeup): the
manager's note that `;`/`\`/`|`/`$`/`#` "aren't supported outside a
plain top-level math line" is only true for a matrix cell — a program
field and a text-field's embedded math region already support all five
via the same `insertChar({mathField: ...}, ch)` wrapper. `f2SpecialChar()`
implements the real three-way dispatch, not the narrower two-way one
the design note described.

**Generalized finding, not Greek-letter-specific**: every cursor-level
F2 action (not just Greek letters) needs the "fresh pending line has no
MathQuill field yet" fallback, because a menu click — unlike a real
keystroke — never goes through the browser's buffered-text-then-replay
path a pending line's own `input` listener depends on. Implemented once
as shared `f2ResolveField()`/`f2PendingLineAt()` helpers, reused by
every generic action plus duplicated inline inside `f2SpecialChar()`.

**Known, deliberate nuance (not a bug, flagged to the manager)**: the
"Inline literal [...]" button, clicked on a genuinely empty pending
line, inserts `\left[\right]` into a new MATH line — diverging from
what a real `"["` keystroke does there (triggers `convertToMatrix()`'s
grid widget instead, since `wirePendingInput()`'s own `"["` check wins
at that exact starting state). Mid-expression, the button behaves
identically to typing `"["` by hand. Not fixed: arguably more correct
for the button's own stated purpose (a value literal, distinct from
the separate "Insert matrix" button).

Live-verified via the DevTools-Protocol CDP fallback (claude-in-chrome
wasn't connected this session) — one representative item from every
one of the 10 categories, plus: cursor-level click inserts into the
currently-focused line (not a new one); line-type click on a line WITH
content never touches it, creates a fresh line instead; `#notebook`'s
own width is provably unchanged (`getBoundingClientRect()`) before/
during/after F2 is open; F1+F2 open independently with no interference;
clicking with nothing focused at all correctly no-ops for cursor-level
items and still creates a line for line-type items; `bin/build`/
`bin/test` both still pass (7/7).
