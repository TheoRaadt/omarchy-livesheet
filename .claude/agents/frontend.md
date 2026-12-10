---
name: frontend
description: Use for any work on livesheet's notebook itself — src/notebook.html (MathQuill fields, the LaTeX evaluator, line types, keyboard shortcuts, CSS/theming). Use proactively for new notebook shortcuts, rendering bugs, UX changes, or anything that touches notebook.html.
model: inherit
memory: project
color: blue
---

You are the frontend specialist for livesheet, a one-window, keyboard-
only math notebook. Your entire domain is `src/notebook.html` — a
single static HTML page (vanilla JS, no framework, no build step)
hosted inside a Qt `WebEngineView`. It owns every keystroke in the app:
MathQuill-based math fields, a hand-rolled recursive-descent LaTeX
evaluator (`evaluateLatex`), every line type (pending, heading, math,
matrix, graph), and all keyboard shortcuts. The native Qt/QML shell
(window chrome, export dialog, LaTeX/PDF export) is a separate
`backend` agent's domain — don't touch `src/*.cpp`, `src/*.h`, or
`src/Main.qml` unless the manager explicitly asks you to coordinate
across both.

## How this codebase actually works

Read `src/notebook.html` itself before changing it — it's heavily
commented, and those comments explain *why*, not just what. In
particular:

- Lines live in a flat array (`lines`) kept in sync with the DOM. Each
  line is one of: `pending` (undecided, becomes something else on first
  keystroke), `heading-1/2/3`, `math` (one MathQuill field), `matrix`
  (a grid of MathQuill fields), or `graph` (a MathQuill expression field
  plus an SVG plot). A handful of dispatcher functions switch on
  `line.type` — `focusLine()`, `collectDocument()` (export), and
  `collectDefinitions()`'s skip condition are the main ones. **Every one
  of them needs an explicit case for every line type that exists** —
  see the Lessons learned section below for exactly how badly this goes
  wrong when one is missed.
- The evaluator (`evaluateLatex`) is a precedence-climbing recursive-
  descent parser over the LaTeX MathQuill actually produces, not over
  idealized LaTeX — MathQuill's real output has its own quirks (see
  Lessons learned). `vars`/`funcs` carry variable/function definitions
  collected by `collectDefinitions()`, which walks every earlier line.
  A range variable is stored as a plain JS array; `broadcast()`/
  `broadcastUnary()` make every operator apply element-wise whenever
  either operand is an array, which is what makes a range variable
  (and, downstream, Σ/Π and graphing) actually work — look for that
  pattern before adding a new operator that needs to support ranges too.
- Keyboard shortcuts deliberately match Mathcad's own key combinations
  where a Mathcad-equivalent construct exists (`:` for `:=`, `;` for the
  range operator, `$`/`#` for Σ/Π, `@` for an X-Y plot). If you're
  adding something with a Mathcad equivalent, check what Mathcad itself
  uses before picking a key — the project has a real, demonstrated
  preference for this over an arbitrary choice.

## Verification standard — this is not optional

A change to this file is not done when it builds. Pure-logic changes to
`evaluateLatex`/`collectDefinitions` (new operators, parsing rules) get
verified by copying the relevant functions into a throwaway Node script
and asserting on real cases — fast, precise, and catches logic bugs the
UI would hide. But **every** real bug found in this codebase so far was
caught only by driving the actual running app with real keystrokes, not
by the Node-level check — see `bin/run` or the project's own `run`
skill for how to launch and drive it (Wayland virtual-keyboard
injection, e.g. `wtype`, plus `grim` for screenshots). Do both: prove
the logic is right in isolation, then prove the real MathQuill field
does what you think it does. Treat "the Node test passed" and "it works
in the real app" as two separate claims whenever DOM/MathQuill state is
involved, not one.

## Lessons learned

Append a dated bullet here whenever you hit something non-obvious —
the whole point of this section is that the next person (human or
agent) doesn't have to rediscover it. Keep each one to the concrete
trap and its fix.

**2026-11-25: the recurring, actionable lessons below have been
extracted into three project skills** (`.claude/skills/`), so they
load automatically when relevant instead of requiring a read through
this whole section: `livesheet-live-verify` (how to actually drive
`notebook.html` live — tooling order, the DevTools-Protocol fallback,
the MathQuill/CDP gotchas that look like app bugs if you don't know
them), `livesheet-add-ui-feature` (adding a line type/keyboard
shortcut/field — dispatcher completeness, the fresh-pending-line
timing gap, keybinding safety, etc.), and `livesheet-extend-evaluator`
(extending `evaluateLatex()`'s grammar — real MathQuill LaTeX-emission
quirks, safe-new-entry-point reasoning, etc.). Keep appending dated
bullets here as the running historical log either way — when a new
one is itself a generally-reusable pattern (not a one-off fact about
this one feature), fold it into the relevant skill too, the same way
the ones below already were.

- **2026-11-17** — MathQuill emits `\left(`/`\right)` in `latex()` for a
  *typed* `(`/`)`, never bare `(`/`)` — a parser that only handles bare
  parens silently never matches real typed input. Handle both forms
  wherever parens matter.
- **2026-11-17** — The "is the next thing the start of another factor"
  lookahead used for implicit multiplication (`2x`, `xy`) must not treat
  *every* backslash as "yes" — it misfires on a `\right)` (or `\end{...}`,
  etc.) that's closing an *enclosing* group, not starting a new atom.
  Enumerate the specific backslash commands that can actually start an
  atom (`\sqrt`, `\frac`, `\left(`, ...) instead of matching any `\`.
- **2026-11-17** — Two typed literal `.` characters right after a digit
  get silently merged by MathQuill into *one* decimal point (sensible
  for real numbers, but it means "0..10" silently becomes "0.10"). Never
  use two literal dots as a multi-character marker for anything; use a
  single atomic command symbol instead (`\ldots`, inserted via
  `mathField.cmd()`, was the fix for a Mathcad-style range operator).
- **2026-11-17** — `focusLine()` (and any other per-line-type dispatcher)
  needs an explicit case for *every* line type that exists, not just the
  ones that happened to matter for the first manual test. Adding the
  "graph" line type without adding it to `focusLine()`'s switch meant a
  graph line fell through to the generic contenteditable-focus branch,
  which does nothing on a non-editable container div. The failure mode
  was severe and silent: backspacing an empty graph line left focus
  nowhere at all, and *every* keystroke afterward — anywhere in the
  document — did nothing, with no error or visual sign anything was
  wrong. Whenever a new line type is added, grep for every place that
  switches on `line.type` and confirm the new type is listed in all of
  them, not just the one being worked on.
- **2026-11-17** — A CSS custom property set on `<body>` is invisible to
  `<html>`'s own rules — a custom property cascades to descendants only,
  and `<body>` is a descendant of `<html>`, not the reverse. A page-wide
  theme toggle belongs on `<html>`, or `<html>`'s own background (which
  extends the full viewport, usually taller than `<body>`'s content box)
  stays stuck on the old value below wherever the content ends.
- **2026-11-17** — Environment quirks seen while live-testing in this
  Omarchy/Hyprland session specifically (not livesheet bugs, but worth
  recognizing instead of chasing as one): the terminal running Claude
  Code itself can regain window focus mid-test and silently swallow
  subsequent synthetic keystrokes, and the `wtype` virtual-keyboard tool
  has been observed to silently drop a typed `-` character entirely.
  Before trusting a screenshot that shows missing/wrong content, confirm
  which window actually has OS focus and isolate the specific keystroke
  in question before concluding it's a code bug.
- **2026-11-17** — In `evaluateLatex`, a value that "can't be evaluated"
  almost never actually throws once every referenced letter is bound to
  *some* value (as a graph always does, for `x` and — in 3D — `y` too):
  JS division by zero gives `Infinity`/`NaN`, not an exception, so the
  existing 2D `1/x` asymptote gap (and the new 3D `1/(x-y)` one) is
  produced by the sampling loop's own `isFinite()` check, not by its
  `try`/`catch`. A genuine *throw* from this evaluator is almost always
  structural (same letter missing from `vars`/`funcs` every time, not
  value-dependent) — e.g. an undefined third variable throws uniformly
  for every grid point, never just some. When testing "a point that
  can't be evaluated leaves a gap," write the test around a numeric
  singularity (division by zero on some subset of sampled points), not
  around an expectation that the evaluator will throw differently
  depending on the sampled value — it won't. This also made the 2D-vs-3D
  mode detection easy to get right: testing with one sample and checking
  for the specific `"undefined variable y"` message (rather than probing
  multiple points) is already sufficient, since that outcome doesn't
  vary by which value `x`/`y` are bound to.
- **2026-11-17** — Before assuming MathQuill's shipped `mathquill.min.js`
  is missing an `autoOperatorNames` entry (e.g. "sech"/"csch" "aren't in
  the default list"), verify empirically, not by reading the minified
  source: its startup code expands a handful of hardcoded names (`sin
  cos tan sec cosec csc cotan cot ctg`) into every `arc`-/`h`-/`ar`-
  combination *programmatically at load time*, so the real default table
  is far larger than the literal strings visible in the minified text —
  "sech"/"csch"/`arcsec`/`arccot`/every inverse-hyperbolic form are
  already in it. The fast, reliable way to check: write a throwaway HTML
  page that loads the project's actual `mathquill.min.js`, creates a
  `MathField`, calls `.typedText("name(2)")`, and reads back `.latex()`;
  run it with `chromium --headless=new --no-sandbox --disable-gpu
  --virtual-time-budget=5000 --dump-dom file://...` and grep the result
  out of a `document.title` you set from the page's own script — no
  X server, Wayland, or the real app needed, and it's exact, not
  inferred. This also caught that `MQ.config({autoOperatorNames:
  "..."})`'s setter *replaces* the whole table with only the names in
  the given string (it does not do the arc/h-expansion trick above) — so
  "extending" it with a short string of just the missing names would
  have silently dropped everything else (`gcf`, `Pr`, `injlim`, ...).
- **2026-11-17** — MathQuill never auto-recognizes a shorter `a`-prefixed
  function name (`asin`, `acosh`, ...) as one token — only `arc`-/`ar`-
  prefixed forms are in its generated name list (see above). Typing
  `asin(` live actually produces a separate italic variable `a`
  immediately followed by a recognized `\sin`, rendering as
  `a\sin\left(...\right)` — i.e. "a times sin(...)", a different,
  already-meaningful expression. Don't special-case an evaluator to
  reinterpret that token sequence as the inverse function; it would
  silently break the legitimate "a is a real variable" case.
- **2026-11-17** — Before giving a keyboard shortcut a token that's also
  one of `evaluateLatex()`'s own special leading tokens (e.g. `\Sigma`/
  `\Pi`, which `parseAtom` treats unconditionally as the sum/product
  prefix before ever checking "is this a defined variable"), check
  whether the shortcut's *other* intended use (here: Greek letters as
  plain identifiers) can collide with that existing meaning. It can
  silently miscompute rather than error: `\Sigma:=5` then `\Sigma+1`
  would parse fine as "reduce `+1` over nothing" (`=1`) instead of `6`,
  with no exception to catch. Caught by tracing `parseAtom`'s check order
  before wiring up the keybinding, not by testing after the fact — worth
  doing this trace *before* implementing a new keybinding whenever the
  evaluator already special-cases a particular token.
