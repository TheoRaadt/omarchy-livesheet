---
name: odesolve-phase1-numerical-ivp
description: odesolve() Phase 1 (numerical IVP solving, any order) — tagged curve value, placeholder substitution, captureRawArg bracket-tracking gap found+fixed, cursorMidOdesolveCall "=" gap found+fixed (structural not textual)
metadata:
  type: project
---

Built 2026-12-05: `odesolve(rhsEquation, y, x, ics, xn)`, TODO.md's
"higher-order differential equations" Phase 1 (numerical only — Phase 2
symbolic closed-form is designed in TODO.md but deliberately deferred
until Phase 1 ships and is independently re-verified by the manager).

**Shape**: `{__odeCurve: true, points: [[x,y], null, ...]}` — a new
tagged-value kind parallel to `isMatrixValue`/`isQuantityValue`, with
its own `appendCurveResult()`/`appendCurveResultInline()` (a new
`.result-curve` CSS class, `display:block` unlike the other three
inline-flex result widgets, since it holds a real `renderGraph()`-style
SVG plot). `parseOdesolveCall()` (nested inside `evaluateLatex`, next to
`parseSolveCall()`) splits the raw equation at its one top-level `=`,
counts the LHS's prime marks for the order `n`, picks `n` fresh
single-letter placeholders (`chooseOdePlaceholders()`, collision-checked
against `vars`/`funcs`/`x`/`y`), and textually substitutes
`y`/`y'`/.../`y^(n-1)` for them (`substituteDerivativeRefs()`) before
handing the result to the UNCHANGED `evaluateLatex()` at each RK4 stage
— no second parser, per the spec. Classic state-space reduction,
genuinely order-agnostic (verified live through order 4). A step that
throws or goes non-finite leaves a PERMANENT gap (RK4's state is
poisoned forward from that point — there is no "resuming on the far
side" for marching numerical integration through a real singularity).

**Two real, design-unanticipated gaps, both found only by live
testing** (see [[frontend]] agent's own dated lessons-learned entry,
2026-12-05, for the full writeup):
1. `captureRawArg()` (shared with `solve()`) never tracked `[`/`]`
   depth — `odesolve`'s own `ics` argument (`[0,1,0]`) has internal
   commas that looked like top-level argument separators to it. Fixed
   at the shared helper (now tracks `[]` the same way it already
   tracked `()`/`{}`), zero regression risk for `solve()`.
2. The global keydown listener unconditionally intercepts every typed
   `"="` on an ordinary math line — but `odesolve`'s own equation
   argument needs a literal `"="` typed into the field. Needed a new
   `cursorMidOdesolveCall(mathField)` guard (added to the ordinary
   math-line path, the program-field last-statement path, the
   text-field inline path, AND the F2 menu's own `"="` item — four call
   sites, one shared helper). The FIRST version of this guard scanned
   `mathField.latex()`'s whole TEXT with a bracket-depth stack — wrong,
   for the exact reason `cursorInsideBracketLiteral()`'s own
   pre-existing comment already warns about: a typed `"("` auto-pairs
   its `")"` immediately, so the latex() STRING is already balanced the
   instant you're "inside" it. Fixed by switching to the SAME
   structural cursor-ancestor walk `cursorInsideBracketLiteral()` uses
   (confirmed empirically that a typed `"("` auto-pairs into a bracket
   node with `ctrlSeq === "\\left("`, mirroring `"\\left["` exactly),
   plus one new trick to scope it to odesolve's OWN paren specifically:
   walking the bracket node's left-sibling chain (`node[-1]`, confirmed
   empirically — each typed letter is its own sibling node) for 8 steps
   checking they spell "odesolve".

**Verification**: both a throwaway Node-level test of the pure
placeholder-substitution/RK4 logic AND real CDP-driven keystroke tests
(typed through `Input.dispatchKeyEvent`, not `insertChar()` calls
directly, specifically BECAUSE the `"="` gap lives in the keydown
listener, not in `insertChar()` itself — a direct `insertChar(line,
"=")` call would never have exercised the bug at all). All of TODO.md's
required live cases confirmed working through genuine typed keystrokes,
not just direct `evaluateLatex()` calls: order 1 (`y'=y`), order 2
(`y''=-y`, matches `cos(x)`), order 3 (`y'''=6`, matches `x^3`), an
ics-length mismatch error, an `xn<=x0` error, and a mid-range
singularity (`y'=y^2`) producing a real one-sided gap in the rendered
curve.

See [[feedback_live_verification]] for the general CDP-driving
discipline this reused (serve `src/` over `python3 -m http.server`,
`--remote-debugging-port`, `PUT /json/new`, native Node `WebSocket`) —
this session additionally needed a CUSTOM `windowsVirtualKeyCode`/
`nativeVirtualKeyCode` per character for `Input.dispatchKeyEvent` calls
that type actual punctuation/brackets, since a plain `key`/`text`-only
dispatch (no vk code) was enough to reach the app's OWN listener (reads
`e.key`) but NOT enough for MathQuill's own internal auto-pair/skip-over
logic (reads legacy `e.which`/`e.keyCode`) to behave correctly — without
it, typing `odesolve(y'=y,...)` character-by-character produced a
garbled, wrongly-nested paren structure that looked like a design bug
but was actually just an under-specified synthetic keyboard event.
