# TODO

Running backlog of requested features, tracked by the manager session
so a new session can pick up immediately without re-reading the whole
conversation history. Update status here as items move; once something
is actually done and verified, its details belong in `PROGRESS.md`, not
here — this file should only ever describe what's *not* done yet, plus
enough design context that whoever picks an item up next doesn't have
to re-derive decisions already made.

Last updated: 2026-11-29. Physical units Phase 2 and the text-field
line type shipped 2026-11-27; statistical functions Phase 1 AND Phase 2,
then common-CAS-functions Phase 1 (`floor`/`ceil`/`round`/`mod`/`gcd`/
`lcm`/`dot`/`cross`/`norm`/`identity`), all shipped 2026-11-29 — see
`PROGRESS.md` for all of it. The statistics backlog item is now fully
closed except its explicitly-out-of-scope items (never phased work to
begin with). Common-CAS-functions Phase 2 (`rank`/`eigenvals`) remains
queued below. One real correctness bug was found while verifying the
text-field feature (pre-existing, unrelated to it) and is also queued.

## Open

- **A variable's value reads back wrong if its defining line was ever
  evaluated with `=` before being referenced** — pre-existing,
  evaluator-core, independently confirmed by the manager against the
  last-committed build (not introduced by this session's work).
  Repro: line 1 `x:=5` then `=` (a normal sanity-check) makes the
  field's own `.latex()` literally `x:=5=5`; line 2 `x+1=` then reads
  `x` as `1`, giving `x+1=2` instead of the correct `x+1=6`. Root
  cause: `collectDefinitionFromLatex()` hands the leftover `"5=5"` to
  `evaluateLatex()`, whose top-level entry point
  (`parseComparisonExpr()`, added for program blocks) parses it as a
  comparison (`5=5` → true → `1`) rather than "5, plus a stray
  trailing `=5`" left over from the earlier evaluation. Real and
  everyday-reachable (define, sanity-check with `=`, then use later) —
  does NOT trigger for a definition line that's never had its own `=`
  pressed, which is likely why it's gone unnoticed this long. A
  plausible fix direction: strip a trailing literal `"=<anything>"`
  from a definition line's latex before treating the rest as its RHS
  (mirroring the LHS `"name:="`-prefix stripping `insertChar()`'s own
  `"="` handling already does, just for the tail instead) — needs its
  own live-testing pass before landing, including checking program
  blocks' `parseProgramAssign()` for the same latent issue. Full
  repro/analysis in `.claude/agent-memory/frontend/
  collectdefinitions-equals-bug.md`.

- **Statistical functions — both phases shipped 2026-11-29 (see
  `PROGRESS.md`).** `mean`/`median`/`mode`/`min`/`max`/`range`/
  `variance`/`stdev`/`quantile`/`percentile`/`skewness`/`kurtosis`/
  postfix `n!`/`choose`/`permute`/`covariance`/`correlation` are all
  implemented. Only the items below (never phased — explicitly bigger,
  standalone features) remain:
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
    - The normal distribution's CDF specifically is more tractable
      without the full Gamma machinery: `Φ(x) = ½(1 + erf(x/√2))`,
      and `erf` has a simple, public-domain closed-form approximation
      (Abramowitz & Stegun 7.1.26, from the US NIST/NBS "Handbook of
      Mathematical Functions" — genuinely public domain as a US
      government publication, not merely "open source," and accurate
      to ~1.5×10⁻⁷). This is plausibly its own small, self-contained
      Phase 3 (`normcdf(x)`/`normpdf(x)` for the STANDARD normal only,
      `z` already standardized — a general `normcdf(x, mu, sigma)`
      taking distribution parameters is an easy follow-on once the
      standard form exists) — flagged separately from Phase 1/2 above
      because it's the first evaluator feature needing a numerical
      approximation formula rather than an exact closed-form
      calculation, which is a different kind of risk (approximation
      error) worth a deliberate decision, not folded in silently.
    - Hypothesis testing (t-tests, p-values, confidence intervals),
      random number generation (livesheet's evaluator has no concept of
      randomness/non-determinism anywhere today — a real product
      decision, not an implementation detail), and histograms/frequency
      tables (a *display* feature, not a scalar-returning function —
      doesn't fit this project's existing "function call returns a
      value" shape at all) are all out of scope, not silently assumed
      in by any of the above.

- **Common CAS functions from Mathcad/Maple/Wolfram, Phase 2 — Phase 1
  shipped 2026-11-29 (see `PROGRESS.md`).** `floor`/`ceil`/`round`/
  `mod`/`gcd`/`lcm`/`dot`/`cross`/`norm`/`identity` are all implemented.
  Still grounded in actual research (PTC's own help pages) and this
  project's IP-respect rule (generic terminology shared across all
  three systems, this project's own existing lowercase naming
  convention, never a vendor's distinctive branding/language design —
  see `ip-respect-rule` memory/CLAUDE.md):
  - **Phase 2 — bigger, each its own real numerical-algorithm design,
    not drive-by additions:**
    - `rank(M)` — matrix rank via Gaussian elimination, reusing the
      existing Gauss-Jordan machinery `solve(A,b)`/`A^-1` already have
      (count non-zero pivot rows after reduction). Needs a deliberate
      numerical-noise tolerance decision — a real PTC community thread
      (found during research) reported a matrix showing 413 nonzero
      eigenvalues but rank 410, because of ~1e-17 round-off noise that
      should be treated as zero; Mathcad's own `rank` already accounts
      for this. Pick and document an epsilon, don't leave it as an
      accident of floating-point comparison.
    - `eigenvals(M)` — eigenvalues of a general real matrix. This is a
      SUBSTANTIALLY bigger lift than anything in the matrix machinery
      so far: `solve`/`inverse` are direct methods (Gauss-Jordan,
      finite, exact up to float precision); eigenvalues need an
      iterative numerical algorithm (e.g. the QR algorithm for a
      general matrix, or the simpler Jacobi eigenvalue algorithm if
      scope is narrowed to symmetric matrices only for v1) with
      convergence/tolerance/iteration-limit considerations this
      project has no precedent for at all. Treat as its own standalone
      design session, not bundled into Phase 1's quick wins.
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
  - **Before implementing anything above**: `rank`/`eigenvals` each
    need the same empirical MathQuill-`autoOperatorNames` collision
    check every prior builtin addition got (Phase 1's ten names are
    already checked and shipped — `gcd`/`lcm` turned out to collide and
    were handled via token-based dispatch, same pattern `min`/`max`
    needed in statistics Phase 1; the other eight are confirmed clean).

## Known rough edges (not queued, revisit only if real use asks for them)

- `row`/`col` (the matrix-indexing functions, shipped 2026-11-26) were
  never added to `BUILTIN_FUNCTION_NAMES` (the inline-completion
  candidate list) — they dispatch correctly once fully typed, they just
  don't show up in the completion dropdown while being typed, unlike
  every other literal-substring builtin. A one-line fix
  (`names.push("row", "col")`) whenever a session is next touching that
  list. Found while verifying statistics Phase 2, unrelated to it.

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

