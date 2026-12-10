# TODO

Running backlog of requested features, tracked by the manager session
so a new session can pick up immediately without re-reading the whole
conversation history. Update status here as items move; once something
is actually done and verified, its details belong in `PROGRESS.md`, not
here — this file should only ever describe what's *not* done yet, plus
enough design context that whoever picks an item up next doesn't have
to re-derive decisions already made.

Last updated: 2026-12-09. Also shipped 2026-12-09 (see `PROGRESS.md`):
`zeros(n)`/`zeros(m,n)`/`eye(n)` matrix constructors (`eye` is a plain
alias onto the existing `identity(n)` implementation); spell check
(English + Dutch, both active at once) for headings and
text-field prose, via QtWebEngine's profile-level spellchecker — math/
matrix/program fields are untouched, nothing prose-like to check
there; and embedded image insertion (paste PNG/JPEG/GIF, or
`Ctrl+Shift+5` for a file picker), as a new atomic, non-editable line
type, with the image stored as base64 directly in the save file for
portability and also included in PDF/LaTeX export (a portable sibling
image file next to the `.tex`/`.pdf`, referenced via
`\includegraphics`). Both resolved via the user's own explicit
sign-off on the open product questions (insertion method, storage
format, export scope) before either was built, and both built as one
parallel two-agent batch against a data contract agreed ahead of time,
independently re-verified by the manager against the real compiled
app (`bin/test`'s 3 new image-export cases, a real `pdflatex` compile
confirmed via `pdfimages -list` to actually contain the image, and the
live-verified notebook.html half).