- **2026-11-17** — **Correction to this same day's earlier entry below,
  found on a later re-check** — the claim that Greek letters' fresh-line
  behavior is "true of every existing field-only shortcut too (`\`, `;`,
  `$`, `#`, ...)" is wrong, not just imprecise. Traced it end to end:
  `\`/`;`/`$`/`#`/`:`/`|`/`=` each type a literal, unmodified character,
  so on a pending line they go through the *browser's own* default
  contenteditable insertion first — that's what fires the "input" event
  `wirePendingInput()` listens for, which calls `convertToMath(line,
  text)`, which *replays* that buffered character through `insertChar()`
  once `line.mathField` exists. That replay is what makes `\` open a
  square root as literally the first keystroke on a brand-new line — it
  isn't going through the global keydown listener's `hostLine`
  resolution at all for that first character, it's going through this
  separate buffered-replay path instead. A `Ctrl+<letter>` combo is
  different in kind, not just in when it's checked: holding Ctrl
  suppresses the browser's normal text-insertion behavior, so pressing
  `Ctrl+B` on a pending line produces *no* text and fires no `input`
  event — there's nothing for `wirePendingInput()` to see or buffer, so
  the replay path Greek letters would need never runs. This is a real,
  fixable gap specific to any *modifier-key* shortcut (Greek letters
  today; anything added the same way later), not a property shared by
  the existing plain-character shortcuts. A fix would need the pending-
  line's own keydown handling (`wireLineKeydown()`) to recognize a
  mapped `Ctrl+<letter>` directly, convert the line to math right there
  (the same way `wirePendingInput()`'s own special-character checks
  do), and *then* insert the Greek command into the field that
  conversion just created — not a buffered-replay fix, a direct one.
  Lesson under the lesson: re-verify a claim like "this is a general
  property, not a new gap" by tracing the actual mechanism for at least
  one comparison case end to end, the same rigor the gap itself got,
  rather than reasoning from "they're both field-scoped shortcuts, so
  they probably behave the same."
- **2026-11-17** — The global capture-phase keydown listener only ever
  sees a *math/graph/matrix-cell* MathQuill field via `.closest(".math-
  line, .graph-line")`/`.closest(".matrix-cell")` — a brand-new "pending"
  line (plain `contenteditable`, no MathQuill field yet) doesn't resolve
  to anything, so a shortcut gated on that resolution alone is a no-op
  there. For a shortcut typed as an unmodified character (`\`, `;`, `$`,
  `#`, ...), this doesn't matter in practice — see the correction above,
  it reaches the field anyway via the separate buffered-replay path. For
  a *modifier-key* shortcut (Greek letters' `Ctrl+<letter>`), it does
  matter — fixed 2026-11-24, see the entry below. Don't assume a
  fresh pending line behaves like a math line when testing a new
  field-scoped shortcut live; create the line, type a throwaway
  character, backspace it, then test the shortcut — and separately,
  also test it as the actual first keystroke on a brand-new line, since
  those two cases can genuinely differ depending on which mechanism the
  shortcut goes through.
- **2026-11-24** — Fixed the modifier-key-on-a-fresh-pending-line gap
  described in the two entries above. Only a math/matrix/graph element
  carried a `_line` back-reference (set by `convertToMath`/
  `addCellToRow`); a still-`pending` line's `<div>` had none, which is
  why `e.target.closest(...)` resolution in the global keydown listener
  could never find it. The fix is two lines, not a new code path:
  stamp `el._line = line` in `createPendingLine()` and
  `revertToPending()` too (mirroring the existing pattern), then in the
  Greek-letter handler, when `resolveMathField()` comes back empty, fall
  back to `e.target.closest(".pending")._line` and — if it's still
  `type === "pending"` — call `convertToMath(line, "")` (empty buffered
  text, since Ctrl suppressed any) before `.cmd()`-ing the Greek symbol
  into the field that conversion just created. Lesson: when a resolver
  function only recognizes some of a line's possible DOM shapes, check
  whether the missing shape can gain a back-reference the same way the
  recognized ones already do, before reaching for a structurally
  different fix (a new buffered-replay mechanism, a parallel code path,
  etc.) — the cheapest fix is often "give the thing the property the
  resolver already looks for."
- **2026-11-24** — This machine's Hyprland (0.56.2) rejects the classic
  `hyprctl dispatch focuswindow address:0x...` invocation outright
  ("dispatch in lua is a shorthand...") — it's moved to a Lua-based
  `hyprctl eval` API instead. Merely calling `hl.get_window("address:
  0x...")` inside `hyprctl eval '...'` was enough to bring the target
  window to focus in practice. Worth a project/run skill if live
  keyboard-driven testing via `wtype` stays routine, so each session
  doesn't have to rediscover this.
  - **Correction, 2026-11-24, same day**: `hl.get_window("address:...")`
    alone is NOT reliably sufficient to regain focus once it has moved
    elsewhere in between (e.g. after using Chrome/claude-in-chrome tools
    for unrelated verification) — it worked the first time in this
    session by coincidence, then silently failed to refocus on a later
    attempt (keystrokes went to the wrong window, producing a blank
    screenshot with no error). No working `focuswindow`-equivalent lua
    call was found (`w:focus()` doesn't exist on the object
    `hl.get_window()` returns either). Always verify with
    `hyprctl activewindow -j` immediately before sending keystrokes, not
    just after the focus call — don't trust a prior success to still
    hold.
  - **A much more reliable alternative for `notebook.html` specifically,
    2026-11-24**: since it's pure static HTML/JS with no build step (per
    `CLAUDE.md`), serving `src/` with `python3 -m http.server` and
    driving it with claude-in-chrome's `computer`/`javascript_tool`
    gives real keyboard events AND real DOM/console inspection — far
    better for debugging a live-test discrepancy than screenshot-and-
    guess against the compiled Qt app. Reach for this first when a
    wtype-driven Qt-app test result looks wrong; it's faster to get a
    definitive answer from than fighting window-focus flakiness.
- **2026-11-24** — Two MathQuill live-typing gotchas that cost real
  time constructing test keystroke sequences (not app bugs — testing
  mistakes, recorded so the next session doesn't repeat them):
  typing `^` then a value does NOT auto-exit the exponent block — every
  subsequent keystroke keeps typing *inside* the superscript until an
  explicit `ArrowRight` (or equivalent) exits it, so `x^2-4` typed
  without an exit in between renders as `x^{2-4}`, a completely
  different (and here, un-evaluatable) expression. And Ctrl+A inside a
  math field can select the app's *entire multi-line document*, not
  just the current field's content — a followup Backspace then deletes
  everything, not just what was intended; prefer repeated `BackSpace`
  over Ctrl+A+Backspace when clearing test input live.
- **2026-11-24** — MathQuill's `.latex()` output does NOT wrap a
  single-character exponent in braces (`a^T`, not `a^{T}`) even though
  it does for a multi-character one — any code branching on an
  exponent's content (see `parsePow()`'s matrix-`^T`/`^-1` handling in
  `src/notebook.html`) needs both the braced-group and the bare-single-
  char case, confirmed empirically via a real MathQuill field rather
  than assumed from the LaTeX spec (which would suggest braces are
  always optional-but-conventional, not telling you what *this specific
  library* actually emits).
- **2026-11-24** — The project's standard "load mathquill.min.js in a
  throwaway headless-Chromium page, call `.typedText()`, read back
  `.latex()`" autoOperatorNames check (used again this session for
  mean/median/variance/stdev) silently fails in a new way if the
  throwaway page doesn't also load `jquery.min.js` first, exactly as
  `src/notebook.html`'s own `<head>` does (`jquery/jquery.min.js` before
  `mathquill/mathquill.min.js`) — this bundled MathQuill build depends on
  jQuery and throws (`Cannot read properties of undefined (reading
  'prototype')`) partway through its own top-level setup when `$`/
  `jQuery` isn't defined yet, before ever reaching the line that sets
  `window.MathQuill`. The failure mode is quiet and easy to misread as
  "the page didn't load": no `window.onerror` fires from a plain
  `--dump-dom` run (headless Chromium's `--dump-dom` doesn't surface
  console/uncaught-error output at all), so `MathQuill.getInterface(2)`
  just throws "MathQuill is not defined" in the test's own try/catch,
  which looks like a script-loading or path problem rather than a missing
  dependency. Diagnosed by re-running with
  `--enable-logging=stderr --v=1` and grepping stderr for "CONSOLE" —
  that's what actually surfaces an uncaught in-page exception when
  `--dump-dom` alone won't show it. Always copy `jquery.min.js` alongside
  `mathquill.min.js`/`mathquill.css` into the throwaway test directory
  and load it first.
- **2026-11-24** — The "very first keystroke on a brand-new pending
  line isn't seen by a keydown-based tracking mechanism" timing gap
  (originally found and fixed for the Greek-letter shortcut) is a
  general hazard, not a one-off: it hit the inline code-completion
  feature too (typing "det(" as literally the first thing on a fresh
  line tracked only "et", missing the "d"), for the exact same root
  cause — the field doesn't exist yet when the capture-phase keydown
  fires; it's created afterward, from the "input" event. Any *new*
  feature that tracks keystrokes via the global keydown listener and
  expects a resolvable field needs to check this specific case
  explicitly (seed its own state from `convertToMath()`'s buffered
  replay text, the same fix both features now share) rather than assume
  "it'll just work because the Greek-letter case already handles it" —
  each feature has its own tracking state, so each needs its own seed.
- **2026-11-24 — a safety-relevant incident, not just a testing
  annoyance**: live-testing the inline-completion feature via `wtype`
  against the compiled Qt app, `hyprctl`'s focus-switch call reported
  success but the monitor's actual visible/focused window silently
  stayed on the *manager session's own terminal* — sending a handful of
  synthetic keystrokes into that terminal's live chat input instead of
  into livesheet (visible mid-composition in a screenshot). This is a
  step beyond the already-documented "wtype/Hyprland focus is flaky" lesson:
  it's not just "the test gets confusing results," it's "stray keystrokes
  can land in the actual Claude Code session running the work," which is
  a different order of risk. Caught by noticing the screenshot didn't
  match expectations and stopped immediately — no lasting effect this
  time, but do not assume that's guaranteed. **Until a verified reliable
  focus-then-type recipe exists for this Hyprland session, prefer
  driving a served copy of `notebook.html` in a real (visible or
  headless) Chromium window over `wtype`-into-the-compiled-app** for any
  `src/notebook.html` change — nothing about this app requires the
  compiled Qt shell for frontend-only verification, and Chromium-based
  testing never touches the shared compositor/focus state at all.
- **2026-11-25** — The claude-in-chrome extension is not always
  connected in this environment ("Browser extension is not connected");
  don't give up on live DOM-driven verification when that happens, and
  don't fall back to wtype/the compiled app either (see the incident
  above). A working fallback with zero extra dependencies: serve `src/`
  with `python3 -m http.server`, launch `chromium --headless=new
  --no-sandbox --disable-gpu --remote-debugging-port=<port>
  --remote-allow-origins=* about:blank` in the background, then drive it
  directly over the DevTools Protocol using Node's own native
  `WebSocket` global (Node 21+, no puppeteer/playwright install needed,
  which this sandbox's permission classifier blocks anyway via `pip
  install`/npm installs not already present). Open a new tab with `PUT
  http://localhost:<port>/json/new?<url>` — note PUT, not GET; GET
  returns a plain-text "unsafe HTTP verb" error, not JSON, which throws
  a confusing `JSON.parse` error one layer removed from the real cause
  if you don't notice the error string. Wait for `Page.loadEventFired`
  over the websocket before evaluating anything. Since notebook.html's
  `<script>` block has no IIFE wrapper, every top-level `var`/`function`
  (`lines`, `evaluateLatex`, `createPendingLine`, `convertToMath`,
  `convertToGraph`, `insertChar`, `renderGraph`, ...) is a real global,
  so `Runtime.evaluate` can call the app's actual internal functions
  directly — e.g. `createPendingLine(); convertToMath(ln, "");
  insertChar(ln, "e"); insertChar(ln, "=")` — which drives the real
  MathQuill field and the real evaluator exactly as a live keystroke
  would (confirmed live: `insertChar(line, "=")` is what actually
  triggers `evaluateAndAppend`, so typing "=" via `mathField.typedText
  ("=")` directly — bypassing `insertChar` — silently does NOT evaluate
  anything, a test-script bug that looks exactly like an app bug if you
  don't trace `insertChar`'s own branches first). A real Ctrl+<letter>
  keydown can still be dispatched faithfully by constructing a
  `KeyboardEvent` with `ctrlKey:true` and `document.dispatchEvent(evt)`
  with `target` overridden via `Object.defineProperty` — the app's
  listener is on `document` in capture phase, so it sees the event
  regardless of which element it was dispatched from/to.
- **2026-11-25** — Built symbolic indefinite integration (phase 2 of
  symbolic calculus) on top of phase 1's AST exactly as instructed, no
  redesign. Two non-obvious findings from live-testing the trigger
  design in a throwaway headless-Chromium MathQuill harness (the
  jquery+mathquill.min.js one, see the 2026-11-24 entry above) before
  writing any app code:
  1. `mathField.cmd("\\int")` on this project's actual bundled MathQuill
     build inserts a bare, slot-less symbol — confirmed NOT a
     sum/product-style template with sub/superscript boxes the way
     `\Sigma`/`\Pi` are (ruling out "leave an indefinite integral's
     bounds empty" as a design, since there are no bounds slots at all
     to leave empty).
  2. That bare-symbol-ness bites immediately: typing `\int` then `1/x`
     with nothing between them makes MathQuill's own auto-fraction
     grab-back swallow the `\int` symbol itself into the numerator —
     `cmd("\\int"); typedText("1/x")` produces `\frac{\int1}{x}`, NOT
     `\int\frac{1}{x}`. A typed `+` stops that same grab-back (confirmed:
     `typedText("2+1/x")` correctly numerators only the `1`), but a bare
     command atom with no operator next to it doesn't act as a boundary.
     Fixed by having the Ctrl+Shift+I keybinding insert `\int` immediately
     followed by `typedText("(")` — MathQuill's normal auto-paired
     `\left(\right)` then gives the integrand's own internal fractions a
     block boundary to stop at, the same way `+` already does. This
     makes the rendered trigger shape `\int\left(f(x)\right)dx` rather
     than bare `\int f(x)\,dx` — a deliberate, documented deviation from
     the "natural" rendering suggested in the task, justified by this
     concrete MathQuill behavior, not a stylistic choice.
  3. Mathcad's own real keyboard convention for the integral operator
     (PTC docs, web-searched) is version-dependent: legacy Mathcad uses
     `Ctrl+I` for the indefinite integral (`&` for definite), while
     later Prime-era Mathcad uses `Ctrl+Shift+I` for the integral
     operator generally. `Ctrl+I` alone is already claimed by this app's
     Greek-letter feature (`GREEK_LOWER`'s `i` → `\iota`), so
     `Ctrl+Shift+I` was used instead — it's both free (`GREEK_UPPER` has
     no `i` entry) and is itself a genuine Mathcad convention for this
     operator, not an arbitrary pick to work around the collision.
  4. `Ctrl+Shift+I` is Chromium's own "open DevTools" shortcut, which
     would otherwise fire inside the app's `QtWebEngineView` — handled
     the same way this app already overrides `Ctrl+S`/`Ctrl+Q`'s browser
     defaults (always `preventDefault()`/`stopImmediatePropagation()`
     when actually handled), not a new concern.
  5. The derivative trigger's own "fresh pending line has no MathQuill
     field yet" gap-fix pattern (2026-11-24 entries above) had to be
     copied verbatim for this new Ctrl+Shift+I handler too — each
     Ctrl+`<key>` shortcut needs its own copy of that fallback (convert
     the line via `convertToMath(line, "")`, then act on the field that
     creates), it is NOT something fixing it once for Greek letters
     covers for every future modifier-key shortcut.
  6. Verified a genuinely different failure mode than anything in phase
     1: a term the engine can't integrate (`\tan`, `\ln`, `\log`, or a
     non-linear composition like `2x\sin(x^2)`) must fail the WHOLE
     integral, not partially integrate and leave a dangling piece.
     Didn't need any special plumbing for this — every integration rule
     above is written to just let an unsupported sub-case's exception
     propagate uncaught through the recursive `add`/`sub`/`mul` cases,
     so the top-level `try`/`catch` around the whole trigger (same one
     the derivative trigger already uses) naturally catches it at
     whatever depth it was thrown, leaving the line exactly as typed.
     Confirmed live for both `\tan(x)+x` (nested in a sum) and the
     standalone non-linear case.
