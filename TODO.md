# TODO

Running backlog of requested features, tracked by the manager session
so a new session can pick up immediately without re-reading the whole
conversation history. Update status here as items move; once something
is actually done and verified, its details belong in `PROGRESS.md`, not
here — this file should only ever describe what's *not* done yet, plus
enough design context that whoever picks an item up next doesn't have
to re-derive decisions already made.

Last updated: 2026-12-05. `PageUp`/`PageDown` navigation, subscript-
based compound names (`K_A`, `F_1`), the inline/unnamed matrix
literal (`2*[k,-k;-k,k]=`), and the `F2` clickable insertion menu all
shipped — see `PROGRESS.md`. `odesolve` Phase 1 (numerical ODE
solving) is in progress; `## Open` below otherwise holds only
already-shipped items' documented out-of-scope boundaries, nothing
else genuinely pending. Physical units Phase 2, the text-field line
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
its keyboard equivalent already calls) — see `PROGRESS.md`. A second
item, also 2026-12-05: higher-order differential equations
(`odesolve`), split into two phases — Phase 1 (numerical, any order) is
designed below and currently being implemented; Phase 2 (symbolic
closed-form, order ≤2, linear constant-coefficient) is designed but
deliberately deferred until Phase 1 ships and is verified, to keep each
delegation reviewable.

## Open

