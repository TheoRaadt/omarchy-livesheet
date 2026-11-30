---
name: engineering-notation-quantity-format
description: formatEngineeringQuantity() — quantity-only engineering-notation formatter, separate from formatNumber(); renormalization-loop design and verification
metadata:
  type: project
---

Added `formatEngineeringQuantity(x)` in `src/notebook.html` (~line
3788, right after `formatNumber()`), used ONLY by
`buildQuantityResultEl()` for physical-quantity "=" results. This was
a pre-decided scope (confirmed with the user via AskUserQuestion with
a before/after preview) — `formatNumber()` itself was explicitly NOT
touched, and every other call site (plain arithmetic, matrix cells,
statistics, derivatives/integrals) still goes through `formatNumber()`
unchanged.

Design: normalize to mantissa*10^exp (exp a multiple of 3, 1<=|mantissa|<1000),
4 sig figs on the mantissa (3/2/1 decimals for a 1/2/3-digit integer
part), via a small renormalization loop that re-checks the mantissa's
magnitude AFTER `toFixed()` rounding (not before) — this is what
correctly handles both "999.96 rounds up a whole exponent tier" and
"9.9996 carries a digit within the same tier" without special-casing
either. Zero returns plain `"0"` (no well-defined 4-sig-fig form for
exactly zero, mirrors `formatNumber()`'s own zero handling). Negative
values: sign is split off up front and reattached to the mantissa
string only, never touching the exponent math.

Verified both levels: a standalone Node copy of the function (12+
cases incl. the renormalization edge case, nano/micro tiers, negative
values) all passed first try with zero logic bugs. Live-verified via
`claude-in-chrome` driving a served copy of `src/` (extension was
connected this session, no DevTools-Protocol fallback needed) using
`insertChar()` per-character (not `typedText`, which skips the "="
evaluation trigger — see [[feedback_live_verification]]) for both the
user's exact `k:=110kN/m, k=` case (rendered DOM confirmed a real `×`
glyph in a `mq-binary-operator` span and a genuine `mq-sup` superscript
block, not literal backslash text) and `5*kg=` (confirmed no `×10⁰`
suffix at exponent 0). Also confirmed negative-exponent/negative-
mantissa rendering via a throwaway `MQ.StaticMath` (both render with
real `−` glyphs). Regression-checked `2+3=` still renders bare `"5"`
(not `"5.000"`), confirming `formatNumber()` itself is untouched and
every other call site is unaffected.

No new MathQuill gotchas surfaced this session beyond what's already
documented — `\times10^{...}` with a negative exponent and a negative
mantissa both rendered correctly on the first attempt, nothing
required special-casing for this bundled MathQuill build.
