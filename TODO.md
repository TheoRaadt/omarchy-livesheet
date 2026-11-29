# TODO

Running backlog of requested features, tracked by the manager session
so a new session can pick up immediately without re-reading the whole
conversation history. Update status here as items move; once something
is actually done and verified, its details belong in `PROGRESS.md`, not
here — this file should only ever describe what's *not* done yet, plus
enough design context that whoever picks an item up next doesn't have
to re-derive decisions already made.

Last updated: 2026-11-29. Physical units Phase 2 and the new
text-field line type (`"` for plain prose with live embedded math
regions, `Ctrl+Shift+M` to insert one) shipped 2026-11-27 — see
`PROGRESS.md`. One real correctness bug was found while verifying the
text-field feature (pre-existing, unrelated to it) and is queued below.
A new research item (statistical functions) was added 2026-11-29 —
research only, not yet implemented or delegated.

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

- **Statistical functions — research done, not yet implemented or
  delegated.** Today's `mean`/`median`/`variance`/`stdev`
  (`src/notebook.html:920-950`, wired via the `callStatFn()` wrapper
  around a single flattened collection — a range variable's values or
  a named matrix, same input `row()`/`col()`/the other stat functions
  already accept) already cover basic central-tendency/spread. Below
  is researched, phased candidate list for extending this, each with
  the convention/formula already resolved so an implementing session
  doesn't have to re-derive it — grounded in the actual standards these
  formulas follow in open-source statistics packages (NumPy, R's
  `stats`), not just "some formula that looks right," per this
  project's IP-respect rule: adopt the well-established, public-domain
  *formula*, write the JS fresh from it, never copy another project's
  source file verbatim.

  - **Phase 1 — fits the existing single-collection `callStatFn()`
    shape as-is, no new grammar needed:**
    - `mode(A)` — most frequent value(s); decide and document a tie
      rule (e.g. smallest value among ties, or return all tied values
      as a matrix) before implementing, this project has no precedent
      to copy from `median`'s own tie-handling (median breaks ties by
      averaging the two middle values, which doesn't generalize to
      "most frequent").
    - `min(A)` / `max(A)` — NOT yet implemented at all (confirmed:
      no `\min`/`\max` handling anywhere in `evaluateLatex()` today).
      Directly resolves the loose end Phase 2 units left behind:
      that work *dropped* `min` as a unit symbol specifically because
      MathQuill's `autoOperatorNames` auto-tokenizes a typed "min" into
      the atomic command `\min` before it can ever be literal text (see
      `collectdefinitions`-era comments in `UNIT_TABLE`) — meaning
      `\min`/`\max` are sitting there as real, already-auto-recognized
      MathQuill tokens with NO evaluator meaning yet. Wire them as
      `NATIVE_BUILTINS`-style entries keyed on the literal tokens
      `"\min"`/`"\max"` (not a literal-substring "min"/"max" match),
      each taking ONE collection argument (a range or matrix, same
      shape as the other stat functions) and returning its extreme
      value — this sidesteps the whole MathQuill-tokenization problem
      units hit, rather than working around it.
    - `range(A)` — trivial, `max(A) - min(A)`, needs nothing new once
      the above two exist.
    - `quantile(A, p)` / `percentile(A, p)` — the p-th quantile
      (`p` in `[0,1]` for `quantile`, `[0,100]` for `percentile`) via
      linear interpolation between order statistics: sort `A`, compute
      `h = (n-1)*p`, take `i = floor(h)`, `g = h - i`, result is
      `sorted[i] + g*(sorted[i+1] - sorted[i])`. This is Hyndman &
      Fan's "Type 7" method — confirmed via web research to be the
      *default* in both R's `quantile()` and NumPy's `numpy.quantile`,
      so it's the unambiguous standard choice, not an arbitrary pick
      among the nine documented quantile conventions. `median(A)` could
      be re-expressed as `quantile(A, 0.5)` for free once this exists,
      though there's no need to actually refactor the existing
      `medianOf()` — just note they'd agree.
    - `skewness(A)` / `kurtosis(A)` — pick the **unadjusted
      Fisher-Pearson form** (third/fourth standardized moment, divided
      by `n` not `n-1`) for BOTH, to stay consistent with this
      project's own existing `varianceOf()`/`stdevOf()`, which are
      already population (divide-by-`n`), not sample-corrected —
      confirmed via research that software varies here (Excel/SPSS/
      Minitab apply a sample-size-adjusted correction instead), so this
      needs to be a stated, deliberate choice, not an accident — document
      it in the README the same explicit way `gal`'s US-vs-imperial
      ambiguity got documented. For kurtosis specifically, also decide
      and document whether to return raw kurtosis (normal distribution
      → 3) or excess kurtosis (normal → 0, i.e. raw − 3) — both are
      common, pick one and say so.
  - **Phase 2 — needs a genuinely new grammar shape (two independent
    collections, not one):**
    - `covariance(A, B)` / `correlation(A, B)` — Pearson's r. Unlike
      every stat function above, this takes TWO equal-length
      collections as separate arguments, not one — `callStatFn()`'s
      current single-collection-argument wiring doesn't fit; this
      needs its own call-site parsing (comma-separated argument list,
      like `solve(expr, x)`/`row(A, i)` already are) before the stats
      logic itself is the hard part. Note: Pearson's r itself is
      identical whether covariance/variance use population or sample
      scaling (the `n` vs `n-1` factors cancel in the ratio) — so this
      one has NO convention ambiguity to resolve, only the grammar
      question above. `covariance(A, B)` alone (not wrapped into a
      ratio) DOES need the same population-vs-sample choice as
      variance above — use population, for the same consistency reason.
    - `factorial(n)` / `choose(n, k)` (combinations, nCr) / `permute(n,
      k)` (nPr) — plain integer arithmetic (iterative products, or
      `choose` via the multiplicative formula that avoids computing a
      huge factorial numerator/denominator separately) — deliberately
      does NOT need the Gamma function at all for integer `n`/`k`,
      keep it that way rather than reaching for Lanczos/Spouge
      approximations here.
  - **Explicitly out of scope for now (bigger, separate features, not
    bundled into the above two phases):**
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
  - **Before implementing anything above**: every new multi-letter
    name (`mode`, `range`, `quantile`, `percentile`, `skewness`,
    `kurtosis`, `covariance`, `correlation`, `factorial`, `choose`,
    `permute`) needs the same empirical MathQuill-`autoOperatorNames`
    collision check this project already requires for every such name
    (see `livesheet-extend-evaluator`'s own documented gotcha — the
    real default name table is larger than what's visible in the
    minified source, expanded programmatically at load time) — none of
    these has been checked yet, this is research into the STATISTICS,
    not a MathQuill verification pass.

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

