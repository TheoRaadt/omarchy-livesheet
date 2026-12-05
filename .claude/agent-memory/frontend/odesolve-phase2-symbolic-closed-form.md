---
name: odesolve-phase2-symbolic-closed-form
description: odesolve() Phase 2 (symbolic closed-form, linear constant-coefficient, order <=2) — two-tier dispatch design, undetermined-coefficients-via-sampling trick, resonance shift logic, the exp(0) cosmetic fold, scope boundaries found while building
metadata:
  type: project
---

Built 2026-12-05, directly on top of [[odesolve-phase1-numerical-ivp]].
Phase 2 tries a symbolic closed-form solve FIRST inside
`parseOdesolveCall()` (`src/notebook.html`); a `null` return falls
through to Phase 1's unchanged numerical RK4 path, exactly as
TODO.md's design specified.

**New tagged-value kind**: `{__odeFormula:true, latex:"..."}`
(`makeOdeFormula()`/`isOdeFormulaValue()`, parallel to
`isOdeCurveValue()`), dispatched through the EXACT same
`appendFormulaResult()`/`appendFormulaResultInline()` widget the
derivative/integral feature already built — added as one more
parallel case at all 3 existing `isOdeCurveValue(result)` dispatch
sites (`evaluateAndAppend`, `evaluateAndAppendInline`,
`evaluateProgramAndAppend`). No new DOM-cleanup code was needed: the
"edit" handlers that clear a stale `resultFormulaEl` on re-edit
already existed (shared with the derivative/integral feature) and
needed zero changes.

**Core design — `trySymbolicOdesolve(order, xName, rhsSub,
placeholders, icsVal, vars, funcs)`** (near `integrate()`, reuses
`parseLatexToTree`/`containsVar`/`linearCoeffs`/`numericExpValue`/
`differentiate`/`simplifyTree`/`treeToLatex`/node constructors
unchanged):