`PageUp`/`PageDown` navigation, subscript-
based compound names (`K_A`, `F_1`), the inline/unnamed matrix
literal (`2*[k,-k;-k,k]=`), the `F2` clickable insertion menu,
`odesolve` Phase 1 (numerical ODE solving, any order), a fix for
`Super+A` (select-all) not working (an Omarchy-level merged-modifier
chord, not a notebook.html bug), `odesolve` Phase 2 (symbolic
closed-form, linear constant-coefficient, order ≤2), mouse
click-and-drag selection across whole lines (a new trigger for the
existing, already line-type-agnostic Shift+Arrow selection/Ctrl+C-copy
machinery, not a new mechanism), and a fix for that same copy feature
leaking raw LaTeX macro names (`\ldots`, `\frac{}{}`, `\left(`/
`\right)`, Greek commands, ...) into the clipboard instead of readable
text (found by the user immediately after the drag-select feature
shipped, same day) are all shipped/fixed — see `PROGRESS.md`. Also
shipped 2026-12-06, all three run as one parallel batch (two
delegations plus one manager-done integration fix): **native save/load**
(`Ctrl+S` Save, `Ctrl+Shift+S` Export — relocated, `Ctrl+Shift+P` Open,
quit-time Save/Don't Save/Cancel prompt, `QSettings`-backed auto-load
of the last file, a brand-new round-trippable JSON format completely
separate from the existing LaTeX/PDF export path); **`Shift+Home`/
`Shift+End`** repurposed (user's own choice, asked directly) to jump to
the notebook's first/last line; and the **`Tab`/arrow-key navigation
gaps on a plain (non-matrix) math line** (no `Tab` handling at all
before, and plain `ArrowUp`/`ArrowDown` not stepping to the adjacent
line) are now fixed. All independently re-verified by the manager
against the real compiled app (CDP-dispatched key combos confirmed the
right `"livesheet:*"` string for each shortcut; physical `wtype`
keystrokes against a throwaway test instance confirmed the Save As/
Export/Open dialogs actually appear and a real save round-trips the
correct JSON to disk; the quit-confirmation dialog correctly appears
only when there are unsaved changes) — see `PROGRESS.md` for the full
writeup, including one found-and-fixed integration gap (the frontend
and backend halves, built in parallel, needed a small keydown-dispatch
change neither delegation had been explicitly asked to do) and one
harmless, since-documented redundancy (two independent, non-conflicting
dirty-tracking variables). `## Open` is now empty of ready-to-build
work — it holds only already-shipped items' documented out-of-scope
boundaries. Physical units Phase 2, the text-field line
type, statistical functions (both phases), common-CAS-functions (both
phases — `floor`/`ceil`/`round`/`mod`/`gcd`/`lcm`/`dot`/`cross`/`norm`/
`identity`/`rank`/`eigenvals`), the standard-normal `normpdf`/`normcdf`
Phase 3, and the pre-existing `=`-readback bug are all shipped/fixed —
see `PROGRESS.md` for all of it. The statistics backlog item (including
its Phase 3) and common-CAS-functions backlog item are now fully closed
except their always-out-of-scope items below (never phases to begin
with). A new `debugger` subagent was also added (`.claude/agents/
debugger.md`) for future bug/crash diagnosis, separate from `frontend`/
`backend`'s feature work. Also shipped 2026-11-30: a general SI-prefix
system for physical units (`kN`, `kPa`, `MHz`, `µF`, ...), a fix for
matrix/formula/quantity `"="` results wrapping onto a second line
instead of sitting beside the `"="`, and engineering notation (4
significant figures) as the standard display for physical-quantity
results specifically (not every number — that was a deliberate,
user-chosen scope boundary; see `PROGRESS.md`). Also shipped
2026-12-02: `row`/`col` added to the inline-completion candidate list
(a pre-existing rough edge, now closed), `Ctrl+Shift+1`/`2`/`3` as
a layout-independent alternative to the typed `"# "`/`"## "`/`"### "`
heading trigger (a user's keyboard layout doesn't produce `#` on
Shift+3 at all), real matrix×matrix multiplication via `*`
(scalar×matrix shipped 2026-11-25, but matrix×matrix was never
implemented and this was never tracked as a follow-on until a user
hit it live), matrix `+`/`-` (elementwise, same dimensions required)
plus matrix÷scalar, and visible error feedback for any failed `"="`
evaluation (previously silent everywhere, app-wide — see
`PROGRESS.md`). Scalar÷matrix, matrix÷matrix, and scalar±matrix
remain deliberately unsupported (no single standard mathematical
meaning). Also fixed 2026-12-02, same day: an ultrareview of the
visible-error-feedback change caught 4 regressions it introduced —
a valid range-variable definition's `"="` wrongly showed a parse
error, a program block's error/matrix-result widget was never
cleared on edit (closing the `createProgramField()` rough edge below
for good, not just the error case), a quantity-valued bare program
result wrongly showed "not finite", and two stale comments — all
fixed and independently re-verified, see `PROGRESS.md`. One new
user-reported gap was queued that day: `PageUp`/`PageDown` doing
nothing useful (since shipped 2026-12-04 — see `PROGRESS.md`; a
separate `End`/`Home` gap, reported the same day, was fixed too — see
`PROGRESS.md`). Also shipped 2026-12-02, same
day: matrix cells may now hold a unit-bearing quantity (e.g. `5kg`),
with `+`/`-`/scalar-or-matrix `*`/scalar `/` all correctly combining
units per-cell the same way plain scalar arithmetic already does
(mismatched units on `+`/`-` throw a clear error, same as the
existing dimension-mismatch errors) — `det`/`trace`/`rank`/`inverse`/
`eigenvals` deliberately still reject a matrix with unit-bearing
cells (a clear, named error, not silent NaN) rather than attempt a
dims-aware rewrite of each; `^T` (transpose) was already safe
unchanged, since it only reorders cells. The unnamed/inline matrix
literal item just below remains open and unrelated — that's about
typing `[...]` directly in an expression without naming it first, a
separate gap from unit support. Also fixed 2026-12-03: `End`/`Home`
only reached the edge of the cursor's current nested sub-block (a
fraction, sqrt, exponent, ...) instead of the true end/start of the
whole field — see `PROGRESS.md` for the full root-cause writeup. Also
shipped 2026-12-03: multi-line selection (`Shift+ArrowUp`/`ArrowDown`,
a visual highlight) and `Ctrl+C` copying the selected lines to the
REAL OS clipboard as readable text — user-reported ("can't copy
multiple items ... for debugging"), scoped via two clarifying
questions to whole-line selection and copy-OUT-only (no paste-back-in
into the document). Took two backend fixes, same day, to actually
reach the real OS clipboard: an `onPermissionRequested` grant fixed
`navigator.clipboard.writeText()` hanging forever in the real app
(it worked in headless Chromium, but QtWebEngine has no default
clipboard-write grant the way a browser tab does) — but that only
made the Promise resolve, not the write actually land, which a user
hit live. Re-routed through Qt's own `QClipboard`
(`Backend::setClipboardText()`, reached the same `"livesheet:..."`
fake-navigation way `exportLatex`/`exportPdf` already are) instead of
the web Clipboard API — independently re-verified by the manager with
genuine physical keystrokes (`wtype`), not just synthetic/CDP ones,
since the bug was specifically about whether a write reaches the real
OS clipboard. See `PROGRESS.md` for the full writeup, including why
the earlier permission-only fix *looked* like it worked in the
manager's own first verification pass (most likely a timing race, not
a real pass).
See `PROGRESS.md` for all of the above in full.
Also shipped 2026-12-05: the `F2` floating, clickable Mathcad-style
insertion menu (10 categories, every item reusing the exact function
its keyboard equivalent already calls), `odesolve` Phase 1
(numerical higher-order ODE solving, any order/any form, given initial
conditions, result shown as a plotted curve), `odesolve` Phase 2
(symbolic closed-form, linear constant-coefficient, order ≤2 — a
two-tier dispatch inside `parseOdesolveCall()` that tries the closed
form first and falls through to Phase 1's numerical path whenever it
doesn't apply), and a fix for `Super+A` (select-all) not working. See
`PROGRESS.md` for all of it.

## Open

- **Physical units — SI-prefix composition, shipped 2026-11-30, Ω
  composition shipped 2026-12-06 (see `PROGRESS.md`).**
  `n`/`u`-or-`\mu`/`m`/`c`/`k`/`M`/`G` now compose with almost any
  existing unit (`kN`, `kPa`, `MHz`, `ns`, `uF`/`µF`, `kΩ`, `µΩ`, ...),
  fixing the `kN` gap the user hit live. Only the always-out-of-scope
  items below remain:
  - Stacking two prefixes (`kkg`, `Mkm`) isn't SI-valid and isn't
    guarded against — it just computes a well-defined, if nonsensical,
    number, consistent with how this app treats other unusual-but-
    harmless combinations elsewhere.
  - Any SI prefix beyond the 7 shipped (`d`/`da`/`h`/`p`/`f`/`T`-as-
    prefix/etc.) — not scoped, not silently assumed in.

- **Statistical functions — all three phases shipped (see
  `PROGRESS.md`).** `mean`/`median`/`mode`/`min`/`max`/`range`/
  `variance`/`stdev`/`quantile`/`percentile`/`skewness`/`kurtosis`/
  postfix `n!`/`choose`/`permute`/`covariance`/`correlation` (phases 1-2,
  shipped 2026-11-29), `normpdf(x)`/`normcdf(x)` for the STANDARD
  normal distribution (phase 3, shipped 2026-11-29 — exact closed form
  for `normpdf`, the Abramowitz & Stegun 7.1.26 public-domain `erf`
  approximation for `normcdf`), and the general `normcdf(x, mu, sigma)`
  follow-on (shipped 2026-12-06 — `normpdf` stays standard-normal-only).
  Only the items below (never phased — explicitly bigger, standalone
  features) remain:
    - `sum(A)` — shipped 2026-11-29, a genuine gap in the original
      Phase 1/2 scoping (the user caught it live: `c:=[a,b]` then
      `sum(c)=` silently parsed as the undefined variables `s*u*m`
      rather than erroring usefully, since no `sum` builtin existed at
      all). Same single-collection shape as `mean`/`median`; unlike
      every sibling stat function, `sum([])` returns `0` rather than
      throwing (the fold identity, a deliberate, documented exception).
    - Hypothesis testing (t-tests, p-values, confidence intervals) is
      out of scope, not silently assumed in by any of the above.
    - **Random number generation — scoped (not built) 2026-12-06,
      research below; still needs the user's own call on (a)/(b)/(c).**
      Confirmed `Math.random()` is used NOWHERE in `src/notebook.html`
      today — genuinely zero precedent. The worry TODO.md used to name
      ("a real product decision, not an implementation detail") turned
      out to mostly dissolve on inspection: this app has NO live-
      recalculation/dependency-graph model at all — a `"="` result is
      computed ONCE, on demand, exactly when `"="` is typed (`insertChar()`'s
      `ch === "="` branch), and editing the field that produced it only
      clears the stale result widget (see the `edit:` handler's own
      comment on this) rather than recomputing anything — recomputation
      only happens if the user deletes and retypes `"="` on that exact
      line. So a `rand()` result would behave exactly like every other
      `"="` result already does (frozen until manually re-triggered on
      that line) — no new "a value silently changes when something
      unrelated elsewhere gets edited" risk gets introduced. What's left
      is genuinely the user's call, not an implementation detail:
      (a) seeded (reproducible) vs. plain unseeded `Math.random()` — a
      seed needs somewhere to live (`evaluateLatex()` is a pure function
      of `vars`/`funcs` today, no persistent/mutable state between
      calls exists to hang a seed on, so this isn't free); (b) function
      surface — `rand()` (uniform 0..1, Mathcad's own convention) vs.
      `random(a,b)` (uniform over a range) vs. both, and whether
      distribution-shaped generators (`randnorm(mu,sigma)`, now that the
      Gamma-family distributions exist) belong in the same pass or are
      their own later decision; (c) `rand()` would be this evaluator's
      first deliberately IMPURE builtin — every broadcast/range mechanic
      elsewhere assumes calling the same function on the same input
      twice gives the same answer, so calling `rand()` where a range
      broadcasts needs an explicit decision (N independent draws, almost
      certainly the only sensible reading, not one draw stamped across
      every element) rather than silently inheriting `broadcastUnary()`'s
      existing assumptions.
    - **Histograms/frequency tables — scoped (not built) 2026-12-06,
      research below; still needs the user's own call on (a)/(b)/(c).**
      Confirmed by reading `renderGraph()` (the existing "graph" line
      type's renderer): its whole model is "sample a continuous scalar
      FUNCTION y=f(x) over a fixed domain, connect the points" — it has
      no concept of taking a raw COLLECTION of data values and bucketing
      it; there's no "x" to sweep over at all for a histogram. So this
      can't be bolted onto the graph line type's existing sampling loop,
      but it's not obviously a *new line type* either (this project's
      architecture names a specific closed list — pending/heading/math/
      matrix/graph/program — see CLAUDE.md's own "Frontend" description):
      `renderGraph()` already has a `detectGraphMode()` that branches
      between 2D/3D based on the typed expression's own shape, and that
      same branch point could plausibly grow a third histogram mode
      (detect "this expression is collection-valued, not a function of
      x" and bucket-and-bar instead of sample-and-curve) reusing the
      graph line's existing UI chrome (field, label area, SVG canvas)
      — a real, concrete alternative to a wholly new line type that
      TODO.md's old one-line "doesn't fit this shape" phrasing left
      unexplored. Open for the user: (a) new mode of the existing graph
      line type vs. a genuinely new (sixth) line type; (b) bin-count
      convention (fixed count, Sturges' rule, or a user-supplied second
      argument); (c) whether it needs its own named trigger syntax at
      all, or whether `detectGraphMode()` can infer "this is a histogram"
      from the expression shape alone, the same way it already infers
      2D-vs-3D with no separate syntax today.

- **Common CAS functions from Mathcad/Maple/Wolfram — both phases
  shipped 2026-11-29 (see `PROGRESS.md`).** `floor`/`ceil`/`round`/
  `mod`/`gcd`/`lcm`/`dot`/`cross`/`norm`/`identity`/`rank`/`eigenvals`
  are all implemented (`eigenvals` deliberately restricted to symmetric
  matrices only — a non-symmetric real matrix can have genuinely
  complex eigenvalues, which would collide with this project's standing
  exclusion of complex numbers; a real QR-based general-matrix version
  would need to lift that exclusion first, a separate decision, not
  assumed here). Only the always-out-of-scope items below remain:
  - **Explicitly out of scope** (either too niche/domain-specific for
    a lean engineering notebook, or requires fundamentally new
    subsystems this project has deliberately never built): Bessel
    functions, wavelet transforms, Fourier transforms, finance
    functions, curve fitting/regression, full differential-equation
    solvers, string functions, date/time functions, complex numbers
    (already excluded project-wide — see `matchIdentifierAt()`'s own
    note on deliberately excluding `i`/`j`), and matching Maple's/
    Mathematica's full general-purpose symbolic-simplification engines
    (those ARE the deep, decades-built core of those specific products
    — not a gap to close, a different scale of product entirely).
  - **Symbolic limits and Taylor series — scoped (not built)
    2026-12-06, research below; still needs the user's own call on the
    ordering question at the end.** Read `differentiate()`/
    `integrate()`/`simplifyTree()`/`treeToLatex()` directly (~line
    5680-6050): the symbolic engine is a small, deliberately-narrow
    hand-rolled tree walker — `differentiate()` only knows
    `sin`/`cos`/`tan`/`exp`/`ln`/`log` (nothing from this project's own
    newer builtins — no `asin`/`sinh`, no `gamma`/`normcdf`/any stat
    function — has a differentiation rule at all); `integrate()` is
    narrower still (`sin`/`cos`/`exp` only, explicitly rejects
    `tan`/`ln`/`log`, and only for a strictly LINEAR composition
    `a*x+b`, not a general one). `limit(expr, x, a)`'s mechanically
    easy 90% (a limit that isn't indeterminate at the point) needs ZERO
    new symbolic machinery — it's just "substitute `x=a` into the
    EXISTING numeric `evaluateLatex()`". The genuinely "substantial"
    10% is specifically the INDETERMINATE-form cases (`0/0`, `∞/∞`,
    `0·∞`, `∞-∞`, `1^∞`, `0^0`) needing real new work: detecting that a
    substitution actually landed on an indeterminate form (not just
    "evaluation threw" — `0/0` may come back as a JS exception, `NaN`,
    or `Infinity` depending on the expression's exact shape, and
    telling those apart from a genuine "limit does not exist" needs
    deliberate design, not an assumption), then repeatedly
    differentiating numerator/denominator via the EXISTING
    `differentiate()` and retrying (L'Hopital), bounded by an iteration
    cap — a one-sided (`x→a⁻`/`x→a⁺`) limit isn't naturally expressible
    in a single `limit(expr,x,a)` call shape either; reporting a
    two-sided mismatch as a clear "limit does not exist" error (this
    project's existing visible-error-feedback convention) is the
    natural choice there, not a real fork. `series(expr, x, a, n)`
    (Taylor series, degree `n`, around `x=a`) is actually the MORE
    mechanically straightforward of the two — no indeterminate-form
    problem at all, just `n` repeated calls to the EXISTING
    `differentiate()`, each evaluated at `x=a` (the same already-solved
    substitution the easy limit case needs), assembled into
    `Σ f⁽ᵏ⁾(a)/k! · (x-a)^k` as a new tree and rendered via the
    EXISTING `treeToLatex()`. Its own real limitation: since
    `differentiate()` only covers `sin`/`cos`/`tan`/`exp`/`ln`/`log`,
    `series()` would throw "don't know how to differentiate X" on
    anything built from this evaluator's own newer function vocabulary
    — worth stating as an honest limitation up front, not discovered
    as a surprise mid-build. Real decision for the user: build
    `limit`/`series` as thin layers on `differentiate()` exactly as
    narrow as it is today (same honest "small function vocabulary"
    limitation this project already has, just inherited rather than
    worsened) vs. first broadening `differentiate()` itself to cover
    more of this evaluator's growing builtin list before building
    `limit`/`series` on top of a wider base — a real ordering decision,
    not an implementation detail.
  - **General polynomial root-finding — the real-roots-only version
    shipped 2026-12-06 as `roots(expr,x,a,b)` (see `PROGRESS.md`); the
    FULL general (complex-inclusive) version remains explicitly out of
    scope.** `roots(expr,x,a,b)` finds every REAL root of `expr` (as a
    function of `x`, the same generality `solve(expr,x)` already has —
    any expression, not literally restricted to polynomials) within the
    closed interval `[a,b]`, via sign-change bracketing across
    `ROOTS_SAMPLES=2000` evenly-spaced samples + bisection refinement
    (not Newton's method — a verified sign-change bracket is bisection's
    own ideal case). This stays entirely real-valued and needed no new
    numeric machinery beyond what `solve(expr,x)`'s own `newtonSolve()`
    already established as a pattern. The full general version — finding
    EVERY root, including complex ones, of an arbitrary polynomial —
    remains blocked behind a bigger, project-wide decision than this
    scoped-down version needed: both plausible algorithms for it
    (Durand-Kerner directly, or a general QR-based eigenvalue solver via
    a polynomial's non-symmetric companion matrix, since the existing
    `eigenvalsOf()` only supports symmetric matrices) inherently operate
    in the complex plane, which collides with this project's own
    deliberate, project-wide complex-number exclusion. Lifting that
    exclusion entirely is a separate, much bigger decision than anything
    `roots(expr,x,a,b)` itself needed, and remains unmade.

## Known rough edges (not queued, revisit only if real use asks for them)

- A `for`'s collection field only accepts a reference to an
  already-defined range variable (`i:=1..3` then `for x in i`) — an
  inline range literal typed directly into the field (`for x in
  1..10`) fails with an unhelpful "trailing input" error, since
  `evaluateLatex()` has no range-literal handling at all (only
  `collectDefinitions()`'s `parseRangeDefinition()` does). Pre-existing,
  found while verifying a prior session's nesting-cap lift.
- A structure that's been typed into at all still can't be one-shot
  deleted via Backspace — intentional safety scope (see `PROGRESS.md`),
  not a gap.
- An unnamed matrix built via the bare `[` shortcut (the structured
  grid widget, Mathcad's own pre-existing matrix-entry convention)
  can't be extended with `+`/`-` another matrix on the SAME line —
  typing an operator while still focused in its trailing cell just
  inserts it into that cell's own value instead of exiting the matrix
  (found/confirmed live 2026-12-10, see `PROGRESS.md`'s same-dated
  entry for the exact repro). Deliberately left unfixed: whether
  typing an operator at the trailing cell's edge should auto-exit the
  matrix is a genuine, ambiguous product decision (a cell's own value
  can legitimately BE an arithmetic expression like `2+3`, so the
  keystroke alone can't say which the user means) — not a technical
  gap with an obvious narrow fix. The two already-working ways to
  combine two matrices remain: name both and combine via a third line,
  or use the inline-literal syntax (`[1,2;3,4]+[5,6;7,8]`) mid-
  expression — which itself can't be the very FIRST thing typed on a
  line either, since a bare leading `[` is already claimed by the grid
  shortcut. If this comes up again from real use, the open question to
  resolve first is specifically: should the grid widget offer an
  explicit "convert to inline-literal text and keep typing" gesture
  (e.g. on Tab/Right-arrow exit, if an operator follows), rather than
  guessing intent from a bare `+`/`-` keystroke.

