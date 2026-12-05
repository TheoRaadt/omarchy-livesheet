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
chord, not a notebook.html bug), `odesolve` Phase 2 (symbolic
closed-form, linear constant-coefficient, order ≤2), mouse
click-and-drag selection across whole lines (a new trigger for the
existing, already line-type-agnostic Shift+Arrow selection/Ctrl+C-copy
machinery, not a new mechanism), and a fix for that same copy feature
leaking raw LaTeX macro names (`\ldots`, `\frac{}{}`, `\left(`/
`\right)`, Greek commands, ...) into the clipboard instead of readable
text (found by the user immediately after the drag-select feature
shipped, same day) are all shipped/fixed, independently re-verified —
see `PROGRESS.md`. One item is now open, designed and ready to
delegate (below): native save/load with a quit-time save prompt (a
real, round-trippable file format, not just the existing export). Two
more were just queued 2026-12-05, not yet designed in detail:
`Home`/`End` for document-level (first/last line) navigation, and
arrow-key/`Tab` navigation gaps on a plain (non-matrix) math line (no
`Tab` handling at all today, and plain `ArrowUp`/`ArrowDown` don't
step to the adjacent line) — both need scope-bounding against already-
claimed keys before delegating; see their own entries below. `## Open`
otherwise holds only already-shipped items' documented out-of-scope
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

