---
name: units-si-prefix-system
description: General SI-prefix system for units (kN/kPa/MHz/ns/uF/mN/\muF, and now kΩ/µΩ/nΩ/mΩ/cΩ) — mechanism, the \mu-space gotcha, longest-match ordering requirement, kg/cm/mm/km removed as redundant
metadata:
  type: project
---

Built TODO.md's "General SI-prefix system for physical units" (fixed
the `kN` bug: `k:=110kN/m` used to throw `undefined variable k` since
`kN` silently decomposed into `k*N`). Decided scope (manager's own
design, not re-litigated): 7 prefix spellings — `n`/`u`/`\mu` (both
micro spellings)/`m`/`c`/`k`/`M`/`G`, factors 1e-9/1e-6/1e-3/1e-2/1e3/
1e6/1e9 — compose with any `UNIT_TABLE` base, tried in `parseAtom()`
only after every direct literal unit/function match already fails.

**2026-12-06 update**: `\Omega` composition (the one base originally
excluded, see below) is now shipped too — `kΩ`/`MΩ`/`µΩ`/`uΩ`/`nΩ`/
`mΩ`/`cΩ` all parse, seed, and display correctly. Confirmed empirically
first that typing a prefix immediately followed by `\Omega` emits the
plain concatenated string with no space ANYWHERE — including `"\mu"`
followed by `"\Omega"` (two adjacent command tokens) — which differs
from the `"\mu"`+plain-letter case below (that one DOES get a space;
a following backslash command token never does, since it can't extend
the preceding command's name). `UNIT_PREFIXES` entries gained a
`display` field (`token` for every prefix except `"\mu"`, which
displays as `"µ"`); `UNIT_LABEL_DISPLAY`'s building loop was rewritten
generically (`p.display + (UNIT_LABEL_DISPLAY[u.symbol] || u.symbol)`)
so it handles Ω's own `"\\Omega"->"Ω"` override and every ordinary
base identically, replacing the old `"\mu"`-hand-specialized version
that would otherwise have produced the WRONG literal text `"µ\Omega"`
once Ω joined the base list. See the dated 2026-12-06 entry in
`.claude/agents/frontend.md` for full detail, including the `file://`
CDP-testing fallback used when `claude-in-chrome` wasn't connected and
backgrounding `python3 -m http.server` was denied by the sandbox.

**Two empirical findings, both only caught live** — see the dated
2026-11-30 entry in `.claude/agents/frontend.md` for the full mechanism
detail:
1. MathQuill's `.latex()` inserts a literal space after `\mu` when
   immediately followed by another letter (`"\mu F"`, not `"\muF"`) —
   standard LaTeX command-disambiguation, invisible to a Node-level
   test that builds LaTeX by hand instead of actually dispatching a
   real `Ctrl+M` keydown.
2. The generic prefix+base matching needs the candidate base list
   sorted LONGEST-SYMBOL-FIRST across the whole table (not just within
   the old multi-letter subset) — `H`(henry) is a literal prefix of
   `Hz`(hertz), so the required `MHz` test case would otherwise match
   `M`+`H` and strand `z`. Same latent hazard also exists for `Wb`/`W`,
   `mol`/`mi`/`m`, `gal`/`g` — verified via an exhaustive 200-combo
   Node sweep, not just the cases named in the spec.

**Removed the 4 now-redundant hardcoded `UNIT_TABLE` entries** (`kg`,
`cm`, `mm`, `km`) rather than keeping them duplicated — confirmed via
Node test that the generic mechanism reproduces their exact seeds
(`kg`=1, `cm`=0.01, `mm`=0.001, `km`=1000) with zero behavior
difference. This required also generically populating `UNIT_SEED_VALUES`
(for every prefix×base combo, not just the old hand-written rows — a
bare composed quantity like `5kN` needs this to display by name instead
of falling back to an auto-generated compound dims label) and
`UNIT_LABEL_DISPLAY["\\mu" + base.symbol] = "µ" + base.symbol` for every
base (so `\mu`-prefixed compounds render the real micro sign, not the
literal text "\mu").

**Decision on `BUILTIN_FUNCTION_NAMES` (inline completion)**: did NOT
add composed prefix units to it. Checked first (per the task's own
instruction to verify, not guess) — confirmed none of the EXISTING
multi-letter units (`kg`/`mol`/`cd`/`Pa`/`Hz`/`ft`/etc.) were ever in
that list either; it's function-name completion only. Adding composed
units now would be inconsistent with that existing convention, not a
genuine gap.

See `.claude/agent-memory/frontend/units-phase1-quantity-type.md` for
the original quantity-type/dims machinery this builds on.
