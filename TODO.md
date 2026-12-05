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
literal (`2*[k,-k;-k,k]=`), the `F2` clickable insertion menu,
`odesolve` Phase 1 (numerical ODE solving, any order), a fix for
`Super+A` (select-all) not working (an Omarchy-level merged-modifier
chord, not a notebook.html bug), and `odesolve` Phase 2 (symbolic
closed-form, linear constant-coefficient, order ≤2) are all
shipped/fixed, independently re-verified — see `PROGRESS.md`. The only
genuinely open item now is asking to save before quitting on unsaved
work (below — needs a product-fork question resolved before
delegating, since this app currently has no save/load mechanism at
all, only export). `## Open` otherwise holds only already-shipped
items' documented out-of-scope boundaries. Physical units Phase 2, the text-field line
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

- **Ask to save before quitting on unsaved work.** User-requested
  2026-12-05 ("add to TODO.md the action to ask for saving when
  quiting"). This REVERSES a prior explicit scope decision (README.md's
  own "Notes" section currently says this app skips "the
  quit-confirmation-on-unsaved-work convention for now... a single-user
  tool, not a published app, so keeping scope down took priority") — on
  REVISITING, not a self-contradiction to leave both saying different
  things once this is actually built.
  - **Real open fork, not yet resolved — needs an `AskUserQuestion`
    before delegating, per this project's own scope-bounding
    convention**: this app currently has **no save/load mechanism for
    the notebook's own content at all**. `Ctrl+S` (`Main.qml`'s
    `onNavigationRequested`, `"livesheet:export"`) opens the
    LaTeX/PDF **export** dialog (`Backend`'s existing export path) —
    one-way, not a round-trippable save format; there is no "Save As"/
    "Open" for a livesheet document, and `Ctrl+Q` (`"livesheet:quit"`)
    currently calls `Qt.quit()` immediately with no check of any kind.
    So "ask to save on quit" needs ONE of these first, genuinely
    different in scope:
    1. **Prompt to export** (LaTeX/PDF) if there's unexported/changed
       content since the last export — reuses the existing `Backend`
       export path as-is, no new file format; "unsaved" means
       "changed since last export."
    2. **Build an actual native save/load file format first** (e.g. a
       JSON dump of `lines`/each line's own state, loaded back into
       the same in-memory model on open) — a materially bigger feature
       (a new `Backend` method, a file-open flow, a document-dirty-
       tracking mechanism), THEN prompt on quit against THAT.
  - Either way needs a dirty-tracking mechanism (something currently
    absent) — the notebook has no concept of "modified since X" at
    all right now; every line-mutating function in `notebook.html`
    would need to flip a flag (or an initial/current light-weight
    content hash comparison), checked only at the `"livesheet:quit"`
    branch in `Main.qml`'s `onNavigationRequested`, which is also
    where a confirmation `Dialog` (same pattern as the existing export
    dialog) would show/gate the actual `Qt.quit()` call.
  - Routing: whichever option is chosen, this spans both domains — the
    dirty-flag/content-hash tracking lives in `src/notebook.html`
    (frontend), the confirmation dialog and gating the real quit call
    lives in `src/Main.qml`/`src/backend.cpp` (backend) — likely two
    coordinated delegations (frontend exposes a `document.title`-style
    "is dirty" signal the QML side can read, the way `Theme`'s live
    accent reading already bridges Qt→web; backend adds the dialog and
    gates `Qt.quit()`), not a single one.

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

