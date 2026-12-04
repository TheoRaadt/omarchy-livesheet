---
name: compound-names-subscript
description: Multi-letter variable/matrix/function names via subscript (K_A, F_1, v_\beta) — shared matchCompoundSubscriptAt() helper, resolution-order priority over M_{i,j} indexing, and the matrix/function name-label display gap found but left unfixed
metadata:
  type: project
---

Shipped 2026-12-04: compound names like `K_A`/`F_1`/`v_\beta` as flat,
independent keys in the same `vars`/`funcs` namespace single-letter
names already use (no hierarchy — `K` and `K_A` are as unrelated as `K`
and `x`). Built on top of the existing `M_{i,j}`/`M_i` matrix-indexing
grammar, which already claimed the `_` subscript — see
[[matrix-indexing-M-i-j]] if that memory exists, otherwise just
`src/notebook.html`'s own "M_{i,j} / M_i" comment in `parseAtom()`.

**Shared helper**: `matchCompoundSubscriptAt(str, pos)` (next to
`matchIdentifierAt()`) — `str[pos]` must be `"_"`; extracts the raw
subscript text (bare single char or `{...}`-braced, same MathQuill
single-character-skips-braces rule as `M_{i,j}`/`parsePow()`'s `^T`),
then validates it's EXACTLY one `matchIdentifierAt()` token or a plain
non-negative integer — nothing else (no nested subscript, no
multi-letter word, no comma pair) matches. Used by both
`parseDefinitionLHS()` (folds a matched subscript into `name` as one
combined string, e.g. `"K_A"`) and `parseAtom()`'s identifier-
resolution branch (tries `ident + "_" + subscript` as a candidate,
but ONLY commits to it — advancing `pos`, replacing `ident` — if that
combined string is already a REGISTERED key in `vars`/`funcs`).

**Why zero regression risk**: the registration gate is what makes this
safe — nothing before this feature ever produced a vars/funcs entry
keyed on a compound string, so for every pre-existing single-letter-
name document the candidate check always comes back false and falls
straight through to the exact `M_{i,j}`/`M_i` indexing behavior,
unchanged. This also means **compound-name registration wins over
indexing when a name collides** (e.g. if someone defines `M_i` as its
own compound variable AND later uses `M_i` intending index `i` into
matrix `M` — the compound name wins) — this is the documented,
intentional resolution order, not a bug.

**Confirmed empirically** (jquery+mathquill.min.js throwaway harness,
this file's own established method): typing `K_A` → bare `"K_A"`
(single-char subscript, no braces); `F_{12}` (multi-digit) and
`v_{\beta}` (Greek command) → both braced, even though `\beta` is
"one token" — braced because its TEXT is more than one character, not
because it's a command. `K_{A_1}` (nested) and `K_{max}` (MathQuill
auto-recognizes "max" as `\max`, same "min"→`\min` gotcha the units
feature hit) both correctly fail to match the compound-name grammar
and fall through untouched.

**Found but NOT fixed (flagged to manager)**: `buildMatrixContainer()`'s
and the program-function-signature builder's own name-label spans
(`nameLabel.textContent = line.name + " := "` at `src/notebook.html`
~line 5584, and `line.fnName + "(" + ... + ") := "` ~line 6099) are
PLAIN TEXT, not MathQuill-rendered — same reasoning as the units
feature's `UNIT_LABEL_DISPLAY` gap (a string reused both as a matching
key and as literal display text). A compound name like `K_B` shows as
literal `"K_B"` (no real subscript glyph) in a matrix's own `:=` name
label, even though the SAME name renders with a proper LaTeX subscript
everywhere else (a plain reference, an evaluated `=` result). This is
purely cosmetic (never affects evaluation/correctness) and was out of
the task's defined scope (grammar only), so left as-is — worth a
follow-up if the manager wants the name label itself LaTeX-rendered.

**Confirmed live, not just via Node**: `K_A:=5` then `=` → `K_A:=5=5`;
`K_A*2=` on a later line → `10`; `F_1:=10`/`F_2:=20` then `F_1+F_2=`→
`30`; `v_{\beta}:=9=9` (Greek via `Ctrl+B` inside the subscript);
`f_1(x):=x+1` then `f_1(2)=` → `3`; a compound-named matrix `K_B:=[...]`
(via the existing `"[":` matrix trigger, which already worked
unchanged since it treats `name` opaquely) then `K_B=` → displays the
matrix widget correctly; pre-existing `xy=12` (implicit multiplication)
and `M_{1,2}=2` (comma-pair indexing) both completely unaffected.
Inline code-completion confirmed to have zero interaction: typing
`K`,`_`,`A` resets/never populates `completion.buffer`/`.matches` at
all (only `/^[a-z]$/` continues the tracked buffer; `_` and uppercase
`A` both fall into the "stop tracking" branch).