1. Parse `rhsSub` (Phase 1's already-placeholder-substituted RHS text)
   into a tree, flatten into signed additive terms
   (`collectAddTerms`), classify each term as either a constant
   multiple of one state placeholder (`linearCoeffs` + a new
   `treeEvalConst` helper that resolves a sub-tree to a plain number,
   checking `vars` for document-level constants) or part of the
   forcing function f(x). Two placeholders in one term, or a
   non-constant coefficient, declines immediately (`return null`).
2. Characteristic equation via the quadratic formula (three cases by
   discriminant sign — distinct real, repeated, complex pair) for
   order 2; order 1's "root" is just the single coefficient directly.
3. **Particular solution via undetermined coefficients, implemented as
   a small numeric linear solve over a symbolic ansatz rather than
   hand-derived per-case derivative formulas.** This was the key
   design decision that made the whole "polynomial × e^{kx} ×
   cos(mx)/sin(mx), with resonance" combinatorial space tractable
   without a combinatorial amount of code:
   - `classifyMonomial()` (+ `polyCoeffsOf()`, `classifyExpFactor()`,
     `classifyTrigFactor()`) recognizes one forcing term as
     `{poly: [c0..cd], expK, trig: {m, fn}|null}` — tried via a fast
     "is this whole node a pure polynomial" path first, falling back
     to structural mul/div/neg/pow/call decomposition only when an
     exp/trig factor is actually present. A product of two trig
     factors declines (needs product-to-sum expansion, out of scope).
   - Forcing terms are grouped by `(expK, trig)` envelope (superposition
     — solve each envelope's particular solution independently, since
     the ODE is linear, then sum).
   - `odeResonanceShift()` computes the multiplicity `s` the envelope
     shares with a characteristic root (0, 1, or 2 — order ≤2 bounds
     this), real-vs-real and complex-vs-complex only (a real envelope
     can never resonate against the complex-pair case and vice versa).
   - `solveParticularForGroup()` builds a SYMBOLIC ansatz (fresh
     internal unknown-coefficient names, never collision-checked
     against `vars`/`funcs`/placeholders the way Phase 1's own RK4
     state placeholders are — they never need to be, since the numeric
     evaluator below always resolves them from explicit `bindings`
     before ever falling back to `vars`), applies the ODE's own linear
     operator L via `differentiate()` called TWICE (reused completely
     unchanged — L[ansatz] is just chain-ruled derivatives and a
     linear combination), then SAMPLES L[ansatz] and the group's own
     raw forcing tree at as many x-values as there are unknowns
     (`treeEvalNumeric()`, a new plain numeric tree evaluator — NOT
     `evaluateLatex()`, which parses text, and NOT `treeEvalConst()`,
     which only succeeds on an x-free constant) to build a linear
     system, solved via the file's own shared `gaussJordanEliminate()`
     primitive (NOT the higher-level `gaussianSolveSystem()` — that
     one's matrix-value wrapping isn't needed here, and reusing the
     low-level primitive directly for a genuinely variable-size system
     is a different call from the ICS step below, which TODO.md
     specifically asked to keep an unwrapped direct closed-form solve).
     Unknowns substituted back in (`substituteNumericVars()`) and
     simplified.
4. ICs solved via **direct closed-form scalar algebra per root case**
   (TODO.md: "solvable directly without pulling in
   `gaussianSolveSystem()`'s general machinery") — order 1 is one
   line; the two order-2 real-root cases are closed-form Cramer's-
   rule/substitution algebra; the complex-pair case needed deriving a
   2x2 rotation-matrix inverse by hand (`C1=Cb*Q0-Sb*Q2;
   C2=Sb*Q0+Cb*Q2`), worked out from `y_h(x0)`/`y_h'(x0)` directly,
   not borrowed from anywhere.
5. Final `y = y_h + y_p` tree rendered via the UNCHANGED
   `simplifyTree()`/`treeToLatex()`.

**One cosmetic fix applied during verification, not anticipated in
the design**: a trivial root `r=0` (e.g. the complex-pair case's own
`alpha=0` — which is exactly what TODO.md's own named cross-check,
`y''+y=0`, produces) rendered as `\exp\left(0\right) \cdot
\cos\left(x\right)` instead of the clean `\cos(x)` the cross-check
names, because `simplifyTree()` has no `exp(0) -> 1` fold (correctly
out of its own deliberately small scope — see
`livesheet-extend-evaluator`). Fixed LOCALLY in this phase's own
`expOf(r)` helper (`r===0 ? numNode(1) : callNode("exp", ...)`) rather
than touching the shared `simplifyTree()` — a narrow, phase-specific
cosmetic fold, not a general simplifier change. Confirmed via the
Node-level test AND live: typing the full cross-check through real
`insertChar`/`cursorMidOdesolveCall`-equivalent input renders exactly
`\cos\left(x\right)`.

**Deliberate scope boundary found while building (not anticipated,
not silently handled)**: `cos(kx+c)`/`sin(kx+c)` with a nonzero
constant offset `c` declines rather than expanding into a cos/sin
pair via the phase-shift identity — `classifyTrigFactor()` requires
`linearCoeffs(arg, xName)`'s constant term to evaluate to (within
1e-9) exactly 0. The exponential case's own constant offset IS
supported (folds into a plain numeric scale, since `e^c` is just a
number) — the asymmetry is real: a trig offset genuinely needs a
different trigonometric identity to resolve, not just a scalar
multiply, and implementing that was judged out of this phase's
already-large scope. A forcing function with a trig phase offset
falls through to Phase 1's numerical path instead of a wrong/partial
answer.

**Robustness gap found by the manager's own independent
re-verification (2026-12-05), fixed same day**: `classifyExpFactor()`/
`classifyMonomial()` already recognize a typed "e^x" STRUCTURALLY
(`pow(var("e"), ...)`) regardless of `vars` — but `treeEvalNumeric()`
(used to numerically SAMPLE the raw forcing-term tree while building
the undetermined-coefficients linear system) had no comparable
fallback: its `"var"` case only ever checked `bindings` then `vars`,
with no built-in notion of "e" as Euler's number at all. Every REAL
call path into `evaluateLatex()` (`collectDefinitions()`,
`runProgram()`, ...) always seeds `vars.e = Math.E` via
`freshBuiltinVars()` before this code ever runs, so this was never
reachable through real typed input — confirmed by re-running the
manager's exact repro strings (bare `e^x`, both resonant and
non-resonant) through this agent's own live CDP-driven test harness
(real `insertChar()`-equivalent input through the actual app), which
had already been rendering the correct closed form all along, for
exactly this reason. But the manager's OWN direct `evaluateLatex(str,
{}, {})` call (bypassing `collectDefinitions()`'s seeding entirely —
a legitimate, narrower way to exercise the evaluator, and the way a
future unit test or direct caller reasonably might) hit it: with an
empty `vars` map, the symbolic path silently declined (fell back to
Phase 1's numerical curve, no visible error) for ANY forcing term
containing bare `e^x`. Root cause pinned down exactly, not guessed:
this agent's own Node-level test suite had happened to spell every
exponential forcing term as `\exp(x)` (`call("exp",...)`, which
`treeEvalNumeric`'s `"call"` case already handles natively) rather
than the bare `e^x` a real user's keystroke naturally produces
(`pow(var("e"),...)`), so the gap existed in the shipped code from the
very first version but was invisible to its own Node suite — a
reminder that testing "the same mathematical thing, two different
ways a user could spell it" matters even when the AST-level
STRUCTURAL recognition (classification) is already verified for both
spellings; classification succeeding doesn't guarantee every
DOWNSTREAM consumer of the resulting tree handles the same spelling
too. Fixed with a one-line fallback in both `treeEvalConst()` and
`treeEvalNumeric()`'s `"var"` case (`vars` lookup first — so a user's
own "e:=5" redefinition still correctly overrides, exactly as any
other document variable would — then `node.name === "e" ? Math.E :
null`/`throw`, as a last resort only). Applied to BOTH numeric-
resolution helpers for consistency (the identical issue could reach
`treeEvalConst()` too via a forcing term or coefficient like `e*y` or
a bare constant `e`, not just the exp-envelope path the manager's
repro happened to hit) — re-verified with the full 21-case Node suite
(unchanged, all still pass) plus the manager's exact two repro strings
with an EMPTY `vars` map (both now correctly return `{__odeFormula:
true, ...}` with the right closed form, not a curve) plus a fresh live
CDP pass confirming both render correctly as actual formula widgets in
the real app.

**Verification**: a 21-case Node-level test against a contiguous
extracted slice of `src/notebook.html` (from the script's start
through the end of `trySymbolicOdesolve`, DOM/MathQuill calls stubbed
via `Proxy` objects) covering all 3 root cases, exponential resonance
(`y''-2y'+y=e^x` → `0.5x^2e^x`), trig resonance (`y''+y=\cos(x)` →
`(x/2)\sin(x)`), non-resonant trig forcing, order 1 forced/unforced,
two deliberate-decline cases (`y'=y^2` nonlinear, `y'=xy`
non-constant-coefficient), an order>2 decline, and a document-constant
coefficient (`y'=ky` with `k` bound in `vars`) — all 21 pass, each
checked by re-deriving the expected closed form by hand and comparing
numerically at several x-values (not just "didn't throw"). Also ran
the FULL pipeline (`evaluateLatex()` on a real `odesolve(...)` call
string, not just `trySymbolicOdesolve()` in isolation) for both the
symbolic and numerical-fallback paths, confirming the two-tier
dispatch itself (not just the symbolic engine alone).

Separately live-verified in a real served copy of `notebook.html` via
[[feedback_live_verification]]'s CDP recipe, driving input through the
real `insertChar()`/`cursorMidOdesolveCall()` mechanism (a thin test
harness that decides, per character, whether to call `insertChar`
(for `"="`) or `mathField.typedText()`/`.cmd()` directly for ordinary
characters — mirroring exactly what the real document-level keydown
listener does) rather than direct `evaluateLatex()` calls — confirmed:
the exact cross-check renders `\cos(x)` as an actual formula widget in
the DOM; a distinct-real-roots case (`y''=3y'-2y`) renders
`-\exp(2x)+2\exp(x)`; the resonance case renders `0.5x^2\exp(x)`; the
nonlinear-decline case (`y'=y^2`) correctly falls through to Phase 1's
plotted-curve widget, not a formula; editing a line after a formula
result clears the stale widget (shared pre-existing cleanup code,
unchanged). One test-harness-only bug found and fixed during this
pass, not an app bug: MathQuill's documented "`^` doesn't auto-exit
the exponent" gotcha (dated 2026-11-24 in this agent's own lessons)
bit the test's own character-replay loop when typing `e^x,...` without
an explicit `Right` keystroke after the exponent — fixed in the test
harness, not the app.
