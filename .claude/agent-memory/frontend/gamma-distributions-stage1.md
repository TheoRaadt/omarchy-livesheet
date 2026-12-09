---
name: gamma-distributions-stage1
description: gamma(x)/gammapdf/gammacdf/chi2pdf/chi2cdf — Lanczos lnGamma + regularized incomplete gamma, log-space PDF/CDF formulas, callDistFn/callDistFn2 call-shape helpers (stage 2 will reuse for t/F/Beta)
metadata:
  type: project
---

Implemented 2026-12-06 in `src/notebook.html` — TODO.md's "continuous
probability distributions needing the real Gamma function" item,
stage 1 of 2 (Student's t/F/Beta, needing the harder incomplete BETA
function, are stage 2 — explicitly NOT started here; don't add
`betapdf`/`betacdf`/`tpdf`/`tcdf`/`fpdf`/`fcdf` without that follow-on
delegation).

**New builtins**: `gamma(x)` (plain callable, not private plumbing —
a product decision made up front), `gammapdf(x,k,theta)`/
`gammacdf(x,k,theta)` (shape `k`, SCALE `theta` not rate),
`chi2pdf(x,k)`/`chi2cdf(x,k)`.

**Internal machinery** (not exposed as builtins): `lnGammaOf(x)` —
Lanczos approximation (g=7, N=9 coefficients, written fresh from the
Wikipedia "Lanczos approximation" article's description, not copied
from any JS Gamma package — same IP discipline as `erfApprox()`'s A&S
7.1.26 citation). `regularizedLowerIncompleteGamma(s,x)` — series
branch (`incompleteGammaPSeries`, x<s+1) + continued-fraction branch
via modified Lentz's algorithm (`incompleteGammaQ`, x>=s+1, Lentz
1976), split exactly per A&S 6.5.29-6.5.32.

**Why log-space is the primary internal primitive, not plain
`Gamma(x)`**: `Gamma(x)` overflows a double around x>171, but
`chi2pdf`/`gammapdf`'s own ratio-of-Gamma-terms formulas stay finite
for much larger realistic parameters. Every PDF/CDF formula computes
each term's log (via `lnGammaOf`) and sums/subtracts in log space,
exponentiating once at the end. Verified live:
`chi2pdf(250,200)=0.0010870446914405514`,
`chi2cdf(250,200)=0.9906208683311729` — both small finite numbers, not
Infinity/NaN/0.

**New call-shape helpers** `callDistFn(name,fn)` (x broadcastable + 1
plain scalar param, e.g. `chi2pdf`/`chi2cdf`) and `callDistFn2(name,fn)`
(x broadcastable + 2 plain scalar params, e.g. `gammapdf`/`gammacdf`),
generalizing `callNormCdfFn()`'s own 3-arg shape. **Stage 2 depends on
this exact shape**: `callDistFn` for `tpdf`/`tcdf`, `callDistFn2` for
`fpdf`/`fcdf`/`betapdf`/`betacdf` — parameter order `fn(x,p1)`/
`fn(x,p1,p2)`, called only once every argument is a plain resolved
value (broadcasting already done). Both guard every argument
(x and every scalar param) against `isQuantityValue` with the same
generic "plain, dimensionless number" message `callBuiltin()` already
uses for x, and a per-function "`<name>`'s parameters must be plain,
dimensionless..." message for the scalar param(s) — domain checks
like "k must be positive" live inside `fn` itself (gammaPdfOf/
chi2PdfOf/etc.), not in the call-shape helper.

**Empirically confirmed** (jquery+mathquill.min.js throwaway harness,
per [[livesheet-live-verify]]): none of `gamma`/`gammapdf`/`gammacdf`/
`chi2pdf`/`chi2cdf` collides with MathQuill's `autoOperatorNames` table
— all five come back as plain typed letters. Dispatch in `parseAtom`
uses the ordinary literal-substring-gated-on-"(" pattern (not a token
match like `\min`/`\max`), placed right after the existing `normpdf`/
`normcdf` checks. Confirmed the "can gamma( false-match gammapdf("
concern is a non-issue: each check's own paren-gate requires a "("
immediately after the matched name, so "gamma(" never matches text
that's actually "gammapdf(" (next char after "gamma" there is "p").

**Live-verified** (headless Chromium + CDP, claude-in-chrome not used
this session — serving `src/` over HTTP + a freshly-isolated
`--user-data-dir` per the 2026-12-06 safety lesson already in this
file's history): both a real keystroke-level round trip
(`createPendingLine`/`convertToMath`/`insertChar` typing e.g.
`"gammapdf(1,1,1)="` and reading the rendered result,
`gammapdf(1,1,1)=0.367879`) AND direct `evaluateLatex()` calls against
the real deployed function (not a Node copy) for every required check
in the task spec: all exact Gamma identities, all chi-squared sanity
checks (including the `chi2cdf(1,1)` vs `2*normcdf(1)-1` internal
cross-check — matches to ~2e-8, within `erfApprox`'s own ~1.5e-7
approximation error budget, NOT exact-precision-level, since normcdf
uses an approximation and chi2cdf doesn't), the gammapdf/chi2pdf cross-
check (5 pairs, diff=0 every time — same `k`, exact algebraic
identity), every argument-guard throw (including a unit-bearing
quantity in EVERY argument position of all 5 functions — x and every
named parameter), every `x<=0`-returns-0 case, and range-broadcasting
through both `chi2pdf(r,2)` and `gammapdf(r,2)`-shaped calls. Also
confirmed `BUILTIN_FUNCTION_NAMES` and the F2 menu both contain all 5
new names via a live DOM/array query against the real running page.

**A real test-harness bug hit and fixed during this session** (not an
app bug): naming a quantity test variable `myq` silently parsed as
`m*y*q` (three separate single-letter implicit-multiplication
factors), not one multi-letter identifier — this grammar's identifiers
are a single Latin letter or a Greek command token only (see
[[livesheet-extend-evaluator]]). Threw a confusing "undefined variable
y" that had nothing to do with the quantity guard being tested. Fixed
by using a single-letter name (`q`) instead — a reminder (echoing
prior sessions' own "named matrix collides with freshBuiltinVars()'s
own keys" lesson) to pick single-letter test variable names deliberately
in this codebase, not by habit from other languages.

Docs updated: help-modal table (~line 706 area), F2 insertion menu's
Statistics section (new row), `BUILTIN_FUNCTION_NAMES` completion list
— all three, same pattern as every prior stat/builtin addition.
`TODO.md`/`PROGRESS.md` deliberately NOT touched (manager's own
instruction — item stays open until stage 2 also lands).