- **`Home`/`End` for quick document-level navigation (jump to the
  first/last line), not just within-field.** User-requested 2026-12-05
  ("add to todo.md the using of home and end key for quick
  navigation"). Needs scope-bounding before delegating — **this
  collides with keys already claimed**:
  - Plain `Home`/`End` already reaches the start/end of the current
    sub-block (fraction/sqrt/exponent/...), and `Ctrl+Home`/`Ctrl+End`
    already reaches the true start/end of the WHOLE current field —
    both fixed 2026-12-03 (see `PROGRESS.md`), mirroring MathQuill's own
    convention (plain = current sub-block, Ctrl = whole field).
  - So there is no unclaimed `Home`/`End`/`Ctrl+Home`/`Ctrl+End`
    combination left for a THIRD, document-level meaning ("jump to the
    first/last line of the notebook") the way `PageUp`/`PageDown`
    already does for line-at-a-time navigation (shipped 2026-12-04).
    Candidates to resolve before implementing, not yet decided: repurpose
    `Shift+Home`/`Shift+End` (currently just extends the in-field
    selection to the sub-block/field edge — would need to check live
    whether that's ever actually used before taking it), or confirm
    with the user whether they actually meant something narrower (e.g.
    `Home`/`End` reaching the true field edge is already PARTIALLY what
    they're after, and the gap is really about repeated presses/some
    other case not yet reproduced live).
  - Re-verify current live behavior first (the `End`/`Home` section in
    `PROGRESS.md` notes a prior session's naive textual scan produced a
    false positive) rather than assuming the above is still accurate.

- **Arrow keys to move between notebook lines, and `Tab` to step in/out
  of an equation.** User-requested 2026-12-05 ("add to todo.md the
  arrow keys for navigating through the livesheet and tab to get in
  and out of equations"). Partially already shipped — the real gap is
  narrower than the request sounds, so confirm scope against what's
  below before delegating:
  - **Already works today**, on a plain (non-matrix) math line:
    `ArrowLeft`/`ArrowRight` at the field's edge already steps to the
    adjacent notebook line (`onMoveOutOf()`, wired as MathQuill's
    `moveOutOf` handler in `convertToMath()`) — same underlying
    mechanism matrix cells/program fields/text segments already use to
    step out to the line before/after them.
  - **Already works today**, inside a matrix: `Tab`/`Shift+Tab` AND the
    arrow keys both move cell-to-cell and step out to the adjacent
    notebook line at the matrix's own edge (README's own matrix
    section documents this) — same for program-block fields and
    text-field segments (each has its own Tab/arrow wiring, see
    `wireTextSegmentKeydown()`/the program-field equivalent).
  - **The actual gap**: a plain math line's MathQuill field has NO
    `Tab` handling wired at all (`convertToMath()`'s `handlers` object
    only sets `enter`/`deleteOutOf`/`moveOutOf`/`edit` — no `Tab` case),
    unlike every other field type above. Needs live verification of
    what `Tab` currently does there before designing the fix (MathQuill
    has no configurable `Tab` handler the way it does `moveOutOf` — the
    existing `Tab` handling for matrix cells/program fields/text
    segments goes through each field's OWN `keydown` listener instead,
    the pattern to mirror here, not MathQuill's `handlers` option).
  - **Also a gap**: plain `ArrowUp`/`ArrowDown` (not `Shift+`) on a
    plain math/heading/pending line does nothing useful today — no
    line-to-line stepping the way matrix cells' Up/Down (same column,
    adjacent row) or `PageUp`/`PageDown` (shipped 2026-12-04) do. Likely
    fix: treat a plain math/heading line as a trivial "1-row" case and
    step to the adjacent notebook line on Up/Down, mirroring
    `onMoveOutOf()`'s Left/Right convention — but confirm live first
    whether Up/Down inside a MULTI-LINE construct (a fraction stacked
    over several rows, a matrix) should keep its existing
    sub-block-internal meaning unchanged (almost certainly yes, same as
    the `Home`/`End` item above's plain-vs-Ctrl precedent) before
    writing the dispatcher logic.

- **Native save/load for the notebook, plus ask to save before quitting
  on unsaved work.** User-requested 2026-12-05 ("add to TODO.md the
  action to ask for saving when quiting"); on asking, the user chose
  **option 2 below** (a real save/load file format, not just an
  export-reminder) and answered two scope-bounding questions: **Ctrl+S
  becomes Save** (the conventional meaning; export moves to a new
  shortcut), and **the app auto-loads the last saved/opened file on
  startup** (not always-blank). This REVISITS a prior explicit scope
  decision (README.md's "Notes" section currently says this app skips
  "the quit-confirmation-on-unsaved-work convention for now... a
  single-user tool, not a published app, so keeping scope down took
  priority") — deliberately, not an oversight.

  This app currently has **no save/load mechanism for the notebook's
  own content at all** — `Ctrl+S` (`Main.qml`'s `onNavigationRequested`,
  `"livesheet:export"`) only opens the one-way LaTeX/PDF **export**
  dialog (`Backend`'s existing export path, which deliberately flattens
  every line down to `{type, content}` — see `Backend::parseDocument()`/
  `blocksToLatex()` — fine for producing readable LaTeX, NOT sufficient
  for a faithful round-trip: a matrix's row/col shape, a program
  block's nested statement tree, a text line's text/math segment
  boundaries would all be lost). Design, resolved below so this is
  ready to delegate once picked up:

  - **New, separate JSON format — do NOT reuse/modify the existing
    `collectDocument()`/`Backend::parseDocument()` export path, which
    must keep its current export-specific flattening unchanged.** A new
    `collectDocumentForSave()` in `src/notebook.html` walks `lines[]`
    and emits one structured object per line, preserving exactly what
    each type's own constructor needs to rebuild it: heading (level +
    text), math (`.latex()`), matrix (name if any + every cell's own
    `.latex()`, row/col shape — NOT a single flattened bmatrix string),
    graph (its stored expression), text (the ordered `segments` array,
    each `{type:"text", text}` or `{type:"math", latex}`), and program
    (the `line.statements` tree — `{kind, field/varField/collField/
    condField, body/thenBody/elseBody}`, recursively — reusing
    `createStatementObject()`/`createProgramField()`/
    `insertStructural()` on load rather than inventing new construction
    code). **Program blocks' nested statement tree is the hardest piece
    to round-trip faithfully** — mirror the interpreter's own existing
    recursive walk (`runStatementList()`/`runStatement()`), replacing
    "execute" with "serialize"/"reconstruct," the same way `odesolve`
    Phase 2 mirrored the AST layer instead of inventing a new one.
  - **Dirty-tracking: no per-mutation-site flag** (would mean touching
    every line-mutating function across every line type — a large,
    high-risk blast radius for something a cheap derived check already
    covers). Instead keep one `lastSavedDocumentJson` string (set
    whenever a save/load/open completes) and compare
    `JSON.stringify(collectDocumentForSave()) !== lastSavedDocumentJson`
    — checked only right before quit (and before a plain Save, to skip
    a no-op write).
  - **Qt↔JS bridge: reuse the EXISTING `"livesheet:<action>"`
    fake-navigation + `preview.runJavaScript(...)` pull/push pattern**
    already established for export (`Main.qml`'s
    `onNavigationRequested` + the export buttons' own
    `runJavaScript("JSON.stringify(collectDocument())", ...)` calls) —
    no WebChannel, no new JS↔Qt infrastructure needed. Save: QML pulls
    `JSON.stringify(collectDocumentForSave())` via `runJavaScript`,
    hands it to a new `Backend::saveDocument(json, path)` (a plain file
    write — no `Block`/LaTeX transformation, the frontend already built
    the full structure). Open/startup auto-load: a new
    `Backend::loadDocument(path)` returns the raw JSON string, which
    QML pushes back IN via `runJavaScript("loadDocumentFromJson(" +
    json + ")")`, a new frontend function that clears `lines[]` and
    rebuilds each line via the EXISTING per-type constructors, then
    sets each field's `.latex()` directly (no keystroke replay needed).
  - **New persistent settings (the first of their kind in this app —
    everything else, window size/paper mode/theme, is explicitly
    session-only today)**: `QSettings` to remember the last saved/opened
    file's path across restarts, read at startup to auto-load it (per
    the user's own choice above).
  - **Keybindings — proposed, NOT yet fully confirmed**: README's own
    Greek-letter table already claims nearly every `Ctrl+<letter>` AND
    `Ctrl+Shift+<letter>` combo (the whole alphabet at the plain level;
    `Ctrl+O`/`Ctrl+Shift+O` are ω/Ω specifically, so conventional
    `Ctrl+O` for Open is NOT available). Only `Ctrl+Shift+S` and
    `Ctrl+Shift+P` are confirmed free (README's own Greek-letters
    section explicitly says so). Proposed: `Ctrl+S` = Save (direct
    write to the known current path; if none yet, prompts for one —
    acts as an implicit "Save As" on the very first save of a new
    document); `Ctrl+Shift+S` = Export (relocated from `Ctrl+S`);
    `Ctrl+Shift+P` = Open. A DEDICATED re-path "Save As" (for an
    already-named document) is deliberately deferred — no free slot
    left for it — not a gap, a phase-2-style scope cut. **Re-verify this
    whole mapping against the live app before implementing** (this
    research hit at least one false positive from a naive grep matching
    this very explanatory sentence in README.md, not an actual binding
    — don't trust a textual scan alone a second time).
  - **Quit-time flow**: in `Main.qml`'s `"livesheet:quit"` branch, pull
    the dirty check above via `runJavaScript` before deciding whether to
    show a confirmation `Dialog` (Save / Don't Save / Cancel — the
    standard three-way convention), gating the existing `Qt.quit()`
    call; "Save" reuses the exact same save flow as `Ctrl+S`.
  - **Routing: two delegations, safe to run in PARALLEL** (unlike the
    earlier F2/`odesolve` overlap this session, which hit the SAME
    file — this genuinely doesn't: frontend touches only
    `src/notebook.html`, backend touches only `src/backend.cpp`/`.h`,
    `src/Main.qml`, `src/main.cpp`) as long as both delegations are
    handed the SAME agreed JSON contract (the per-line-type shape
    above) so neither side has to guess the other's half.

- **Physical units — SI-prefix composition, shipped 2026-11-30 (see
  `PROGRESS.md`).** `n`/`u`-or-`\mu`/`m`/`c`/`k`/`M`/`G` now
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

