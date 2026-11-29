---
name: common-cas-functions-phase1
description: floor/ceil/round/mod/gcd/lcm/dot/cross/norm/identity (TODO.md "common CAS functions" Phase 1) — which two names collided with MathQuill autoOperatorNames, new call-shape helper, cross() orientation
metadata:
  type: project
---

Shipped 2026-11-29 in `src/notebook.html`, directly on top of
[[statistics-phase1]]/[[statistics-phase2]]'s `callStatFn`/
`callStatFn2`/`callStatFnPair`/`callScalarFn2` machinery.

- **Of the ten names, exactly two collided with MathQuill's
  `autoOperatorNames` table — `gcd` and `lcm` — confirmed empirically
  (jquery+mathquill.min.js headless-Chromium harness)**: typing "gcd("
  reads back the real native LaTeX macro `\gcd\left(\right)` (same
  tier as `\det`/`\sin`), and typing "lcm(" reads back the wrapped form
  `\operatorname{lcm}\left(\right)` (same tier as `sech`/`csch`). Both
  needed their own special-case dispatch rather than the usual
  literal-substring-gated-on-"(" treatment: `\gcd` sits right after the
  existing `eat("\\det")` check (`if (eat("\\gcd")) return
  callScalarFn2(gcdOf);`), and `lcm` is special-cased INSIDE the
  existing generic `\operatorname{...}` block (checked before the
  `WRAPPED_BUILTINS.hasOwnProperty` lookup, since that table is
  unary-only via `callBuiltin()` and lcm needs two scalar arguments).
  **The other eight (`floor`/`ceil`/`round`/`mod`/`dot`/`cross`/
  `norm`/`identity`) all come back as plain typed literal text** — in
  particular, `floor`/`ceil`/`round` do NOT collide with MathQuill's
  own `\lfloor`/`\rfloor`/`\lceil`/`\rceil` delimiter-bracket rendering
  (a different mechanism, for typesetting an already-computed value),
  despite that being flagged as the one case worth extra caution.
- **New sibling validator `requireInt(x, label)`** (next to the
  existing `requireNonNegInt`): same finite/within-1e-9-of-an-integer
  check, but allows negative integers — needed because `gcd`/`lcm`/
  `identity` legitimately take or reject negative integers differently
  than `factorial`/`choose`/`permute` do (`gcd(-12,18)` is valid and
  normal; `identity(-3)` throws for being non-positive, a separate
  check layered on top of `requireInt`, not folded into it).
- **New call-shape helper `callScalarToMatrixFn(fn)`**, for
  `identity(n)`: one plain scalar argument (no `flattenCollection()`,
  unlike `callStatFn()`), but the result is a brand-new matrix, not a
  scalar — neither `callBuiltin()`'s `broadcastUnary()` nor
  `callStatFn()`'s shape fits a "scalar in, matrix out" function. This
  is the first builtin in the file with that exact shape.
- **`cross(A, B)` returns a 3×1 COLUMN matrix** (`makeMatrix(r.map(v
  => [v]))`), matching `colOf()`'s own single-column convention
  (`rows.map(row => [row[ci-1]])`), not a 1×3 row — confirmed live with
  the standard basis-vector example (`i × j = k`) rendering as a
  vertical 3-cell result, read back correctly via
  `line.resultMatrixEl.querySelectorAll(".matrix-cell")`.
- **Verified live (not just the Node-logic copy) the two sign-
  convention cases that most easily go subtly wrong**: `round(-2.5) =
  -3` (symmetric round-half-away-from-zero, not JS's native
  `Math.round(-2.5) = -2`) and `mod(-7,4) = 1` (true mathematical
  modulo matching the divisor's sign, not JS's native `-7 % 4 = -3`).
  Both confirmed through the real running app (`insertChar` replay +
  `createPendingLine`/`convertToMath`, the standard no-IIFE-globals
  trick — see [[feedback_live_verification]]), not just the throwaway
  Node extraction.
- **`row`/`col` are STILL missing from `BUILTIN_FUNCTION_NAMES`**, the
  gap [[statistics-phase2]] already flagged and left unfixed as a
  different feature's scope — still true after this session (I added
  all ten of THIS phase's new names to that list, but didn't fix the
  pre-existing `row`/`col` gap either, same "not my feature" reasoning
  the prior session used). Worth a dedicated one-line fix
  (`names.push("row", "col")`) whenever someone next touches that
  area, rather than leaving it to accumulate a third mention.
- Testing note: building named vector test fixtures directly via
  `convertMathToMatrix(line, name)` + `addRow`/`addCellToRow` (bypassing
  the real "A:[" matrix-naming keystroke UI) is a legitimate middle
  ground, same precedent as [[statistics-phase1]]'s row/col test — but
  the matrix's `name` string MUST be a single Latin letter (or Greek
  command token) to ever be referenced from a typed expression
  afterward, since `matchIdentifierAt()` only ever matches one
  character/token. Naming a test fixture `"J2"` and then typing
  `cross(I,J2)` silently parses as `cross(I, J*2)` instead — a
  self-inflicted test bug, not an app bug, caught by the result
  matrix coming back `null` (no matrix result at all) rather than a
  thrown error.