- **`odesolve` — higher-order differential equations.**
  User-requested 2026-12-05 ("incorporate higher order differential
  equations"), scoped via two rounds of clarifying questions: (1) full
  general-purpose symbolic ODE solving isn't buildable as a scoped
  feature (it's a whole new CAS capability), so the split is
  **numerical IVP solving for any order/any form** (general fallback)
  plus **symbolic closed-form for linear constant-coefficient ODEs**
  (a bounded, well-known algorithm — characteristic equation +
  undetermined coefficients — covering the common textbook/engineering
  case); (2) result display is **a formula when symbolic, a plotted
  curve when numerical** (each shown the way that kind of answer
  already looks elsewhere in the app, not a new, third result style).

  **Syntax (decided, not to be redesigned by the subagent):**
  `odesolve(rhsEquation, y, x, ics, xn)` — mirrors `solve(expr, x)`'s
  existing convention of capturing raw, unevaluated argument text via
  `captureRawArg()` (see `parseSolveCall()`, ~line 2827) and passing
  bare identifier tokens for which letter means what:
  - `rhsEquation`: raw text containing exactly one top-level `=`. The
    LHS must be exactly the `y`-named identifier followed by some
    number of literal primes (`y`, `y'`, `y''`, ...) — a plain
    string-level check (trim whitespace/braces, compare against the
    `y` argument's own name plus a run of primes), not real parsing.
    The number of primes on the LHS is the ODE's order `n`. The RHS is
    an arbitrary expression in `x` and in `y`/`y'`/.../`y^(n-1)` (the
    unknown function and its lower derivatives, each used as an
    ordinary sub-expression, exactly the way `f(x, y, y')` reads in any
    ODE textbook).
  - `y`: a bare identifier token naming the unknown function (same
    "capture raw, check it's a single identifier" convention
    `parseSolveCall()` already uses for its own `x` argument).
  - `x`: a bare identifier token naming the independent variable.
  - `ics`: a matrix/row-vector value `[x0, y0, y0', ..., y0^(n-1)]` —
    length must be exactly `n+1` (the starting point plus one value
    per derivative order up to `n-1`); a mismatch against the LHS's
    own prime count is a clear, named error, not a silent
    misalignment.
  - `xn`: the upper integration bound (a plain number/expression) —
    required because the numerical path always needs a solving range
    to produce a curve; `xn <= x0` is a clear error.

  **Phase 1 (numerical, any order, any form) — ready to delegate:**
  - **Reuse `evaluateLatex()` for the RHS with zero new expression
    grammar**: before evaluating the RHS at each integration step,
    textually substitute each of `y`, `y'`, ..., `y^(n-1)` (in the RHS
    text) for fresh, collision-checked internal placeholder identifier
    names bound to that step's current numeric state in `vars`, then
    call the EXISTING `evaluateLatex(rhsWithPlaceholders, vars, funcs)`
    exactly as any other expression — `f(x, y, y')` becomes an
    ordinary expression the current grammar already fully understands
    (trig, built-ins, arithmetic, ...) once `y`/`y'` are swapped for
    plain bound variables. Don't build a second expression parser for
    this.
  - **Classic state-space reduction, order-agnostic by construction**:
    state vector `Y = [y, y', ..., y^(n-1)]`; `dY[i]/dx = Y[i+1]` for
    `i < n-1`, and `dY[n-1]/dx = RHS(x, Y[0..n-1])` (the one equation
    the user actually typed). Integrate from `x0` to `xn` with
    standard RK4, same fixed-step-count convention `renderGraph()`'s
    own `GRAPH_SAMPLES` already establishes (reuse that scale/pattern,
    doesn't need to match it exactly). A step where the RHS evaluates
    to non-finite (NaN/Infinity — division by zero, an undefined
    reference, ...) should leave a gap in the resulting curve, the
    same convention `renderGraph()` already uses for an unplottable
    point, not abort the whole result.
  - **Dispatch and rendering — mirrors the existing `isMatrixValue`/
    `isQuantityValue` tagged-return-value pattern in
    `evaluateAndAppend()` (~line 5354), not the separate derivative/
    integral line-trigger mechanism** (that one bypasses
    `evaluateLatex()` entirely via `matchDerivativeTrigger()`/
    `matchIntegralTrigger()` — wrong shape here, since `odesolve(...)`
    is an ordinary function call like `solve`, not a whole-line
    prefix). Add `odesolve` as a new `parseAtom()` case (same
    recognition style as `parseSolveCall()`), returning a new tagged
    value shape (e.g. `{__odeCurve: true, points: [[x,y], ...]}`).
    `evaluateAndAppend()`/`evaluateAndAppendInline()` need a new
    `isOdeCurveValue(result)` check and a new `appendCurveResult(line,
    points)` / `appendCurveResultInline(seg, points)` pair, structurally
    parallel to `appendMatrixResult()`/`appendQuantityResult()`.
  - **Curve rendering reuses `renderGraph()`'s own SVG approach**
    (~line 6816 — plain `<svg>`/`<polyline>`, no canvas, no plotting
    library, monochrome `currentColor` styling) with one difference:
    `renderGraph()`'s x-domain is the fixed `[-10,10]` `GRAPH_DOMAIN`
    constant with only the y-axis auto-scaled; this curve's x-domain is
    `[x0, xn]` from the call's own arguments, so BOTH axes need
    auto-scaling (same auto-scale-with-10%-padding logic already used
    for the y-axis, just applied to x too). A run of consecutive
    plottable points is one `<polyline>`; a gap (a non-finite step)
    ends the current one and starts a new one, identical convention to
    `renderGraph()`'s own segment-flushing loop.
  - **First empirical step, before writing the LHS/order-detection
    check**: verify what MathQuill actually emits for a typed `'`
    (confirm via a throwaway `MQ.MathField`, the same empirical-first
    discipline every other grammar addition in this file follows —
    don't assume it's a literal apostrophe or guess `\prime` from the
    LaTeX spec). Design the LHS prime-counting check around whatever
    it actually emits.
  - Live-verify per `livesheet-live-verify`: a 1st-order case (sanity
    check against the trivial, hand-checkable `y'=y`, `y(0)=1` →
    `e^x`-shaped growth), a 2nd-order case matching Phase 2's own
    worked example below (so both phases can later be cross-checked
    against the same problem), a 3rd-order (or higher) case to prove
    the order-agnostic reduction genuinely isn't capped at 2, an
    order/`ics`-length mismatch error, an `xn <= x0` error, and a case
    with a genuine mid-range singularity showing a real gap in the
    curve rather than a crash or a silently wrong connected line.

  **Phase 2 (symbolic closed-form, linear constant-coefficient, order
  ≤2) — designed, deliberately NOT yet delegated** (do this only after
  Phase 1 ships and is independently re-verified — keeps each
  delegation's diff reviewable, and Phase 2 can reuse Phase 1's
  `rhsEquation`/`y`/`x` argument-parsing groundwork once it exists):
  - Detect "linear, constant-coefficient, order ≤2" from the SAME
    `rhsEquation` shape Phase 1 already parses — rewritten as
    `a*y'' + b*y' + c*y = f(x)` (order 1 is the `a=0` special case).
    `a`/`b`/`c` must be plain numbers (not expressions involving `x`
    or `y`) and the equation must be linear in `y`/`y'`/`y''` (no
    `y*y'`, `y^2`, etc.) — anything failing either check is NOT a
    silent wrong answer; it's where Phase 2 explicitly declines and
    Phase 1's numerical path is used instead. This is the ONE place
    the two phases need to cooperate: `odesolve` tries the Phase-2
    symbolic path first, and only falls back to Phase 1's numerical
    integration when Phase 2's own linearity/constant-coefficient
    check fails — a real two-tier dispatch, not two unrelated
    functions.
  - **Characteristic equation**: roots of `a*r^2+b*r+c=0` via the
    quadratic formula (order ≤2 means this never needs a general
    polynomial root-finder — deliberately staying under that
    threshold; see this same file's common-CAS-functions item for why
    general polynomial root-finding was previously scoped OUT
    entirely). Three cases by discriminant sign: distinct real roots
    (`y_h = C1 e^{r_1 x} + C2 e^{r_2 x}`), repeated real root
    (`y_h = (C1+C2 x) e^{rx}`), complex conjugate pair `α±βi`
    (`y_h = e^{αx}(C1\cos(βx)+C2\sin(βx))`) — complex arithmetic is
    used only INTERNALLY to get here (this project excludes complex
    numbers as a user-facing value type project-wide — see
    `matchIdentifierAt()`'s own note — but a real sinusoidal solution
    derived FROM an internal complex-root computation is not a
    complex-numbered result, the same way this project's own
    `eigenvals()` restriction to symmetric matrices sidesteps a
    similar boundary rather than crossing it).
  - **Particular solution via undetermined coefficients**, for `f(x)`
    recognized as one of: a polynomial, `e^{kx}`, `\cos(kx)`/`\sin(kx)`,
    or a product of these — WITH the resonance case (multiply the
    assumed form by `x` once, or twice for a double root, whenever it
    already overlaps a homogeneous-solution term). This is the single
    most delicate piece of Phase 2 — budget real test coverage for the
    resonance case specifically, it's the easiest part to get subtly
    wrong.
  - Apply the initial conditions (`ics`, same shape Phase 1 uses) to
    solve for `C1`/`C2` — a plain 2×2 (or 1×1, for order 1) linear
    system, solvable directly without pulling in
    `gaussianSolveSystem()`'s general machinery.
  - Render the final `y_h+y_p` tree via `appendFormulaResult()`,
    reusing the EXACT same symbolic-tree rendering
    (`treeToLatex()`/`simplifyTree()`) the derivative/integral feature
    already built — same node shapes, no new tree-rendering code.
  - Worked cross-check example for live verification once built:
    `y''+y=0`, `y(0)=1`, `y'(0)=0` → `y=\cos(x)` (closed form) should
    match Phase 1's numerical curve for the same problem closely over
    a reasonable range, within ordinary RK4 floating-point tolerance.

- **General SI-prefix system for physical units — shipped 2026-11-30
  (see `PROGRESS.md`).** `n`/`u`-or-`\mu`/`m`/`c`/`k`/`M`/`G` now
  compose with almost any existing unit (`kN`, `kPa`, `MHz`, `ns`,
  `uF`/`µF`, ...), fixing the `kN` gap the user hit live. Only the
  always-out-of-scope items below remain:
  - Composing a prefix with `\Omega` (`k\Omega`, kiloohm) — Ω is a
    Greek-command token, not a plain ASCII letter, and needs different
    matching than every other base; deliberately deferred, not
    silently handled.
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
  shipped 2026-11-29), and `normpdf(x)`/`normcdf(x)` for the STANDARD
  normal distribution (phase 3, shipped 2026-11-29 — exact closed form
  for `normpdf`, the Abramowitz & Stegun 7.1.26 public-domain `erf`
  approximation for `normcdf`). Only the items below (never phased —
  explicitly bigger, standalone features) remain:
    - Continuous probability distributions needing the real Gamma
      function (chi-squared, Student's t, F, Beta, Gamma distributions)
      — the Gamma function itself has a well-established public-domain
      numerical approximation (the Lanczos approximation, published by
      Cornelius Lanczos in a 1964 SIAM J. Numer. Anal. paper — the
      *formula/coefficients* are the reusable public artifact here, not
      any particular MIT-licensed npm package implementing it; several
      exist — `gamma.js`, `@qubyte/gamma`, `mathjs`'s `lgamma` — but per
      this project's IP policy, write the coefficients fresh from the
      published formula, don't copy any of those files), but that's a
      whole new category of special-function machinery this project
      has no precedent for — a standalone design decision, not a
      drive-by addition to a stats phase.
    - A general `normcdf(x, mu, sigma)` taking distribution parameters
      (rather than requiring the caller to pre-standardize `z`
      themselves) was left as an easy, still-unstarted follow-on to the
      standard-normal form shipped above — not done, not required by
      the item above.
    - `sum(A)` — shipped 2026-11-29, a genuine gap in the original
      Phase 1/2 scoping (the user caught it live: `c:=[a,b]` then
      `sum(c)=` silently parsed as the undefined variables `s*u*m`
      rather than erroring usefully, since no `sum` builtin existed at
      all). Same single-collection shape as `mean`/`median`; unlike
      every sibling stat function, `sum([])` returns `0` rather than
      throwing (the fold identity, a deliberate, documented exception).
    - Hypothesis testing (t-tests, p-values, confidence intervals),
      random number generation (livesheet's evaluator has no concept of
      randomness/non-determinism anywhere today — a real product
      decision, not an implementation detail), and histograms/frequency
      tables (a *display* feature, not a scalar-returning function —
      doesn't fit this project's existing "function call returns a
      value" shape at all) are all out of scope, not silently assumed
      in by any of the above.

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
    note on deliberately excluding `i`/`j`), symbolic limits and Taylor
    series (both would be substantial new additions to the existing
    `differentiate()`/`integrate()` tree-based symbolic engine — a
    limit evaluator needs indeterminate-form handling (L'Hopital's
    rule etc.), a series expansion needs repeated-derivative
    bookkeping; both are real, interesting future features but belong
    in their own dedicated design pass, not folded into this one),
    general polynomial root-finding beyond the single-equation
    Newton's-method `solve(expr,x)` already has (finding ALL roots of
    a polynomial is a different, harder problem — Durand-Kerner, a
    companion-matrix-eigenvalue approach, etc. — and would anyway
    depend on `eigenvals` above existing first for the cleanest
    approach), and matching Maple's/Mathematica's full general-purpose
    symbolic-simplification engines (those ARE the deep, decades-built
    core of those specific products — not a gap to close, a different
    scale of product entirely).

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