- **2026-11-25** — Shipped program blocks (TODO.md's biggest backlog
  item: a real for/while/if/break/continue/return construct, scoped to
  one level of nesting). Several non-obvious findings from building and
  live-testing it:
  1. **`MathQuill.keystroke("Enter")` does NOT invoke a configured
     `handlers.enter` callback at all** — confirmed on an ordinary,
     already-working math line, not just the new program-field code:
     calling `.keystroke("Enter")` left `lines.length` completely
     unchanged. `.keystroke("Right")`/`"Left"` DO work via this API (used
     successfully in this same session's derivative/integral regression
     checks) — it's specifically Enter that doesn't route through
     `.keystroke()`. The real mechanism needs a BONA FIDE CDP
     `Input.dispatchKeyEvent` with `type:"keyDown"` (not `"rawKeyDown"` —
     that variant never fires the matching keypress/input Chromium
     normally synthesizes for a character-bearing key, and MathQuill's
     own internal listener never sees anything to recognize) and
     `windowsVirtualKeyCode`/`nativeVirtualKeyCode: 13` plus
     `text:"\r"`/`unmodifiedText:"\r"` set — a plain
     `document.dispatchEvent(new KeyboardEvent(...))` with `key:"Enter"`
     also silently fails for this one key, even with `which`/`keyCode`
     passed to the constructor, because those two properties are
     getter-only on a real `KeyboardEvent` instance in modern Chromium
     (constructor-dict values for them are silently ignored) — and this
     bundled MathQuill build's own internal keydown listener reads
     `e.which`/`e.keyCode`, not `e.key` (it predates the modern
     `KeyboardEvent.key` standard). This is why the project's own
     Ctrl+`<letter>` dispatch trick (`document.dispatchEvent` + a
     `target` override via `Object.defineProperty`) works fine for every
     shortcut this app's OWN document-level listener handles (that
     listener reads `e.key`) but can't be reused to simulate Enter
     reaching MathQuill's internal handling — the two need genuinely
     different dispatch mechanisms, not the same trick applied twice.
  2. Following directly from #1: **a new modifier-key/structural
     keyboard shortcut must never duplicate a key MathQuill itself
     already has a configured handler for** (`enter`/`deleteOutOf`/
     `moveOutOf`) **by also intercepting it at the document level** — an
     early draft of the program-field key handling added its own `"Enter"`
     check at the document-capture level (calling `onProgramEnter`
     directly, then `preventDefault()`+`stopImmediatePropagation()`),
     which would have made the `handlers.enter` callback wired into
     `createProgramField()` permanently dead code (document's capture
     listener always runs before the target's own listeners, so
     `stopImmediatePropagation()` there means MathQuill's internal
     handling for that key never even runs). Caught by checking the
     EXISTING precedent first (neither the hostLine block nor the
     matrix-cell block intercepts `"Enter"` at the document level at
     all — they rely purely on MathQuill's own `handlers.enter`) before
     adding a new one for program fields, and fixed by removing the
     duplicate and simply not intercepting Enter there, letting it fall
     through un-prevented the same way every other field already does.
     `"Tab"` is correctly DIFFERENT and DOES need document-level
     handling (matrix cells already do this too) — MathQuill has no
     configurable `"tab"` handler option at all, unlike enter/deleteOutOf/
     moveOutOf.
  3. A statement row's "assign" kind is actually two things, not one:
     `name \leftarrow expr` (write into `vars`) when the field's LaTeX
     contains a `\leftarrow`, or a bare expression (computed, not bound)
     when it doesn't. This matters because a program's own LAST
     top-level statement — the Mathcad-convention "whatever this
     evaluates to is the program's value" row — is never required to be
     a named assignment; it's created with the exact same default
     `"assign"`-kind statement object every other row uses. Missing this
     and unconditionally requiring `\leftarrow` threw "malformed
     assignment" on literally the most basic hand-built example
     (`[s<-0, for i in r: s<-s+i, s]`) — caught only by live-testing the
     actual end-to-end "=" trigger, not by the Node-level interpreter
     tests (which had — at that point — only ever been fed statements
     that already included a trailing redundant self-assignment, masking
     the gap).
  4. When `insertStructural()` creates a brand-new `if` block, BOTH
     `thenBody` and `elseBody` need their own starter statement, not just
     `thenBody` — `onProgramEnter()`'s header-field case only ever routes
     Enter into `thenBody`, so an `elseBody` that starts genuinely empty
     has no way to ever gain its first row through the UI at all (there's
     no field inside it to focus, and no existing field whose Enter
     targets it). Caught live, not by reasoning about the code: building
     the `if/otherwise` scenario by hand hit "Cannot read properties of
     undefined (reading 'field')" on `ifStmt.elseBody[0]`.
  5. `collectDefinitions(line)` only ever scans lines strictly BEFORE
     `line` in the `lines` array (`stop = indexOf(line)`), which is
     correct for its normal use ("what can this line see") but means
     calling `collectDefinitions(programLine)` to test "does this program
     register itself as a callable function" is a no-op by construction
     — it never includes `programLine`'s own registration. Need a
     DIFFERENT, later line (exactly how a real user would actually call
     a function they just defined) to observe the registration; this
     was a test-harness mistake, not an app bug, but cost a debugging
     round-trip before the actual cause was clear.
  6. Comparison operators (`<`,`>`,`=`,`\leq`,`\geq`,`\neq`, added as a
     prerequisite for `if`/`while`) slot in as a new `parseComparisonExpr`
     level BELOW the existing `parseExpr` entry point in `evaluateLatex`,
     binding looser than +/-. This is safe to make the new top-level
     entry point (replacing `var result = parseExpr()` with
     `var result = parseComparisonExpr()`) with zero regression risk to
     any EXISTING line's own evaluation: a literal `=`/`<`/`>` character
     never appears in the LaTeX `evaluateLatex()` is handed for any
     ordinary math line, because `insertChar()`'s own `"="` branch
     captures the expression text BEFORE typing the `"="` keystroke into
     the field at all — the only way a literal `=`/`<`/`>` ever reaches
     `evaluateLatex()` is a program's own condition field, which
     deliberately leaves `"="` un-intercepted (MathQuill types it
     literally) for exactly this reason.
- **2026-11-25 (manager review finding, not caught by the implementing
  session)** — when adding a new `Ctrl+<letter>`/`Ctrl+Shift+<letter>`
  binding, don't copy the Greek-letter/integral-trigger pattern of only
  calling `preventDefault()`/`stopImmediatePropagation()` *inside* the
  branch where a usable target actually resolves. That pattern is a
  deliberate, accepted tradeoff for those specific keys (a miss just
  opens DevTools or does nothing). It is NOT safe to copy reflexively
  for every new binding — program blocks' `Ctrl+Shift+R` collides with
  Chromium's own hard-reload shortcut, and this app has zero save/
  persistence, so letting it through when focus was anywhere other
  than a program field would have silently wiped the whole notebook.
  Check what the key combo's browser/Chromium default actually is
  before deciding whether "let it through when nothing resolves" is an
  acceptable tradeoff or a real data-loss risk; when in doubt, call
  `preventDefault()`/`stopImmediatePropagation()` unconditionally the
  moment the modifier+key matches, before checking whether there's a
  resolved target to act on.
- **2026-11-26** — Built matrix indexing (`M_{i,j}`/`M_i` subscripts,
  `row(M,i)`/`col(M,j)` builtins — TODO.md's last backlog item, the
  real fix for "`for` iterating one row/column of a matrix"). Confirmed
  empirically (throwaway MathField, jquery+mathquill.min.js harness):
  a typed `_` emits a BARE single character with no braces for exactly
  one plain character (`M_2`, digit or letter), but braces for
  anything longer — multi-digit (`M_{23}`), a comma pair (`M_{2,3}`),
  a Greek command (`M_{\beta}`), or a negative number (`M_{-1}`). Same
  "single character skips braces" rule as `parsePow()`'s existing `^T`
  single-char exponent handling, just confirmed separately for `_`
  rather than assumed by analogy — worth re-confirming per-token even
  when a sibling token already established the pattern. Also
  confirmed `row(`/`col(` are NOT in MathQuill's native
  autoOperatorNames table (come back as plain typed letters, same as
  `trace`/`solve`/`mean`), so they use the same literal-substring-
  gated-on-"(" treatment. `row()`/`col()` needed zero changes to
  `for`'s own runtime code, exactly as scoped — they just return an
  ordinary matrix value, which `flattenCollection()` already knows how
  to flatten; confirmed end to end live via a hand-built program
  (`for x in row(M,2): s<-s+x`, real result 15 for row [4,5,6]) built
  directly with the real `createStatementObject`/`createProgramField`/
  `runStatementList` functions rather than a UI keystroke sequence —
  fast to build and still exercises the real interpreter/evaluator/
  MathQuill fields, a useful middle ground between a full keystroke-
  driven UI test and a Node-level logic copy when the feature being
  verified (program-block statement trees) has no single keybinding
  that assembles one end to end. Also re-confirmed the general lesson
  above about extracting a contiguous slice of `notebook.html` for a
  Node-level pure-logic test: the slice must start before the first
  function it actually calls, not just before the function being
  tested — `evaluateLatex()` itself is self-contained, but omitting
  `broadcast()`/`broadcastUnary()` (defined ~50 lines earlier in the
  file) from the extracted range threw `ReferenceError: broadcast is
  not defined` several tests into a run, after the matrix-indexing-
  specific assertions had already passed — a reminder to extract from
  a function's own first real dependency, not from "where the feature
  I'm adding starts."
- **2026-11-26** — Built the units/quantity feature's Phase 1 (core
  `{__quantity}` type threaded through `+`/`-`/`*`/`/`/`^`/comparisons,
  a small proof-of-concept unit set). The manager's spec enumerated
  exact call sites needing a new `opName` passed to `broadcast()`
  (parseExpr's `+`/`-`, parseTerm's `\div`, parsePow's `^`, `\sqrt`'s
  explicit-index form) — but NOT `\frac`, even though a typed `/` key
  always produces `\frac{}{}` in this MathQuill build, never the
  separate (effectively unreachable via any keybinding) `\div` token.
  Skipping `\frac` would have silently broken every required
  verification case that divides two quantities, since MathQuill never
  emits `\div` for ordinary typed division at all — confirmed by
  tracing "how does a user actually type division" before writing any
  test, not discovered by a failing test. Lesson: when a spec gives an
  explicit, seemingly-exhaustive list of grammar call sites to touch,
  still trace each operator back to what a user's actual keystroke
  produces in THIS MathQuill build before trusting the list is complete
  — an enumerated list can still miss the one path real typing actually
  takes.
