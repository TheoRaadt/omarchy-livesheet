# TODO

Running backlog of requested features, tracked by the manager session
so a new session can pick up immediately without re-reading the whole
conversation history. Update status here as items move; once something
is actually done and verified, its details belong in `PROGRESS.md`, not
here — this file should only ever describe what's *not* done yet, plus
enough design context that whoever picks an item up next doesn't have
to re-derive decisions already made.

Last updated: 2026-12-03 (multi-line copy, fixed for real this time —
see below — plus a new Open item: subscript-based compound names
`K_A`, fully scoped, not yet built). Physical units Phase 2, the text-field line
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
user-reported gap remains queued below: `PageUp`/`PageDown` doing
nothing useful (a separate `End`/`Home` gap, reported the same day,
is fixed too — see `PROGRESS.md`). Also shipped 2026-12-02, same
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
Nothing else is currently queued beyond the always-out-of-scope
notes and the known rough edges below.

## Open

- **An unnamed/inline matrix literal (e.g. `[k,-k;-k,k]*2=`, typed
  directly in an expression without naming it first) can't be used as
  a value at all.** User-reported 2026-12-02, resolved via a
  clarifying question: the user typed `[` directly (not preceded by
  `name:=`), so no real matrix grid was ever created — `"["` only
  converts a math line into the real matrix-entry widget when the
  field shows EXACTLY an identifier followed by `:=` so far (see the
  global keydown listener's own `e.key === "["` check); anywhere else,
  `[` just falls through to MathQuill's default literal-bracket
  typing. The user's actual underlying goal — a matrix built from
  variable cell values (`k`, `-k`, ...), then multiplied by a scalar —
  **already works today** when the matrix is named first (confirmed
  live: `A:=[k,-k;-k,k]` then `A*2=` correctly gives
  `[[10,-10],[-10,10]]` for `k=5`, no error). What's still a real,
  unimplemented gap: using a matrix literal directly inline, without
  binding it to a name first. This needs design before it's handed to
  `frontend`, not just a quick fix — the current matrix system is
  entirely a dedicated MathQuill grid widget tracked per-line
  (`line.rows`), not a LaTeX matrix environment `evaluateLatex()`
  parses from text; making `[...]` work mid-expression means either
  teaching `evaluateLatex()` a textual `\begin{bmatrix}...\end{bmatrix}`
  (or bracket/semicolon) grammar from scratch, or some other mechanism
  entirely — a real architectural decision, not an obvious extension
  of the existing named-matrix grid.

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

- **`PageUp`/`PageDown` don't do anything useful — now fully scoped,
  ready to delegate.** User-reported 2026-12-02; design pass done by
  the manager 2026-12-04 (checked the actual layout/scroll model
  first, not guessed):
  - **There's no custom scroll container to work around** — `#notebook`
    (src/notebook.html's `<div id="notebook">`) and `html, body` have
    no `overflow`/fixed `height` of their own, so the whole page just
    grows with content and scrolls via the browser's own default
    document scroll (`window`/`document.scrollingElement`). Nothing
    today manages scroll position at all — not even a `scrollIntoView`
    call anywhere in the file; focusing an off-screen field already
    relies entirely on the browser's native "scroll a newly-focused
    element into view" behavior. This means `window.scrollBy(...)` is
    the right, already-consistent mechanism — no competing scroll
    container to reconcile.
  - **Converges to standard editor behavior, no real product
    ambiguity to ask the user about**: `PageDown`/`PageUp` should
    scroll the viewport by about one screenful
    (`window.innerHeight`, or a slightly smaller fraction like ~85-90%
    to leave a little visual continuity between pages — a minor UX
    call, leave the exact fraction to whoever implements this) and
    then move focus to whichever line ends up nearest the top of the
    viewport afterward (iterate `lines`, compare each
    `line.el.getBoundingClientRect().top` against a small reference
    offset near 0 — account for `#notebook`'s own `padding: 40px 48px`
    — and call the existing generic `focusLine()` helper on the
    closest one), same as every standard text editor's PageUp/PageDown
    already works. Clamp at the document's first/last line exactly
    like the Shift+ArrowUp/Down selection feature already clamps at
    `lines.length` boundaries — `PageDown` past the last line lands on
    (stays on) the last line, not off the end of the document;
    `PageUp` before the first line lands on the first line.
  - **Must work identically regardless of what's focused** — a plain
    math line, inside a matrix cell, inside a program block, a
    graph's expression field, a text field's embedded math region —
    using the same generic "resolve which whole LINE this is"
    approach the multi-line-selection feature already established
    (`e.target.closest(".line")._line`, now reliable for every line
    type including matrix/graph containers after this same week's
    `_line`-stamping fix — see `PROGRESS.md`). Don't special-case
    PageUp/PageDown's meaning per line type the way plain `ArrowUp`/
    `ArrowDown` are repurposed for matrix-row-navigation — a "page" has
    no obvious equivalent per-cell meaning, so it should always mean
    "move by a whole screenful of LINES," full stop.
  - **Where the cursor lands within the newly-focused line**: just
    call `focusLine()`/the field's own default `.focus()` behavior,
    same as clicking a line or Tab already does — no need to force a
    specific End/Home-style cursor position.
  - **Interaction with the multi-line-selection feature**: a plain
    (unmodified) `PageUp`/`PageDown` should clear any active selection,
    same as every other non-extending key already does (the existing
    eager-clear check at the top of the document-level keydown
    listener already covers this for free, as long as PageUp/PageDown
    aren't added to its `selIsExtend`/`selIsCopy` exceptions). A
    `Shift+PageUp`/`Shift+PageDown` "extend selection by a page" is a
    natural follow-on but explicitly OUT of scope for this item —
    don't build it without being asked, this item is plain
    PageUp/PageDown navigation only, matching the original bug report.
  - Route to `frontend`. Still needs, as empirical/UX discovery (not
    yet done): the exact scroll-fraction constant, and live
    verification that landing-line detection is robust across every
    line type (a tall multi-row matrix, a graph, a heading, a program
    block) and at both document edges.

- **Multi-letter variable/matrix/function names, via a subscript
  (`K_A`), not bare concatenation.** User hit the single-letter-name
  limit 2026-12-03 (see the same-day `PROGRESS.md` entry) wanting a
  two-letter matrix name (`KA`). Scoped by the manager (not a quick
  fix — real grammar surface), then the user picked the direction via
  `AskUserQuestion`:
  - **Bare concatenation (`KA` as a literal two-letter name) is
    REJECTED, not just deferred** — it's a correctness trap, not a
    missing feature. `parseTerm()`'s implicit-multiplication lookahead
    already treats any two adjacent letters with no operator as
    `x*y` (the backbone of how every single-letter-heavy formula in
    this app already reads); if `matchIdentifierAt()` ever greedily
    matched multiple letters, defining `KA:=...` anywhere in a
    document would silently flip the meaning of `K` next to `A`
    ANYWHERE ELSE it occurs too — a silent, retroactive regression on
    existing documents, not an additive change. Do not implement this,
    even if asked again later without this context.
  - **Chosen direction: subscript names** (`K_A`, `F_1`, `v_\beta`,
    rendered with a real subscript) — matches how real engineering
    notation already disambiguates this (nobody writes `KA` on paper
    to mean one compound thing). The design work below is the
    manager's own scope-bounding pass (read the actual code first,
    not guessed) — treat it as non-negotiable constraints for whoever
    implements this, not open questions to re-litigate:
    1. **The `_` subscript is already claimed** by matrix indexing
       (`M_{i,j}`/`M_i`, `parseAtom()` ~line 3294 on), gated at
       evaluation time on the base identifier already being bound to
       a matrix (`"K_...: subscript indexing requires a matrix
       variable"` otherwise). Confirmed empirically this is genuinely
       free, unclaimed territory for a NEW compound name: today,
       typing `K_A:=5` does nothing useful at the definition site —
       `parseDefinitionLHS()` only ever matches ONE `matchIdentifierAt()`
       token (just "K"), so `rest` comes back as `"_A:=5"`, which
       every one of its 8 call sites (grep `parseDefinitionLHS(` to
       find them all — the `[` matrix-trigger gate, the function-vs-
       variable check, several others) already rejects as "not a
       recognized `:=`/`(` continuation." No existing behavior to
       preserve there.
    2. **The one change needed at definition sites**:
       `parseDefinitionLHS()` itself, and ONLY it — after matching the
       base token, optionally also consume a trailing `_` + subscript
       (confirm MathQuill's actual bare-vs-`{...}`-braced emission for
       a typed subscript here, the same empirical check the existing
       `M_{i,j}` comment already did for the indexing case — don't
       assume it's identical without checking), and return the
       COMBINED string (`"K_A"`) as `name`. Every one of the 8 call
       sites only ever inspects `rest`/treats `name` as an opaque
       string key already — none of them should need their own
       changes, but verify each one live rather than assuming.
    3. **The one change needed at use sites**: `parseAtom()`'s existing
       `_` branch (~3311) needs ONE new check inserted BEFORE its
       current "requires a matrix variable" error: if the combined
       `ident + "_" + <subscript text>` is already a registered key in
       `vars`/`funcs`, resolve it as that compound identifier instead.
       Falls through to today's exact indexing behavior, completely
       unchanged, whenever no such compound name is registered — zero
       regression risk to any existing `M_{i,j}` usage, since nothing
       produces a compound-named registry entry until this feature
       ships, and even then only for names someone actually defines.
    4. **Scope the subscript itself, for a NEW compound name
       specifically** (indexing's own subscript grammar is untouched
       and can stay broader): exactly one `matchIdentifierAt()` token
       (a single Latin letter or Greek command, e.g. `K_A`, `K_\beta`)
       or a non-negative integer literal (`F_1`, `F_2` — the common
       "indexed variable family" convention, Mathcad has this too, a
       natural bonus beyond the user's own literal example). Explicitly
       OUT of scope: a multi-letter word subscript (`K_max`), a nested
       subscript (`K_{A_1}`), and a negative/expression subscript for
       a NAME as opposed to an INDEX (where those already legitimately
       work and must keep working).
    5. **Compound names are flat, unrelated keys** in the same
       `vars`/`funcs` namespace single-letter names already use — `K`
       and `K_A` are two completely independent identifiers with no
       hierarchical relationship, same as `K` and `x` are today. Don't
       invent a "K has sub-members" model.
    6. **Applies uniformly to variables, matrices, AND function
       definitions** (`f_1(x):=...` too) for architectural consistency
       — all three already share `parseDefinitionLHS()`, so there's no
       principled reason to allow it for one and not the others.
  - Still needs, as real empirical/UX discovery (not yet done, leave
    to whoever implements this): confirming MathQuill's subscript
    LaTeX emission in the definition-typing context specifically (not
    just the already-confirmed indexing-RHS context), a full regression
    pass on every existing `M_{i,j}`/`M_i` indexing test, confirming
    autocomplete/inline-completion has no interaction (should be none —
    it only ever suggests built-in function names, never user-defined
    identifiers — but verify), and confirming a compound-named result
    displays correctly (should be automatic, since it's just a longer
    string key, but verify). Route to `frontend` once picked up.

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