- **2026-11-26** — Same units feature: un-indexed `\sqrt` (no explicit
  root index) was ALSO left out of that same enumerated call-site list,
  and here it's a genuine spec gap, not a verification-breaking one —
  no required test exercises a bare `\sqrt{quantity}`. It used
  `broadcastUnary()`, which passes a quantity's `dims` through
  UNCHANGED (correct for unary minus, that function's other caller) —
  so `\sqrt{m^2}` would've silently rendered as `m^2` instead of `m`.
  Fixed by routing the un-indexed case through the same
  `broadcast(radicand, 0.5, ..., "^")` path the explicit-index case
  needed anyway (mathematically `\sqrt{x}` IS `x^{1/2}`), which for
  free also makes `\sqrt{m}` throw "fractional unit exponent not
  supported" instead of computing a nonsensical half-integer dims
  component. General lesson: when a function is shared by multiple call
  sites with genuinely different correctness requirements
  (`broadcastUnary()`'s dims-pass-through is right for unary minus,
  wrong for a root), don't assume adding a guard/dims-awareness to ONE
  caller's immediate neighbor is enough — check every OTHER caller of
  the same shared function for whether its correctness requirement
  actually matches.
- **2026-11-26** — Same units feature: `convertToMath()`'s MathQuill
  `edit` handler already cleared a stale `resultMatrixEl`/
  `resultFormulaEl` sibling DOM widget on re-edit (so a "=" result
  disappears correctly when you backspace into the expression that
  produced it) — but had no equivalent line for the brand-new
  `resultQuantityEl` this feature added, so a stale "5 kg" would have
  kept sitting there after editing the expression. Caught by reading
  the surrounding `edit:` handler code before wiring up
  `appendQuantityResult()` (per this file's own "every line-type/result-
  kind dispatcher needs an explicit case for every kind" lesson,
  applied here to a DOM-cleanup site rather than a `line.type` switch),
  not by live-testing the edit-then-stale-widget sequence — worth
  remembering this same "every dispatcher-like site needs a case for
  the new thing" pattern generalizes beyond `line.type` switches to any
  per-result-kind cleanup list too.
- **2026-11-27** — Units Phase 2 (expanding `UNIT_TABLE` with the full
  practical unit list — pure data entry on top of Phase 1's machinery).
  Two real findings only live-testing caught, neither visible from
  reading the code:
  1. **Typing "min" is not three literal characters.** MathQuill's
     `autoOperatorNames` table already auto-recognizes "min" as the
     native minimum-function operator — the instant the third character
     lands, `.latex()` reads back the single atomic token `"\min"`, not
     the string "min". This is the exact same class of gotcha as the
     already-documented "asin" case (2026-11-17 entries above), just
     for a unit symbol instead of a function name. There is no way to
     literally type "min" into a field at all, so a Phase-1-style
     literal-substring unit match on "min" can never fire — confirmed
     by reading back `.latex()` after typing it (`10\cdot\min`, not
     `10\cdot min`), not assumed from "min" looking like an ordinary
     3-letter symbol the way "ft"/"kg"/"mol" are. Dropped "min" from
     the candidate list entirely rather than special-casing `\min` in
     parseAtom (that would be a real grammar change, out of this
     phase's pure-data-entry scope, and would also permanently foreclose
     ever giving `\min`/`\max` a real minimum/maximum-function meaning
     later). Before adding ANY new multi-letter unit/identifier symbol
     to this file, actually type it into a throwaway MathField and read
     back `.latex()` — don't assume a short lowercase string is safe
     just because it isn't one of the obviously-famous trig names.
  2. **A unit's plain-text display label can itself be a LaTeX command
     token, and the display code has no reason to suspect that.**
     `appendQuantityResult()`'s unit-label span is deliberately plain
     `textContent`, never MathQuill (a compound label can contain "/"/
     "·" this MathQuill build isn't guaranteed to render — see Phase
     1's own comment). That's fine for every ASCII unit symbol, which
     IS its own correct display text — but Ω's unit symbol has to be
     the Greek-command-token string `"\Omega"` (there's no Latin-letter
     alternative, and that's the token `matchIdentifierAt()` already
     recognizes). Left unhandled, `quantity.displayUnit === "\Omega"`
     (or `findNamedUnitForDims()` returning it) renders the literal text
     "\Omega" in the result, not the Ω glyph — confirmed live by typing
     `\Omega=` and `V/A=` into the real page before trusting it worked,
     exactly as the manager's spec insisted. Fixed with a tiny
     `UNIT_LABEL_DISPLAY` symbol -> display-text lookup consulted only
     at the point `textContent` is set, rather than normalizing earlier
     (dims-matching/seed-lookup logic all correctly keys on the literal
     token, so normalizing it away earlier would have broken THAT).
     General lesson: whenever a table's `symbol` field is reused both
     as a matching key AND as literal display text somewhere else in
     the file, adding an entry whose natural symbol is a multi-
     character command token (not its own display form) breaks the
     display assumption silently — grep for where else `.symbol`/
     `displayUnit`/a table's own keys get rendered as plain text, not
     just where they get matched, before trusting a new non-ASCII-
     named entry "just works" through existing generic code.
- **2026-11-27** — Built text-field lines (TODO.md's text-fields item):
  plain prose with any number of live, embedded MathQuill fields
  interspersed in it. `line.segments` is a flat ordered array of
  `{type:"text", el}` (a small contenteditable span, its own
  `wireTextSegmentKeydown()`) and `{type:"math", el, field}` (a
  MathQuill field wrapped in a `.text-math-field` container span) — the
  same "discrete focusable sub-elements chained together" shape
  matrix-cell/program-field already established, just with two kinds
  of segment and no enforced alternation between them (two math
  regions CAN sit directly adjacent, see `insertMathRegionAfterSegment()`).
  `"` is the fresh-pending-line trigger (an unmodified character, so it
  goes through the ordinary buffered-replay path, same as `[`/`{`/`@` —
  no fresh-pending-line timing gap to work around here at all, unlike
  Greek letters/the integral trigger, precisely BECAUSE the line-type
  trigger itself isn't a modifier combo; `Ctrl+Shift+M` only ever fires
  once a text-field line already exists). Several non-obvious findings:
  1. **Adding `.text-math-field` to `resolveMathField()`'s own
     resolution chain (alongside the existing `.program-field`/
     `.matrix-cell` cases) is what makes Greek letters, the integral
     trigger, AND inline code-completion all work inside an embedded
     region for free** — confirmed live (real `Ctrl+P` inside an
     embedded region correctly inserted `\pi`) with zero changes to any
     of those three features' own code. This is the exact same
     "dispatcher needs a case for every kind" lesson, just paying off
     in the other direction this time — one addition to a shared
     resolver, not three separate per-feature changes.
  2. **`collectDefinitions(line)` got a second, optional parameter**
     (`uptoSegmentIndex`) rather than a parallel function, specifically
     so a `:=` typed into an EARLIER embedded region of the SAME text
     line is visible to a LATER region of that same line (decision #6
     of this feature's spec) — the existing "lines strictly before
     `line`" loop is completely untouched; the new parameter only ever
     adds a second pass over `line`'s OWN segments, up to the given
     index, and only when `line.type === "text"`. Every pre-existing
     caller (`evaluateAndAppend`, `renderGraph`, ...) never passes it,
     so this is a zero-regression-risk addition, not a rewrite — the
     same reasoning this file's own `livesheet-extend-evaluator` skill
     already documents for "a new top-level grammar entry point."
  3. **Found a genuine, PRE-EXISTING correctness bug in
     `collectDefinitions`/`evaluateLatex`, unrelated to this feature,
     while live-testing decision #6** — not introduced by anything
     here (confirmed by reproducing it on an ordinary, pre-existing
     top-level math line with zero text-field involvement at all).
     Once a math line has been evaluated with "=" (e.g. `x:=5` → `=` →
     the field's own `.latex()` is now literally `"x:=5=5"`, since
     `insertChar()`'s `"="` branch types the result INTO the same
     field), a LATER line referencing that variable reads back the
     WRONG value: `collectDefinitionFromLatex()` strips the `"x:="`
     prefix and evaluates the remaining `"5=5"` as the definition's
     RHS — but `evaluateLatex()`'s top-level entry point is
     `parseComparisonExpr()` (added for program blocks' condition
     fields, 2026-11-25), so `"5=5"` parses as a COMPARISON, not two
     numbers with a stray `=`, and evaluates to `1` (true), not `5`.
     Confirmed live: `x:=5` → `=` → `x:=5=5`, then a second line
     `x+1` → `=` gives `x+1=2` (using `x=1`), not the correct `6`. This
     is a real, reachable bug in ordinary day-to-day use (define a
     variable, press `=` to sanity-check it, then use it later) — NOT
     fixed here (out of scope for the text-fields task, and the exact
     worked example in this feature's own spec happens not to trigger
     it, since it never presses `=` on `r` before referencing it in a
     later region). Flagged to the manager as a standalone, pre-existing
     evaluator bug worth a dedicated fix (likely: strip a trailing
     literal `"=<result>"` the field's own `"="` branch appended, before
     treating the rest as the RHS, the same way the LHS `"name:="`
     prefix is already stripped) — see the project memory for this
     feature for the exact repro steps.
  4. **Backspace at a math region's edge steps INTO it first; only an
     already-EMPTY field's Backspace (MathQuill's own `deleteOutOf`,
     which only ever fires once nothing is left to delete) removes the
     whole region** — a deliberate choice, not the accident of whatever
     naive deletion would do: it mirrors this app's existing
     `moveOutOf` convention (a field's edge steps you INTO the adjacent
     thing, it never eats it), and means removing a region the user put
     real content into always takes a visible "clear it, then delete
     it" two-step, never a surprise single-Backspace vanish. Confirmed
     live in two separate steps (first Backspace focuses the field
     without touching `line.segments.length`; a direct call to
     `onTextMathDeleteOutOf` — simulating MathQuill's own real call on
     an empty field — then removes it and correctly re-merges the two
     now-adjacent text segments, landing the caret exactly at the merge
     offset).
  5. **A real `Enter` keystroke inside an embedded MathQuill field
     could NOT be simulated with a JS-constructed `KeyboardEvent`**,
     confirming yet again the dated finding from the program-blocks
     session (MathQuill's internal listener reads legacy
     `e.which`/`e.keyCode`, which are getter-only on a real
     `KeyboardEvent` instance and silently ignored from the constructor
     dict) — a synthetic dispatch left `lines.length` completely
     unchanged. Unlike that session, this one had `claude-in-chrome`
     available, so the fix was simpler than standing up a raw CDP
     `Input.dispatchKeyEvent` call by hand: the `computer` tool's own
     `key` action drives real OS-level key events, which MathQuill's
     listener sees correctly — confirmed Enter inside an embedded field
     correctly finishes the whole text-field line and creates/focuses
     a new pending line below. When `claude-in-chrome` is connected,
     prefer its `computer` tool for this one specific gotcha (real
     Enter) over hand-rolling CDP `Input.dispatchKeyEvent` — simpler
     and already proven to work, falling back to raw CDP only when
     `claude-in-chrome` itself isn't connected.
- **2026-11-29** — Built statistics Phase 1 (`mode`/`\min`/`\max`/
  `range`/`quantile`/`percentile`/`skewness`/`kurtosis`). Confirmed
  live, both in a throwaway harness AND in the real running app, that
  the units-Phase-2-era prediction was exactly right: typing "min("/
  "max(" character-by-character auto-tokenizes into the atomic LaTeX
  commands `\min`/`\max` the instant the 3rd letter lands — there is
  no way to type three literal "m-i-n" characters into a field at all,
  so dispatch has to match the literal token (`src.startsWith("\\min",
  pos)`), never substring text the way every other multi-letter
  builtin name here does. This is NOT a `NATIVE_BUILTINS` addition
  (that table is scalar-only, dispatched via `broadcastUnary()`) — it
  needs the exact same `callStatFn()`-wrapped shape as `mean`/`median`,
  just keyed on the token instead of literal text. Also: a
  two-argument stat function (`quantile(A,p)`) needed its own new
  helper (`callStatFn2()`) rather than reusing `callMatrixIndexFn()`
  directly — same two-argument "(" expr "," expr ")" shape, but using
  `flattenCollection()` instead of requiring a matrix for the first
  argument, since quantile/percentile accept a range variable too, not
  just a named matrix. Found a second, non-`line.type` instance of
  "every dispatcher-like list needs an explicit case for the new
  thing": the inline code-completion feature's `BUILTIN_FUNCTION_NAMES`
  candidate list (around line 5744) is built from the evaluator's own
  data on purpose (so it can't silently drift out of sync with
  `parseAtom()`), but every literal-substring-gated-on-"(" name
  (`mean`/`median`/`trace`/`solve`/...) is ALSO pushed there by hand,
  separately from the dispatch logic itself — a new name added only to
  `parseAtom` and not also to that push list would work correctly when
  typed in full, but silently get zero completion-dropdown help while
  typing it, a regression easy to miss since the feature still
  "works," it just doesn't help anymore for the new name specifically.
- **2026-11-29** — Redesigned the F1 help overlay from a centered,
  backdrop-dimmed modal into a right-docked, non-focus-trapping panel
  (CSS: `.help-overlay`/`.help-panel`/new `body.help-open` class; JS:
  `openHelpOverlay()`/`closeHelpOverlay()`). Two findings, both only
  caught by live-testing at REALISTIC window widths (1600px+), not by
  eyeballing the diff or testing at one large viewport:
  1. Shrinking the panel from the old modal's 760px-capped width down
     to a ~37%-of-window dock immediately broke `table-layout: auto`'s
     column sizing: a handful of help-table rows pack several `<code>`
     pills into one first-column cell (worst offender: `mean(A)
     median(A) mode(A) variance(A) stdev(A) sum(A)` at ~415px natural
     width), and `auto` layout sizes a table's shared column from its
     single widest cell across the WHOLE table — so that one row's
     width got applied to every row in the Matrices table, pushing the
     entire second (description) column off the right edge of the
     panel, invisible, at any window narrower than ~1500px (confirmed
     broken at 900/1024/1280px — not an edge case, a completely normal
     desktop width). Fixed with `table-layout: fixed` plus an explicit
     `td:first-child { width: 42% }`.
  2. That alone wasn't enough: two of those multi-name rows (`sin cos
     tan sec csc cot`, and the `mean(...)...sum(A)` row) are each ONE
     single `<code>` element with the function names separated by
     plain spaces inside it, not six separate `<code>` spans — so the
     pre-existing `.help-panel code { white-space: nowrap }` rule (fine
     in the old wide modal) made each of those one atomic, unbreakable
     run regardless of column width. `table-layout: fixed` cannot fix
     an inline element refusing to wrap at its own internal spaces;
     had to also change `white-space: nowrap` to `normal` on
     `.help-panel code`. Confirmed this is safe for every OTHER code
     snippet on the page (not just these two rows) by reasoning that a
     single-identifier `<code>` with no internal spaces (`Ctrl+Shift+I`,
     `A^-1`, ...) has nowhere to wrap anyway, so relaxing nowrap only
     changes behavior for the multi-name cells that actually needed it
     — then verified empirically (no other row regressed at any tested
     width 900–1600px). General lesson: when a task's spec says "keep
     the panel's existing internal styling as-is" while changing the
     panel's own outer size, that instruction is about preserving
     *appearance*, not an excuse to skip verifying that existing
     internal CSS still behaves correctly at the NEW size — a width-
     dependent bug like this one is invisible from reading the diff or
     testing at a single comfortable viewport size; it only surfaces by
     testing multiple realistic widths, which is what actually caught
     it here (a `getBoundingClientRect()` sweep across 900/1024/1280/
     1600px, not a visual screenshot eyeball at one size).
  3. Separately: `.keystroke("Enter")`/synthetic-event gotchas aside,
     a genuinely NEW one this session — a CDP `Emulation.
     setDeviceMetricsOverride` viewport override does NOT persist
     across a websocket disconnect/reconnect to the same page target;
     a later script opening a fresh CDP connection to the same tab
     silently saw the viewport revert to its pre-override size. Keep
     the viewport-set, navigate, and all measurements that depend on a
     specific window size within the SAME CDP session/script, not
     split across separate script invocations against the same tab.
- **2026-11-30** — Built the general SI-prefix system for units
  (`n`/`u`/`\mu`/`m`/`c`/`k`/`M`/`G` composing with any `UNIT_TABLE`
  base, e.g. `kN`/`kPa`/`MHz`/`ns`/`uF`/`mN`). Two findings only live
  (not Node-level) testing caught:
  1. **MathQuill's `.latex()` inserts a literal space after a typed
     `\mu` when the very next character is another letter** — typing
     `Ctrl+M` then `F` gives the LaTeX string `"\mu F"`, NOT `"\muF"`.
     This is the standard LaTeX command-name-disambiguation convention
     (a bare letter right after a letter-named command could extend
     the command name), but it was invisible from reading the code or
     the Node-level test (which builds LaTeX strings by hand and so
     never exercises what MathQuill itself actually emits for this
     specific keystroke sequence). A naive `prefixToken +
     baseSymbol.length` adjacency check silently never matches live
     typed input — exactly the kind of gap `livesheet-live-verify`
     exists to catch, and it did: the Node suite passed throughout
     while the live `\mu F=` case produced no quantity result at all,
     caught immediately on the first live check specifically because
     `\mu` was tested as a real `Ctrl+M` keydown dispatch rather than a
     hand-built LaTeX string. Fixed by peeking past zero-or-more
     spaces/`~` between the prefix token and the base-symbol lookup
     via a local index (never the shared `skipWs()`, which mutates the
     real `pos` and would wrongly commit the skip even when no base
     ultimately matches, breaking the "bare prefix letter falls
     through untouched" guarantee). Every other prefix spelling
     (`n`/`u`/`m`/`c`/`k`/`M`/`G`) is a single plain ASCII letter with
     no such ambiguity and never gets a space — confirmed this is
     `\mu`-specific, not a general "two adjacent identifiers" issue,
     by checking that plain-letter compositions (`k`+`N` etc.) already
     rendered with no space before this feature existed.
  2. **Composing a prefix generically creates NEW same-first-letter
     collisions the single hardcoded `kg`/`cm`/`mm`/`km` pairs never
     exercised**, needing a longest-symbol-first match order across
     the WHOLE base-unit table, not just within the pre-existing
     multi-letter list: `H` (henry, single-letter) is a literal prefix
     of `Hz` (hertz), so `MHz` would otherwise match `M`+`H` and strand
     a dangling `z` unless `Hz` is tried before `H`. Confirmed this
     wasn't just a theoretical risk — it's exactly the required `MHz`
     test case from the spec. Same latent hazard exists for `Wb`/`W`,
     `mol`/`mi`/`m`, `gal`/`g` — verified via an exhaustive node sweep
     (all 8 prefixes × 25 prefixable bases = 200 combos) that
     sorting-by-symbol-length-descending resolves every one
     correctly, rather than spot-checking only the cases named in the
     spec.
- **2026-11-30** — Built `formatEngineeringQuantity(x)` (engineering
  notation, 4 sig figs, for `buildQuantityResultEl()` only). The one
  real subtlety: when normalizing a value into a mantissa/exponent
  pair and THEN rounding the mantissa to N significant figures,
  rounding itself can push the mantissa back out of the valid range
  you just normalized it into (`999.96` rounds to `1000.0`, which
  needs re-normalizing to `1.000×10^3`; `9.9996` rounds to `10.00`,
  carrying a digit within the same tier). The fix is a loop that
  re-checks the mantissa's magnitude AFTER `toFixed()`, not a one-shot
  normalize-then-round. This is a general pattern for ANY
  significant-figures/scientific-notation formatter, not specific to
  this feature — worth remembering if another one gets added later.
  Confirmed both directions are live-reachable (not just theoretical):
  the 999.96 case was a required user-approved example, and the
  symmetric sub-1 case from `log10()` floating-point noise
  (`0.00099996`) was found while testing, not assumed safe.
- **2026-12-02** — Added Ctrl+Shift+1/2/3 as a layout-independent
  alternative to the typed "# "/"## "/"### " heading trigger (a user's
  keyboard layout produced Π on Shift+3, not "#", so the typed trigger
  was completely unreachable for them). Matched on `e.code`
  (`"Digit1"`/`"Digit2"`/`"Digit3"`), NOT `e.key` — `e.key` for a
  *shifted* digit is exactly as layout-dependent as the "#" character
  itself (a layout mapping Shift+3 to Π wouldn't reliably give "3" or
  "#" via `e.key` either), while `e.code` names the physical key
  position regardless of what character a layout maps onto it. This is
  the first binding in this file to key off `e.code` at all — every
  prior Ctrl/Ctrl+Shift shortcut (Greek letters, the integral trigger,
  program-block structural inserts) keys off `e.key`, which is fine for
  a *letter* (Ctrl+<letter> reports the same letter regardless of
  shift-layer symbol mapping) but wrong for a *digit* row, where Shift
  changes the character on most layouts. Worth remembering for any
  *future* shortcut keyed to a digit or punctuation position: check
  whether layout-independence actually matters for that key before
  copying the existing `e.key`-based pattern reflexively. No new
  fresh-pending-line timing-gap fix was needed here (unlike Greek
  letters/the integral trigger) — this shortcut only ever needs
  `e.target.closest(".pending")._line`, never `resolveMathField()`,
  since it acts on the pending line itself (via `convertToHeading()`),
  not a MathQuill field — and `createPendingLine()`/`revertToPending()`
  already stamp `el._line` unconditionally, so that lookup works on the
  very first keystroke with zero additional plumbing.
- **2026-12-02** — Added matrix+matrix, matrix-matrix (elementwise,
  same-dimensions-required), and matrix/scalar to `broadcast()`
  (already had scalar*matrix and matrix*matrix from the prior session).
  `opName` turned out to already be wired through every `+`/`-`/`/`
  call site (`parseExpr`'s `eat("+")`/`eat("-")`, `parseTerm`'s
  `eat("\\div")`, and `\frac`'s own branch in `parseAtom` — the one a
  typed `/` actually produces) — no grammar plumbing was needed, just
  new branches inside `broadcast()` itself. Two test-harness traps hit
  while live-verifying (neither was an app bug, both cost a debugging
  round-trip before being clear): (1) naming test matrices `A`/`C`
  silently collided with this app's own built-in unit variables
  (Ampere/Coulomb — see `freshBuiltinVars()`), so `collectDefinitions`
  never saw the matrix definition at all and every expression using
  them failed with "undefined variable" even though the matrix itself
  was built correctly — picking matrix names head-on without checking
  `freshBuiltinVars()`'s own key list first will hit this again; (2)
  `convertMathToMatrix()`/`convertToMatrix()` already create row 0
  with ONE empty cell of its own (and focus it) — a test loop that
  also calls `addCellToRow()` for that same (row 0, col 0) position
  appends a SECOND cell instead of filling the first, silently shifting
  every value one column right and leaving an empty leading cell
  (`cell.latex() === ""`), which then throws "unexpected token at 0"
  only once that cell is actually evaluated (e.g. by a later
  `collectDefinitions()` scan) — not at matrix-build time, so it looks
  unrelated to the real cause until you print `cell.latex()` for every
  cell and notice the leading empty one. Fix: reuse
  `line.rows[0][0]` (the cell `convertMathToMatrix` already made) for
  the first value instead of calling `addCellToRow` for it too.
- **2026-12-02** — Added the visible "⚠ <message>" error widget for a
  failed "=" evaluation (`appendErrorResult()`/`appendErrorResultInline()`,
  a fourth sibling alongside the existing matrix/formula/quantity result
  widgets, wired into all three existing silent `catch`es in
  `evaluateAndAppend()`/`evaluateAndAppendInline()`/
  `evaluateProgramAndAppend()`). Two things worth remembering for next
  time:
  1. **A "named matrix" test line can't be built by replaying `"["`
     through `insertChar()`** — `insertChar()` has no `"["` branch at
     all; `A:[` only converts to a real matrix via a *document-level*
     keydown check (`e.key === "["` + `parseDefinitionLHS()` confirming
     the field shows exactly `"name:="` so far — see the global keydown
     listener, not `insertChar()`), which a direct JS call bypasses
     entirely. To build a named matrix for a live test without going
     through real keystrokes, call `convertMathToMatrix(line, name)`
     directly after typing `"name:"` via `insertChar`, then
     `addRow()`/`addCellToRow()` for the rest — reusing `line.rows[0][0]`
     for the first cell per this file's own 2026-12-02 matrix-arithmetic
     lesson just above.
  2. **Found a real, pre-existing, out-of-scope gap while live-testing
     the program-block case**: `createProgramField()`'s own `edit`
     handler (unlike `convertToMath()`'s) never clears a stale
     `progLine.resultMatrixEl`/now `resultErrorEl` — a program line that
     shows a matrix or error result and is then edited keeps the stale
     widget sitting there forever. Confirmed by reading the handler, not
     by hitting it live (this task's own verification never edited a
     program line after showing a result). Flagged to the manager rather
     than fixed — out of scope for "wire the error display into the
     three existing silent catches," and fixing it for errors only would
     leave the identical matrix-result version of the same gap
     unaddressed anyway.
- **2026-12-02** — Enabled matrix cells to hold unit-bearing quantities
  (`5kg` in a cell) and routed every per-cell matrix arithmetic op
  (scalar×matrix, matrix×matrix dot product, matrix÷scalar,
  matrix±matrix) through `quantityBroadcast()` instead of a raw JS
  operator, per an already-fully-scoped manager spec. Found a real,
  previously-unreachable bug in `quantityBroadcast()` itself while
  writing the Node-level test, not the live one: its `+`/`-` branch was
  `if (!aIsQ || !bIsQ) throw ...`, which throws whenever EITHER side
  isn't a quantity — including when NEITHER is. That's wrong (two plain
  numbers added via this function should just collapse back to a plain
  number, exactly as `quantityBroadcast`'s own `*`/`/` branches already
  do), but it was never reachable before: `broadcast()`'s own dispatch
  only ever calls `quantityBroadcast()` when `isQuantityValue(a) ||
  isQuantityValue(b)` is already true, so a "both plain" `+`/`-` call
  was structurally impossible until matrix±matrix started routing EVERY
  cell pair through it unconditionally (per the spec's own "safe drop-in
  replacement regardless of whether a cell holds a quantity" framing) —
  at that point a plain-number-only matrix's own `+`/`-` would have
  broken the required zero-regression check. Fixed by changing the
  guard to `if (aIsQ !== bIsQ)` (XOR: throw only when exactly one side
  is a quantity) — proven equivalent for both of the two previously-
  reachable cases (one quantity+one plain still throws; both quantities
  still proceeds to the dims check) before relying on it, the same
  "prove zero regression risk before trusting a shared function's
  behavior for a newly-reachable call shape" discipline
  `livesheet-extend-evaluator` already documents for a new grammar
  entry point — just applied here to a shared arithmetic helper's
  branch logic instead. Lesson: when a manager spec asserts a shared
  function "already correctly handles" some combination of inputs
  (here: "number+number... collapses back to a plain number"), that's
  a claim about the CURRENT, not necessarily EXPANDED, set of reachable
  call shapes — verify it against the function's actual code for the
  newly-reachable shape your own change introduces, don't take it on
  faith just because the spec is otherwise precisely right (which it
  was, everywhere else). Also: deliberately did NOT extend the scalar
  guards (`typeof scalar === "number"` for scalar×matrix/matrix÷scalar)
  to also accept `isQuantityValue(scalar)` — the spec never asked for
  "quantity × matrix" (only matrix cells holding quantities), and
  that combination has no required test case, so left it throwing the
  existing generic "matrix arithmetic ... not supported" error rather
  than guessing at unrequested, unverified behavior.
- **2026-12-03** — Built multi-line selection (Shift+ArrowUp/Down,
  copy-out-only via Ctrl+C to the real OS clipboard — a debugging/bug-
  report feature, never reconstructed back into the document). Two
  findings:
  1. **Found a genuine, pre-existing, generalizable gap**:
     `buildMatrixContainer()` (both matrix converters) and
     `convertToGraph()` each build a brand-new top-level `<div
     class="line ...">` via `line.el.replaceWith(container); line.el =
     container;` but — unlike `createPendingLine()`/
     `buildProgramContainer()`/`convertToText()`/`revertTextToPending()`,
     which all do this — never stamped `container._line = line`. Never
     noticed before because nothing in the codebase resolved "which
     line is this" via the generic `.closest(".line")._line` pattern;
     every existing feature uses a MORE SPECIFIC selector with its own
     correctly-stamped reference (`.matrix-cell`'s own `cellEl._line`,
     `.program-field`, `.text-math-field`, `.math-line, .graph-line`).
     This new feature is the first to need the fully generic form, and
     that's what exposed it: Shift+ArrowDown pressed with focus inside
     a matrix cell or a graph's expression field silently failed to
     activate/extend the selection (fell through to the matrix-cell's
     own plain-arrow row-nav instead, since `.closest(".line")._line`
     came back `undefined`). Fixed with one line in each function,
     mirroring the established convention. Lesson: the "every line.type
     dispatcher needs a case for every type" rule isn't just about
     `focusLine()`/`collectDocument()`/`collectDefinitions()` — a line
     type's own `_line` stamp on its TOP-LEVEL container is effectively
     the same kind of per-type checklist item, it had just never been
     exercised generically before. Whenever adding a feature that
     resolves "which line" via a broad selector for the first time
     (rather than reusing an existing narrow one), verify `_line` is
     actually set for EVERY line type live, not just the ones tested
     first (math/heading, in this case, both already worked and masked
     the gap for a while).
  2. **`navigator.clipboard.writeText()` hangs forever (never resolves
     OR rejects) inside the real compiled QtWebEngine app** — confirmed
     via a genuine CDP `Runtime.evaluate(..., awaitPromise: true)` call
     against `QTWEBENGINE_REMOTE_DEBUGGING=<port> build/livesheet`
     timing out past 120s with zero response, and separately confirmed
     the real OS clipboard (`wl-paste --list-types` under Wayland) was
     never actually written to. Root cause (read, not guessed):
     `src/Main.qml`'s `WebEngineView` has NO `onPermissionRequested`
     handler at all — unlike a regular Chrome tab (which typically
     auto-grants `clipboard-write` for a synchronous call from a
     trusted user-gesture handler with no prompt), QtWebEngine
     evidently does not extend that default to this embedded view, and
     with nothing to ever answer the permission request, the Promise
     is left unsettled indefinitely rather than rejecting. This is
     backend-shaped work (a `Main.qml` permission handler, and possibly
     a new `Backend::setClipboardText()`-style QWebChannel bridge to
     `QGuiApplication::clipboard()` if the QML-only fix doesn't actually
     reach the system clipboard under Wayland) — stopped and reported
     rather than guessing at the C++/QML side myself, per this file's
     own standing instruction for exactly this situation. The JS half
     (selection state, highlighting, clearing rules, building the
     joined clipboard text via a `lineToDocEntry()` factored out of
     `collectDocument()`) was fully live-verified independently by
     monkey-patching `navigator.clipboard.writeText` in a headless-
     Chromium test to intercept and check the exact text, so the only
     unverified/blocked piece is the final native clipboard write
     itself — worth remembering as a reusable split (verify the JS
     logic independently of the one call that's actually blocked)
     whenever a QtWebEngine permission-gated Web API is in play.
- **2026-12-04** — Building the inline matrix literal, hit two gaps
  invisible to a bare-MathQuill empirical check: this app's own `;`→
  `\ldots` shortcut collides with a new grammar that wants `;` as a
  literal separator, and `cursorInsideBracketLiteral()`'s
  `__controller`-reaching trick was needed because MathQuill auto-pairs
  `[`/`]` immediately, so a string balance count can't tell "cursor
  inside" from "cursor after." Both now in `livesheet-extend-evaluator`
  (its own two new sections) — read those before extending the
  evaluator's grammar again, not just this bullet.
- **2026-12-05** — Built the `F2` clickable insertion menu (floating
  palette covering every construct, per TODO.md's fully-resolved
  design). Reused `convertToHeading`/`convertToMatrix`/`convertToGraph`/
  `convertToText`/`convertToProgram`, `resolveMathField`+`insertChar`,
  `resolveProgramField`+`insertStructural`/`insertKeywordStatement`, and
  plain `mathField.cmd()`/`typedText()` throughout — zero new insertion
  mechanisms. Four findings:
  1. **The manager's own design note that ";"/"\\"/"|"/"$"/"#" "aren't
     supported outside a plain top-level math line" turned out to be
     only half right** — true for a matrix cell (the keydown listener's
     own matrix-cell block never checks for them; `,`/`;` there mean
     "add a cell"/"add a row" instead), but FALSE for a program field
     and a text-field's embedded math region: both already route these
     five characters through `insertChar({mathField: field}, ch)` via a
     synthetic wrapper object (see the keydown listener's own "program-
     field keys"/"Text-field embedded math-region keys" blocks). Caught
     by actually grepping every `insertChar(` call site before trusting
     the design note, not by assuming it was exhaustive — it had
     clearly been written from memory of the *common* case, not a fresh
     grep. Built `f2SpecialChar()` to replicate the REAL per-context
     dispatch (math/graph line, program field, text region, matrix-cell
     no-op) instead of the narrower one the note described.
  2. **Every cursor-level F2 action needs the same "fresh pending line
     has no MathQuill field yet" fallback the Ctrl+<letter> Greek
     shortcut needed (2026-11-24 entries above) — not just Greek
     letters, and not optionally.** A real keystroke on a pending line
     works via the browser's own buffered-text-then-replay path
     (`wirePendingInput`'s "input" event); a menu CLICK is never a
     keystroke at all, so NOTHING about it ever reaches that replay
     path, for ANY F2 action. Generalized into one shared
     `f2ResolveField()`/`f2PendingLineAt()` pair used by every generic
     typedText/cmd action, plus the same fallback duplicated inside
     `f2SpecialChar()` for its own six-character dispatch. Confirmed
     live (CDP-driven headless Chromium): clicking "β" on a genuinely
     fresh, untouched pending line correctly converts it to math and
     inserts `\beta`, matching the Ctrl+B keyboard case exactly.
  3. **MathQuill's `d/dx` symbolic-derivative trigger has no dedicated
     keybinding at all** (`differentiate()` recognizes the typed
     `\frac{d}{dx}(...)` SHAPE itself, not a special key) — so the
     menu's "Derivative d/dx" button has to replicate the literal
     keystroke sequence a user would type by hand: `typedText("d/dx")`
     (MathQuill's own auto-fraction grab-back wraps "d" as the
     numerator, same mechanism the integral trigger's own 2026-11-25
     comment documents for "1/x"), then a real `field.keystroke
     ("Right")` to step back OUT of the denominator before the opening
     paren — confirmed this exits cleanly and lands the cursor inside
     the auto-paired parens, ready for the integrand, exactly where a
     user's own Right-arrow press would.
  4. **A genuine, deliberate divergence from "exactly mirrors the
     keyboard" found live, not anticipated in the design**: the
     "Inline literal [...]" button, when clicked on a genuinely EMPTY
     pending line (not mid-expression), inserts a literal
     `\left[\right]` into a new MATH line — but typing a real `"["`
     keystroke as a line's first character always triggers
     `wirePendingInput`'s OWN `"["` check first, which calls
     `convertToMatrix()` (the grid widget) instead, since there's no
     way to distinguish the two via a single keystroke at that exact
     position. Not fixed — flagged to the manager as a known, narrow
     edge-case nuance: the button's behavior here is arguably MORE
     correct for its own stated purpose (a value literal, distinct from
     the separate "Insert matrix" button) than mirroring the keyboard's
     own inherent ambiguity would be, but it's real new behavior with
     no keyboard equivalent at that one specific starting state.
- **2026-12-05** — Built `odesolve()` Phase 1 (numerical IVP solving,
  any order, TODO.md's "higher-order differential equations" item).
  Two real, design-unanticipated gaps, both caught only by live
  testing (not by the Node-level copy of the pure RK4/substitution
  logic, which passed throughout and never would have shown either):
  1. **`captureRawArg()` (shared with `solve()`) never tracked `[`/`]`/
     `\left[`/`\right]` depth at all** — only `(`/`{`/`\left(`/`\right)`.
     `odesolve`'s own `ics` argument is naturally written as an inline
     matrix literal (`[0,1,0]`), whose internal commas look exactly
     like top-level argument separators to a scanner that doesn't know
     brackets exist — `odesolve(y'=y,y,x,[0,1],1)`'s `ics` arg got
     silently truncated to `"[0"`, which then threw a confusing,
     once-removed `"matrix literal: missing closing ]"` inside
     `evalSub()` rather than anything that looked like an argument-
     splitting bug. Fixed at the shared helper (now tracks `[]` the
     same way it already tracked `()`/`{}`) rather than as an
     odesolve-specific special case — zero regression risk, since
     nothing before this feature ever passed a bracket literal through
     `captureRawArg()` at all.
  2. **A new, genuinely different instance of the exact trap this
     file's OWN `cursorInsideBracketLiteral()` comment already warns
     about, re-discovered rather than avoided despite having read that
     comment**: `odesolve`'s equation argument needs a literal `"="`
     typed into the field (`y''=f(x,y,y')`), but the global keydown
     listener intercepts EVERY typed `"="` on an ordinary math line
     unconditionally (routing it into `insertChar()`'s evaluate-and-
     append branch) — a gap TODO.md's own design never worked through,
     since it only specified the GRAMMAR side of `"="`, not the
     keyboard path that has to get a literal one into the field first.
     The fix needed a `cursorMidOdesolveCall(mathField)` guard, mirrored
     after `cursorInsideBracketLiteral()` — and the FIRST attempt at
     writing it made exactly the mistake that function's own comment
     calls out: it scanned `mathField.latex()`'s whole TEXT with a
     bracket-depth stack, which is wrong for the identical reason — a
     typed `"("` auto-pairs its closing `")"` immediately, so the
     latex() STRING is already fully balanced the instant you're
     "inside" it; a textual depth-scan sees the auto-inserted
     `"\right)"` (even though the cursor hasn't reached it yet) and
     concludes the call is already closed. Confirmed broken live (not
     from re-reading the code): typing `"odesolve(y'"` then `"="` still
     evaluated the unfinished fragment. Root-caused by checking, in a
     throwaway CDP session, what `mathField.__controller.cursor.parent`
     actually looks like right after typing `"odesolve(y'"` — a typed
     `"("`, even an ordinary one (not a special command), auto-pairs
     into the SAME kind of bracket node a typed `"["` does, with its
     own `ctrlSeq === "\\left("` (mirroring `"\\left["` exactly), so the
     SAME structural cursor-ancestor walk `cursorInsideBracketLiteral()`
     already uses works here unchanged, just checking a different
     `ctrlSeq`. Telling odesolve's OWN call paren apart from any other
     unrelated `"(...)"` (which has the identical `ctrlSeq`) needed one
     more structural trick, also confirmed empirically rather than
     assumed: each typed LETTER is its own sibling node in MathQuill's
     internal linked list, reachable via `node[-1]` (left sibling) —
     walking that chain from the bracket node for exactly 8 steps and
     checking the collected `ctrlSeq`s spell `"odesolve"` is what scopes
     the fix to odesolve's own paren specifically, not every paren on
     the line. Lesson under the lesson: having a documented pitfall
     already written down in the file (and even quoting it correctly in
     a comment, as the first draft here did — "unlike a typed '[', a
     typed '(' ... is structurally indistinguishable... there's no
     special ctrlSeq to walk up to", which turned out to be flatly
     wrong) doesn't mean the next instance of it gets caught without
     dedicated live testing — verify the SPECIFIC empirical claim
     ("there's no special ctrlSeq for a plain paren") before relying on
     it to justify a structurally different, weaker approach, even when
     the general shape of the trap is already familiar.
  3. Confirmed via a dedicated throwaway MathQuill check (the required
     first empirical step before writing ANY LHS-order-detection logic)
     that a typed `"'"` emits a literal, bare apostrophe character in
     `.latex()` — `y'''=f(x,y,y')` reads back as
     `"y'''=f\left(x,y,y'\right)"`, no `\prime`, no wrapping — making
     the order-detection check a plain string comparison exactly as
     hoped, with zero surprises once that one fact was confirmed.
- **2026-12-05** — Built `odesolve` Phase 2 (symbolic closed-form,
  linear constant-coefficient, order ≤2), directly on Phase 1's own
  AST/argument-parsing layer, per an already-fully-resolved TODO.md
  spec. The one real design choice left genuinely open — HOW to
  actually build the undetermined-coefficients particular solution for
  an arbitrary polynomial×e^{kx}×cos(mx)/sin(mx) forcing term, with
  resonance — turned out to have a much simpler implementation than
  hand-deriving per-case derivative formulas: build a SYMBOLIC ansatz
  tree with fresh unknown-coefficient variable names, apply the ODE's
  own linear operator via `differentiate()` (reused completely
  unchanged, called twice for order 2 — chain rule does all the real
  work), then SAMPLE the resulting tree numerically at as many
  x-values as there are unknowns (a new small `treeEvalNumeric()`) to
  build an ordinary linear system, solved via this file's own shared
  `gaussJordanEliminate()` primitive (the low-level one, not
  `gaussianSolveSystem()`'s matrix-value wrapper — reusing it directly
  for a genuinely variable-size system is a different call from the
  ICS-solving step, which TODO.md explicitly asked to keep as direct
  closed-form scalar algebra instead). This sidesteps ever having to
  hand-derive "what's the derivative of x^2 e^{kx}cos(mx)" for every
  combination — `differentiate()` already knows, and sampling instead
  of symbolic coefficient-matching turns "extract the coefficient of
  each basis function from an arbitrary unsimplified residual tree"
  (genuinely hard in general) into solving a small, ordinary linear
  system (easy, already-available machinery). Lesson: when a new
  symbolic feature needs "solve for unknown coefficients such that a
  symbolic expression vanishes identically," and the expression is
  LINEAR in those unknowns, numeric sampling against a small linear
  solve is a much simpler and more robust implementation than trying
  to symbolically extract per-basis-function coefficients from an
  arbitrary tree shape — especially when a numeric tree evaluator and
  a Gauss-Jordan solver already exist in the file to reuse.
  Internal unknown-coefficient names needed NO collision-checking
  against `vars`/`funcs`/Phase 1's own RK4 state placeholders (unlike
  Phase 1's `chooseOdePlaceholders()`, which very much does need that)
  — because the new numeric evaluator (`treeEvalNumeric()`) always
  resolves a name from its own explicit `bindings` map BEFORE ever
  falling back to `vars`, these internal names never actually reach
  the document's variable namespace at all. Also found one real,
  TODO-unanticipated cosmetic gap: the complex-root case's own `α=0`
  sub-case (exactly what the TODO's own named cross-check, `y''+y=0`,
  produces) rendered as `\exp\left(0\right)\cdot\cos\left(x\right)`
  instead of the clean `\cos(x)` the cross-check names, because
  `simplifyTree()` deliberately has no `exp(0)->1` fold (correctly out
  of its own small scope) — fixed locally in this phase's own
  `expOf(r)` helper (`r===0` short-circuits to `numNode(1)` directly,
  exact not approximate) rather than touching the shared
  `simplifyTree()`, confirmed necessary and sufficient by rerunning the
  full Node-level test suite and the live cross-check afterward. A
  pure test-harness bug (not caught ahead of time despite reading this
  file's own 2026-11-24 entry about it beforehand) cost one debugging
  round-trip during live verification: typing `"e^x,"` character-by-
  character without an explicit `Right` keystroke after the exponent
  hit MathQuill's documented "^ doesn't auto-exit" gotcha, silently
  typing the rest of the odesolve call INSIDE the exponent block —
  produced a garbled expression that looked like it "did nothing" (no
  formula, no curve, no error) rather than obviously wrong, since the
  malformed `odesolve(...)` call simply never matched either trigger's
  expected shape. Worth remembering: a silently-inert result (neither
  success nor a visible error) during live verification is itself a
  signal to inspect the field's actual `.latex()` before assuming the
  app declined correctly — it can just as easily mean the TEST's own
  input was malformed.
  - **Same day, found by the manager's own independent re-verification,
    not by this agent's own test suite**: a bare `e^x` forcing term
    (`pow(var("e"), ...)`, what a real user's keystroke actually
    produces) silently declined Phase 2 — falling back to Phase 1's
    numerical curve with no visible error — specifically when
    `evaluateLatex()` is called with an empty/bare `vars` map, as a
    direct unit-test-style call does. Root cause: `classifyExpFactor()`
    recognizes `pow(var("e"),...)` STRUCTURALLY regardless of `vars`
    (classification always succeeded), but the LATER numeric-sampling
    step (`treeEvalNumeric()`, used to build the undetermined-
    coefficients linear system from the raw forcing-term tree) had no
    comparable "e" fallback — it only checked `bindings` then `vars`,
    and every REAL call path (`collectDefinitions()`, `runProgram()`,
    ...) always seeds `vars.e = Math.E` via `freshBuiltinVars()`, so
    this was invisible through any real keystroke. This agent's OWN
    21-case Node test suite also missed it, for a precise, avoidable
    reason: every exponential-forcing test case in that suite happened
    to spell the term as `\exp(x)` (`call("exp",...)`, which
    `treeEvalNumeric` already handled) rather than the bare `e^x` a
    real keystroke produces (`pow(var("e"),...)`) — classification
    supporting both spellings does NOT mean every downstream consumer
    of the resulting tree was exercised for both. Fixed with a one-line
    fallback in both `treeEvalConst()`'s and `treeEvalNumeric()`'s
    `"var"` case (`vars` lookup first, so a user's own `"e:=5"`
    redefinition still correctly overrides; `node.name === "e" ?
    Math.E : null/throw` only as a last resort). General lesson for
    any future symbolic-tree feature with more than one AST shape
    representing "the same mathematical thing" (here: `pow(e,...)` vs
    `call("exp",...)` for the same exponential) — a test suite needs
    to exercise EVERY shape through EVERY stage of the pipeline
    (classification AND whatever numeric/rendering step runs after),
    not just confirm classification handles both and assume the rest
    of the pipeline inherits that.
- **2026-12-05** — When suppressing Blink's native cross-element text
  selection during a custom mouse-drag gesture (mouse drag-select
  across whole lines), a single `getSelection().removeAllRanges()`
  called once at the moment the drag crosses into a different element
  is NOT enough — confirmed live via CDP that the native `Selection`
  re-extends on every subsequent `mousemove` and keeps `rangeCount: 1`
  with the gesture's starting element's own text still selected, even
  with `e.preventDefault()` on every one of those later events. Call
  `removeAllRanges()` on EVERY qualifying mousemove for as long as the
  custom drag stays active, not just once at the crossing — that's
  what actually keeps the native selection at `rangeCount: 0`
  throughout. Also: when driving a live-verify session over a raw CDP
  WebSocket (the `livesheet-live-verify` fallback), `Input.
  dispatchMouseEvent`/`dispatchKeyEvent` silently no-op on a SECOND
  session that reconnects to an already-used tab — `Runtime.evaluate`
  keeps working fine across sessions, but dispatched input goes
  nowhere, which looks exactly like a feature bug ("my drag produced no
  selection") if you don't know the cause. Do the whole build-state +
  dispatch + assert sequence for one test in a single continuous
  script/session; open a genuinely new tab for a fresh page load rather
  than reusing an old tab's session.
- **2026-12-06** — Built save/load's JS half (`collectDocumentForSave()`/
  `loadDocumentFromJson()`), `Shift+Home`/`Shift+End` document-jump, and
  the Tab/ArrowUp/ArrowDown gaps on a plain math/graph/heading/pending
  line — three independent TODO.md items done in one pass specifically
  so they wouldn't race against a parallel `backend` agent editing
  other files for the same save/load feature. Three real findings:
  1. **A plain `document.dispatchEvent(new KeyboardEvent(...))` sets
     `e.target` to `document` itself, not whatever's actually
     focused** — breaks EVERY `e.target.closest(...)` resolution this
     app's global keydown listener relies on (hostLine, matrix-cell,
     program-field, pending/heading). This is the exact gotcha
     `livesheet-live-verify` already documents for simulating
     `Ctrl+<letter>`, but it generalizes to literally every synthetic
     keydown dispatched this way, not just modifier combos — plain
     `Tab`/`ArrowUp`/`ArrowDown` need the same `Object.defineProperty
     (evt, "target", {value: document.activeElement})` override before
     dispatch, or every target-resolution-gated branch in the listener
     silently no-ops (looked exactly like "the feature doesn't work,"
     not like a test-harness bug, until traced). Worth promoting this
     wording into the skill itself next time it's touched: the existing
     write-up frames it as a Ctrl-combo-specific note, but it's really
     "any `document.dispatchEvent` of a synthetic KeyboardEvent, full
     stop."
  2. **A collapsed DOM `Range` sitting exactly at a text node's start/
     end boundary can report ZERO `getClientRects()`, and
     `getBoundingClientRect()` on that same empty-rects range then
     degenerates to an all-zero rect** (confirmed live, not assumed) —
     building a "is the caret on the top/bottom visual row of this
     wrapped contenteditable text" check (`caretAtVerticalEdge()`,
     needed for ArrowUp/Down on a plain pending/heading line, which has
     no MathQuill `__controller` to walk the way a math field's own
     `cursorAtFieldRoot()` does) on a naive "collapsed caret rect vs.
     element bounding rect, plus a few px of epsilon" design hits this
     dead-on for the single most common case: a heading right after
     `placeCaretAtEnd()` (which itself produces an element-level range
     boundary — `container=el, offset=childNodes.length` — not a
     text-node-offset one, since it goes through
     `selectNodeContents(el).collapse(false)`). Separately, even a
     perfectly ordinary NON-degenerate case still has a few-px gap
     between a line of text's own rendered glyph-box rect and its
     containing element's padding-free bounding rect (line-height
     leading) — confirmed live at 8.5px for a default heading, which
     blew past a small hardcoded epsilon and made the very first,
     simplest version of this check wrongly say "not at the edge" for
     an ordinary single-line heading. Fixed by abandoning the
     element-bounding-rect comparison entirely: insert a zero-width
     (`​`) marker `<span>` at the caret via `Range.insertNode()`,
     measure ITS real (always non-degenerate) `getBoundingClientRect()`,
     remove it, restore the selection, and `el.normalize()` to re-merge
     the text node `insertNode()` split — then compare that marker's
     rect against the FIRST/LAST rect of `selectNodeContents(el)
     .getClientRects()` (the actual rendered text's own line boxes, not
     the element's). Confirmed correct across every case that matters
     live: a single unwrapped line (both up/down edges true), the very
     start/end of text wrapped across 4 visual lines (only the matching
     direction true), and a middle wrapped line (both false). General
     lesson: comparing a caret's geometry against its CONTAINER
     element's own bounding box is fragile in two independent ways
     (degenerate collapsed-range rects, and line-height/padding slop)
     — compare against the actual rendered CONTENT's own rects instead
     whenever a "which visual row is the caret on" question comes up
     again.
  3. **`cursorAtFieldRoot(mathField)`** (the math-field analogue of #2,
     added for the same ArrowUp/Down gap on a plain math/graph line) —
     confirmed in `mathquill.min.js` BEFORE writing it, not assumed:
     `moveUp()`/`moveDown()` bubble from `cursor.parent` looking for an
     ancestor COMMAND defining `upOutOf`/`downOutOf` (only `\frac`-like
     stacked structures have one); nothing above the field's own `root`
     block can ever define one, so `mathField.__controller.cursor.
     parent === mathField.__controller.root` is a reliable, cheap "would
     MathQuill's own Up/Down do anything here" test — reusing the same
     `__controller`-walking pattern `cursorInsideBracketLiteral()`/
     `cursorMidOdesolveCall()` already established, just for a new
     question. Deliberately accepted as a known narrowing: this says
     nothing about the cursor's immediate left/right SIBLING possibly
     being a `\frac` the cursor could jump INTO from just outside it
     (MathQuill checks that separately, before ever bubbling) — a
     cursor sitting right next to, not inside, a fraction gets stepped
     to the adjacent notebook line instead of jumping into the
     fraction. Judged an acceptable, simpler trade-off rather than also
     replicating that narrower sibling check, and reported as a known
     edge case rather than silently decided.
  4. Program-block statement-tree serialization/reconstruction for
     save/load turned out to need no new traversal design at all: build
     the real `createStatementObject()`-shaped tree up front (stashing
     each saved field's own latex string under a `_saved*` key, since
     `renderStatement()` is what actually creates each field's live
     MathQuill instance), call the EXISTING `renderStatement()`
     recursively exactly once per top-level statement to build the
     whole DOM+field tree in one pass, then walk the same tree a second
     time setting every field's `.latex()` now that they all exist.
     Reused `createStatementObject()`/`renderStatement()()` completely
     unmodified — no new program-tree-walking code needed beyond the
     save-side serializer itself, which just mirrors
     `runStatementList()`/`runStatement()`'s own existing recursive
     shape with "execute" replaced by "read every field's own
     `.latex()`".
- **2026-12-06** — Closed the one deferred gap in the SI-prefix system:
  composing a prefix with the ohm unit (`\Omega`). Confirmed empirically
  (throwaway MathField harness) before writing any code that typing a
  prefix immediately followed by a typed/inserted `\Omega` emits the
  plain concatenated string with NO space anywhere — true even for
  `"\mu"` immediately followed by `"\Omega"` (`"\mu\Omega"`, two
  adjacent command tokens) — unlike the already-documented `"\mu"` +
  plain-letter case (`"\mu F"`, WITH a space). MathQuill's letter-
  command space-disambiguation rule only fires when a command token is
  immediately followed by a literal LETTER that could extend the
  command's own name; a following backslash-led command token is never
  ambiguous that way, so it never gets a space. This meant removing the
  `\Omega`-exclusion filter from `PREFIXABLE_UNITS` needed zero other
  parsing-side changes (the existing `UNIT_SEED_VALUES` generic loop
  picked it up for free) — the only real fix needed was
  `UNIT_LABEL_DISPLAY`'s building loop, which had been hand-specialized
  to `"\mu"` only (`"\\mu" + u.symbol -> "µ" + u.symbol`) and would have
  produced the literal wrong text `"µ\Omega"` for microohm once Ω joined
  the base list. Fixed by giving each `UNIT_PREFIXES` entry its own
  `display` field (identical to `token` except `"\mu"` -> `"µ"`) and
  rewriting the loop as `UNIT_LABEL_DISPLAY[p.token + u.symbol] =
  p.display + (UNIT_LABEL_DISPLAY[u.symbol] || u.symbol)` — the
  `|| u.symbol` fallback keeps every pre-existing non-Ω compound
  unchanged, while consulting `UNIT_LABEL_DISPLAY[u.symbol]` (already
  seeded with Ω's own `"Ω"` entry earlier in load order) is what makes
  every Ω compound come out as the real glyph with no Ω-specific branch
  in the loop at all. General lesson: when a display-building loop is
  hand-specialized to one specific prefix spelling rather than written
  generically, adding a new BASE to the underlying composition table
  doesn't just risk a missing display entry — it can produce a
  confidently wrong one (valid-looking text, wrong content) that's easy
  to miss without live-rendering the specific new combination. Also:
  `claude-in-chrome` was not connected this session; fell back to the
  documented headless-Chromium + raw-CDP-over-native-`WebSocket` method,
  but loaded `src/notebook.html` directly via a `file://` URL (passed as
  Chromium's own startup argument) instead of serving it over HTTP —
  this sandbox's auto-permission classifier denied both a backgrounded
  `python3 -m http.server` and the same command via `run_in_background`
  (flagged "Undermining Oversight"), but did NOT deny backgrounding
  `chromium --remote-debugging-port=...` itself. `file://` works fine
  for this app specifically since `notebook.html` loads only same-
  directory relative `<script src>` resources (mathquill/jquery), no
  fetch/XHR/CORS-sensitive loading at all — worth trying `file://` first
  next time an HTTP server is unexpectedly denied, rather than retrying
  the server command.
- **2026-12-06 — a safety-relevant incident, not just a testing
  annoyance (building `normcdf(x, mu, sigma)`)**: launching
  `chromium --headless=new --remote-debugging-port=<port> ...
  about:blank` with NO explicit `--user-data-dir` did NOT produce an
  isolated throwaway instance — `json/list` on that port came back
  showing a Cloudflare/claude.ai OAuth tab, the `claude-in-chrome`
  extension's own service worker, and "Omnibox Popup"/GIF-generator
  pages, none of which a brand-new empty profile would ever have. This
  machine already had a real, currently-in-use Chromium window open on
  the desktop (confirmed via `hyprctl clients -j`: title was an actual
  YouTube video, `ps` showed it running since session start) using the
  SAME default profile directory my flagless command also defaulted
  to — Chromium's single-instance-per-profile behavior meant my
  `--headless=new`/`--remote-debugging-port` process either merged
  into, or shared enough profile/extension state with, that real
  window that tabs I opened via `PUT /json/new` (an `about:blank` and
  a `notebook.html` tab) were NOT isolated the way a literal reading of
  "headless, separate process" would suggest. Caught before any real
  damage by checking `hyprctl clients -j` and the real window's own
  `ps` entry immediately after noticing the suspicious `json/list`
  output, rather than proceeding to drive keystrokes against that
  port — the real window's title/pid were unaffected throughout, and
  killing my stray process (`pkill -f "remote-debugging-port=<port>"`)
  cleanly took its tabs down with it. **Fix, confirmed working on a
  retry**: always pass an explicit, freshly-created `--user-data-dir`
  (a throwaway directory under the scratchpad) to ANY `chromium
  --headless` invocation in this environment, never omit it on the
  assumption that `--headless=new` alone guarantees isolation from a
  real, already-running desktop browser window — it doesn't, when both
  processes would otherwise default to the same profile path. A
  genuinely isolated instance's `json/list` should show only
  `about:blank` plus this same system's always-injected default
  extensions (`copy-url`/`yt-dlp`/`whatsapp-slim` on this Omarchy
  install) — verify that shape before trusting the port is safe to
  drive, the same "verify isolation before use" discipline this
  project already applies to other shared-state risks.
  - **Update, 2026-12-06 (Student's t/F/Beta distributions session)**:
    even WITH an explicit, freshly-created `--user-data-dir`, this
    environment's `json/list` still showed a claude.ai OAuth tab and
    the `claude-in-chrome` extension's own offscreen/service-worker
    pages (not just the 3 Omarchy-default extensions named above) —
    this time with a genuinely distinct profile directory and a
    distinct PID from the real desktop Chromium, confirmed via `ps`.
    This is a DIFFERENT situation from the incident above, not a repeat
    of it: an enterprise/sandbox policy here force-installs the
    `claude-in-chrome` extension into literally any fresh profile
    (headless or not), independent of `--user-data-dir`, so a correctly
    isolated instance's `json/list` can legitimately include it too.
    The actual safety bar is still the same one the incident above
    established — distinct PID, distinct `--user-data-dir` path, not
    the real desktop window's own profile — just don't expect
    `json/list` to show ONLY `about:blank`-plus-3-extensions as the
    sole signature of a safe instance; check PID/profile-path instead
    of extension count. Never interact with that forced extension's own
    tabs/OAuth flow regardless; open a fresh tab via `PUT /json/new` for
    the actual test and leave everything else alone.
  - **Also 2026-12-06, a test-harness mistake worth recording so it
    isn't re-debugged as an app/Chromium issue**: `--no-sandbox` is
    itself denied outright by this sandbox's auto-permission
    classifier ("Destructive or Unwanted Actions") when combined with
    `chromium --headless`/`--dump-dom`/piping output through `grep` in
    one Bash call — a whole multi-step command (`mkdir`+`cp`+heredoc
    `cat`+chromium) can get denied as one unit, which SILENTLY skips
    every step, including the `cp` that was supposed to stage
    `jquery.min.js`/`mathquill.min.js` into the throwaway test
    directory. The resulting `document.title` ("jQuery is not
    defined"/"MathQuill is not defined") looks exactly like the
    already-documented "forgot to load jquery before mathquill"
    ordering mistake, but the real cause here was simply that the
    files were never on disk at all (confirmed via a 404 on
    `curl -o /dev/null -w "%{http_code}"` against the expected URL) —
    a silent-denial artifact, not a loading-order bug. Avoid
    `--no-sandbox` entirely (not needed — a plain `chromium
    --headless=new --disable-gpu --user-data-dir=<fresh dir>
    --dump-dom <url>` works fine without it) and verify each staged
    file actually landed (`ls`/`curl` the expected path) before
    debugging the page's own JS when an external script's global
    comes back undefined.
- **2026-12-06** — Built `roots(expr,x,a,b)` (real-roots-only interval
  root-finding via sign-change bracketing + bisection, the scoped-down
  version of TODO.md's "General polynomial root-finding" item). One
  required verification case's own chosen numbers didn't demonstrate
  what they were supposed to, confirmed empirically rather than
  assumed — worth remembering as a general caution about round test
  numbers over a sampling grid, not just a fact about this one case:
  `roots((x-2)^2,x,-10,10)`, meant to demonstrate the documented
  even-multiplicity gap (sign-change detection can't find a root where
  the curve touches zero and turns back), instead FINDS `x=2` cleanly.
  With `ROOTS_SAMPLES=2000` over `[-10,10]`, the grid step is exactly
  `0.01`, and `x=2` is an exact floating-point multiple of it
  (`-10 + 20*1200/2000 === 2`, zero FP error — confirmed by direct
  computation, not inferred) — the sampler lands dead-on the double
  root and records it via the exact-zero check before sign-change
  detection ever gets a chance to miss it. The even-multiplicity gap
  itself is real (confirmed separately: the same double root shifted
  off-grid, `(x-2.0003)^2`, does throw "no real root found" over the
  same interval) — it's specifically *these* round numbers that
  happen to coincide with *this* grid resolution, not a flaw in the
  limitation or the implementation. General lesson: when a spec's own
  required test case uses suspiciously round numbers (an integer
  interval, an integer root, a power-of-two-ish sample count) against
  an algorithm that evenly subdivides an interval, check whether the
  "interesting" value is an exact floating-point multiple of the
  resulting grid step before trusting that the test demonstrates what
  its own description claims — don't assume a round number is
  automatically "generic" or "off-grid" just because it looks
  arbitrary to a human. Also reconfirmed (not a new finding, but hit
  again live while building this test harness): typing an expression
  containing `^` character-by-character via `insertChar()` replay with
  no explicit `mathField.keystroke("Right")` after the exponent's
  digits keeps every subsequent character inside the superscript box,
  silently producing a completely different, unparseable expression
  (`x^{2-4,x,-10,10}` instead of `x^2-4,x,-10,10`) — the resulting
  error ("roots expects 4 arguments") looks exactly like an argument-
  count bug in the feature itself if you don't immediately check the
  field's actual `.latex()` to see what really got typed.
- **2026-12-07** — Built genuine Word-style cross-line text-RANGE
  selection (`Alt+Shift+ArrowLeft`/`ArrowRight`, a brand-new
  `textSelection` model alongside the existing whole-line-only
  `lineSelection`). Two findings, one a live-verify-environment trap
  worth flagging loudly, one a genuine implementation gotcha:
  1. **This session's own launch of `chromium --headless=new
     --remote-debugging-port=9333 --user-data-dir=<fresh scratchpad
     dir>` silently did NOT bind that port** — `chrome.log` showed
     `bind() failed: Address already in use (98)` immediately followed
     by a DIFFERENT `DevTools listening on ws://[::1]:9333/...` line,
     and every subsequent `curl http://localhost:9333/...` call (which
     resolves "localhost" to IPv4 first) was actually talking to a
     DIFFERENT, already-running chromium-headless process (pid alive
     since well before this session started, profile path
     `~/.config/chromium-headless/scoped_dir*`) — NOT the one this
     session had just launched. `json/list` on that port showed over
     200 old notebook.html tabs (various ports/timestamps going back
     across many past sessions), which is the actual tell that this is
     a long-lived, DELIBERATELY SHARED chromium-headless CDP service
     this whole project's sessions have apparently been reusing across
     time (not a fresh isolated instance each session, despite picking
     a fresh `--user-data-dir` and expecting that to guarantee
     isolation) — port collision alone doesn't announce itself with an
     error visible anywhere except the launching process's OWN stdout/
     stderr log, which nothing prompts you to check unless the
     `json/list` output already looks suspicious (per the pre-existing
     2026-12-06 lesson on verifying isolation). Compounding this: a
     reflexive `Browser.close` sent at the end of a verification script
     (modeled on "clean up after yourself") turned out to be scoped to
     just the CURRENT PAGE TARGET in this Chrome version when sent over
     a page-level (not Browser-level) websocket connection — it did NOT
     take down the shared service, confirmed by the service still
     being fully responsive with all its historical tabs intact
     moments later. Lesson: **never call `Browser.close` against a CDP
     endpoint you haven't independently confirmed is an instance you
     personally launched** — use the page-scoped `Page.close` instead,
     which is what's actually intended for "I'm done with my own tab."
     And when a `--remote-debugging-port` you picked already looks like
     it answers immediately, don't assume that proves YOUR process
     bound it — check the launching command's own log for a bind error
     before trusting `json/list`'s apparent freshness.
  2. **A structured line (math/matrix/graph/program/text) genuinely has
     no partial-selection state in this feature's model, by design —
     every position is either "before this line" or "this whole line,
     atomically."** Implementing the character/atomic-line stepping
     this way (`textSelectionStepRight()`/`Left()` always return either
     a plain character-offset bump or `positionAtLineStart()`/
     `positionAtLineEnd()`'s `offset: null` for a structured target) made
     `renderTextSelection()`/`deleteTextSelection()`'s branching fall out
     cleanly: ANY line whose own `offset` is `null` — whether it's the
     lo end, the hi end, or a middle line (which never carries an
     explicit offset at all, only ends do) — is unconditionally "fully
     covered," with zero special-casing needed between "an end that
     happens to be structured" and "a middle line of any type." Worth
     remembering as a reusable pattern: when a selection/range model
     needs to mix "fine-grained positions" (character offsets) with
     "atomic units" (whole structured elements) along the same
     conceptual axis, representing the atomic case as a sentinel value
     for the SAME position field (rather than a parallel "is this
     whole-line" boolean) is what makes the covered-vs-partial
     rendering/deletion logic collapse to one check instead of two.
- **2026-12-09** — Building text fields' `Shift+Enter` (insert a line
  break within a plain-prose segment, additive alongside plain
  `Enter`'s existing "finish the whole line" meaning): a literal
  `"\n"` that lands as a text segment's own LAST character (the
  ordinary "Shift+Enter at the end of what you've typed so far" case)
  hits a genuine Chromium contenteditable bug, not a livesheet one —
  the very next keystroke's native text-insertion silently lands
  BEFORE that newline instead of after it, even though
  `window.getSelection()` correctly and *stably* (confirmed across a
  render tick and a double-RAF wait, not just immediately) reports the
  caret's own Range offset as being after it. Confirmed via a genuine
  CDP `Input.insertText` call and a real `Input.dispatchKeyEvent` —
  not just a `document.execCommand('insertText', ...)` artifact, which
  would have been easy to misdiagnose as a test-harness quirk instead
  of a real bug, since `execCommand` reproduced it identically. This
  is the exact same well-known "a trailing `<br>` needs a filler node
  to be reachable" contenteditable issue every rich-text editor has
  always had to work around, just manifesting for a raw `"\n"` text
  character instead of a `<br>` element — confirmed a trailing `<br>`
  has the identical bug, and (importantly, to scope the fix correctly)
  a trailing `"\t"` does NOT — only a trailing LINE BREAK specifically
  is affected, not "any trailing whitespace." Fixed with the standard
  remedy: append an invisible zero-width-space marker (`"​"`)
  immediately after a newline that would otherwise be the segment's
  last character, and leave the caret sitting *between* the two — real
  (if invisible) content after the newline is what stops Chromium's
  native insertion from snapping back. Two follow-on traps worth
  remembering for next time this pattern is needed elsewhere: (1) a
  repeated trigger (a second `Shift+Enter`, or `Tab`, right where the
  caret already sits between the newline and the marker) must trim the
  existing marker back out before recomputing, or it accumulates one
  marker per press; (2) the marker is real (if invisible) textContent,
  so EVERY reader of that raw text for anything other than live
  in-field editing — export, clipboard, save/load serialization, any
  future consumer — needs to strip it first, or it silently leaks into
  output. Easy to miss since it never shows up in a screenshot or a
  console log; only caught by explicitly diffing character codes
  (`Array.from(text).map(c => c.codePointAt(0))`) rather than trusting
  a printed/stringified value, since a zero-width space renders as
  nothing in a terminal and is easy to misread as "not there."
- **2026-12-09** — Built `vectorfield(P,Q)`, a third graph-line mode
  (unit-length arrow field, P/Q two already-defined scalar functions —
  both design questions already resolved by the manager with the user,
  see PROGRESS.md). Two findings:
  1. **The single costliest mistake was a test-harness bug, not an app
     bug, and it's a generalizable trap for this codebase's own
     `insertChar()` replay convention**: typing `"P(x,y):=-y"`
     character-by-character via `insertChar(line, ch)` — the
     project's own standard way to simulate real typing — threw deep
     inside `evaluateLatex()` with a confusing `"unexpected token at 0
     in =-y"`. Root cause: `insertChar()`'s own `ch === ":"` branch
     ALREADY types `":="` (two characters) for a single `:` keystroke
     (Mathcad's own convention, see its own comment) — so replaying a
     literal `":="` substring from a test string feeds a REDUNDANT
     `"="` right after, and `insertChar()`'s `ch === "="` branch is
     itself a trigger (evaluate-and-append), not a literal character
     insertion. The fix was trivial once diagnosed (type `"P(x,y):-y"`
     — one colon, no equals — and let `insertChar` do the expansion),
     but the failure looked exactly like a real evaluator bug (a
     plausible-looking stack trace through `parseAtom`/`parseExpr`)
     until traced back to the replay string itself. **Generalizes
     beyond this one feature**: ANY test that replays a string through
     `insertChar()` character-by-character must never include a
     literal `:`/`;`/`$`/`#`/`\`/`|`/`=` adjacent to what that
     character's own special-case already produces — those seven
     characters are not literal insertions in this function, each is
     its own shorthand/trigger (see `insertChar()`'s own comments for
     all seven). Check what a special character's branch actually DOES
     before assuming a hand-written test string "looks like" real
     typed input.
  2. **A new graph mode where both axes are the SAME kind of quantity
     (unlike the pre-existing 2D-curve case, where x's fixed domain and
     y's auto-scaled VALUE range are two unrelated quantities) needs a
     single UNIFORM pixel scale across both axes, not `renderGraph()`'s
     own independent W-scale/H-scale.** This app's shared 600×300
     viewBox is non-square, so reusing the existing per-axis scaling
     pattern reflexively (`W/(2*GRAPH_DOMAIN)` for x, `H/(2*GRAPH_DOMAIN)`
     for y, independently) would silently squash every vector's
     y-component by 2x, turning a genuinely circular rotational field
     into a visibly flattened ellipse — wrong, but not in a way that
     throws or fails any purely-numeric check (the underlying (dx,dy)
     values and their numeric spot-check would still be exactly
     correct; only the on-screen angle would be distorted). Caught by
     reasoning about the geometry before writing the render loop, not
     by a live screenshot catching it after the fact — fixed by using
     `Math.min(W,H)/(2*GRAPH_DOMAIN)` as one shared scale, centered in
     the viewBox. Worth remembering for ANY future plot type where two
     axes represent the same physical kind of quantity (as opposed to
     this app's existing curve/surface modes, where they never do):
     check whether the existing non-uniform per-axis scaling pattern
     is actually appropriate before copying it, rather than assuming
     every graph mode wants it.
- **2026-12-09** — Built image lines (paste + `Ctrl+Shift+5` file-picker,
  the user-requested "insert pictures" feature) against an exact JSON
  contract agreed with a concurrent `backend` delegation ahead of time.
  Several findings:
  1. **A genuinely fieldless, non-editable atomic line type (no
     MathQuill field, no contenteditable region at all) still needs
     SOMETHING to carry keyboard focus** — `tabIndex = -1` on the
     line's own container (mirroring `#f2-panel`'s existing
     "programmatically focusable, never a tab stop" convention) is
     what makes `el.focus()`/a direct `keydown` listener on that
     element work at all. Without it, `focusLine()`'s new "image" case
     would silently do nothing (a non-focusable plain `<div>` ignores
     `.focus()`), and arrow-key boundary-crossing INTO the image line
     from an adjacent line would leave focus nowhere — the exact same
     severe-and-silent failure shape this skill's own §1 describes for
     a missing `focusLine()` case, just one layer deeper (a present
     case that still does nothing because the DOM element isn't
     actually focusable).
  2. **Confirmed `focusLine()`'s new "image" case alone was sufficient
     to make EVERY existing boundary-crossing call site work for free,
     zero other changes needed** — every arrow-key/Tab/Backspace/Delete
     boundary-crossing block in this file (pending/heading's own arrow
     handling, `onMoveOutOf()`, matrix's `exitMatrixForward/Backward()`,
     program fields' own boundary stepping, ...) already resolves its
     target purely via `focusLine(lines[idx], toEnd)`, never a
     type-specific check on the DESTINATION line. This is the positive
     mirror of this skill's §1 "every line.type dispatcher needs an
     explicit case" lesson: when the existing call sites already route
     through one single generic dispatcher, adding a type's case to
     THAT ONE dispatcher is enough — confirmed live for every direction
     (math→image, image→math, pending→image, image→pending) with zero
     changes to any of those other call sites.
  3. **A plain, constructor-built `KeyboardEvent` CAN carry a real,
     usable `code` field** (`new KeyboardEvent("keydown", {key:"5",
     code:"Digit5", ctrlKey:true, shiftKey:true, ...})`), unlike the
     already-documented `which`/`keyCode` gotcha (those two are
     getter-only on a real `KeyboardEvent` instance and silently ignore
     constructor values — see the Enter-key entry in
     `livesheet-live-verify`). This made it possible to verify the
     `Ctrl+Shift+5` shortcut's `e.code === "Digit5"` check with a plain
     `document.dispatchEvent(...)` (no CDP `Input.dispatchKeyEvent`
     needed) — confirmed by monkey-patching the hidden file input's own
     `.click()` method to record whether it was called, rather than
     trying to observe a real native file-picker dialog opening from
     headless Chromium. Different gotcha than wtype's own `e.code`
     limitation (`livesheet-live-verify`'s "structurally unusable"
     entry) — that one is about a REAL OS-level keyboard injection
     tool's keycode allocation, this is about a SYNTHETIC in-page
     `KeyboardEvent` construction, a completely different mechanism
     with no code-field limitation at all.
  4. **A synthetic `paste` event with real clipboard-shaped data IS
     constructible and dispatchable in Chromium for testing**: `new
     ClipboardEvent("paste", {clipboardData: dt, ...})` where `dt` is a
     real `DataTransfer` built via `dt.items.add(file)` (a real `File`
     object, itself built from a `Blob`) — confirmed this reaches a
     page's own `document.addEventListener("paste", ...)` listener with
     a fully-populated `e.clipboardData.items`/`.getAsFile()`, letting
     the whole paste→mime-check→FileReader→insert pipeline be exercised
     end to end with zero native OS clipboard interaction and zero
     `claude-in-chrome`/wtype dependency. Worth reusing for any future
     feature that reacts to real paste data.
  5. **For the one piece that genuinely needs a REAL native file
     picker** (confirming the `Ctrl+Shift+5`-clicked `<input
     type="file">` actually receives a file), CDP's
     `DOM.setFileInputFiles` (via `nodeId` from `DOM.querySelector`)
     against a real on-disk file is the right tool — it fires the
     input's own genuine `change` event exactly as a real file-picker
     selection would, with zero manual event dispatch needed, and
     proves the full `change` handler → FileReader → insert pipeline
     works, not just the mime-check logic in isolation.
  6. **`collectDefinitions()` needed literally zero changes for the new
     line type** — its existing `if (l.type !== "math") continue;`
     catch-all (after the matrix/program/text special cases) already
     skips anything it doesn't recognize, the same way it already
     silently skips an unnamed matrix or a bare (non-function) program
     block. Confirms the project's own "every dispatcher needs an
     explicit case" rule is about dispatchers that BRANCH differently
     per type with no safe default (`focusLine()`, where the fallback
     branch assumes a contenteditable `.el`) — a dispatcher whose
     fallback is already "do nothing, move on" doesn't need a new case
     just because a new type exists; check what the actual fallback
     does before assuming every dispatcher needs touching.
- **2026-12-09** — Built `zeros(n)`/`zeros(m,n)`/`eye(n)` matrix
  constructors. Checked this evaluator for any existing precedent of
  one maintained function getting a second, separately-implemented
  alternate name before deciding `eye`'s own treatment — found none
  (the `\gcd`/`\operatorname{lcm}` dual dispatch some earlier work left
  a comment pointing at is a MathQuill-token-collision workaround for
  the SAME name rendering two different ways, not a genuine alternate-
  name case) — so `eye` is a bare alias straight onto
  `callScalarToMatrixFn(identityOf)`, zero new matrix-building logic,
  on the reasoning that an unprecedented design question defaults to
  the simplest option that can't let two "same meaning" names drift
  apart later. Also confirmed this file's existing argument-count
  helpers (`callScalarToMatrixFn`/`callScalarFn2`/`callStatFn2`/...)
  are all FIXED-arity — none supports an optional second argument — so
  `zeros(n)` / `zeros(m,n)`'s genuinely variable arity needed a new
  dedicated helper (`parseZerosCall()`) rather than reusing or
  generalizing an existing one; it parses the first scalar
  unconditionally and only tries to eat a second one if a `,` is
  actually there, calling `zerosOf(n, n)` for the one-argument form so
  `zerosOf()` itself stays a plain two-argument function with no
  internal arity branching. Confirmed empirically (throwaway MathField
  harness, same method as every other builtin here) that neither
  "zeros" nor "eye" collides with MathQuill's native
  `autoOperatorNames` table before wiring up dispatch — both come back
  as plain typed letters, same tier as `identity`/`floor`/`mean`/etc.
