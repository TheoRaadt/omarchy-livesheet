# Progress

Tracks what's done, per feature, against `README.md`'s spec. Everything
below was verified by building (`bin/build`), running the backend tests
(`bin/test`), and driving the actual compiled app with real keystrokes
(not just reading the source).

## Done

- **Headings** — `#`/`##`/`### ` at the start of a line convert it to a
  Title (large, bold, centered) / Paragraph (bold) / Subparagraph (bold
  italic). Verified live: typing `# ` then text renders a large centered
  heading.
- **Live math fields** — default line type; numbers, letters, operators
  render through MathQuill as you type.
- **Variable assignment (`:` → `:=`)** — `a:3` renders as `a := 3` and
  the value is available to later lines. Verified live.
- **Fractions (`/`)** — opens a two-placeholder fraction, Tab/Shift+Tab
  moves between numerator and denominator.
- **Square root (`\`)** — inserts a root with an empty radicand.
- **Nth root (`Shift+\` / `|`)** — inserts an index + radicand template
  linked by Tab/Shift+Tab. Verified live.
- **Evaluation (`=`)** — evaluates the line, resolving variables defined
  on earlier lines. Verified live: `a:3`, `b:27`, then the *a*-th root of
  *b* followed by `=` correctly gave `3`.
- **Line navigation** — Enter starts a new line; Backspace at the start
  of an empty line removes it and returns to the end of the previous one.
- **Matrices (`[`)** — grid of MathQuill cells with rendered brackets.
  - `,` adds a column, `;` finishes a row and starts a new one.
  - Tab/Shift+Tab and arrow keys move between cells, crossing into the
    adjacent cell at content edges (Left/Right) or jumping a row at the
    same column (Up/Down).
  - Stepping out at the matrix's outer edge hands off to the
    notebook line before/after it — forward always lands somewhere
    (creates a line if needed, like Enter), backward only moves to an
    existing line.
  - Backspace on an empty trailing cell removes it; backspacing the last
    cell of a 1×1 matrix reverts the line to plain/pending.
  - Enter finishes the matrix and starts a new line below it.
  - Exports as `\begin{bmatrix}...\end{bmatrix}`.
  - Verified live: `[1,2;3,4]` rendered as a correct bracketed 2×2 grid.
- **Export (`Ctrl+S`)** — opens a dialog (`src/Main.qml`) to export the
  notebook to `.tex` (headings → `\paragraph`/`\subparagraph`/centered
  bold line, math → centered `\[ \]` display equations, matrices →
  `bmatrix`, empty non-math lines dropped) or straight to `.pdf` via
  `pdflatex` (`src/backend.cpp`). Covered by 4 backend unit tests, all
  passing.
- **Quit (`Ctrl+Q`)**.
- **Theme following** — `Theme` (`src/theme.cpp`) reads the live accent
  color, with a documented fallback (`#FFD60A` / black foreground) when
  no `colors.toml` is present. Covered by a passing unit test.
- **Build/test/install scripts** — `bin/build` (qmake6 + make),
  `bin/test` (offscreen QtTest run), `bin/install` (`makepkg -fsi`).
- **Functions as variables (`f(x):=...`, `f(4)=`, now multi-variable too)**
  — a single-letter name followed by one or more comma-separated
  single-letter parameters in parens, e.g. `f(x):=x^2+4` or
  `f(x,y):=\sqrt{x^2+y^2}`, defines a function the same way `a:3` defines
  a variable. Calling it later, e.g. `f(4)=` or `f(2,3)=`, substitutes
  each argument for the matching parameter and evaluates the body,
  including referencing variables/other functions defined above it
  (`src/notebook.html`: `collectDefinitions()` now returns `{vars, funcs}`
  instead of just variables, with `funcs[name] = {params, body}`;
  `evaluateLatex()`'s `parseAtom` recognizes a known function name
  followed by `(`/`\left(` as a call rather than implicit multiplication,
  reading one comma-separated argument per parameter). Calling with the
  wrong number of arguments throws rather than silently misbinding.
  - Fixed as part of this: typed parens were previously unparseable at
    all — MathQuill emits `\left(`/`\right)` for a typed `(`/`)`, not bare
    `(`/`)`, so `parseAtom` now accepts both forms, and the implicit-
    multiplication lookahead in `parseTerm` (which used to treat *any*
    backslash as "start of another factor") was narrowed to only
    `\sqrt`/`\frac`/`\left(` so it stops misfiring on a `\right)` that's
    closing an enclosing group.
  - Verified with a standalone Node script running `evaluateLatex`/
    `collectDefinitions` copied verbatim from the file (no DOM/MathQuill
    needed for the pure evaluator logic): `f(x):=x^2+4` then `f(4)` →
    `20`; a function body referencing an earlier variable; a variable
    definition calling an earlier function; plain `2(3+4)` → `14`; an
    undefined `c(4)` still throws rather than silently returning 0.
  - Re-verified live in the running app once the GUI-driving flakiness
    settled (see the range-variable entry below for the same caveat):
    `f(x):=x^2+4` then `f(4)=` rendered `= 20`.
  - Multi-variable upgrade verified with a standalone Node script: a
    2-param `f(x,y):=\sqrt{x^2+y^2}` called as `f(2,3)` gives `3.605551`
    (√13); a 3-param function; the original single-param case still works
    unchanged; calling with the wrong argument count throws; a multi-param
    function called with a range argument still broadcasts correctly.
    Also confirmed live by the user, who tried `f(x,y):=\sqrt{x^2+y^2}`
    then `f(2,3)=` by hand in the running app (before this fix landed, so
    it rendered but the call itself wasn't evaluable yet).
- **Range variables (Mathcad-style, `;` for the range operator)** —
  `i:0;5` renders as `i := 0…5` (the integers 0 through 5); `i:0,2;10`
  renders as `i := 0,2…10` for an explicit step of 2. Any formula that
  references a range variable evaluates once per value in the range, the
  same as real Mathcad, rather than as a single number.
  - `src/notebook.html`: every arithmetic operator (`+ - * / ^ \sqrt
    \frac`, plus function calls) now goes through `broadcast()`/
    `broadcastUnary()`, which apply element-wise whenever either operand
    is an array instead of a number; `parseRangeDefinition()` builds that
    array from a `start…end`/`start,second…end` definition (capped at
    1000 entries so a typo like `i:0;1000000` can't hang the page); the
    marker itself is MathQuill's `\ldots` command (inserted via `.cmd()`
    on `;`), not two typed literal dots — MathQuill treats two typed `.`
    right after a digit as "still one decimal point" and silently drops
    the second one, which would have turned `0..5` into `0.5`.
  - Verified with the same kind of standalone Node script as the function
    feature above: `i:=0…5` is the array `[0,1,2,3,4,5]`; `i^2` over it
    gives `0, 1, 4, 9, 16, 25`; explicit step (`0,2…10`), descending
    ranges (`5…0`), a range broadcast against a plain scalar, a range
    passed as a function argument, and `\sqrt`/`\frac` broadcasting all
    checked; mismatched-length range arithmetic throws rather than
    silently misaligning; an absurdly long range is rejected.
  - Also re-verified live in the running app (after working around the
    GUI-driving flakiness noted above by giving the page a moment to
    repaint before screenshotting — the input itself wasn't the problem,
    the screenshot was just taken before the browser finished redrawing):
    `i:0;5` then `i^2=` rendered `i := 0…5` and `i^2 = 0, 1, 4, 9, 16, 25`.
- **Sum/product operators (Mathcad-style, `$`/`#` for Σ/Π)** — `$`/`#`
  (Mathcad's own bare, unmodified shortcuts) insert the plain `\Sigma`/
  `\Pi` symbol; the expression typed right after is summed/multiplied
  once per value of whatever range variable it contains, e.g. with
  `i := 0…5`, `$i^2=` gives `55` and (with `i := 1…4`) `#i=` gives `24`.
  - `src/notebook.html`: `reduceOverRange()` folds the array a range-
    broadcasted expression already produces with `+`/`*` — no new
    broadcasting plumbing needed, since Σ/Π are pure reducers on top of
    what range variables already built. `parseAtom` treats `\Sigma`/`\Pi`
    as a tight unary prefix (one `parsePow()`'s worth of operand, the same
    precedence unary minus uses), so `$i^2` sums `i^2` but summing a
    multi-term body needs explicit parens (`$\left(i+1\right)`) — without
    them, `$i+1` parses as `($i)+1`, same restriction Mathcad itself has.
    A scalar body (no range variable involved) passes through unchanged,
    so "the sum of one value" is just that value.
  - Verified with a standalone Node script: `Σi²` over `i:=0..5` → `55`;
    `Πi` over `i:=1..4` → `24`; `Σ(i+1)` sums the whole parenthesized
    body; `Σi+1` confirms the tight-binding precedence; a plain scalar
    body passes through; a sum used inside a larger scalar formula.
  - Not yet re-verified live: while testing this, the user was
    independently testing multi-variable function syntax by hand in the
    same running window my own test keystrokes were going to, so I
    stopped driving that window to avoid clobbering their input (see the
    multi-variable function entry above, which came out of exactly that).

- **White-paper/black-ink toggle (`Ctrl+L`)** — flips between the
  white-background/black-text default and a dark-sheet alternative.
  Session-only (no settings storage in this app at all, so it's back to
  paper on next launch, same as window size/position).
  - `src/notebook.html`: the two appearances are `--bg`/`--ink` CSS custom
    properties, read by every color rule (directly, or via `currentColor`
    for things like the matrix brackets) rather than hardcoded colors, so
    `html.paper` overriding those two variables is the only place the
    look is actually defined; `togglePaperMode()` just toggles that class
    and is wired to `Ctrl+L` in the same global keydown listener as
    `Ctrl+S`/`Ctrl+Q`.
  - **2026-11-24: paper made the default**, at the user's request — the
    `<html>` tag now carries the `paper` class from page load, and
    `Ctrl+L` removes it for the dark sheet instead of adding it (the two
    were always just a CSS class presence/absence, so this is a one-line
    change, not a new code path). Verified live: a fresh launch shows
    white background/black ink with no keystroke needed; `Ctrl+L` still
    flips to the dark sheet and back.
  - Fixed as part of this: the class and variables initially went on
    `<body>`, which seemed natural, but a CSS custom property only
    cascades to descendants — `<body>` is a descendant of `<html>`, not
    the reverse, so `<html>`'s own background rule couldn't see the
    override. Caught live: the white background only painted behind
    `<body>`'s content box, leaving the (taller) `<html>` viewport below
    it stuck on the old dark color. Moved the class to `<html>` instead.
  - Verified live in the running app: `Ctrl+L` flips `a := 2` from white-
    on-dark to black-on-white filling the whole window, and back again
    on a second `Ctrl+L`.

- **Graphing (Mathcad-style, bare `@` for an X-Y plot)** — `@` starts a
  new "graph" line type: a MathQuill expression field ("y ="), live-
  plotted below it as an SVG curve over a fixed `x ∈ [-10, 10]` domain
  with the y-axis auto-scaled to the computed data. Can plot a plain
  expression (`x^2`) or call a function defined on an earlier line
  (`f(x)`), reusing `evaluateLatex()`/`collectDefinitions()` unchanged —
  the graph just binds `x` to each of 201 sampled values and evaluates
  the expression once per sample on every edit.
  - A sample that throws (undefined reference, 1/0, a range-variable
    result instead of a plain number, ...) breaks the curve into a new
    `<polyline>` there instead of drawing a spurious straight line across
    the gap, the same way a real asymptote isn't connected across itself.
  - Exports as just the defining equation (`y = ...`) rather than an
    embedded plot image — an actual rendered graph in the `.tex`/`.pdf`
    output would need a real plotting package (`pgfplots` or similar),
    out of scope here; documented as a known limitation in the README.
  - **Real bug caught by live testing, not by the Node-level checks**:
    `focusLine()` (the one function responsible for putting the cursor
    into any line type once it exists) only had explicit cases for
    `"math"` and `"matrix"` — a `"graph"` line fell through to the
    generic contenteditable-focus path, which does nothing useful on a
    non-editable container div. The failure mode was severe: backspacing
    an empty graph line left focus nowhere at all, and *every* keystroke
    afterward — not just on that line, anywhere in the document — silently
    did nothing, with no error, crash, or visual sign something was wrong.
    Caught only by testing the actual multi-line flow (define a function,
    graph a call to it) rather than each graph in isolation. Fixed by
    adding `"graph"` alongside `"math"` in `focusLine()`'s first branch
    (both just focus `line.mathField`).
  - Verified live in the running app: `x^2` plots a correctly-centered
    parabola with both axes drawn; `1/x` correctly breaks into two
    separate branches at the asymptote instead of a spurious vertical
    line through it; defining `g(x):=x^3-4x` on one line and graphing
    `g(x)` on the next plots the call correctly, and backspacing an empty
    graph line no longer freezes input (the bug above, now fixed).
  - One test-environment caveat, not an app issue: this session's
    synthetic keystroke tool (`wtype`, used to drive the GUI for testing)
    silently drops a typed `-` character in this environment — confirmed
    independently (typing `-5` produced `5`, and `-5=` evaluated to
    `5=5`). An intermediate screenshot showing `g(x):=x^3-4x` as
    `x^{3}4x` is that tool limitation, not a parsing bug; typing the same
    thing from a real keyboard is unaffected.

- **3D surface plotting (same `@` graph line, auto-detected)** — the
  same graph expression field now plots a wireframe surface `z=f(x,y)`
  instead of a 2D curve, with no new shortcut: `renderGraph()` tries
  evaluating the expression with just `x` bound (exactly like the 2D
  path always has); if that throws specifically because `y` is the
  undefined reference, the expression must be using `y` as a second free
  variable, so it switches to 3D (binding both `x` and `y` across a
  15x15 grid, each always overriding any same-named `collectDefinitions()`
  entry, same rule as `x` already had). Anything else — `y` unused, or
  already defined by an earlier line like `y:=5` and used as that
  ordinary value — stays on the unchanged 2D path. The "y ="/"z =" label
  to the left of the field updates live in `renderGraph()` since the
  mode can't be known until the expression is actually evaluated.
  Rendered as an SVG wireframe (no 3D/graphing library, consistent with
  the rest of the project having no build step): a fixed isometric
  projection (x/y each tilt 30° off horizontal in opposite directions,
  z moves straight up the screen, scaled against the *computed* z-range
  the same way the 2D curve auto-scales its y-axis), with the projected
  footprint auto-fit/centered into the viewport from its own bounding
  box. A grid point that can't be evaluated (or evaluates to a
  non-finite number, e.g. a genuine 3D asymptote like `1/(x-y)` on the
  x=y diagonal) leaves a gap in the mesh lines through it rather than a
  spurious connection, checked per mesh segment in both the row and
  column directions.
  - Verified with a throwaway Node script
    (`detectGraphMode`/`renderGraph3D` copied verbatim out of
    `src/notebook.html`, with minimal `document`/`svg` stubs standing in
    for the DOM): a 2D-only expression (`x^2`) stays 2D; `x+y` with no
    prior `y` definition switches to 3D; `x+y` with an earlier `y:=5`
    line stays 2D and actually uses `y=5`; `y` left entirely unused
    (`sqrt(x)`) stays 2D; a defined single-variable function call (`f(x)`)
    stays 2D; a real paraboloid (`x^2+y^2`, every grid point finite)
    draws exactly the expected 2×15=30 unbroken mesh polylines; a genuine
    3D asymptote (`1/(x-y)`) breaks mesh lines at the x=y diagonal
    without throwing, into more than 30 polylines, none degenerate; and
    an expression where *every* grid point fails (`x+y+z`, `z` never
    defined) renders nothing without crashing. 43/43 assertions passed.
  - Verified live in the running app: typing `@x^2+y^2` renders a
    correctly-labeled (`z =`) wireframe paraboloid (bowl-shaped mesh,
    both grid directions visible). Re-ran the existing 2D cases
    afterward as a regression check — `@x^2` still plots the same
    parabola and `@1/x` still breaks into two branches at the asymptote,
    both unchanged. Separately confirmed live: `y:=5` on one line then
    `@x+y` on the next stays a 2D straight line (`y =` label) using the
    defined value (renders as `y=x+5`, matching the earlier Node check);
    and backspacing an empty graph line placed immediately after an
    existing graph line still correctly lands focus back in that
    previous line (the `focusLine()` "graph" case from the original
    feature still covers this; no regression there from adding 3D mode).

- **Greek letters (`Ctrl+<letter>`/`Ctrl+Shift+<letter>`)** — inserts a
  lowercase/uppercase Greek glyph into whatever math field, graph
  expression, or matrix cell has focus (see README's "Greek letters"
  table for the full mapping), usable as a real variable name, function
  name, or function parameter, not just a typed symbol.
  - `src/notebook.html`: `evaluateLatex()`'s identifier model (previously
    "one Latin letter, full stop") is generalized by `matchIdentifierAt()`
    to also accept one Greek command token (`\beta`, `\Gamma`, ...);
    `parseAtom`'s variable/function-call branch and the implicit-
    multiplication lookahead in `parseTerm` both go through it now.
    `collectDefinitions()`'s variable/function-definition matching was
    rewritten from two regexes to hand-rolled parsing (`parseDefinitionLHS()`
    + the same `matchIdentifierAt()`) — a regex alternation built from a
    dynamic list of Greek command strings needs the backslash
    double-escaped to work as `RegExp` source, and the project's own style
    already favors hand-rolled parsing (`eat`/`peek`) over that kind of
    regex gymnastics.
  - **Deviation from the originally-sketched mapping**: dropped the
    planned `Ctrl+Shift+S`→Σ and `Ctrl+Shift+P`→Π (2 of the original 11
    uppercase slots). Reason, found while implementing rather than
    assumed up front: `\Sigma`/`\Pi` already mean something specific to
    `parseAtom` (the summation/product prefix — see the `$`/`#` feature
    below) checked unconditionally before anything looks at whether it's
    a defined variable. Keeping the mapping as planned would've made
    `\Sigma:=5` followed by `\Sigma+1` silently evaluate as "reduce `+1`
    over nothing" (`= 1`) instead of `6` — a wrong-answer bug, not a
    cosmetic one, since both readings parse successfully. Σ/Π already
    have working, Mathcad-faithful shortcuts for their one existing
    meaning; every other letter in the original mapping is unaffected.
  - **Also investigated and deliberately did *not* do**: the task
    description raised extending MathQuill's `autoOperatorNames` (via
    `MQ.config()`) to cover `sech`/`csch`/inverse-sec-csc-cot/inverse-
    hyperbolic names, on the assumption the shipped `mathquill.min.js`'s
    default list was missing them. Checked empirically instead of
    assumed: typed each name into a throwaway `MathField` in a headless
    Chromium (`chromium --headless=new --dump-dom`) running the exact
    `mathquill.min.js` in this repo, and read back `.latex()`. Every one
    of them is already auto-unitalicized out of the box (rendered via
    `\operatorname{sech}` etc. rather than a native `\sech`, but still
    upright, not italic) — MathQuill's own startup code expands its
    hardcoded `sin cos tan sec cosec csc cotan cot ctg` list into every
    arc-/h-/ar- combination at load time, which isn't visible just
    reading the literal strings in the minified source. Calling
    `MQ.config()` wouldn't have extended that table either way — its
    setter *replaces* the whole table with only the names given — so
    doing it would have risked silently breaking unrelated existing names
    (`gcf`, `hcf`, `proj`, `Pr`, ...) for zero benefit. No `MQ.config()`
    call was made; see the comment above `var MQ` in `src/notebook.html`.
  - Verified with a standalone Node script (pure evaluator functions
    copied verbatim out of `src/notebook.html`, same pattern as every
    prior feature here): `\beta:=5` then `\beta+1` → `6`; a Greek function
    parameter (`f(\beta):=\beta^2`, `f(4)` → `16`); a Greek function name
    with mixed Greek/Latin params; implicit multiplication by a Greek
    identifier (`2\beta`, `\beta\gamma`); `\alpha` (deliberately unmapped)
    and `\Sigma`/`\Pi` (deliberately excluded) both confirmed NOT
    recognized as identifiers, with `\Sigma i^2` over a range still
    working as the sum operator; regression-checked a plain single-letter
    variable and function definition still work unchanged. 47/47
    assertions passed (shared with the built-in-functions feature below,
    same test file).
  - Verified live in the running app: `Ctrl+B` on a math field inserts
    `β`; `β:=5` on one line then `Ctrl+B` again on the next, `+1=`, gives
    `β+1=6`; `Ctrl+G` and `Ctrl+Shift+D` inside a 2-cell matrix render
    `[γ  Δ]`; `Ctrl+Shift+S` followed by typing `test` produces the plain
    word "test" (confirming Σ was correctly *not* inserted); the `$`
    sum-over-range shortcut (`Σk² = 14` over `k:=0…3`) still works
    unchanged. Also confirmed the Greek-letter shortcut only fires inside
    an actual math/graph/matrix-cell field — on a brand-new pending line
    it's a no-op.
  - **Correction, found on a later re-check, since fixed**: the fresh-
    pending-line no-op above was originally written off as "by design,
    the same as every other field-only shortcut." That was wrong — a
    plain-character shortcut (`\`, `;`, `$`, `#`, ...) *does* work as
    literally the first keystroke on a brand-new line, via a buffered-
    replay path (`wirePendingInput()` → `convertToMath()` →
    `insertChar()`) that a `Ctrl+<letter>` combo never enters, because
    holding Ctrl suppresses the browser's normal text insertion that
    path depends on — a gap specific to Greek letters (and any future
    modifier-key shortcut), not a shared property of every shortcut.
    **Fix**: `createPendingLine()` and `revertToPending()` now stamp
    `el._line = line` on the pending `<div>` (mirroring the back-
    reference math/matrix elements already carried); the Greek-letter
    block in the global keydown listener, when `resolveMathField()`
    finds no field yet, checks `e.target.closest(".pending")._line` for
    a still-pending line and, if found, calls `convertToMath(line, "")`
    to convert it right there before inserting the Greek command into
    the field that conversion just created. Verified live: `Ctrl+B`/
    `Ctrl+Shift+D` as the literal first keystroke on a fresh line now
    insert β/Δ and convert the line to math; re-verified unchanged:
    `\`/`;`/`$`/`@`/heading-marker as first keystroke, and `Ctrl+<letter>`
    mid-line in an already-converted field. `bin/build`/`bin/test` both
    clean (7/7).

- **Built-in named functions (`sin cos tan ...`, no definition needed)**
  — `sin cos tan sec csc cot` and their inverses (`arcsin arccos arctan
  arcsec arccsc arccot`), the hyperbolic versions (`sinh cosh tanh sech
  csch coth`) and their inverses (`arcsinh arccosh arctanh arcsech
  arccsch arccoth`), plus `ln` (natural log → `Math.log`), `log` (base 10
  → `Math.log10`), and `exp`, all evaluate directly — no `name:=...`
  definition line needed first, unlike every other function this app
  supports. MathQuill already renders every one of these upright the
  moment it's typed (confirmed empirically, see the Greek-letters entry
  above for why no `autoOperatorNames` change was needed).
  - `src/notebook.html`: two new lookup tables in `evaluateLatex()` —
    `NATIVE_BUILTINS` (`[latex command, JS function]` pairs, e.g.
    `["\sinh", Math.sinh]`, checked by exact command string) and
    `WRAPPED_BUILTINS` (`name -> JS function`, checked by the name inside
    a literal `\operatorname{...}`) — cover the two different ways
    MathQuill actually renders a recognized name (confirmed by the same
    headless-Chromium probe as above: `\sin\left(2\right)` for natively-
    LaTeX names, `\operatorname{sech}\left(2\right)` for the rest).
    `parseAtom` tries both tables (and `\operatorname{` unwrapping) before
    the generic identifier branch; `parseTerm`'s implicit-multiplication
    lookahead was extended the same way (plus `\operatorname{` and the
    Greek-command check above) so `2\sin\left(x\right)` parses correctly.
    `NATIVE_BUILTINS` is ordered longest-name-first within any group that
    shares a prefix (`sinh` before `sin`, `cosh` before `cos`, etc.) so
    greedy matching doesn't swallow `sinh(` as `sin` plus a dangling `h`.
    Every call goes through a shared `callBuiltin()` helper that in turn
    uses `broadcastUnary()`, so range broadcasting (and everything else
    that already works for `\sqrt`/`\frac`) works for these too, free.
    Inverse sec/csc/cot use the standard reciprocal identities
    (`arcsec(x) = acos(1/x)`, etc.).
  - **Deliberately not supported**: the shorter `a`-prefixed spelling
    some calculators use instead of `arc...` (`asin`, `asinh`, ...).
    Checked empirically (same headless-Chromium probe): MathQuill never
    auto-recognizes `asin` as one token at all — typing it live actually
    produces a separate italic variable `a` immediately followed by a
    recognized `\sin`, i.e. `a\sin\left(...\right)`, meaning "a times
    sin(...)" — an already-meaningful, different expression. Special-
    casing the evaluator to reinterpret that specific token sequence as
    arcsine would silently break the legitimate case where `a` is an
    actual defined variable.
  - Verified with the same standalone Node script as the Greek-letters
    feature above (47/47 total assertions): every named function on a
    plain scalar (`sin(0)=0`, `coth(1)`, `ln(1)=0`, `log(100)=2`,
    `exp(0)=1`, ...); broadcasting over a range variable (`sin(i)` and
    `ln(i)` over `i:=0…3`/`1…3`, and the `\operatorname{}`-wrapped
    `sech(i)`); inverse round-trips (`arcsin(sin(0.5))`,
    `arcsinh(sinh(0.5))`, `arcsec(sec(0.5))`, `arccot(cot(0.5))`,
    `arccsch(csch(0.5))`, `arccoth(coth(0.5))`, all ≈ `0.5`); the
    `sinh`/`sin` (and `cosh`/`cos`, `tanh`/`tan`, `coth`/`cot`) prefix
    case specifically, to catch the greedy-matching bug the ordering
    above exists to prevent; implicit multiplication by a builtin call
    (`2\cos(0)=2`); and the `a\sin(0)` "not arcsine" case from both
    directions (throws when `a` is undefined, evaluates as `a*sin(0)`
    when it's defined).
  - Verified live in the running app: `sin(0)=0` and `ln(1)=0`, both
    rendering the upright native `sin`/`ln` (unchanged from before this
    feature); `sin(k)` over a range `k:=0…3` gives
    `0, 0.841471, 0.909297, 0.14112`; `sech(0)=1`, rendering upright via
    `\operatorname{sech}` (confirming no `autoOperatorNames` regression);
    `arcsin(sin(0.5))=0.5`; and a `@sin(x)` graph (same "y=" expression
    field the existing graphing feature uses, which calls `evaluateLatex()`
    unchanged) plots a correct, unbroken sine curve — a regression check
    that the builtin-function plumbing didn't disturb graphing.

- **Matrix functions & equation solver** — matrices are now real,
  nameable values, not just standalone typeset widgets, plus
  `transpose`/`det`/`trace`/`inverse` and a `solve()` for both a single
  equation and a linear system.
  - **Matrices as values**: `A:[` on a math line showing exactly `A:=`
    (nothing else typed yet) names the matrix that follows — same
    spirit as `A:3` becoming `A := 3`. Still `line.type === "matrix"`
    (just with a new `line.name`), so every existing per-type
    dispatcher needed no changes. `collectDefinitions()` reads a named
    matrix line's grid of cells into a tagged value,
    `{ __matrix: true, rows: [[...]] }` — tagged rather than a bare
    array specifically so `broadcast()`/`broadcastUnary()`'s
    `Array.isArray()` checks (which mean "this is a range") never
    confuse the two; a matrix reaching either of those (`A+B`, `sin(A)`)
    throws a clear error rather than misbehaving silently. An unnamed
    matrix (the original bare `[` on a pending line) is unchanged —
    still just a typeset widget, not a value.
  - **`transpose` and `inverse` are `A^T`/`A^-1`, not function calls**
    — a deliberate pivot, not the original plan. MathQuill's
    `autoOperatorNames` table (what makes `sin(`/`det(` render upright
    instead of as separate italic letters) is a closure-internal table
    with no reachable reference to extend in place — `MQ.config()`
    *replaces* the whole table rather than adding to it (same
    conclusion the sech/csch investigation reached earlier in this
    file), and "transpose"/"inverse" aren't in it by default. Rather
    than accept that gap, `parsePow()` special-cases a matrix base:
    `A^T` → `transposeMatrix()`, `A^-1` → `inverseMatrix()` (Gauss-
    Jordan with partial pivoting) — this is also literally how Mathcad
    itself displays both operations (real toolbar operators, not typed
    words), so it's a better match for the app's own conventions, not
    just a workaround.
  - **`det`/`trace` are function calls.** `\det` *is* in MathQuill's
    native table (confirmed empirically, same standard as every other
    `autoOperatorNames` claim in this file), so `det(A)` renders
    upright for free. `trace` is not — typing it renders as 5 separate
    italic single-letter variables with no distinguishing mark, same
    underlying risk as the existing `asin` note above. Matched as a
    literal substring in `parseAtom`, gated to fire only when
    immediately followed by `(`, which was judged a much lower
    collision risk than `asin` (needs the exact letters `t-r-a-c-e` as
    adjacent variables *and* an immediately-following call-shaped
    paren). Cosmetic gap: `trace(A)` renders italicized, unlike `det`.
  - **A matrix-valued result renders as a real typeset matrix, not a
    flat number list** — but not via the originally-planned mechanism.
    The plan was to write `matrixLatex()`'s `\begin{bmatrix}...
    \end{bmatrix}` string into the field via `MathField.write()`;
    checked empirically before building anything (a throwaway
    `MathField`, `write()` with that exact string, read `.latex()`
    back) and found this bundled MathQuill build has **no bmatrix/array
    environment support at all** — `write()` with that string silently
    leaves the field empty. `matrixLatex()` itself is still correct and
    unchanged — it's only ever handed to the C++ `Backend` for export,
    which has a real LaTeX engine behind it, not MathQuill. The actual
    mechanism: `appendMatrixResult()` builds a small read-only
    bracket+grid widget (the same CSS an editable matrix line uses,
    with `MQ.StaticMath` cells instead of `MQ.MathField`) appended as a
    DOM sibling of the line's own field whenever a result is a matrix
    value; a field `edit` handler clears the stale widget on further
    edits to that line.
  - **`solve(expr, x)` / `solve(A, b)`** — one call, dispatching on
    whether the second argument is already a matrix-bound variable.
    Neither `solve` nor `trace` are in MathQuill's native name table
    either, matched the same literal-substring way. Single equation:
    Newton's method (`newtonSolve()`, fixed starting guess of 1 — not
    0, which trivially zeroes the derivative of any pure power and
    stalls on step one), chosen over bisection because bisection needs
    a bracketing interval this one-argument-per-side call shape has no
    room to supply. Known limitation inherent to Newton's method, not
    this implementation: returns whichever root the fixed guess
    converges to, not "the" root of an equation that may have several.
    System: `gaussianSolveSystem()` reduces `[A | b]` straight to
    `[I | x]`, reusing the same `gaussJordanEliminate()` helper
    `inverse()` is built on.
  - **A real, pre-existing, non-matrix-specific bug found and fixed
    along the way**: `insertChar()`'s `"="` handler evaluated the
    field's *entire* current LaTeX, including any `name:=` prefix,
    rather than just the RHS — so defining and displaying a value on
    one line (`x:=5=`) had always been broken (nothing had exercised
    that combination before; every existing verified example defines
    on one line and evaluates on the next). Fixed by applying the same
    `name:=` stripping `collectDefinitions()`'s `parseDefinitionLHS()`
    already does, inside `insertChar()`'s `"="` branch too.
  - Verified with Node-level logic tests against the pure matrix/solver
    functions (transpose, det, trace, inverse and its singular-matrix
    throw, `solve(x^2-4,x)=2`, a linear system, matrix-arithmetic safety
    guards throwing instead of misbehaving) and live in both the
    compiled app and a plain-Chrome-hosted copy of `notebook.html`
    (`bin/build`/`bin/test` clean, 7/7): `a:=[2,1;1,3]` then
    `det(a)=5`, `trace(a)=5`, `a^-1=` renders
    `[[0.6,-0.2],[-0.2,0.4]]`, `b:=a^T=` renders the transpose inline
    on a named-definition line (the combination the "=" prefix bug
    above was found through), `solve(x^2-4,x)=2`, and
    `solve(m,b)` for `m:=[2,1;1,3]`, `b:=[5;10]` → `[1;3]` (2·1+1·3=5,
    1·1+3·3=10 ✓). Statistical functions (`mean`/`median`/`variance`/
    `stdev`) shipped separately — see the entry right below.

- **Statistical functions** — `mean`, `median`, `variance`, `stdev`,
  each accepting either a range (already a flat array) or a named
  matrix value (flattened row-major into one list via
  `flattenCollection()`), returning a scalar.
  - **Variance/stdev use the population convention** (divide by n, not
    n-1): this evaluator has no notion of "a sample drawn from a larger
    unobserved population" — a range or matrix the user hands in is the
    actual, complete dataset on the sheet, so dividing by n ("the
    spread of exactly this data") is the more faithful reading. Matches
    Python's `statistics.pvariance`/`pstdev` default. Only one
    convention was built, matching this item's "small" scoping in
    `TODO.md`.
  - **Not in MathQuill's native operator-name table** (checked
    empirically, same method as every other such claim in this file) —
    all four use the same literal-substring-gated-on-`(` pattern as
    `trace`/`solve` from the matrix work above, with the same
    collision-risk reasoning.
  - A gotcha hit and fixed while checking the above empirically, now in
    `.claude/agents/frontend.md`'s lessons: the project's standard
    throwaway-headless-Chromium MathQuill check silently reports every
    name (even natively-recognized ones) as "unrecognized" if the test
    page loads `mathquill.min.js` without `jquery.min.js` first — this
    bundled MathQuill build depends on jQuery and throws during its own
    setup if `$` isn't defined yet, and `--dump-dom` doesn't surface
    that error on its own.
  - Verified with a Node-level check of the pure functions (mean/
    median/variance/stdev over a plain array, an even-length list, a
    messy unsorted/negative list cross-checked against an independently
    computed variance, a flattened 2×3 and 3×2 matrix, and error cases
    on an empty/non-collection argument) and live in the running app
    (`bin/build`/`bin/test` clean, 7/7): `i:=0…4` then `mean(i)=2`,
    `median(i)=2`, `variance(i)=2`, `stdev(i)=1.414214`; a named 2×3
    matrix gives `mean=3.5`, `median=3.5`, `variance=2.916667`,
    `stdev=1.707825`, matching independently-recomputed expectations;
    `mean(5)` (a bare scalar) leaves just `=` rather than crashing; and
    `trace` on a non-square matrix still correctly fails, confirming
    the new dispatch checks didn't disturb existing `trace`/`solve`/
    `det` ordering.

- **Inline code-completion for built-in function names** — an IDE-style
  autocomplete dropdown anchored at the live text cursor in any math-
  line/matrix-cell/graph-expression field. Typing 2+ letters that
  prefix-match a built-in function name (`sin`, `det`, `trace`, `solve`,
  `mean`, ... — see below) shows a dropdown; Up/Down moves a highlight,
  Enter/Tab finishes typing the match (plus the following `(`), Escape
  dismisses leaving the typed text untouched.
  - **Two design pivots before this shape was settled** (full history
    in the git log/conversation, condensed here): the user first asked
    for "a clever key combination" to surface "all the available
    commands and functions" → researched command-palette UX (VS Code/
    Linear/Vercel/Superhuman-style Cmd/Ctrl+K), designed as an `F1`-
    triggered searchable *reference* overlay (confirmed non-executing,
    specifically to avoid a generic command-dispatch layer) → the user
    then asked for it to be "code completion like" instead, which
    replaced the overlay idea entirely with inline, cursor-anchored
    autocomplete. Worth remembering: "inserts on select" here is still
    *not* the executable-command-palette risk that was deliberately
    avoided earlier — completion only ever finishes typing text already
    started, through the same `typedText()`/`.cmd()` calls every other
    shortcut already uses, never a new generic action-dispatch layer.
  - **Candidate list built from the evaluator's own data, not a
    separate hand-maintained list**: every `NATIVE_BUILTINS` entry
    (`sinh`/`sin`/.../`ln`/`log`/`exp`), `det` (native too, but its own
    `parseAtom()` branch rather than living in that table), every
    `WRAPPED_BUILTINS` key, and the literal-substring-matched names
    (`trace`/`solve`/`mean`/`median`/`variance`/`stdev`) — 34 names
    total. `transpose`/`inverse` are deliberately absent (they're
    `^T`/`^-1` operators on a matrix base, not typed names — nothing to
    complete). Greek-letter-by-spelled-name completion (e.g. typing
    "alpha") was deliberately scoped out too: that action would need to
    *delete* the typed prefix and substitute a command, a different and
    riskier mechanism than "finish typing this string," and Greek
    letters already have a fast one-keystroke shortcut once known.
  - **Match ordering matters**: sorted shortest-first (ties
    alphabetical), specifically so typing exactly `sin` highlights `sin`
    itself rather than `sinh` — `NATIVE_BUILTINS`' own array order lists
    `sinh` before `sin` (for the evaluator's own greedy-match parsing
    reasons), which would otherwise make `sinh` the default Enter/Tab
    target right after typing a complete, different, valid name.
  - **Cursor-anchoring question** (left open in the design, now
    resolved): MathQuill's live cursor is a real DOM element
    (`.mq-cursor`, confirmed empirically) with a normal
    `getBoundingClientRect()` in every field shape this app creates
    (math-line, graph-line expression field, matrix-cell) — all three
    are the same `MQ.MathField` constructor with a different container,
    so one `field.el().querySelector(".mq-cursor")` call needed no
    per-shape branching at all.
  - **A timing gap generalized from the Greek-letter fix**: the very
    first keystroke on a brand-new pending line isn't seen by the
    completion tracker either, for the identical reason the Greek-
    letter shortcut hit this on 2026-11-24 (the field doesn't exist
    until the "input" event fires, after the capture-phase keydown has
    already run) — e.g. typing "det(" as literally the first thing on a
    fresh line tracked only "et". Fixed the same way: `convertToMath()`
    seeds completion tracking from the buffered text it's already
    replaying, when that text is a run of lowercase letters.
  - Verified with a Node-level check of the candidate-list/match/sort
    logic, and live against the real `src/notebook.html` (served over
    HTTP, driven with real synthetic keyboard events — both via the
    implementing session's headless-Chromium+CDP harness and, in a
    separate independent check from the manager session, a visible
    Chromium window via `claude-in-chrome`): `bin/build`/`bin/test`
    clean, 7/7. Typing "de" in a math line shows "det", positioned at
    the cursor; Enter inserts `\det\left(\right)`. Typing "mea" in a
    matrix cell shows "mean"; typing "tr" shows "trace". Typing exactly
    "sin" then Enter correctly inserts `\sin\left(\right)`, not
    `sinh(...)`. Escape dismisses cleanly, leaving the field fully
    usable (confirmed by continuing to type normally afterward).
    Typing "sin(0)=" entirely by hand, never touching the dropdown,
    still evaluates to `0` exactly as before. `Ctrl+B` (Greek letters,
    sharing the same keydown listener) still inserts β correctly as a
    fresh line's first keystroke.
  - **An environment incident worth recording, not an app bug**: the
    implementing session's first live-testing attempt used `wtype`
    against the compiled Qt app and, despite reporting success,
    Hyprland's window focus silently stayed on a different window —
    sending a handful of stray keystrokes into the manager session's
    own terminal input instead of the livesheet window. Caught quickly
    and had no lasting effect (confirmed: nothing was sent or executed
    as a result), but see `.claude/agents/frontend.md`'s lessons for the
    full writeup and the safer alternative this pushed verification
    toward.

- **Symbolic derivatives** (`TODO.md`'s "symbolic calculus" item,
  phase 1 of 2 — indefinite integrals are phase 2, still queued, see
  `TODO.md`) — a line typed in Leibniz notation, `d/dx(expr)` (typed
  naturally: `d`, `/`, `d`, `<var>`, Right-arrow out of the denominator,
  then the expression), evaluates to the symbolic derivative *formula*
  of `expr` with respect to `<var>`, not a number at a point.
  - **Why this needed new infrastructure, not just a new builtin**:
    every line of `evaluateLatex()` goes straight from LaTeX to a
    number — there was no expression-tree anywhere in the codebase, and
    a symbolic result needs one (apply a rule to a node, get back
    another node, not a value). Built as a brand-new, purely **additive**
    layer in `src/notebook.html` (confirmed via `git diff | grep '^-'`
    showing a single non-logic comment line removed, nothing else) —
    `evaluateLatex()`/`collectDefinitions()` were not touched at all,
    so every existing math/matrix/graph line's numeric evaluation is
    unaffected by construction, not just by testing.
  - **Node shape** (for integrals, phase 2, to reuse — don't redesign
    it): `{type:"num",value}`, `{type:"var",name}`, `{type:"neg",arg}`,
    `{type:"add"|"sub"|"mul"|"div", left, right}`,
    `{type:"pow", base, exp}` (exp is itself a node), `{type:"call",
    name, arg}` (`name` one of `sin`/`cos`/`tan`/`exp`/`ln`/`log`).
    Every node is immutable — every function returns a brand-new node,
    never mutates in place, so the same subtree can safely appear twice
    in one result (the exponential rule reuses the original `b^f`
    subtree verbatim).
  - **Pipeline**, each stage its own reusable top-level function:
    `parseLatexToTree(latex)` — a full separate recursive-descent
    parser mirroring `evaluateLatex()`'s own grammar/precedence, but
    narrower (no ranges/Σ/Π/matrices/user functions/det/trace/solve/
    stats, and it never touches `vars`/`funcs` — every identifier is
    just a name until differentiation decides what to do with it) →
    `differentiate(tree, varName)` → `simplifyTree(tree)` (a small
    identity-cleanup pass — folds `+0`/`*1`/`^0`/`^1`/double-negation/
    constant-constant arithmetic, deliberately NOT a general simplifier
    per the agreed scope, so e.g. the quotient rule on `x/(x+1)` renders
    as the correct-but-unreduced `\frac{x+1-x}{(x+1)^2}`, not `\frac{1}
    {(x+1)^2}` — not a bug) → `treeToLatex(tree)` (precedence-aware
    renderer back to display LaTeX).
  - **Rules implemented** (the agreed v1 scope — not a general CAS):
    constant → `0`, the diff variable → `1`, any other variable → `0`
    (another variable is just as "constant" to a given differentiation
    as a literal number — `containsVar()` checks this correctly, not a
    literal-number check), sum/difference linearity, product rule,
    quotient rule, power rule for a constant exponent, a general
    exponential rule for a constant base (`d/dx(b^f) = b^f·ln(b)·f'`,
    covering `exp(f)`/`e^f` the same way as any other base — note `e`
    is just an ordinary `var` node to this layer, not a recognized
    constant, so `ln(e)` does NOT simplify away; `d/dx(e^{3x})` renders
    as the correct-but-unreduced `e^{3x}\cdot\ln(e)\cdot3`, confirmed
    live, not a bug), `sin`/`cos`/`tan` (`tan` returns `f'/\cos(f)^2`
    rather than introducing a `sec` node, since `sec` isn't in this
    layer's vocabulary), `ln` (`f'/f`), `log` (base-10, `f'/(f\cdot
    \ln10)`, matching this codebase's own existing `\log` → `Math.log10`
    convention elsewhere, not the calculus-textbook natural-log
    convention). The chain rule falls out automatically everywhere via
    "multiply by the inner derivative" at every rule, rather than
    needing separate handling. Throws (falls back to "can't evaluate
    yet" UX) on `f(x)^g(x)` (both base and exponent depend on the diff
    variable) and on any function name outside the six supported — a
    hyperbolic function (`\sinh` etc.) inside the expression would
    mis-parse as `\sin`+dangling `h` rather than being recognized or
    rejected cleanly; a known, documented gap, not fixed since
    hyperbolic derivatives aren't in scope.
  - **Trigger syntax, confirmed live, not assumed**: a typed `d`, `/`,
    `d`, `<var>` produces exactly `\frac{d}{dx}` in MathQuill (the
    denominator's `d` and the variable are two adjacent single-letter
    nodes, no separator) — confirmed via the DevTools-Protocol fallback
    below, not guessed from the LaTeX spec. `matchDerivativeTrigger()`
    recognizes this shape specifically (numerator trims to exactly `d`,
    denominator is exactly `d` + one identifier token and nothing else)
    so it never collides with an ordinary typed fraction/division;
    checked first in `evaluateAndAppend()`, before the numeric path
    runs at all, falling through (returns `null`) to the ordinary
    numeric evaluator for anything that doesn't match. Works for a
    Greek diff variable too (`d/d\beta`), confirmed live.
  - **Display**: a new, deliberately generic `appendFormulaResult(line,
    latex)` — any LaTeX string in, no derivative-specific assumptions —
    renders a read-only `MQ.StaticMath` as a DOM sibling of the line's
    own field, same spirit/placement as the existing
    `appendMatrixResult()`. New `.result-formula` CSS class, same
    pattern as `.result-matrix`. `convertToMath()`'s edit handler now
    also clears a stale `resultFormulaEl` on any edit, mirroring the
    existing `resultMatrixEl` cleanup. Built specifically so the
    upcoming integral feature (`TODO.md`) can reuse this exact function
    rather than needing its own result-display mechanism. Known,
    deliberate limitation carried over from the matrix-result pattern:
    this is DOM-only — `collectDocument()`'s LaTeX export won't include
    an appended formula result, same pre-existing limitation matrix
    results already have, not a new regression.
  - One inline code comment (on the exponential rule) was found and
    fixed during review: it originally claimed `ln(e)` "simplifies to 1
    in `simplifyTree()` below," which contradicts both the actual code
    (`simplifyTree()`'s `call` case has no such special case) and the
    live-tested output above — corrected to accurately describe the
    real, documented behavior instead.
  - Verified with a Node-level test of the parse/differentiate/
    simplify/render pipeline (29 assertions covering every rule above,
    including the required chain-rule composition `d/dx\sin(x^2)`, and
    both positive/negative `matchDerivativeTrigger()` cases), and live
    against the real `src/notebook.html` (headless Chromium over the
    DevTools Protocol via Node's native `WebSocket` — `claude-in-chrome`
    wasn't connected in this environment; recipe documented in
    `.claude/agents/frontend.md`'s 2026-11-25 entry). `bin/build`/
    `bin/test` clean, 7/7, confirmed again after the comment fix above.
    Live: `d/dx(x^2)` → `2\cdot x`; `d/dx\sin(x^2)` → `\cos(x^2)\cdot2
    \cdot x`; `d/dx(x^3+2x)` → `3x^2+2`; backspacing after a result
    clears the stale formula widget correctly. Regression spot-check,
    same Chromium session: `2+3=` → `5`, `\sin(0)=` → `0`, `x:=5` then
    `x+1=` → `6`, and `@\sin(x)` still converts to a graph and renders
    its curve — all unaffected, confirming the new derivative call site
    is a genuinely separate branch that never runs for an ordinary line.

- **Symbolic indefinite integration** (phase 2 of symbolic calculus,
  completing the `TODO.md` item) — a line typed as `\int(expr)dx`
  evaluates to the symbolic antiderivative of `expr`, reusing phase 1's
  AST layer (`parseLatexToTree`/`containsVar`/`simplifyTree`/
  `treeToLatex`/`appendFormulaResult`) as-is, with zero changes to
  `evaluateLatex()`/`collectDefinitions()` or the derivative code path
  — purely additive, confirmed via `git diff | grep '^-'` showing only
  comment-text removals.
  - **Trigger, and why it isn't bare `\int f(x)\,dx`**: `Ctrl+Shift+I`
    inserts `\int` immediately followed by an auto-paired `(`, so the
    typed/rendered shape is `\int\left(f(x)\right)dx`. Confirmed live
    that MathQuill's `\int` is a bare, slot-less symbol in this app's
    bundled build (not a `\Sigma`/`\Pi`-style template with sub/
    superscript boxes — there's no "leave the bounds empty" option for
    an indefinite integral, there are no bounds slots at all), and that
    a bare `\int` with no block boundary gets swallowed into a
    numerator by MathQuill's own auto-fraction grab-back the moment the
    integrand contains a `/` (confirmed: `\int` then `1/x` with nothing
    between produces `\frac{\int1}{x}`, not `\int\frac{1}{x}`) — the
    forced paren wrapper exists specifically to give the integrand a
    block boundary that grab-back respects, which is what makes the
    required `n=-1` case (`∫1/x dx`) typeable at all, not a style
    choice. `matchIntegralTrigger()` detects the shape purely textually
    (starts with `\int`, ends with literal `d` + one identifier token),
    same "return null to fall through to the numeric path" convention
    `matchDerivativeTrigger()` already established.
  - **Why `Ctrl+Shift+I` and not `Ctrl+I`**: Mathcad's own real
    keyboard convention (PTC docs, web-searched) is version-dependent —
    legacy Mathcad uses `Ctrl+I` for the indefinite integral, later
    Prime-era Mathcad uses `Ctrl+Shift+I`. `Ctrl+I` is already claimed
    in this app by the Greek-letter feature (`\iota`), so
    `Ctrl+Shift+I` was used — free, and itself a genuine Mathcad
    convention, not an arbitrary pick. `Ctrl+Shift+I` is also
    Chromium's own "open DevTools" shortcut, handled with the same
    `preventDefault()`/`stopImmediatePropagation()` override this app's
    `Ctrl+S`/`Ctrl+Q` already use.
  - **Rules implemented** (same agreed-scope spirit as phase 1, not a
    general CAS): power rule including the `n=-1` case (`→ ln(x)`,
    handled separately from the general power formula to avoid
    dividing by zero), `sin`→`-cos`, `cos`→`sin`, `exp(f)`/`e^f`→itself,
    a constant base `b^x`→`b^x/\ln(b)`, linearity (`∫(f+g) = ∫f+∫g`),
    and constant-factor pull-out (`∫k\cdot f = k\cdot∫f`). **"Simple
    compositions" is scoped specifically to linear substitution**
    (`∫f(ax+b)dx = F(ax+b)/a`, via a new `linearCoeffs()` helper that
    structurally detects "linear in the integration variable" the same
    way phase 1's rules already distinguish "constant w.r.t. this
    variable" from "literal number" — not general u-substitution
    pattern-matching, which was deliberately ruled out as an unbounded
    problem). `\tan`/`\ln`/`\log` are explicitly out of scope (not just
    unimplemented) and a non-linear composition (e.g. `∫2x\sin(x^2)dx`,
    a product of two factors both depending on the integration
    variable) fails gracefully rather than guessing — confirmed live
    that an unsupported sub-term anywhere (even nested inside a sum)
    fails the *whole* integral rather than partially integrating and
    leaving a dangling piece, by simply letting the exception propagate
    uncaught up through the recursive rules to the same top-level
    try/catch the derivative trigger already uses.
  - Verified with a Node-level test (29 assertions: every rule above,
    `n=-1`, two linear-substitution cases, linearity/pull-out, the
    "other variable treated as constant" case, and the graceful-
    failure cases for `tan`/`ln`/`log` — standalone and nested in a sum
    — and the non-linear-composition case), and live against the real
    `src/notebook.html` (headless Chromium over the DevTools Protocol,
    `claude-in-chrome` wasn't connected in this environment). `bin/
    build`/`bin/test` clean, 7/7. Live: `Ctrl+Shift+I` on a brand-new
    pending line inserts `\int\left(\right)` correctly (confirming the
    same "fresh pending line" fallback phase 1 needed was re-applied
    for this new shortcut too); `\int(1/x)dx` → `\ln(x)`; `\int\sin(3x)
    dx` → `-\cos(3x)/3`; `\int e^{2x}dx` → `e^{2x}/2`; `\int\tan(x)dx`
    and `\int2x\sin(x^2)dx` both leave the line unevaluated (graceful
    failure, no result appended); `Ctrl+Shift+I` on a heading line is a
    safe no-op. Regression spot-check, same session: `3+4=` → `7` and
    `d/dx(x^2)=` → `2\cdot x` (phase 1) both still correct, confirming
    this phase never touched the numeric or derivative paths.

- **Program blocks** (`TODO.md`'s last and biggest backlog item — a
  real programming construct, styled close to math notation) — `{`
  starts a program block, either bare on its own line or as a
  function's body (`f(x):={`, mirroring how `[` already starts a named
  matrix). A program is a flat, keyboard-navigable sequence of
  statement rows: local assignments (`x\leftarrow expr`, typed via `:`
  inside a statement field — the program-scoped meaning of the same
  physical key that means worksheet-level `:=` on an ordinary math
  line, not a collision, since Mathcad itself genuinely uses a
  different symbol for the two), at most one `for`/`while` loop, at
  most one `if`/`otherwise`, and `break`/`continue`/`return` (inserted
  via `Ctrl+Shift+R`/`W`/`N`/`B`/`T`/`E` — see below for why these
  letters, none of which are Mathcad conventions). A program evaluates
  to its last statement's value unless an earlier `return` exits it
  first (Mathcad's own convention). One level of nesting only (the
  decided v1 scope): a loop's or `if`'s own body is plain assignment
  statements, enforced structurally (`insertStructural()` refuses to
  insert a second top-level loop/`if`, or any structural insert at a
  nested level at all), not just by convention.
  - **Reuses existing infrastructure rather than inventing a parallel
    mechanism**: a program-block function body is registered through
    the exact same `name(params):=rest` path `collectDefinitions()`
    already uses for an ordinary function (`funcs[name] = {params,
    program: line}` instead of `{params, body: latexString}`);
    `evaluateLatex()`'s function-call site gained exactly one new
    branch (`fn.program ? runProgram(...) : evaluateLatex(fn.body,
    ...)`) and is otherwise unchanged. A bare (non-function) program
    block evaluates in place the same way an ordinary math line does,
    through the same trigger-detection convention symbolic calculus's
    `matchDerivativeTrigger`/`matchIntegralTrigger` already
    established in `evaluateAndAppend()`.
  - **Comparison operators didn't exist before this** (`evaluateLatex()`
    was arithmetic-only) — added `<`/`>`/`=`/`\leq`/`\geq`/`\neq` as a
    new `parseComparisonExpr()` precedence level directly below
    `evaluateLatex()`'s entry point (binding looser than `+`/`-`,
    non-chaining, representing true/false as plain `1`/`0` — no new
    boolean type). Confirmed zero regression risk: no pre-existing
    line's LaTeX can ever contain a literal `=`/`<`/`>` character,
    since `insertChar()`'s own `"="` branch always captures a math
    line's text *before* that keystroke is inserted.
  - **Local assignment scope**: `runProgram()` copies the caller's
    `vars` into a fresh local object once, up front; every `←`
    assignment and `for`-loop binding writes only into that local
    copy, never the caller's own object — confirmed live that a
    program parameter/local variable shadows an outer sheet variable
    of the same name during execution and never leaks back out after.
  - **Control flow via thrown sentinels** (`{__programSignal:
    "break"|"continue"|"return", value?}`), caught by the enclosing
    loop (`break`/`continue`) or the top-level `runProgram()`
    (`return`) — consistent with how this evaluator already uses
    throw/catch for its own error propagation. A `break`/`continue`
    that escapes every enclosing loop (used outside one entirely) is a
    clear reported error, not a silent no-op or an uncaught exception
    reaching the UI.
  - **Infinite-loop safety**: both `for` and `while` are hard-capped at
    `PROGRAM_MAX_ITERATIONS = 100000`; exceeding it throws a clear
    error instead of hanging the `WebEngineView` with no way to cancel
    — Node-tested directly against a `while(1)` that never terminates.
  - **`for` iterates a range value or a flattened named matrix**
    (reusing `flattenCollection()`, the same helper `mean`/`median`/
    `variance`/`stdev` already use) — a bare scalar collection
    expression is rejected the same way those functions already reject
    one. Iterating one row/column of a matrix specifically is not
    supported (no existing representation of "one row of a matrix"
    anywhere in this file to build on) — a documented v1 limitation,
    not silently missing.
  - **Editor model**: a new `"program"` line type, added to every
    existing `line.type` dispatcher (`focusLine()`, `collectDocument()`/
    export, `collectDefinitions()`'s registration) rather than any
    being missed — this project's own hard-won lesson about exactly
    that failure mode (`.claude/agents/frontend.md`'s lessons). Visual
    grouping reuses the same CSS-border bracket technique the matrix
    lines already use (`.matrix-bracket-left`), not a stretched glyph
    or anything copied from a specific app's UI. Tab/Left/Right walk a
    freshly-computed flattened reading-order list across the whole
    nested structure; Enter (via MathQuill's own configurable
    `handlers.enter`, confirmed NOT reachable through a simulated
    `.keystroke("Enter")` — see below) adds a sibling statement in
    whichever list contains the focused field; Backspace on an empty
    plain statement row removes it, and emptying a bare program's only
    statement reverts the whole line to pending (mirrors the matrix
    line's own revert-to-pending behavior).
  - **Why the block-start/control-flow keys are what they are**:
    Mathcad has no bare-key convention for inserting a program block or
    its for/while/if/break/continue/return at all — its real
    Programming toolbar inserts every one of these by a toolbar click
    (PTC's own docs, web-searched, not guessed), so none of this app's
    choices here are a Mathcad convention the way `←`/`∈`/`:=`/`;` are.
    `{` (proposed in `TODO.md`, confirmed still unclaimed) starts a
    block. `Ctrl+Shift+R`/`W`/`N`/`B`/`T`/`E` insert
    for/while/if/break/continue/return — chosen only from letters free
    of every existing Ctrl/Ctrl+Shift binding (every bare `Ctrl+<letter>`
    is already claimed by Greek letters or this app's own `s`/`q`/`l`;
    `Ctrl+Shift+I` is already the integral trigger), so mnemonics are
    weak for a couple of them (documented inline, not silently picked):
    R for "for" (a for-loop iterates a Range), W for "while" (exact),
    N for "if" (I was taken), B for "break" (exact), T for "continue"
    ("conTinue"), E for "return" ("rEturn"). `for`/`while`/`if`/
    `otherwise`/`∈` render as static text labels, never typed into
    MathQuill at all — sidesteps `TODO.md`'s own open question about
    whether MathQuill's `autoOperatorNames` already covers these
    keywords, by simply never needing it to.
  - **A safety fix made during review, not by the implementing
    session**: the new `Ctrl+Shift+R`/`W`/`N`/`B`/`T`/`E` handler
    originally only called `preventDefault()`/`stopImmediatePropagation()`
    when a program field actually resolved from the event target —
    mirroring the existing (deliberate, documented) Greek-letter/
    integral-trigger pattern of letting the browser default through
    otherwise. That's an acceptable tradeoff for those older shortcuts
    (a missed one opens DevTools or does nothing), but `Ctrl+Shift+R`
    specifically collides with Chromium's own hard-reload shortcut, and
    this app has zero save/persistence — letting that through from a
    stray keystroke while focus was anywhere else (e.g. an ordinary
    line) would have silently wiped the entire in-progress notebook.
    Fixed to preventDefault/stopImmediatePropagation unconditionally
    for all six letters whenever the modifier combo matches, regardless
    of whether a program field resolves.
  - **Two real bugs found and fixed live, not caught by the Node-level
    tests alone**: (1) a program's own trailing/last statement — never
    forced to be a named assignment, per the "last statement's value"
    convention — originally threw "malformed assignment" unconditionally;
    fixed by falling back to evaluating the field as a bare expression
    when it contains no `\leftarrow` at all. (2) a brand-new `if`
    originally seeded a starter row only in `thenBody`, leaving
    `elseBody` permanently empty with no way to ever focus/add a row
    into it through the UI — fixed to seed both branches.
  - **A MathQuill finding worth remembering**: `.keystroke("Enter")`
    does **not** invoke a configured `handlers.enter` callback at all
    (confirmed even on an already-working ordinary math line, not just
    a program field) — `.keystroke("Left"/"Right")` do. Testing Enter
    live requires a real CDP `Input.dispatchKeyEvent` with
    `type:"keyDown"` (not `"rawKeyDown"`) plus
    `windowsVirtualKeyCode`/`nativeVirtualKeyCode:13` and
    `text`/`unmodifiedText:"\r"` — a JS-constructed `KeyboardEvent`
    can't fake `which`/`keyCode` (getter-only in modern Chromium),
    which is what this bundled MathQuill build's internal listener
    actually reads.
  - Verified with a Node-level test (comparisons, sequential
    assignment, shadowing/local-scope, a for-loop over a range,
    while+break, for+continue, early return via `if`, both `if`/
    `otherwise` branches, break-outside-loop error, the iteration-cap
    error, program-backed function-call dispatch, the empty-program
    error, and the bare-trailing-expression fix), and live against the
    real `src/notebook.html` (headless Chromium over the DevTools
    Protocol, `claude-in-chrome` wasn't connected in this environment).
    `bin/build`/`bin/test` clean, 7/7, re-confirmed again after the
    `Ctrl+Shift+R` safety fix above. Live: built a complete bare
    program (`s\leftarrow0`, `for i\in r: s\leftarrow s+i`, trailing
    `s`) through real `{`/Enter/`Ctrl+Shift+R`/`:`/`=` keystrokes →
    `s=10`; built a complete function-body program (`f(x):={if x>0:
    y\leftarrow1 otherwise y\leftarrow-1; y}`) the same way →
    `f(5)=1`, `f(-5)=-1`; Tab navigation across a for-loop's var/
    collection fields, break/continue/return insertion, and backspace-
    revert-to-pending on an emptied bare program all confirmed.
    Regression, same session: `2+3=` → `5`, `d/dx(x)=` and `\int(x)dx=`
    both still produce a formula result — unaffected.
  - **Backspace now deletes a whole pristine `for`/`while`/`if`
    structure**, closing the rough edge noted above: Backspace-when-
    empty on a structure's first header field (`for`'s "var",
    `while`/`if`'s "cond") removes the entire structure — but only when
    `isStructurePristine()` confirms nothing's been typed anywhere in
    it since insertion (every header field still empty, body/bodies
    still exactly the untouched starter statement). A non-pristine
    structure, or Backspace on a `for`'s second header field ("coll"),
    keeps the old behavior (move focus to the previous field) —
    deliberately scoped this way so a half-filled-in loop/if can never
    be silently discarded by one keystroke; this is the intended final
    shape, not a remaining gap. Live-verified over the CDP fallback
    (bare for/while/if each revert the whole line to pending when
    deleted as the program's only statement; a `for` inserted as a
    second top-level statement removes cleanly without disturbing the
    assign statement before it; typing into a structure's body/header
    before backspacing correctly blocks deletion; the "coll" field
    still only navigates, never deletes), including one pass with a
    genuine CDP `Input.dispatchKeyEvent` Backspace (not a direct
    function call) to confirm MathQuill's `deleteOutOf` wiring reaches
    the new logic end-to-end.
  - **Program-block nesting is now unrestricted**, closing the other
    rough edge noted above: any number of `for`/`while`/`if` structures
    can coexist at the same level, and any of them can nest inside
    another's body/branches, to any depth (previously: at most one
    `for`/`while` and one `if`, ever, both top-level only, bodies
    restricted to plain statements). The interpreter
    (`runStatement()`/`runStatementList()`), the field-navigation model
    (`programFieldList()`), statement lookup (`locateStatement()`), and
    rendering (`renderStatement()`'s `nestedBody()`) were all already
    written as plain unconditional recursion with no depth assumption —
    the v1 cap was enforced in exactly one place,
    `insertStructural()`'s guard clauses, so lifting it was a one-
    function change plus updating several comments that had asserted
    "only one level" as if it were still enforced elsewhere. Also
    confirmed the pristine-Backspace-deletes-a-structure behavior above
    generalizes to a nested structure with no extra code: deleting a
    nested, untouched structure removes just that one, leaving its
    parent and siblings untouched; a nested structure with real content
    still can't be deleted this way, same safety rule as at the top
    level. Live-verified (claude-in-chrome connected this session):
    nested a `while` inside a `for`'s body via real `Ctrl+Shift+R`/`W`
    keystrokes; ran two sequential top-level `for` loops end to end
    (`s←0; for i in r: s←s+i; for i in r: s←s+i; s` → `12`, confirming
    both actually execute, not just that the UI accepted the insert);
    inserted a second top-level `if`; built and ran a 2-level nested
    `for`-inside-`for` sum (`for i in r: for j in r: s←s+i·j` → `36`,
    i.e. `(1+2+3)²`); confirmed Backspace-deletes-pristine-structure on
    a nested structure both deletes-when-pristine and declines-when-
    not, exactly mirroring the top-level case above. One cosmetic note
    recorded in-code rather than fixed: `.program-body-nested`'s
    `opacity: 0.92` compounds multiplicatively per nesting level (≈0.85
    at 2 levels, ≈0.78 at 3) since each nested div is its own
    compositing layer — checked live at 3 levels and judged still
    clearly legible, so left as-is.
  - **Newly-documented v1 limitation, found while verifying the above,
    not introduced by it**: a `for`'s collection field only accepts a
    reference to an already-defined range variable (`i:=1..3` on an
    earlier line, then `for x in i`) — typing an inline range literal
    directly into the field (`for x in 1..10`) fails, because
    `evaluateLatex()` itself has no `\ldots`/range-literal handling at
    all; only `parseRangeDefinition()` (used solely by
    `collectDefinitions()` for a `name:=start..end` binding line) does.
    This is exactly the natural thing a user would try first, and fails
    with an unhelpful "trailing input" error rather than a clear
    message — worth revisiting (either teach `evaluateLatex()` to parse
    an inline range, or at least give `for`'s own error path a clearer
    message for this specific case) if real use of program blocks hits
    it, but not explicitly requested yet, so not queued as open work.
  - **General matrix indexing** — `M_{i,j}` (scalar element at row `i`,
    column `j`, 1-indexed) and `M_i` (the `i`-th element of a
    vector-shaped matrix, 1 row or 1 column; a clear error on a
    genuinely 2D matrix telling the user to use `M_{i,j}` instead), plus
    new `row(M, i)`/`col(M, j)` builtin functions returning a new 1×n
    row or n×1 column matrix value. This is the real fix for the
    `for`-row/column rough edge noted above: `for x in row(M, 2)` needed
    ZERO changes to `for`'s own runtime code, because `flattenCollection()`
    already flattens any matrix value row-major — `row()`/`col()` just
    had to hand it one. Empirically confirmed before writing any parsing
    code (throwaway MathField against the shipped `mathquill.min.js`,
    same standard as every other LaTeX-emission claim in this file): a
    typed `_` emits a bare, unbraced single character for exactly one
    plain character (`M_2`, `M_i`) — same "single character skips
    braces" rule `parsePow()`'s `^T` exponent handling already relies
    on, confirmed separately rather than assumed by analogy — and a
    braced `{...}` group for anything longer (multi-digit, a
    comma-separated pair, a Greek command, a negative number); an empty
    subscript renders as `M_{ }`, never a bare dangling `_`, so there's
    no reachable brace-less-and-empty gap in the parser. Neither `row(`
    nor `col(` is in MathQuill's native `autoOperatorNames` table (come
    back as plain typed letters, same as `trace`/`solve`/`mean`), so
    both use the same literal-substring-gated-on-"(" treatment as those.
    Index validation (`checkMatrixIndex()`): must be finite and within
    `1e-9` of an integer, then bounds-checked to `[1, max]`; a clear,
    label-specific error either way. A subscript after a plain scalar
    variable (not a matrix) is a clear error too, not silent
    misbehavior. Live-verified: a real 3×3 matrix and a real 1×3 vector
    built through the app's own DOM-builder functions; `M_{2,3}=`,
    `V_2=`, `row(M,2)=`/`col(M,2)=` (each rendering as a real
    `.result-matrix` via the existing, unchanged matrix-result display
    path) all correct; `M_1` on the 2D matrix throws the documented
    "use `M_{i,j}` instead" error; out-of-range and non-integer indices
    on both `M_{i,j}` and `row`/`col` all rejected cleanly; a real
    program-block statement tree (`s←0; for x in row(M,2): s←s+x; s`,
    built with the actual statement/field constructors, not simulated
    keystrokes) correctly summed row 2 (`[4,5,6]` → `15`) through the
    real, unmodified interpreter; `det`/`trace`/`^T`/`^-1`/plain-scalar
    regressions all unaffected.

## Not done / out of scope (per README's own "Notes" section)

- No i18n (`qsTr`/translation catalogs) — explicitly skipped.
- No quit-confirmation-on-unsaved-work — was explicitly skipped; now
  revisited and queued as an open `TODO.md` item (2026-12-05).

## Verification log

- 2026-11-17: `bin/build` and `bin/test` both clean (7/7 tests pass).
  Ran the compiled binary under Wayland/Hyprland, drove it with `wtype`
  for headings, variables, nth-root evaluation, and a 2×2 matrix;
  screenshotted each with `grim` and confirmed correct rendering.
- 2026-11-17: 3D surface plotting added to the existing `@` graph line.
  `bin/build`/`bin/test` both clean (7/7). A standalone Node script
  (functions copied verbatim out of `src/notebook.html`) passed 43/43
  assertions on the 2D/3D detection rule and the 3D grid/projection/gap
  logic. Live in the running app: `@x^2+y^2` renders a correctly
  z-labeled wireframe paraboloid; the original `@x^2` and `@1/x` 2D
  cases, and the already-fixed empty-graph-line backspace/focus
  behavior, all re-verified unchanged; `y:=5` then `@x+y` confirmed to
  stay 2D and plot `y=x+5`.
- 2026-11-17: Greek letters (`Ctrl+<letter>`/`Ctrl+Shift+<letter>`) and
  built-in named functions (`sin`/`cos`/.../`ln`/`log`/`exp`, inverse and
  hyperbolic forms). `bin/build`/`bin/test` both clean (7/7). A standalone
  Node script (pure evaluator functions copied verbatim out of
  `src/notebook.html`) passed 47/47 assertions covering both features
  together (variable/function definitions and lookups, implicit
  multiplication, range broadcasting, inverse round-trips, the deliberate
  `\Sigma`/`\Pi`/`asin`-style omissions, and a regression check of the
  pre-existing single-Latin-letter path). Also used a headless Chromium
  (`chromium --headless=new --dump-dom`) running the actual
  `mathquill.min.js` shipped in this repo to confirm, empirically rather
  than by reading the minified source, exactly how MathQuill renders each
  built-in name and each Greek `.cmd()` call — this is what caught that no
  `autoOperatorNames` change was actually needed (see the entries above).
  Live in the running app: `Ctrl+B` inserts `β`; `β:=5` then `β+1=6` on
  the next line; `Ctrl+G`/`Ctrl+Shift+D` in a matrix cell render `[γ  Δ]`;
  `Ctrl+Shift+S` confirmed to NOT insert Σ; `sin(0)=0`, `ln(1)=0`,
  `sech(0)=1` (upright via `\operatorname{}`), `sin(k)` broadcasting over
  a range, and `arcsin(sin(0.5))=0.5`; `@sin(x)` plots an unbroken sine
  curve as a graphing regression check; the pre-existing `$i^2=` sum
  shortcut re-verified unchanged.
- 2026-11-24: Fixed Greek-letter shortcuts (`Ctrl+<letter>`/`Ctrl+Shift+
  <letter>`) not working as the literal first keystroke on a brand-new
  pending line (see "Greek letters" entry above for the fix itself).
  `bin/build`/`bin/test` both clean (7/7). Live in the running app,
  driven with `wtype` and screenshotted with `grim`: `Ctrl+B`/`Ctrl+Shift+
  D` as the first keystroke on a fresh line now insert β/Δ and convert
  the line to math; `\`/`;`/`$`/`@`/heading-marker as first keystroke,
  and `Ctrl+<letter>` mid-line in an already-converted field, all
  re-verified unchanged.
- 2026-11-24: Matrix functions & equation solver (see the entry above
  for the full design). `bin/build`/`bin/test` clean (7/7). Live-tested
  twice over: once in the compiled app for basic matrix-naming, and a
  full pass in a plain-Chrome-hosted copy of `notebook.html` (this is
  pure static HTML/JS with no build step — serving it directly gives
  real DOM/console inspection the compiled Qt app doesn't) after an
  initial Qt-app test of a named-definition transpose appeared to fail
  silently; re-running the identical keystroke sequence in Chrome
  produced the correct result every time, pointing to a Qt-app-specific
  test artifact (most likely the known terminal-focus-steals-keystrokes
  hazard already in `.claude/agents/frontend.md`'s lessons) rather than
  a real bug — see that file's newest entries for the full writeup and
  for two new live-testing gotchas hit along the way (MathQuill
  exponent blocks don't auto-exit after typing, and Ctrl+A can select/
  delete across the *entire* document, not just the focused field).
- 2026-11-24: Statistical functions (see the entry above for the full
  design). `bin/build`/`bin/test` clean (7/7). Verified independently
  (not just trusting the delegated report) in a plain-Chrome-hosted
  copy of `notebook.html`: `i:=0…4` then `mean(i)=2`, `median(i)=2`,
  `variance(i)=2`, `stdev(i)=1.414214` — all correct. A
  `.claude/agent-memory/` directory the implementing session created
  was removed before committing, on the mistaken belief it was an
  invented location — **corrected 2026-11-25: it wasn't.**
  `.claude/agents/frontend.md`'s `memory: project` frontmatter makes
  `.claude/agent-memory/frontend/` that agent's real, documented,
  meant-to-be-committed persistent memory (see the manager's own
  `verification-discipline` memory for the full correction). That
  directory was deleted this same mistaken way at least three times
  across sessions before being caught and fixed on 2026-11-25 — this
  entry's deleted content (the jQuery-load-order gotcha) is
  unrecoverable beyond what was already duplicated into
  `.claude/agents/frontend.md`'s lessons-learned section, but the
  directory itself is restored and preserved going forward.
- 2026-11-24: Paper mode made the default (see the entry above). One-
  line change (`<html class="paper">`). `bin/build`/`bin/test` clean
  (7/7). Verified live in the compiled app: fresh launch shows white
  background; typed text renders in black ink, confirming it's not
  white-on-white.
- 2026-11-24: Inline code-completion for built-in function names (see
  the entry above for the full design). `bin/build`/`bin/test` clean
  (7/7). Verified independently in a visible Chromium window via
  `claude-in-chrome` (not just trusting the delegated report): typing
  "de" in a math line showed "det" positioned at the cursor, Enter
  inserted `det( )` correctly rendered upright; typing exactly "sin"
  then Enter inserted `sin( )`, not `sinh(...)`; Escape after typing
  "me" left the field untouched and still usable (continuing to type
  "an(5)" produced the expected literal `mean(5)`, confirming nothing
  was inserted); "sin(0)=" typed entirely by hand evaluated to `0`
  unchanged; `Ctrl+B` still inserted β as a fresh line's first
  keystroke; typing "tr" inside a matrix cell showed "trace" positioned
  correctly there too.
- 2026-11-25: `e` and `\pi` seeded as built-in numeric constants
  (`Math.E`/`Math.PI`) in every fresh `vars` object the evaluator
  creates (`src/notebook.html`): the main per-line `collectDefinitions()`
  scan and both the 2D and 3D graph-sampling loops, via a shared
  `freshBuiltinVars()` helper so there's one seed, not three copies.
  Seeded *before* each scope's own `:=` scan runs, so a user's own
  `e:=5` overwrites the default in the same object with no special-
  casing in lookup — confirmed live: `e:=5` on an earlier line makes a
  later `e=` read `5`, not `2.718282`. Deliberately scoped to `e`/`π`
  only; `i`/`j` (complex numbers) are untouched — a separate, much
  bigger item if ever requested. Verified live (headless Chromium over
  the DevTools Protocol directly, `claude-in-chrome` wasn't connected
  in this environment — see `.claude/agents/frontend.md`'s dated entry
  for the fallback recipe, now documented for next time): `e=` →
  `2.718282`; `\pi=` (via a real `Ctrl+P` keydown, not just inserting
  the token directly) → `3.141593`; `e:=5` override as above; graph
  lines `@e^x` (2D) and `e^x - y\cdot\pi` (3D) both sample and render
  correctly; `f(e):=e+1` then `f(10)=` → `11`, confirming a function
  parameter named `e` shadows the constant inside that function.
- 2026-11-25: Scalar-matrix multiplication (`2*A`/`A*2`, either
  operand order, including implicit-multiplication juxtaposition like
  `2A`). `broadcast()` (`src/notebook.html`) gained a 4th `opName`
  parameter, passed as `"*"` only from `parseTerm()`'s two actual
  multiplication branches; when one operand is a matrix
  (`isMatrixValue()`) and the other a plain number, it now returns a
  new matrix (`makeMatrix()`) with the scalar multiplied into every
  cell, instead of throwing. Every other matrix-operand combination
  (`+`, `-`, matrix×matrix, `/` either direction) still throws the
  same pre-existing "matrix arithmetic ... is not supported" error,
  confirmed by re-testing each one, not just assuming the scoped fix
  didn't touch them. Display needed no new code — `evaluateAndAppend()`
  already routes any matrix result through the existing
  `appendMatrixResult()` widget. `bin/build`/`bin/test` clean (7/7).
  Verified live (headless Chromium over the DevTools Protocol,
  `claude-in-chrome` wasn't connected in this environment — see
  `.claude/agents/frontend.md`'s 2026-11-25 fallback recipe): built a
  real named matrix `A` through the app's own matrix-entry keyboard
  path, then confirmed `2*A=` and `A*2=` both produce `[[2,4],[6,8]]`
  from `A=[[1,2],[3,4]]`; `A+A=`, `A*A=` (matrix×matrix), `A/2=`, and
  `2/A=` all still produce no matrix result (still throw), unchanged.
- 2026-11-26: Backspace-deletes-pristine-structure, the program-block
  nesting cap lift, and general matrix indexing (`M_{i,j}`/`M_i`,
  `row()`/`col()`) all shipped and live-verified this session (details
  above). `bin/build`/`bin/test` re-confirmed clean (7/7) afterward —
  expected, since nothing backend-side changed, but run anyway as a
  whole-project sanity check before closing out the session. Also
  brought `README.md`'s matrix/program-block sections up to date,
  including documenting `det`/`trace`/`^T`/`^-1`/`solve`/`mean`/
  `median`/`variance`/`stdev`, which had been shipped and verified in
  this file across earlier sessions but never made it into the
  user-facing feature list.
- 2026-11-26: **In-app F1 help overlay**, the first in-app help
  livesheet has ever had — user-requested, with the trigger keys
  (`F1` open/toggle, `Esc` close) specified by the user up front. A
  hand-written static cheat sheet (no generation mechanism, matching
  this project's no-build-step philosophy) covering every section of
  `README.md`'s feature list as compact key→action tables rather than
  prose, built entirely in `src/notebook.html` (no QML/backend
  involvement — confirmed the whole notebook already lives in the
  WebEngineView). Design highlights: `F1` is checked first in the
  global keydown listener, unconditionally, before every other
  branch — so once help is open, its own `Escape` meaning ("close
  help") always wins over the pre-existing function-name completion
  dropdown's own `Escape` handler further down the same listener,
  with no ordering bug to worry about; opening help also proactively
  dismisses that dropdown if it's showing, so the two overlays never
  stack. Focus/cursor state is captured before opening and restored
  exactly on close — a MathQuill-backed field (math/graph/matrix-
  cell/program) just needs `.focus()` again (MathQuill tracks cursor
  position internally, independent of DOM blur); a plain
  pending/heading contenteditable line needed its own saved-character-
  offset-plus-`TreeWalker` restore, since the DOM has no built-in
  "focus at character offset N." Colors read `var(--bg)`/`var(--ink)`
  exactly like every other themed element, confirmed to flip correctly
  with `Ctrl+L` in both directions. One content inaccuracy introduced
  by the implementing session's own paraphrase of README's Greek-letter
  footnote was caught and fixed at review time (it implied
  `Ctrl+Shift+S`/`Ctrl+Shift+P` were "app shortcuts" — they're actually
  just deliberately left unmapped, to keep `Σ`/`Π` from silently
  doubling as plain variable names). Live-verified (claude-in-chrome):
  F1 opens from every focus state (empty pending line, math field with
  real cursor position, matrix cell, program field) and Escape restores
  the exact same field/cursor each time with zero document-state
  change; F1 toggles both directions; opening help while the
  completion dropdown is showing cleanly dismisses it; Ctrl+L while
  help is open updates its colors live; Ctrl+S/Ctrl+Q/Greek-letter/
  program-block shortcuts all unaffected. `bin/build`/`bin/test`
  reconfirmed clean (7/7) afterward. Also checked, at review time, that
  nothing native competes for F1: grepped `src/*.qml`/`src/*.cpp`/
  `src/*.h` for any existing `F1`/`Qt.Key_F1`/`StandardKey.Help`
  binding (none exists), and confirmed F1 isn't one of Chromium's own
  hard-wired keyboard accelerators the way `Ctrl+Shift+R`
  (hard-reload, this project's own past incident) or `Ctrl+Shift+I`
  (devtools) are — unlike those two, "Help" in real Chrome is a menu
  action, not a global accelerator, so there's nothing underneath for
  the page's own unconditional `preventDefault()` to need to race
  against.
  - **Confirmed directly against the real compiled binary** (follow-up
    the same session, after working around this sandbox's non-standard
    Lua-based `hyprctl dispatch` syntax — see
    `.claude/projects/.../memory/hyprctl-lua-dispatch-quirk.md` for the
    `wtype -M alt -k Tab -m alt` workaround that sidesteps it entirely):
    launched `build/livesheet` fresh, `wtype`'d a literal `F1` keypress,
    and `grim`-screenshotted the actual running window — the overlay
    opened correctly, with every section (line types through the App
    table) rendering and scrolling correctly. `Escape` closed it
    cleanly with focus genuinely back in the empty pending line
    (cursor visible, blinking). `Ctrl+L` while the overlay was open
    correctly flipped its colors live (confirmed via a second
    screenshot, light → dark). No native interception of F1 by Qt/
    Chromium observed, confirming the static analysis above.
  - **2026-11-29 follow-up: redesigned from a centered, backdrop-dimmed
    modal into a right-docked side panel**, user-requested so the
    notebook and the help reference can be read side by side instead of
    one blocking the other (described as making it "Omarchy" —
    everything visible side by side, tiling-style, rather than a
    classic popup dialog). `.help-overlay` now docks to the right at a
    fixed `--help-dock-width` (37%), full height, no backdrop;
    `body.help-open` adds right padding equal to that width, which
    shrinks `#notebook`'s own (`auto`) layout width to make room rather
    than letting the dock cover it — no new flex wrapper needed. The
    notebook stays fully live/interactive the whole time help is open
    (a deliberate behavior change, not just a visual one): the old
    `captureFocusState()`/`restoreFocusState()` focus-trap machinery
    was removed entirely rather than adapted, along with the click-
    outside-the-backdrop-closes handler (there's no backdrop to click
    outside of any more). Toggling closed still works identically via
    `F1`, `Esc` (confirmed to still fire correctly with focus genuinely
    in the notebook, not the panel — the existing check was already
    keyed on overlay-open state, not panel focus, so needed no change),
    or the `×` button.
    - **Real bug found and fixed during verification, not in the
      original ask**: shrinking the panel from the old ~760px-capped
      modal down to a ~37%-of-window dock broke the existing
      `table-layout: auto` help tables — a handful of rows that pack
      several function names into one `<code>` cell (worst case:
      `mean(A) median(A) mode(A) variance(A) stdev(A) sum(A)`) forced
      that column wide enough to push the entire description column
      off-screen, invisible, at any realistically-sized window
      (confirmed broken at 900/1024/1280px, not just some extreme
      narrow case). Fixed with `table-layout: fixed` + a 42%-width first
      column, plus changing `.help-panel code`'s `white-space` from
      `nowrap` to `normal` (multi-name cells need to actually wrap at
      their internal spaces; no single-identifier code snippet
      elsewhere on the page has anywhere to wrap anyway, so nothing
      else regressed). Caught specifically because verification swept
      several realistic window widths rather than screenshotting just
      one — now also a standing lesson in `.claude/agents/frontend.md`.
    - Also audited the help tables against every actual builtin
      (`BUILTIN_FUNCTION_NAMES`/`NATIVE_BUILTINS`/`WRAPPED_BUILTINS`/
      `parseAtom()`'s dispatch branches) while making this change: the
      built-in named-function row (`sin cos tan ...`/`ln`/`log`/`exp`)
      turned out to already be present (added when the overlay itself
      first shipped, 2026-11-26, above) — the one genuine gap was
      `sum(A)`, added to the existing stats row the same day it shipped
      (see the statistical-functions entry above), noting its one
      behavioral difference from its row-mates: `sum` of an empty
      collection is `0`, not an error.
    - Verified live against the real compiled app (headless Chromium
      over the DevTools Protocol, `claude-in-chrome` not connected in
      that environment, and independently re-confirmed by the manager
      against the actual `build/livesheet` binary via `grim`
      screenshots): `F1` opens the dock on the right at the correct
      width with the notebook fully visible (not dimmed/covered) at
      reduced width alongside it; typing into a notebook line while the
      dock is open actually updates it, confirming the notebook is
      still live, not inert; `Esc` closes the dock with focus
      genuinely in the notebook; `F1` and the `×` button both reopen/
      close it; both paper and dark mode render the dock's colors
      correctly; the panel scrolls independently of the notebook when
      its content overflows; every new/existing function row renders
      correctly post-fix at 900/1024/1280/1600px. Regression-checked
      `Ctrl+L`/`Ctrl+S` unaffected. `bin/build`/`bin/test` clean, 7/7 —
      reconfirmed independently by the manager, not just the
      implementing session's own report.
    - **Incident during the manager's own independent live-check,
      worth recording**: driving the real compiled binary with `wtype`
      hit the same focus flakiness noted elsewhere in this file (see
      the inline-completion feature's own "environment incident" entry)
      — a `wtype`'d keystroke meant for the `livesheet` window landed in
      the manager's own terminal instead after focus silently drifted
      there between commands, with no error or warning. Caught
      immediately (the terminal's own unsent input line, not any
      document state, was affected) and corrected with matching
      backspaces before anything was submitted — no actual harm, but a
      reminder that this sandbox's window focus cannot be assumed
      stable between consecutive `wtype` calls even within one
      verification pass; re-check `hyprctl activewindow` before every
      keystroke that matters, not just once at the start.
- **F1 help dock, follow-up fixes — 2026-11-30**, both caught by the
  user while actually using the redesigned dock from a day earlier:
  1. **`#notebook`'s content visibly jumped left when the dock
     opened, and sat far from the left edge on a wide/full-screen
     window even with the dock closed.** Root cause: `#notebook { ...
     margin: 0 auto; }` center-justifies the (max-width-capped)
     content within whatever width is actually available — full
     window width with the dock closed, window-minus-37% with it
     open. On a wide monitor this put a large, inconsistent gap to the
     content's left that visibly shrank/grew every time the dock
     toggled, instead of the dock simply claiming unused space.
     **Fix**: changed to `margin: 0` (left-anchored, same fixed
     padding either way) — the content's position is now identical
     regardless of window width or dock state; the freed width goes
     entirely to the dock instead of half of it being unused centering
     margin. Verified via a headless-Chromium CDP check at a real
     1920px viewport (per `livesheet-live-verify`): the first line's
     left edge is `48px` from the window edge with the dock closed AND
     open — previously this value differed between the two states and
     scaled with window width.
  2. **The F1 help table never documented what a program block
     actually evaluates to** — `README.md` already said "its last
     statement's value, unless an earlier `return` exits it first,"
     but that line never made it into the in-app help table itself,
     despite listing every one of the six program-block keystrokes
     individually. Added a row stating the same rule, right after the
     `return` row. Confirmed present via the same CDP check
     (`help-panel`'s rendered text contains "last statement's").
  - `bin/build`/`bin/test` clean, 7/7, after both fixes.
- **Fixed: a matrix/formula/quantity "=" result wrapped onto a visually
  separate line instead of sitting right after the "=" — 2026-11-30**,
  caught live by the user testing the new unit-prefix feature (`k=`
  after `k:=110kN/m` showed the result a line below instead of beside
  it). Routed to the `debugger` subagent per this project's own
  routing rule (diagnosis is the specialist's job, not pre-resolved by
  the manager) — confirmed independently afterward, not just trusted.
  - **Root cause**: `mathquill.css`'s own `.mq-root-block { width:
    100%; overflow: hidden; }` is correct for MathQuill's normal usage
    (a small bordered field filling its own dedicated wrapper), but
    `convertToMath()` makes a `.line.math-line` — a full-width,
    `display: block` element — double as the field's own container,
    with no separate inner wrapper. So the root-block stretches to the
    ENTIRE line width (684px in the repro) regardless of how little
    text it actually holds, leaving zero room in that inline formatting
    context for `appendMatrixResult()`/`appendFormulaResult()`/
    `appendQuantityResult()` (all three — confirmed identically
    affected, not just quantities) to place their result widget beside
    it, so it wraps to a second line instead. A plain scalar result
    never hits this, since it's written INTO the field via
    `mathField.typedText(...)`, never appended as an external sibling
    competing for line-box space.
  - **The naive fix (unconditional `width: auto`) was ruled out**: it
    would have silently broken a currently-working, unrelated case — a
    long typed expression (confirmed live with 250 digits) relies on
    exactly that fixed 100%-width plus `overflow: hidden` to stay
    clipped/scrollable within the line rather than spilling the page
    horizontally.
  - **Fix shipped**: a new `.has-result` class, added by all three
    `append*Result()` functions and removed by `convertToMath()`'s
    `edit` handler once every one of `resultMatrixEl`/
    `resultFormulaEl`/`resultQuantityEl` is actually gone, gates a
    narrowly-scoped override (`.line.math-line.has-result .mq-root-block
    { width: auto; max-width: 100%; }`) — only a line that actually has
    a result widget needing room gets it; every other math line keeps
    `mathquill.css`'s default sizing/clipping untouched. `max-width:
    100%` caps the (unlikely) stacked case of a pathologically long
    expression shown alongside a result, so even that combination stays
    clipped rather than growing unbounded.
  - Verified live (headless Chromium/CDP): the exact reported repro now
    sits on one line (`mq-root-block` shrinks to content width, line
    height drops from two rows to one); matrix and formula results
    confirmed fixed the same way; a plain scalar result (`z:=5`, `z=`)
    confirmed unaffected (`has-result` never added); the 250-digit
    long-expression case confirmed still clips exactly as before
    (`has-result` absent there); editing a line after a result is shown
    correctly removes the stale widget AND drops `has-result`, widening
    the field back; checked responsive at several widths (shares a line
    when it genuinely fits, wraps gracefully when it genuinely doesn't,
    not a forced single-line hack); confirmed `appendMatrixResult()`'s
    OTHER caller (a program block's own final-statement result, a
    `.line.program-line` flex container, not `.math-line`) is untouched
    either way since the new CSS selector doesn't match that container
    type — explicitly flagged as unchecked for its own, possibly
    different layout behavior, not silently assumed fine. `bin/build`/
    `bin/test` clean, 7/7. **Independently re-verified by the manager**:
    read the full diff directly, reran the exact repro script against
    the rebuilt app via an independent headless-Chromium/CDP session
    (not reusing the debugger's own script) and visually confirmed via
    screenshot that `k = 110000 kg/s^2` now renders on one line;
    independently re-ran `bin/build`/`bin/test` (clean, 7/7).
- **General SI-prefix system for physical units — 2026-11-30**, fixing
  a real gap the user hit live: `k:=110kN/m` then `k=` gave nothing,
  because `kN` (kilonewton) wasn't a recognized unit at all — each
  prefixed unit (`kg`/`km`/`cm`/`mm`) had been individually hardcoded,
  so `110kN/m` silently decomposed into the two separate identifiers
  `110 * k * N / m` and threw `undefined variable k` (confirmed
  directly against `evaluateLatex()` before deciding anything). The
  user chose a general prefix mechanism over a one-off `kN` entry,
  asked via `AskUserQuestion` since the two options produce genuinely
  different end-user capability (any future unit automatically gets
  every prefix, vs. each one needing its own one-off addition forever).
  - **Decided prefix set** (manager's own scope-bounding call, recorded
    in `TODO.md` before delegating): `n` (nano, 1e-9), `u` AND the real
    Greek `\mu` token (micro, 1e-6 — both spellings), `m` (milli,
    1e-3), `c` (centi, 1e-2), `k` (kilo, 1e3), `M` (mega, 1e6), `G`
    (giga, 1e9) — a lean, explicitly bounded set, not the full 20-prefix
    SI list, consistent with this project's own scoping elsewhere.
  - **Mechanism**: `UNIT_PREFIXES` (the 7 entries above) and
    `PREFIXABLE_UNITS` (every `UNIT_TABLE` entry except `\Omega`,
    deliberately — see below) are checked in `parseAtom()` only AFTER
    every existing literal unit/function match has already failed, so
    zero precedence change for anything already working. A new shared
    `findUnitAt()` helper is reused by both the pre-existing direct
    multi-letter-unit match and this new prefix-composition check,
    instead of a second parallel loop. A match composes a new unit
    sharing the base's `dims` with `seed = base.seed * prefix.factor` —
    no partial/fuzzy matching, the remainder after the prefix must
    EXACTLY equal a complete existing symbol, which is what keeps this
    collision-free against every function name and unit already in the
    grammar (confirmed both by hand before delegating and by an
    exhaustive Node-level sweep of all 8×25 prefix×base combinations
    during implementation).
  - **Removed the 4 now-redundant hardcoded entries** (`kg`/`cm`/`mm`/
    `km`) from `UNIT_TABLE` — confirmed mathematically and then
    empirically that they reproduce identical seeds (`1`/`0.01`/
    `0.001`/`1000`) through the generic mechanism alone (e.g.
    `kg` = kilo(1e3) × `g`'s seed of `0.001` = `1`, matching exactly),
    so this is a pure cleanup, not a behavior change.
  - **Non-shadowable, exactly like `kg`/`km`/`cm`/`mm` already were** —
    a literal match, never influenced by runtime shadowing of the base
    single letter — and a compound match wins over reading the same
    letters as implicit multiplication of two adjacent identifiers
    (e.g. `ks` now means kiloseconds, not `k*s`), the same resolution
    rule `kg` already used over `k*g` before this feature generalized
    it to every other letter pair, not a new kind of ambiguity.
  - **Two real findings, only caught live, not by the Node-level
    tests alone**:
    1. MathQuill's `.latex()` serialization inserts a literal space
       after `\mu` when immediately followed by another letter token
       (`Ctrl+M` then `F` produces the LaTeX string `"\mu F"`, not
       `"\muF"`, to stay re-parseable) — confirmed empirically in a
       throwaway MathField, the same standard every other MathQuill-
       emission claim in this file uses. The first implementation
       (naive adjacency) passed all 41 Node-level assertions but
       produced no result at all live, since the Node test never
       exercises real MathQuill emission for this exact keystroke.
       Fixed by peeking past zero-or-more spaces/`~` via a LOCAL index
       between the prefix token and the base lookup — deliberately not
       the shared `skipWs()`, which mutates the real parse cursor and
       would have wrongly committed the skip even when nothing valid
       ultimately follows, breaking the "a bare prefix letter alone
       falls through unchanged" guarantee for e.g. a lone `M`.
    2. Composing prefixes generically creates new same-first-letter
       collisions the 4 old hardcoded pairs never exercised: `H`
       (henry) is a literal prefix of `Hz` (hertz), so `MHz` — one of
       the feature's own required cases — would otherwise match `M`+
       `H` and strand a dangling `z`. Same latent hazard existed for
       `Wb`/`W` and `mol`/`mi`/`gal` vs `m`/`g`. Fixed by sorting
       `PREFIXABLE_UNITS` longest-symbol-first rather than using the
       base table's own order; verified exhaustively (not just the
       named cases) via a Node sweep of all 200 prefix×base
       combinations.
  - **Explicitly out of scope for v1, not silently handled**: `\Omega`
    prefixing (`k\Omega`, a real electronics unit) — Ω is a Greek-
    command token, not a plain ASCII letter, and would need different
    matching than every other base here; deferred (shipped 2026-12-06,
    see below). Stacking two prefixes (`kkg`, `Mkm`) isn't SI-valid and
    isn't guarded against — it just computes a well-defined, if
    nonsensical, number, consistent with this app's existing tolerance
    for other unusual-but-harmless combinations.
  - **Deliberately did not touch `BUILTIN_FUNCTION_NAMES`** (inline
    completion) — checked first: none of the pre-existing multi-letter
    units (`kg`, `mol`, `Pa`, `Hz`, etc.) were ever in that list either,
    since it's function-name completion only; adding composed prefix
    units now would be inconsistent with that existing convention, not
    a genuine gap.
  - Verified with a Node-level check (41/41 assertions — every required
    case, `kg`/`km`/`cm`/`mm`/`ft`/`lb`/`gal`/`hr`/`mol`/`Wb` all
    unchanged, single-letter shadowing, a bare prefix letter with
    nothing following still correctly throws `undefined variable`
    exactly as before, `mean`/`ceil`/`choose`/`cross` still dispatch)
    plus a separate exhaustive collision/ordering sweep, and live
    (`claude-in-chrome`, driving the real app's own internal functions
    and a genuine `Ctrl+M` keydown for `\mu`): the user's own exact
    repro end to end, `k:=110kN/m` then `k=` → `110000 kg/s^2`
    (dimensionally N/m, hand-checked correct), `\mu` via real keystroke
    → `F` → `=` renders "1 µF" (the real micro sign, not literal
    `\mu`), and a full regression spread. `bin/build`/`bin/test` clean,
    7/7. **Independently re-verified by the manager, not just trusting
    the delegated report**: read the full diff directly, then an
    independent headless-Chromium/CDP check (not reusing the
    implementing session's own test script) against `evaluateLatex()`
    directly for `110kN`, `\mu F`, `uF`, `kPa`, `MHz`, `ns`, `mN`,
    `kg`/`cm`/`mm`/`km` (all correct, matching the implementing
    session's own findings), a bare `M` (correctly throws `undefined
    variable M`, confirming it falls through rather than misfiring),
    the full `k:=110kN/m` repro (`110000`, dims of N/m, confirmed by
    hand), and the `UNIT_LABEL_DISPLAY`/`UNIT_SEED_VALUES` entries for
    `\muF`/`kN` directly; independently re-ran `bin/build`/`bin/test`
    (clean, 7/7).
- **SI-prefix composition with the ohm unit (`\Omega`) — 2026-12-06**,
  closing the one remaining gap the general SI-prefix system above
  deliberately deferred: `kΩ`, `MΩ`, `µΩ`/`uΩ` (both spellings), `nΩ`,
  `mΩ`, `cΩ` now all compose and evaluate correctly.
  - **Removed `PREFIXABLE_UNITS`'s own `\Omega` filter** — the original
    exclusion was caution, not a proven blocker. Confirmed empirically
    (throwaway MathField, the project's standard jquery+mathquill.min.js
    harness) before touching any code: typing a prefix immediately
    followed by a typed/inserted `\Omega` produces the plain
    concatenated literal string every time, with no space anywhere —
    true for an ASCII-letter prefix (`k` then `\Omega` → `"k\Omega"`)
    AND for `\mu` itself (`\mu` then `\Omega` → `"\mu\Omega"`, two
    adjacent command tokens). This genuinely differs from the already-
    documented `\mu`-then-plain-letter case (`\mu` then `F` → `"\mu
    F"`, WITH a space) — MathQuill's letter-command disambiguation only
    inserts a space when a command token is immediately followed by a
    literal letter that could extend the command's own name; a
    following backslash-led command token is never ambiguous that way.
    `UNIT_SEED_VALUES`'s existing generic prefix×base loop then produces
    every correct seed (`"k\\Omega"` → 1000, `"\\mu\\Omega"` → 1e-6,
    ...) with zero further code change, exactly as expected.
  - **The one real code fix needed**: the existing `UNIT_LABEL_DISPLAY`-
    building loop was `\mu`-prefix-specific (`"\\mu" + u.symbol` → `"µ"
    + u.symbol`), which would have produced the wrong, literal-text
    entry `"\\mu\\Omega"` → `"µ\\Omega"` once Ω joined
    `PREFIXABLE_UNITS`, instead of the correct `"µΩ"`. Added a `display`
    field to each `UNIT_PREFIXES` entry (equal to its own `token` except
    `"\\mu"`, which displays as `"µ"`), then replaced that loop with one
    fully generic version: `UNIT_LABEL_DISPLAY[p.token + u.symbol] =
    p.display + (UNIT_LABEL_DISPLAY[u.symbol] || u.symbol)` — the
    fallback-to-`u.symbol` half is what makes every *other* base's
    compound (`"µF"`, `"kN"`, ...) come out unchanged, while the
    `UNIT_LABEL_DISPLAY[u.symbol]` half (already seeded with `"\\Omega"
    -> "Ω"` earlier in load order) is what makes every Ω compound come
    out as the real glyph (`"kΩ"`, `"µΩ"`, `"nΩ"`, ...) with no
    Ω-specific code in the loop itself.
  - Verified live end to end against the real running app (headless
    Chromium + raw CDP over its native `WebSocket`, loading
    `src/notebook.html` directly via `file://` — no `claude-in-chrome`
    connection available this session): for `k`/`\mu`/`u`/`n`/`m`/`c`
    all composed with `\Omega` via the real `createPendingLine`/
    `convertToMath`/`insertChar`/`mathField.cmd("\\Omega")` sequence
    (the exact same `.cmd()` call the real `Ctrl+Shift+O` keybinding
    itself makes, confirmed by reading the keydown handler) — every
    case produced the correct bare `.latex()` string (`"k\Omega="`,
    `"\mu\Omega="`, ...), the correct evaluated quantity (seed value
    divided back out to `1.000` in each unit), and the correct rendered
    label in `appendQuantityResult()`'s own DOM (`kΩ`, `µΩ`, `uΩ`, `nΩ`,
    `mΩ`, `cΩ`). Also confirmed the copy-out path: built a real `5k\Omega`
    line and ran it through the actual `lineToDocEntry()`/
    `readableLatexText()` functions the multi-line-selection Ctrl+C
    feature uses, which already turns the composed token into `"5kΩ"`
    with zero code changes needed there (its `\Omega`→`Ω` entry in
    `GREEK_COMMAND_TO_UNICODE` is sourced from the same
    `UNIT_LABEL_DISPLAY["\\Omega"]` and that function scans token-by-
    token, not by exact full-string match, so it already handled a
    composed symbol correctly). Did not separately re-verify the
    matrix-cell quantity-display call site (`buildMatrixResultEl()`) —
    it shares the identical `quantityDisplayParts()`/
    `UNIT_LABEL_DISPLAY[label] || label` lookup already proven correct
    above, with no Ω-specific branch of its own.
- **Engineering notation (4 significant figures) for physical-quantity
  results — 2026-11-30**, the second half of the same user report that
  led to the layout fix above (`k:=110kN/m` then `k=`): once the result
  stopped wrapping to a second line, the user asked for it to also show
  in engineering notation with 4 significant figures as the standard
  display, rather than the raw unformatted number `formatNumber()`
  produced. Scope resolved via `AskUserQuestion` before delegating —
  global (every displayed number) vs. physical-quantity results only —
  since those have genuinely different blast radii (global would touch
  arithmetic, matrix cells, statistics, derivatives/integrals; the user
  chose quantity-results-only).
  - **New `formatEngineeringQuantity(x)`**, deliberately separate from
    `formatNumber()` (which is untouched, byte-for-byte) — one call
    site, `buildQuantityResultEl()`. Normalizes to mantissa × 10^exponent
    with the exponent always a multiple of 3 and `1 ≤ |mantissa| < 1000`
    (true engineering notation, not scientific), shown to 4 significant
    figures; `exponent === 0` renders as a plain decimal with no
    `×10⁰` suffix; a nonzero exponent renders as real LaTeX
    `\times10^{...}` through `MQ.StaticMath(...).latex(...)`, the same
    pipe the call site already used.
  - **Renormalization-after-rounding, not before**: rounding the
    mantissa to 4 sig figs can itself carry it to the next tier
    (`999.96` → `1000.0` → renormalizes to `1.000×10^3`) or up a digit
    within the same tier (`9.9996` → `10.00`) — handled with a loop that
    re-checks magnitude AFTER `toFixed()`, confirmed live-necessary (the
    999.96 case is the user-approved required example, not a
    theoretical edge), plus the symmetric sub-1 case from `log10()`
    floating-point noise (`0.00099996` → `1.000×10^-3`), confirmed
    actually reachable, not just defensive.
  - Zero returns plain `"0"` (no well-defined 4-sig-fig form for exactly
    zero), mirroring `formatNumber()`'s own zero handling. Sign is split
    off up front and reattached only to the final mantissa string, never
    entering the exponent math, so negative values at any tier work with
    no special-casing.
  - Verified with a standalone Node-level copy (17 assertions: both
    user-approved before/after examples, zero, negative zero, the
    exponent-0 no-suffix case, nano/micro tiers, the 999.96 and
    0.00099996 renormalization cases, digit-carry-within-tier, negative
    values at every tier — all passed first attempt) and live
    (`claude-in-chrome`, real `insertChar` keystrokes including the
    final `"="` per this project's own documented `insertChar` gotcha):
    `k:=110kN/m` then `k=` renders a genuine `×` glyph (`mq-binary-
    operator`) and a genuine `mq-sup` superscript `3` (not literal
    backslash text) ahead of the unchanged `kg/s^2` unit label;
    `5*kg=` renders `5.000 kg` with no suffix; a throwaway
    `MQ.StaticMath` confirmed both a negative exponent and a negative
    mantissa render correctly; `2+3=` still renders bare `5`, confirming
    `formatNumber()` and every other call site (matrix cells,
    statistics, derivatives/integrals) are unaffected. `bin/build`/
    `bin/test` clean, 7/7. **Independently re-verified by the manager**:
    read the full diff directly (confirmed it's exactly the one new
    function plus the one call-site line change, `formatNumber()`
    untouched), reran `bin/build`/`bin/test` (clean, 7/7), then an
    independent headless-Chromium/CDP session (fresh server/browser
    instance, not reusing the implementing session's own script)
    reproducing both approved examples plus the regression and edge-case
    checks directly against `formatEngineeringQuantity()` and the real
    DOM — all matched the implementing session's reported output
    exactly.
- **`row`/`col` added to the inline-completion candidate list —
  2026-12-02.** A pre-existing, already-documented rough edge (found
  while verifying statistics Phase 2, unrelated to it): `row(A,i)`/
  `col(A,j)` (matrix indexing, shipped 2026-11-26) dispatched correctly
  once fully typed, but never appeared in the completion dropdown while
  being typed, unlike every other literal-substring builtin, because
  they were never added to `BUILTIN_FUNCTION_NAMES`. A genuine one-line
  fix (`names.push("row", "col")`, same tier as `trace`/`rank`/
  `eigenvals` etc. already in that list) — done directly by the
  manager rather than routed to `frontend`, per `CLAUDE.md`'s own
  guidance that a true one-liner doesn't need a subagent round-trip.
  Verified: `bin/build`/`bin/test` clean (7/7); extracted the page's
  script and confirmed `node --check`-clean; live (headless Chromium/
  CDP) confirmed `BUILTIN_FUNCTION_NAMES` now contains both names and
  `completionMatchesFor("ro")`/`("co")` return `["row","round"]`/
  `["col","cos","cot","cosh","coth","covariance","correlation"]` — no
  new collisions, `round`/`cos`/etc. still present alongside them.
- **`Ctrl+Shift+1`/`2`/`3` as a layout-independent alternative to the
  typed `"# "`/`"## "`/`"### "` heading trigger — 2026-12-02.** A user
  reported "Shift+3 doesn't give a title" — their keyboard layout
  produces `Π` (Greek capital Pi) on Shift+3, not `#`, so the typed
  trigger was simply unreachable on their hardware. Confirmed this
  wasn't a code bug first (dispatched a real CDP key event that
  actually delivers the character `#`, and `convertToHeading()` fired
  correctly), narrowing it to a keyboard-layout gap rather than a
  regression, before deciding what to build.
  - **Keyed off `e.code` (`"Digit1"`/`"Digit2"`/`"Digit3"`), not
    `e.key`** — the actual fix for the reported problem, not just a
    different trigger spelling: `e.key` for a *shifted digit* is
    exactly as layout-dependent as `#` itself (a layout mapping
    Shift+3 to `Π` wouldn't reliably give `"3"` or `"#"` via `e.key`
    either), while `e.code` names the physical key position regardless
    of what character a layout maps onto it. This is the first
    binding in the codebase keyed off `e.code` rather than `e.key` —
    every prior Ctrl/Ctrl+Shift shortcut (Greek letters, the integral
    trigger, program-block inserts) uses `e.key`, which is fine for a
    *letter* (Ctrl+<letter> reports the same letter regardless of
    shift-layer symbol mapping) but wrong for the digit row, where
    Shift changes the character on most non-US layouts.
  - **Scope mirrors the existing `"# "` trigger exactly, not expanded**:
    only fires on a line that's still genuinely untouched
    (`line.type === "pending"` AND `line.el.textContent === ""`) —
    a mid-typed pending line (even a bare buffered `"#"` still waiting
    for its second character) or any already-converted line (math,
    matrix, heading, program) is a no-op, same precondition
    `convertToHeading()` itself already enforces for the typed path.
  - Verified `bin/build`/`bin/test` clean (7/7), then live via two
    independent CDP sessions (the implementing session's own, and the
    manager's separate one dispatching real `Input.dispatchKeyEvent`
    calls with `code` set rather than reusing `insertChar`): Ctrl+Shift+
    1/2/3 each convert a fresh pending line to the right heading level;
    no-op confirmed on a pending line with other text already in it,
    on an already-converted math line, and on an already-converted
    heading line (re-pressing doesn't downgrade/change it); the
    existing typed `"# "` trigger and the unrelated Ctrl+Shift+R
    program-block insert and plain Ctrl+P (Greek π) regression-checked
    unaffected. Help overlay and `README.md` (both the heading section
    and the Shortcuts table) updated to document the new shortcut and
    why it exists. **Independently re-verified by the manager**: read
    the full diff directly, reran `bin/build`/`bin/test` (clean, 7/7),
    then a fresh, separate headless-Chromium/CDP session reproducing
    every case above plus the Greek-π regression — all matched.
- **Real matrix×matrix multiplication via `*` — 2026-12-02.** A user
  reported "I can't get matrices multiplied by *" — a genuine,
  previously-undocumented scoping gap, not a bug: scalar×matrix
  multiplication shipped 2026-11-25 (see the dated entry above), but
  matrix×matrix was deliberately left unimplemented at the time and
  that follow-on was never written into `TODO.md`, so there was no
  record it was still missing until the user hit it live.
  - Extended `broadcast()`'s existing `opName === "*"` branch (the same
    branch the scalar case already uses) with the standard
    linear-algebra definition: for an m×n matrix times a p×q matrix,
    requires `n === p`; result is m×q with
    `result[i][j] = sum_k A[i][k]*B[k][j]` (row dot column, not
    elementwise). A dimension mismatch throws a specific, named error
    (`"matrix multiplication requires the left matrix's column count
    (n) to equal the right matrix's row count (p)"`) rather than
    falling through to the old generic "not supported" message, which
    would now be actively misleading.
  - Deliberately scoped to `*` only, mirroring exactly how the scalar
    case itself was scoped narrowly when it shipped — matrix+matrix,
    matrix-matrix, and any matrix division (either direction) all
    still throw their original "not supported" error, confirmed
    unchanged rather than assumed.
  - A 1×1 matrix needed no special-casing — the general m×n rule
    handles it correctly on its own, confirmed rather than assumed.
  - Verified with a Node-level extraction (hand-computed:
    `[[1,2],[3,4]]·[[5,6],[7,8]] = [[19,22],[43,50]]`; a non-square
    2×3·3×2 case `[[58,64],[139,154]]`; a 2×2·3×3 dimension mismatch
    throwing with both counts named; `A+A`/`A-A`/`A/2`/`2/A` all still
    throwing exactly as before; `A*2`/`2*A` scalar paths unchanged;
    `1×1` and `A*identity` sanity checks) and live, building real named
    matrices through the app's own matrix-entry keyboard path
    (`claude-in-chrome` connected this session). `bin/build`/`bin/test`
    clean (7/7) throughout — a `notebook.html`-only change. `README.md`
    and the F1 help overlay's Matrices table updated to document the
    new dimension rule and that `+`/`-`/division between two matrices
    is still unsupported. **Independently re-verified by the manager**:
    read the full diff directly, reran `bin/build`/`bin/test` (clean,
    7/7), then a separate headless-Chromium/CDP session calling
    `evaluateLatex()` directly against freshly-built `{__matrix:true}`
    values (not reusing the implementing session's own script) —
    reproduced the same `[[19,22],[43,50]]` and `[[58,64],[139,154]]`
    results by hand, the named dimension-mismatch error, and confirmed
    `A+A`/`A-A`/`\frac{A}{2}` still throw the original message and
    `2\cdot A` still scalar-multiplies correctly.
- **Matrix `+`/`-` (elementwise) and matrix÷scalar — 2026-12-02,** the
  direct follow-on the user asked for right after matrix×matrix
  landed ("also add all matrix arithmetic that is possible").
  - **In scope**: `A+B`/`A-B` (elementwise, requires IDENTICAL
    dimensions on both sides — a mismatch throws a named error citing
    both shapes, e.g. `"matrix addition requires both matrices to have
    the same dimensions (2x2 vs 2x3)"`) and `A/2` (matrix÷scalar,
    elementwise — the natural counterpart of the already-shipped
    scalar×matrix).
  - **Deliberately still out of scope, decided by the manager before
    delegating, not guessed at by the implementer**: scalar÷matrix
    (`2/A`) has no established elementwise meaning; matrix÷matrix
    (`A/B`) is ambiguous between a left-inverse (`A*B^-1`) and
    right-inverse (`B^-1*A`) reading, which differ since matrix
    multiplication isn't commutative — a user who wants either can
    already write it explicitly via the existing `^-1`; and
    scalar±matrix (`A+5`, `5-A`) has no standard meaning either. All
    three still fall through to the original generic "matrix
    arithmetic ... is not supported" error, confirmed unchanged rather
    than assumed.
  - `opName` was already correctly threaded through `broadcast()`'s
    call sites for `+`/`-`/`\div`/`\frac` before this work started — no
    grammar/call-site changes were needed, the entire change is
    contained inside `broadcast()` itself.
  - One real implementation slip caught by the Node-level test before
    it ever reached live verification: the matrix÷scalar code was
    first pasted inside the existing `opName === "*"` block by
    mistake, so `D/2` silently fell through to the generic throw
    instead of dividing — moved into its own `opName === "/"` branch
    once the test caught it.
  - Verified with a Node-level extraction (hand-computed:
    `[[1,2],[3,4]]+[[5,6],[7,8]] = [[6,8],[10,12]]`; same pair
    subtracted `= [[-4,-4],[-4,-4]]`; a 2×2 vs 2×3 mismatch throwing
    with both shapes named for both `+` and `-`; `[[2,4],[6,8]]/2 =
    [[1,2],[3,4]]`; confirmed `2/A`, `A/B`, `A+5`, `5-A` all still
    throw the original unchanged message) and live, building real
    named matrices through the app's own matrix-entry keyboard path.
    `bin/build`/`bin/test` clean (7/7) — a `notebook.html`-only change.
    `README.md` and the F1 help overlay's Matrices table updated to
    document the larger supported set and explain, with reasons, why
    the three remaining cases stay unsupported.
    **Independently re-verified by the manager**: read the full diff
    directly, reran `bin/build`/`bin/test` (clean, 7/7), then a
    separate headless-Chromium/CDP session calling `evaluateLatex()`
    directly (using variable names that don't collide with the app's
    own built-in unit constants, unlike the implementing session's
    first attempt — see its own lessons-learned entry) — reproduced
    every result above by hand, including the still-unsupported cases
    and a matrix-multiplication/scalar-multiplication regression check.
- **Visible error feedback for a failed `"="` evaluation — 2026-12-02.**
  Long-standing, deliberate design across the WHOLE app: every thrown
  evaluation error (`evaluateLatex()`, `differentiate()`, `integrate()`,
  `runProgram()`, and everything they call) was caught and completely
  silently swallowed — the line just kept its typed `"="` with nothing
  after it, no matter what went wrong. Surfaced when the user hit the
  matrix-dimension-mismatch case above and, correctly, couldn't tell
  whether anything had even tried to happen. Scope resolved via
  `AskUserQuestion` (twice — first whether to add visible feedback at
  all, then exactly how to display it, with a concrete before/after
  preview) since this app is keyboard-only by design, ruling out a
  hover tooltip outright.
  - **Approved design**: the thrown `Error`'s own `.message` shown
    verbatim, prefixed with `⚠`, as inline text right after the `=` —
    not a generic "error" tag, not a tooltip. Every real throw site in
    this codebase already carries a specific, human-readable message
    ("undefined variable x", "matrix multiplication requires the left
    matrix's column count (2) to equal the right matrix's row count
    (1)", ...) — this surfaces exactly that, no new message wording or
    validation logic added anywhere.
  - New `--error` CSS custom property, following the exact `--bg`/
    `--ink` fallback convention: an explicit `#b3261e` in `html.paper`
    (light paper), a separate literal `#ff6b6b` fallback at the one use
    site for the dark-sheet default — picked for legibility against
    each background respectively, not a single color assumed to work
    unmodified in both.
  - New `appendErrorResult()`/`appendErrorResultInline()` (plus a
    shared `buildErrorResultEl()` and a defensive `errorMessageOf()`
    extractor), mirroring the existing `appendMatrixResult()`/
    `appendFormulaResult()`/`appendQuantityResult()` trio's own DOM
    pattern exactly — tracked as `line.resultErrorEl`, added to the
    SAME `has-result`-class/stale-widget-cleanup logic in
    `convertToMath()`'s `edit` handler as the other three (load-bearing
    for the matrix/formula/quantity line-wrap fix shipped earlier
    today — an error message is exactly the same kind of appended DOM
    sibling that bug affected, so it needed the identical fix, not a
    parallel one).
  - Wired into all four places that had a silent catch: `evaluateAndAppend()`'s
    3 catches (derivative/integral/main), `evaluateAndAppendInline()`'s
    matching 3, and `evaluateProgramAndAppend()`'s 1 — no throw sites,
    error wording, or evaluation logic touched anywhere, only the
    append/catch sites and the edit-handler cleanup.
  - **Flagged, not fixed (explicitly out of scope)**: `createProgramField()`'s
    own `edit` handler has never cleared a stale `resultMatrixEl` (only
    calls `completionOnFieldEdited()`) — a program block showing a
    matrix or now error result, then edited, leaves the stale widget
    sitting there forever. Pre-existing, predates this session, not one
    of the four named silent catches — flagged for a future pass rather
    than fixed as a drive-by (fixing it for errors alone would leave
    the identical matrix-result version of the same gap unaddressed).
  - Verified `bin/build`/`bin/test` clean (7/7), and live
    (`claude-in-chrome`): the exact reported case renders the full
    message after `=`; editing the line clears the widget (same
    lifecycle as the other three); `2+3=` unaffected; a plain
    `undefined variable` error, a program-block error, and a text-field
    inline-region error all show correctly; confirmed the error widget
    sits on the SAME line as the field even for the long matrix message
    (the has-result/mq-root-block fix applying correctly, not just
    assumed); both themes' `--error` value confirmed via
    `getComputedStyle`. **Independently re-verified by the manager**:
    read the full diff directly, reran `bin/build`/`bin/test` (clean,
    7/7), then a separate headless-Chromium/CDP session — rather than
    fight the same matrix-entry-UI construction trap the implementing
    session had already hit and documented, fabricated real
    `{type:"matrix", name, rows}` line objects directly into the
    document's own `lines` array (the exact shape `collectDefinitions()`
    reads), confirming the genuine `collectDefinitions()` →
    `evaluateLatex()` → `evaluateAndAppend()` → `appendErrorResult()`
    pipeline end to end: the widget showed the exact dimension-mismatch
    message, italic, correctly colored, sitting on the same line as the
    field (fieldTop/errTop within 2px) rather than wrapped below.
- **Physical units, Phase 1 of 2** — a new `{__quantity: true, value,
  dims, displayUnit}` tagged value type (the matrix-tagged-value
  convention, `{__matrix:true,...}`, applied to a second shape), fully
  wired through every arithmetic operator, with a small, deliberately
  bounded proof-of-concept unit set: `m`/`s`/`A`/`K`/`N` (single-letter,
  seeded into `freshBuiltinVars()` and shadowable exactly like `e`/`π`
  already are) and `kg`/`mol`/`cd`/`Pa`/`Hz` (multi-letter, permanently
  reserved — `matchIdentifierAt()`'s single-token grammar means a user
  could never define a 2+-letter name like `kg` to shadow it in the
  first place). `dims` is a 7-key SI base-dimension vector (length,
  mass, time, current, temperature, amount, luminosity); `value` is
  always canonical SI regardless of what was typed. The architecture
  (not just the unit list) is Phase 1's actual deliverable — Phase 2
  (a separate, later task) only needs to add more `UNIT_TABLE` entries
  and named-derived-unit entries, not touch any arithmetic logic.
  - **The blast-radius-containing design decision**: any quantity whose
    `dims` end up all zero (e.g. two matching units cancelling via
    division) collapses back to a plain JS number immediately
    (`collapseIfDimensionless()`) — never a dimensionless `{__quantity}`
    wrapper. This is what makes "divide by a unit to convert and get a
    plain number" (`(5·kg)/kg` → `5`) flow unchanged into every
    existing feature (comparisons, program-block variables, ranges,
    display) with zero further special-casing, and it's also the
    invariant every other quantity check in the file relies on: a
    `{__quantity}` that ever survives anywhere always has at least one
    nonzero dims component, so "is this a quantity at all" already
    means "...with real units," with no separate zero-check needed.
  - **Operator-by-operator propagation**, added via an explicit
    `opName` now threaded through every `broadcast()` call site (most
    of which — `+`/`-`/`\div`/`\frac`/`^`/`\sqrt` — passed none before
    this): `+`/`-` require matching `dims` (a plain number mixed with a
    real quantity is a clear error), result keeps the dims and the
    LEFT operand's `displayUnit`. `*`/`/` combine `dims` component-wise
    (sum/difference), look up the result against a small named-
    derived-unit table (N/Pa/Hz for Phase 1) for a nicer display name,
    and fall back to an auto-generated compound label (`dimsLabel()`,
    e.g. `"m/s"`) when nothing matches. `^` requires a plain
    (dimensionless) exponent and multiplies `dims` by it, rejecting a
    non-integer result (e.g. `m^0.3`) with a clear "fractional unit
    exponent" error rather than a nonsensical unit — `\sqrt`'s radicand
    (both the explicit-index and un-indexed forms) routes through this
    same `^` machinery as exponent `1/n`, rather than the
    dims-preserving `broadcastUnary()` unary-minus uses, so
    `\sqrt{m^2}` correctly simplifies to `m` and `\sqrt{m}` correctly
    errors. Comparisons (`<`/`>`/`=`/...) reuse the same dims-matching
    rule via a deliberate signal: `parseComparisonExpr()` is now the
    ONE place in the whole grammar that calls `broadcast()` with no
    `opName` at all, which `quantityBroadcast()` reads specifically as
    "this is a comparison, not arithmetic" (safe precisely because
    every other call site now explicitly passes one). `sin`/`cos`/`ln`/
    every other transcendental function rejects a dimensioned argument
    via one guard in `callBuiltin()` (the single choke point all of
    them share), not inside `broadcastUnary()` itself — unary minus is
    `broadcastUnary()`'s other caller and legitimately must allow a
    dimensioned quantity through unchanged.
  - **Three places the implementing session found the spec itself
    needed adjusting** (recorded in `.claude/agent-memory/frontend/
    units-phase1-quantity-type.md` and `.claude/agents/frontend.md`'s
    lessons): (1) a typed `/` key always produces `\frac{}{}` in this
    MathQuill build, never the separate `\div` token the original
    call-site list named — `\frac` needed the `"/"` opName too, or
    every division-of-quantities case would have silently used plain
    object division instead; found by tracing how `/` is actually
    typed, before writing any live test. (2) un-indexed `\sqrt` (no
    explicit root) was left off the original call-site list entirely —
    a genuine gap, not just an open judgment call — since it used to
    route through `broadcastUnary()`, which passes `dims` through
    unchanged (correct for negation, silently wrong for a root); fixed
    by routing it through the same `"^"`-tagged `broadcast()` path as
    the explicit-index form. (3) the math-field `edit` handler already
    cleared a stale matrix/formula result widget on re-edit but had no
    equivalent for the new quantity-result widget — added the matching
    cleanup line.
  - **Explicit v1 exclusions** (clear thrown errors, not silent
    misbehavior): a quantity inside a matrix cell; a quantity as a
    range bound (`i:=0kg;5kg` — an explicit named error, not just the
    pre-existing generic `isFinite` fallback, which already caught it
    but with a confusing message); mixing a matrix and a quantity in
    one operation. `for x in <bare quantity>` (not a range/matrix)
    already failed cleanly via the pre-existing `flattenCollection()`
    error with zero new code, confirmed rather than assumed. No
    Celsius/Fahrenheit or other additive-offset units (Kelvin only,
    purely multiplicative unit scaling) — not relevant to Phase 1's
    list, just noting the constraint for Phase 2.
  - Verified independently by the manager, not just trusting the
    delegated report: `node --check` clean on the extracted script,
    `bin/build`/`bin/test` clean (7/7), and — directly against the
    real compiled `build/livesheet` binary (`wtype` keystrokes, `grim`
    screenshots) — `3m+2m=` → `5 m`, and `5kg+3m=` → left exactly as
    typed with no result appended (the mismatched-units error). The
    implementing session's own live verification (`claude-in-chrome`,
    driving real `insertChar`/MathQuill fields, not a reimplementation)
    additionally confirmed: `2kg*9.8(m/s^2)=` → `19.6 N` (named-unit
    lookup after multiplication, not just a literally-seeded unit);
    `10m/2s=` → `5 m/s` (compound-label fallback); unit-cancelling
    division collapsing to a plain number with no wrapper at all;
    `sin(3m)=` erroring while `sin(3)=` still works; `-5kg=` → `-5 kg`;
    `m:=7` shadowing the meter unit for every later line (`m+1=` → `8`,
    not treated as a quantity); dims-matching and mismatched-dims
    comparisons inside a program-block condition; the range-bound and
    matrix-cell rejections; and a full regression pass (`e`/`π`, Greek
    letters, `det`/`trace`/`^T`/`^-1` on a real matrix, `mean`/`median`/
    `variance`/`stdev`, plain ranges, program blocks) all unaffected.
    No console errors throughout. 55 Node-level assertions also passed
    (dims helpers, every operator's dims math, named-unit lookup,
    collapse behavior, and the same regressions) — see the memory file
    above for the full list.
- **Physical units, Phase 2 of 2** — pure data entry on top of Phase
  1's architecture, exactly as Phase 1 anticipated: no arithmetic/
  display machinery changed. `UNIT_TABLE` grew from 5 single-letter +
  5 multi-letter entries to 9 single-letter (`m s A K N g J W V F T H
  C` plus the Greek-command-token `\Omega`/ohm) and 16 multi-letter
  (`kg mol cd Pa Hz Wb ft in mi cm mm km lb oz hr gal`).
  `NAMED_DERIVED_SYMBOLS` grew from 3 to 12 (added `J W V F T H C Wb
  \Omega`).
  - **Candidate dropped**: `min` (minutes). Confirmed live that typing
    "min" never produces the literal characters — MathQuill's own
    `autoOperatorNames` table auto-recognizes it as the atomic
    minimum-function token `\min` the instant the third character
    lands, so the literal-substring unit-match mechanism every other
    multi-letter unit uses can never fire for it. Fixing this would
    need a real `parseAtom` grammar change (special-casing the `\min`
    token itself) and would also permanently foreclose ever giving
    `\min`/`\max` a real min/max-function meaning later — out of this
    phase's pure-data-entry scope, so dropped rather than worked
    around. `hr` alone covers the time category for now.
  - **Bug found and fixed by live testing, not visible from reading
    the code**: Ω's unit symbol has to be the LaTeX command-token
    string `"\Omega"` (no Latin-letter form exists), but
    `appendQuantityResult()`'s unit-label span is plain `textContent`,
    never MathQuill — every other unit symbol already IS its own
    correct display text, so this was never an issue before. Left
    unhandled, an ohm result rendered the literal text `\Omega`
    instead of the Ω glyph; confirmed by actually typing `\Omega=` and
    `V/A=` into the real page. Fixed with a small `UNIT_LABEL_DISPLAY`
    lookup consulted only at the point the label's `textContent` is
    set — dims-matching/seed-lookup elsewhere correctly keep using the
    literal `"\Omega"` token, so the fix is scoped to display only.
  - Ω itself doubles as both the ohm unit and the Greek letter Omega
    (`Ctrl+Shift+O`) when used as a bare variable — the same kind of
    shadowable dual-purpose identifier m/s/A/K/N already have, not a
    new kind of ambiguity.
  - `gal` (US liquid gallon, 0.003785411784 m³ — not the imperial
    gallon, a different value) exercises a `length:3` dims vector and
    confirmed live that the compound-label fallback (`dimsLabel()`)
    round-trips it correctly (`2*gal=` → `0.007571 m^3`) with no
    further machinery changes, as Phase 1 predicted.
  - Deliberately did NOT add any non-SI unit (`ft`/`km`/`lb`/`gal`/
    etc.) to `NAMED_DERIVED_SYMBOLS` even where its dims match another
    entry — `findNamedUnitForDims()` returns the first match in that
    list, and letting e.g. `ft` arbitrarily win over `m` for every
    length-dims `*`/`/` result would be wrong.
  - Also added a "Units" section to the in-app `F1` help overlay and
    to `README.md` (deliberately deferred for Phase 1 — see Phase 1's
    own note above — now that the real end-user unit list exists).
  - Verified live via the `livesheet-live-verify` skill's
    DevTools-Protocol fallback (claude-in-chrome reported "Browser
    extension is not connected," consistent with this project's prior
    sessions): confirmed, by reading back actual rendered DOM, `5*g=`
    → `0.005 kg`, `g=` → `1 g`, `3*ft=` → `0.9144 m`, `2*km=` →
    `2000 m`, `10*mi=` → `16093.44 m`, `2*hr=` → `7200 s`, `2*gal=` →
    `0.007571 m^3`, `J=` → `1 J`, `\Omega=` → `1 Ω` (glyph, post-fix),
    `V*A=` → `1 W`, `V/A=` → `1 Ω`; all 16 multi-letter and 9
    single-letter symbols' `.latex()` readback confirmed literal (no
    MathQuill auto-token collisions) except the dropped `min`; and the
    F1 overlay's new Units section confirmed present via DOM query.
- **Text-field line type** — `"` at the start of a line (Mathcad's own
  text-region convention) starts a line of plain prose with any number
  of live, embedded MathQuill fields in it, freely interspersed with
  the text — e.g. `"Given radius r:=5, area is A:=\pi r^2 which gives
  A=` all on one line, with `r:=5`/`A:=\pi r^2`/`A=` each a real,
  separately-focusable math field, not simulated text. `line.segments`
  is the content model: a flat ordered array of `{type:"text", el}`
  (a small contenteditable span) and `{type:"math", el, field}` (a
  real `MQ.MathField`), reusing the same "discrete focusable
  sub-elements chained together" shape matrix-cell/program-field
  already established — just two kinds of segment, with no enforced
  alternation (two math regions can sit directly adjacent).
  - **`Ctrl+Shift+M`** inserts a live math region at the cursor —
    confirmed unclaimed before picking it (structural shortcuts use
    I/R/W/N/B/T/E, Greek-uppercase uses G/D/Q/L/J/U/F/Y/O), and guarded
    unconditionally since Chromium's own Ctrl+Shift+M (profile
    switcher) has no UI to show inside this embedded QtWebEngineView.
  - **A `:=` typed into one embedded region is visible to a later
    region of the SAME line, and to every line below** — the
    trickiest correctness point in the feature. Solved by extracting
    the per-line definition-parsing logic that used to live inline in
    `collectDefinitions()` into a shared `collectDefinitionFromLatex()`
    (zero behavior change for every existing math-line caller — a
    faithful mechanical extraction, confirmed by diff), then adding an
    optional `uptoSegmentIndex` argument to `collectDefinitions()`
    itself: when given (only ever by a text-field line's own
    evaluation path), it additionally scans THIS line's own earlier
    segments after the normal "every line before this one" loop
    finishes, so a region's own position within its line extends the
    usual document-order rule rather than replacing it. Every other
    caller (`evaluateAndAppend`, `renderGraph`, ...) never passes the
    new argument, so their behavior is provably unchanged.
  - **Backspace at a math region's boundary** — a deliberate choice:
    stepping onto a region's edge from the text side focuses it first
    (mirrors this app's `moveOutOf` convention — an edge steps you in,
    it doesn't eat what's there); only an already-EMPTY field's
    Backspace (MathQuill's own `deleteOutOf`, the same trigger every
    other field in this app already uses for "actually delete me")
    removes the whole region, re-merging the two now-adjacent text
    segments and landing the caret at the exact merge point. A region
    the user put real content into can never vanish on a single stray
    Backspace.
  - **Export**: confirmed zero backend changes needed before building
    anything — `src/backend.cpp`'s `Block::Text` already passes its
    `content` straight through unmodified, so a text-field line exports
    each embedded region's own typed LaTeX (never its evaluated
    result, same convention an ordinary math line's export already
    follows) wrapped `\(...\)` for inline LaTeX math mode, in reading
    order.
  - Greek letters, the integral trigger, and inline code-completion all
    work inside an embedded region for free, zero changes to any of
    those three features — a `.text-math-field` case was added to the
    shared `resolveMathField()` resolver (the same place matrix-cell/
    program-field already hook in), not reimplemented per-feature.
  - Verified independently by the manager, not just trusting the
    delegated report: read the full ~780-line diff to `src/notebook.html`
    directly (not summarized), confirming the `collectDefinitions()`
    extraction is behavior-preserving and the dispatcher cases are
    complete. Then live-verified via `claude-in-chrome` against the
    real page, independently of the implementing session's own tests:
    `"` starts a text field; plain prose containing `r:=5` typed as
    literal text (not inside a math region) correctly does NOT define
    anything (confirms prose is never parsed for definitions, only an
    actual embedded region is); a full worked example with THREE
    embedded regions (`r:=5`, `A:=\pi r^2`, `A=`) on one line correctly
    evaluated to `A = 78.539816`, confirming same-line cross-region
    definition visibility end to end; real `Enter` inside an embedded
    region correctly finished the whole line and created a new one
    below.
  - **Found and confirmed independently, NOT fixed, now queued** (see
    `TODO.md`): a genuine pre-existing bug, unrelated to text fields —
    reproduced on a bare top-level math line with zero text-field
    involvement, and independently reproduced by the manager against
    the exact last-committed build (`git show HEAD:src/notebook.html`)
    to rule out this session's own `collectDefinitions()` refactor
    before queuing it. Typing `x:=5` then `=` to sanity-check it makes
    the field's own LaTeX literally `x:=5=5` (`insertChar()`'s `"="`
    branch types the result into the same field). A later line
    referencing `x` then reads back `1`, not `5` — because
    `collectDefinitionFromLatex()` hands the leftover `"5=5"` to
    `evaluateLatex()`, whose top-level entry point
    (`parseComparisonExpr`, added for program blocks) parses it as a
    comparison (`5=5` → true → `1`) rather than "5, plus a stray
    trailing =5". Real and everyday-reachable: define a variable, press
    `=` once to sanity-check it, then use it later — full repro and a
    suggested fix direction are in `.claude/agent-memory/frontend/
    collectdefinitions-equals-bug.md`.
- **Statistical functions, Phase 1 of 2** — `mode(A)`, `\min(A)`/
  `\max(A)`, `range(A)`, `quantile(A,p)`/`percentile(A,p)`, and
  `skewness(A)`/`kurtosis(A)`, extending the existing `mean`/`median`/
  `variance`/`stdev` (all still population statistics, divide-by-`n`).
  Research (conventions, phasing, what's out of scope) was done and
  committed to `TODO.md` ahead of time (2026-11-29, commit `4a1a9bc`),
  so this session's implementing agent had every formula/convention
  resolved rather than re-deriving them.
  - **`mode(A)`** always returns a single scalar — the smallest value
    among those tied for highest frequency — keeping its return type
    consistent with every other stat function here (never sometimes-
    a-matrix). Verified independently by the manager with a genuine
    tie case the implementing session's own live test happened not to
    exercise (`M:=[[1,1],[2,2],[3,9]]` → `mode(M)=1`, correctly
    resolving the 1-vs-2 frequency tie to the smaller value) — the
    implementing session's Node-level test did cover a real tie, just
    not its one live-DOM example.
  - **`\min(A)`/`\max(A)`**: NOT a `NATIVE_BUILTINS` addition (that
    table is scalar-only, via `broadcastUnary()`) — these reuse
    `callStatFn()`, the exact same single-collection wrapper `mean`/
    `median`/etc. use, just matched on the literal MathQuill command
    token `"\min"`/`"\max"` rather than literal-substring text, since
    typing "min"/"max" auto-tokenizes into those atomic commands the
    instant the third letter lands (the same MathQuill
    `autoOperatorNames` gotcha that made Phase 2 units drop `min` as a
    unit symbol entirely — this feature resolves that loose end rather
    than leaving it dangling). Confirmed independently: `min(M)`/
    `max(M)` render in upright roman font (MathQuill's visual signature
    for an auto-recognized operator name, same as `\sin`/`\det`), while
    `mode(M)` renders in italic (plain, unrecognized typed letters) —
    a visual, independent confirmation of the tokenization claim beyond
    just trusting `.latex()` readback.
  - **`quantile(A,p)`/`percentile(A,p)`** use Hyndman & Fan's "Type 7"
    linear-interpolation method — confirmed via web research to be the
    default in both R's `quantile()` and NumPy's `numpy.quantile`, not
    an arbitrary pick among the nine documented quantile conventions.
    These needed a new two-argument grammar shape: `callStatFn2()`, a
    sibling of the existing `callStatFn()`/`callMatrixIndexFn()`
    helpers (a collection via `flattenCollection()`, a comma, then a
    scalar `p` — deliberately NOT reusing `callMatrixIndexFn()` itself,
    since that one requires its first argument to already be a matrix,
    which would have wrongly excluded a plain range variable).
  - **`skewness(A)`/`kurtosis(A)`** use the unadjusted Fisher-Pearson
    form (divide by `n`, consistent with this file's existing
    population `variance`/`stdev`, not the sample-corrected form
    Excel/SPSS/Minitab use instead). `kurtosis` returns EXCESS kurtosis
    (normal distribution → 0), matching SciPy's/pandas's default
    convention, not raw kurtosis (→3) — both are genuine, deliberate,
    documented choices, not accidents. A zero-variance collection
    throws a clear error instead of silently producing `NaN`/`Infinity`.
  - Every new multi-letter name was individually checked for a MathQuill
    `autoOperatorNames` collision (per this project's own established
    gotcha) — only `min`/`max` collide; `mode`/`range`/`quantile`/
    `percentile`/`skewness`/`kurtosis` all render as plain typed
    letters, confirmed empirically rather than assumed.
  - Verified independently by the manager, not just trusting the
    delegated report: read the full diff directly, confirmed the
    Type-7 quantile formula and all four new statistics' math by hand,
    confirmed `bin/test` still 7/7 and the extracted script still
    `node --check`-clean, then live-verified via `claude-in-chrome`
    against the real page — the genuine mode-tie case above, plus
    `min(M)=1`/`max(M)=9` against the same matrix, both via real
    character-by-character typing (not simulated tokens).
  - **Phase 2** (`covariance`/`correlation`, `factorial`/`choose`/
    `permute`) and everything flagged out of scope (Gamma-function
    distributions, `normcdf`/`normpdf`, hypothesis testing, RNG,
    histograms) remain in `TODO.md`, not started.
- **Statistical functions, Phase 2 of 2** — postfix `n!` (factorial),
  `choose(n,k)`/`permute(n,k)` (combinations/permutations), and
  `covariance(A,B)`/`correlation(A,B)` (population covariance/Pearson's
  r), completing the Phase 1/2 split `TODO.md` laid out.
  - **Factorial is postfix `!`, not a function call** — a genuine
    product decision the user made explicitly (TODO.md had scoped
    `factorial(n)` as a function; the user chose standard postfix
    notation instead, matching this app's own `^T`/`^-1` postfix-on-an-
    atom precedent). New `parseFactorial()` sits between `parseUnary()`
    and `parseAtom()` in the precedence chain, so `!` binds tighter
    than unary minus and `^` on either side — confirmed independently
    by the manager via real keystrokes: `-5!=` → `-120` (confirms
    `-(5!)`, not `(-5)!`) and `2^3!=` → `2^{3!}=64` (confirms `2^(3!)`,
    not `(2^3)!`). Only one `!` is ever consumed; a stray second one
    (`5!!`) surfaces as the same ordinary "trailing input" error every
    other unsupported token already produces, rather than being
    misread as double factorial (not implemented).
  - **`choose`/`permute`** validate both arguments as non-negative
    integers via a new shared `requireNonNegInt()` helper, and return
    `0` (not an error) when `k > n` — the standard combinatorics
    convention (confirmed: matches Python's `math.comb`/`math.perm`).
    `choose` uses the multiplicative form (incremental product/division)
    rather than two separate huge factorials.
  - **`covariance`/`correlation`** needed a genuinely new two-argument
    shape — TWO collections, not one collection plus a scalar like
    `quantile`/`percentile`'s `callStatFn2()`. Added `callStatFnPair()`
    (flattens both arguments) alongside a second new helper,
    `callScalarFn2()` (flattens NEITHER — `choose`/`permute`'s `n`/`k`
    are plain scalars), both confirmed structurally and live to flatten
    exactly what they should and nothing else. `covariance` uses the
    population convention (divide by `n`, consistent with existing
    `variance`/`stdev`); `correlation` (Pearson's r) has no such
    convention to pick, since the `n`/`n-1` factors cancel in the
    ratio — both collections' lengths must match or a clear error is
    thrown, and `correlation` additionally throws on zero variance
    (undefined otherwise) rather than returning `NaN`/`Infinity`.
  - All four new multi-letter names (`covariance`, `correlation`,
    `choose`, `permute`) were individually checked for a MathQuill
    `autoOperatorNames` collision — none collide, so unlike `min`/`max`
    in Phase 1, no token-based dispatch workaround was needed for any
    of them.
  - **Pre-existing gap found, not fixed, flagged for a follow-up**: the
    matrix-indexing functions `row`/`col` (shipped 2026-11-26) were
    never added to `BUILTIN_FUNCTION_NAMES` (the inline-completion
    candidate list) — they dispatch correctly once fully typed, they
    just never show up in the completion dropdown while being typed, a
    small UX inconsistency with every other literal-substring builtin.
    A one-line fix (`names.push("row", "col")`) whenever a session is
    next touching that list.
  - Verified independently by the manager, not just trusting the
    delegated report: read the full diff directly (confirmed the
    `chooseOf`/`permuteOf` multiplicative formulas and the
    `covarianceOf`/`correlationOf` formulas by hand), confirmed
    `bin/test` still 7/7 and the extracted script still `node --check`-
    clean, then independently re-verified the trickiest precedence
    cases live via `claude-in-chrome` with real keystrokes (the `-5!`/
    `2^3!` cases above) rather than only trusting the implementing
    session's own (separately thorough) test suite.
  - This closes out Phases 1/2 of the statistical-functions backlog
    item. Phase 3 (`normpdf`/`normcdf`) followed separately — see below
    — leaving only the previously-flagged out-of-scope items
    (Gamma-function distributions, a general `normcdf(x,mu,sigma)`,
    hypothesis testing, RNG, histograms) open in `TODO.md`.
- **Statistical functions, Phase 3 — `normpdf(x)`/`normcdf(x)` for the
  STANDARD normal distribution** (mean 0, stdev 1 — a general
  `normcdf(x, mu, sigma)` taking distribution parameters is left as an
  easy, unstarted follow-on, not done here). Flagged separately from
  Phases 1/2 in `TODO.md` because it's the first evaluator feature
  needing a numerical *approximation* rather than an exact closed-form
  calculation.
  - `normpdf(x)` is an exact closed form, `(1/√(2π))·e^(-x²/2)` — no
    approximation needed. `normcdf(x) = Φ(x) = ½(1+erf(x/√2))` needs
    `erf`, which has no exact closed form; implemented via the
    Abramowitz & Stegun formula 7.1.26 (US NBS/NIST "Handbook of
    Mathematical Functions" — genuinely public domain as a US
    government publication, accurate to ~1.5×10⁻⁷). Per this project's
    IP policy, the coefficients/formula were transcribed fresh from the
    published source rather than copied from any existing JS `erf`
    implementation (`gamma.js`, `mathjs`, Stack Overflow snippets,
    etc.). `erf` itself (`erfApprox()`) is an internal helper only, not
    exposed as its own callable builtin.
  - Both are literal-substring-matched names gated on an immediately-
    following `(`, same tier as `trace`/`solve`/`mean` above — neither
    collides with MathQuill's native `autoOperatorNames` table (checked
    empirically, same method as every other such claim in this file).
    Routed through `callBuiltin()` (the plain-scalar/`broadcastUnary()`
    shape `sin`/`ln`/`floor` use), not `callStatFn()` (the collection-
    reducing shape every other stat function uses) — each takes one
    scalar `x`, not a collection. Both names were added to
    `BUILTIN_FUNCTION_NAMES` (the inline-completion list) at the same
    time they were implemented, avoiding a repeat of the `row`/`col`
    completion-list omission noted elsewhere in this file.
  - Verified with a Node-level check of `erfApprox`/`normalPdfOf`/
    `normalCdfOf` copied verbatim out of the file: `normcdf(0)=0.5`,
    `normcdf(1.96)≈0.975`, several more values against standard normal
    tables, `normpdf(0)≈0.3989423`, `normpdf(1)≈0.2419707`, `normcdf`'s
    oddness (`F(-x)=1-F(x)`) and `normpdf`'s evenness, and monotonicity/
    bounds sanity across `x∈[-5,5]`. Also verified live (headless
    Chromium over the DevTools Protocol, `claude-in-chrome` not
    connected in that environment): `normpdf(0)→0.398942`,
    `normcdf(0)→0.5`, `normcdf(1.96)→0.975002`, `normcdf(-1)→0.158655`,
    `normpdf(-1)→0.241971`, all matching the Node-level check; range-
    variable broadcasting confirmed (`normcdf(i)` over `i:=0…3` →
    `0.5, 0.841345, 0.97725, 0.99865`); regression-checked `sin(0)=0`
    and `mean(i)` over the same range still work unchanged. `bin/build`/
    `bin/test` clean, 7/7. Independently re-verified by the manager:
    read the full diff directly (confirmed the `erfApprox` coefficients
    match the published A&S 7.1.26 formula, and the `norm(` dispatch
    just above can't collide since it requires `(` immediately after
    "norm", which `normcdf(`/`normpdf(` never satisfy), then
    independently re-ran `bin/build`/`bin/test` (clean, 7/7) rather than
    only trusting the implementing session's own report.
- **Statistical functions — `sum(A)`, a genuine gap in the original
  Phase 1/2 scoping**, caught live by the user: `a:=3`, `b:=3`,
  `c:=[a,b]` (a named 1×2 matrix), then `sum(c)=` silently parsed as
  the three undefined single-letter variables `s*u*m` multiplied
  together — there was no `sum` builtin at all. Fixed the same day.
  - Same single-collection shape as `mean`/`median`/etc.
    (`callStatFn()`/`flattenCollection()`, accepting either a range
    variable's array or a named matrix) and the same literal-
    substring-gated-on-`(` dispatch tier as `trace`/`solve`/`mean` —
    confirmed empirically that typing `sum(` stays plain typed letters
    rather than auto-tokenizing into MathQuill's native `\sum` command
    the way `min`/`max` do, and that it doesn't collide with this
    app's unrelated `$`-prefix Σ-over-range-variable shortcut (a
    completely different mechanism — a literal `\Sigma` token inserted
    via `.cmd()`, matched by its own separate check).
  - **Deliberate exception to every sibling stat function**: `sum([])`
    returns `0` (the fold identity — the same reason Σ over an empty
    range is 0) rather than throwing, unlike `mean`/`mode`/etc., for
    which "of nothing" is genuinely undefined. Documented in the code
    comment and the `frontend` agent's own memory, specifically flagged
    so a future session doesn't assume by analogy that every stats
    builtin throws on an empty collection.
  - Added to `BUILTIN_FUNCTION_NAMES` (inline completion) at the same
    time, not as a follow-up — avoiding a repeat of the pre-existing
    `row`/`col` completion-list omission noted elsewhere in this file.
  - Verified with a Node-level check of `sumOf()` (plain array,
    flattened-matrix-shaped array, empty→0, single-element, all-
    negative, mixed-sign, fractional values) and live in the real app
    (headless Chromium over the DevTools Protocol, `claude-in-chrome`
    not connected in that environment), reproducing the user's own
    exact repro end to end through the real UI functions
    (`createPendingLine`/`convertToMath`/`convertMathToMatrix`/
    `addCellToRow`): `a:=3`, `b:=3`, `c:=[a,b]` → `sum(c)=6`; regression-
    checked `mean(c)=3`/`median(c)=3` and the pre-existing `$i^2=14`
    range-sum shortcut (over `i:=0…3`) both still work unchanged.
    `bin/build`/`bin/test` clean, 7/7. Independently re-verified by the
    manager: read the full diff directly (confirms the exact pattern
    above, no surprises), independently re-ran `bin/build`/`bin/test`
    (clean, 7/7).
- **Statistical functions — general `normcdf(x, mu, sigma)`**, the
  easy, previously-unstarted follow-on flagged in Phase 3's own entry
  above: a general normal distribution with mean `mu`/stdev `sigma`,
  instead of requiring the caller to pre-standardize to `z` themselves.
  `normpdf` is untouched and stays standard-normal-only, not in scope.
  - New `callNormCdfFn()` call-shape helper (next to `callBuiltin()`/
    `callStatFn2()`): parses `x`, then optionally `,mu,sigma` — no
    comma after `x` falls through to the exact same
    `callBuiltin(normalCdfOf)`-equivalent 1-arg behavior as before
    (same quantity guard, same `broadcastUnary()` over a range `x`).
    The 3-arg form computes `normalCdfOf((x-mu)/sigma)`, also via
    `broadcastUnary()` so `x` can still be a range value in either
    form; `mu`/`sigma` are plain scalars (parsed with no
    `flattenCollection()`/broadcast of their own), the same convention
    `callStatFn2()`'s own scalar `p` argument already follows. Guards:
    `mu`/`sigma` must not be quantity-valued (same "plain, dimensionless
    number" error `callBuiltin()` already uses for `x`), and
    `sigma <= 0` throws `"normcdf: sigma must be a positive number"`
    (a domain error, not a silent `Infinity`/`NaN`). The F2 insertion-
    menu entry and `BUILTIN_FUNCTION_NAMES` completion entry for
    `normcdf` needed no changes — both already just insert/complete the
    bare name, the same convention every other multi-arg builtin here
    (`quantile`/`percentile`/`mod`/`gcd`/`choose`/`permute`) already
    uses regardless of its arg count.
  - Verified with a Node-level test (the evaluator functions copied
    verbatim out of the file, including `broadcastUnary`/`isQuantityValue`
    per this project's own "extract from the first real dependency"
    lesson): 1-arg form unchanged, 3-arg form with `mu=0,sigma=1`
    matches the 1-arg form exactly, `normcdf(10,10,2)=0.5` (x==mu is
    always the median), a range `x` broadcasts correctly (one result
    per element, confirmed element-wise against `normalCdfOf((xv-mu)/
    sigma)`), `sigma=0`/`sigma=-1` both throw the sigma guard, a
    quantity-valued `mu` or `sigma` both throw the dimensionless guard,
    and the 2-arg form throws a clear parse error. Live-verified
    separately in a real MathQuill field (headless Chromium over the
    DevTools Protocol — `claude-in-chrome` not connected in that
    environment) via `createPendingLine`/`convertToMath`/`insertChar`,
    confirming every one of the above through the real UI/evaluator
    path, not just the Node copy: `normcdf(0)=0.5`,
    `normcdf(0,0,1)=0.5`, `normcdf(10,10,2)=0.5`, `normcdf(0,0,0)` and
    `normcdf(0,0,-1)` both surface the visible `"⚠ normcdf: sigma must
    be a positive number"` widget, `normcdf(0,1)` surfaces `"⚠ normcdf
    expects 1 argument (x) or 3 (x, mu, sigma)"`, a range `r:=1…3` fed
    through `normcdf(r,1,2)` returned three distinct comma-separated
    values (not a single scalar or an error), and `q:=5kg` fed in as
    `mu` via `normcdf(0,q,1)` surfaced the dimensionless-guard error.
    `normpdf` itself untouched by any of this, per scope.
- **Common CAS functions from Mathcad/Maple/Wolfram, Phase 1 of 2** —
  `floor(x)`/`ceil(x)`/`round(x)`, `mod(a,b)`, `gcd(a,b)`/`lcm(a,b)`,
  `dot(A,B)`/`cross(A,B)`/`norm(A)`, and `identity(n)`, per the research
  already committed to `TODO.md` (web-grounded against PTC's own docs,
  not guessed, and scoped against this project's IP-respect rule to use
  generic terminology shared across all three systems rather than any
  one vendor's distinctive naming/branding).
  - **`round`/`mod` conventions, both deliberate departures from JS's
    own native operators** (consistent with this session's established
    practice of resolving — not leaving ambiguous — every convention
    choice): `round` is round-HALF-AWAY-FROM-ZERO (symmetric), not JS's
    `Math.round` (which rounds `.5` toward `+Infinity`, giving the
    surprising `Math.round(-2.5) = -2`); `mod` is TRUE mathematical
    modulo (result's sign matches the divisor), not JS's `%` (whose
    result's sign matches the dividend) — confirmed independently by
    the manager via real keystrokes: `round(-2.5)=-3`, `mod(-7,4)=1`.
  - **`gcd`/`lcm` turned out to collide with MathQuill's native
    `autoOperatorNames` table** — the one real finding of this phase.
    `gcd` auto-tokenizes to the real LaTeX macro `\gcd` (same tier as
    `\det`/`\sin` — `\gcd` is in fact a standard LaTeX math operator
    name, confirmed consistent with general LaTeX convention, not
    something MathQuill invented); `lcm` auto-tokenizes to the wrapped
    `\operatorname{lcm}` form (same tier as `sech`/`csch`). Both needed
    their own dispatch rather than the plain literal-substring match
    every other name in this phase uses. Confirmed independently by the
    manager via a visual tell beyond just `.latex()` readback:
    `gcd`/`lcm` render in upright roman font (MathQuill's signature for
    an auto-recognized operator name, same as `\sin`/`\det`/`min`/
    `max`), while `round`/`mod` (confirmed clean) render in italic —
    the same visual-confirmation technique used for `min`/`max` back in
    statistics Phase 1.
  - `floor`/`ceil`/`round` were specifically checked against MathQuill's
    OWN native `\lfloor`/`\rfloor`/`\lceil`/`\rceil` DELIMITER rendering
    (a different mechanism — typesetting an already-computed value, the
    same way `|x|` renders absolute value) before assuming they were
    clean — confirmed no collision with that either.
  - **`cross(A,B)`** returns a new 3×1 COLUMN matrix (not a row),
    matching `col()`'s own existing single-column convention — verified
    both by reading the code (`makeMatrix(r.map(v => [v]))`) and live:
    `cross([1;2;3], [4;5;6])` gave `[-3;6;-3]`, hand-checked correct
    against the standard cross-product formula.
  - New shared call-shape helper: `callScalarToMatrixFn()` for
    `identity(n)` — one plain scalar in, a brand-new matrix out, a
    shape distinct from every prior helper (`callBuiltin` is scalar-in/
    scalar-out, `callStatFn` is collection-in/scalar-out).
  - Verified independently by the manager, not just trusting the
    delegated report: read the full diff directly (confirmed the
    `gcdOf`/`lcmOf`/`crossOf`/`normOf`/`identityOf` formulas by hand),
    confirmed `bin/test` still 7/7 and the extracted script still
    `node --check`-clean, then independently re-verified live via
    `claude-in-chrome` with real keystrokes: `round(-2.5)=-3`,
    `mod(-7,4)=1`, `gcd(-12,18)=6`, `lcm(4,6)=12` (plus the upright-vs-
    italic rendering tell above), `dot([1;2;3],[4;5;6])=32`,
    `cross([1;2;3],[4;5;6])=[-3;6;-3]`, `norm([1;2;3])=3.741657`
    (= `sqrt(14)`), and `identity(3)` producing a correct real 3×3
    identity matrix.
  - **Phase 2** (`rank(M)`, `eigenvals(M)` — both need new numerical-
    algorithm machinery this project doesn't have yet) and everything
    flagged explicitly out of scope (Bessel/wavelet/Fourier/finance
    functions, curve fitting, differential-equation solvers, complex
    numbers, symbolic limits/series, general polynomial root-finding,
    matching Maple's/Mathematica's full symbolic-simplification depth)
    remain in `TODO.md`, not started.
- **Fixed: a variable's value read back wrong if its defining line was
  ever evaluated with `=` before being referenced** (the pre-existing
  bug found while verifying the text-field feature — full repro in
  `TODO.md`'s own prior entry, now removed since this is fixed).
  - **Why the "obvious" fix was wrong, and the fix that replaced it**:
    stripping everything after a definition's first top-level `=`
    would have silently broken a currently-correct case — the grammar
    genuinely allows a comparison as a definition's RHS (`y:=3=4`,
    giving `y=0`), since `evaluateLatex()`'s top-level entry point is
    the same comparison parser used everywhere. The actual fix
    (`stripStaleEvaluatedSuffix()`, next to `collectDefinitionFromLatex()`)
    only strips a trailing `=X` when `X` is PROVABLY the auto-appended
    result of evaluating what precedes it (exactly matches
    `formatNumber()` of that value) — never on suspicion alone. This
    correctly fixes the bug while leaving `y:=3=4` → `y=0` unchanged,
    independently confirmed by the manager via direct field
    construction (every real `=` keystroke triggers evaluation, so
    this legitimate case can only be constructed by bypassing the
    normal keydown path — confirmed `mathField.typedText(":=3=4")`
    after `y` produces exactly `"y:=3=4"`, and a later `y=` still gives
    `0`, not `3`).
  - **Found live, not anticipated at design time**: the manager's
    original design (a single strip-and-check pass) handles exactly one
    stale `"=<result>"` pair but breaks on a SECOND cascaded one
    (pressing `=` twice: `"5=5=5"` — splitting at the last `=` leaves
    an unstripped `"5=5"` prefix, which misreads as its own comparison).
    Fixed by recursing into the prefix FIRST (fully resolving its own
    staleness) before validating it — confirmed live up to 4 cascaded
    `=` presses on the same line, both for that line's own repeated
    display and for a later line referencing it.
  - **A second, related manifestation found during live-testing** (not
    in the original bug report): a RANGE/matrix/quantity-valued
    definition's `=` press leaves a bare DANGLING trailing `=` (its
    computed value lives in a separate DOM widget, never baked into the
    field's own latex) — re-parsing that later threw an error instead
    of silently giving a wrong number, but was the same root cause.
    Fixed by the same helper: an empty suffix after the last top-level
    `=` is unambiguous (no legitimate syntax has an empty comparison
    RHS) and always strips. Needed its own small deviation from the
    original design — a new `evaluateDefinitionRhs()` helper that tries
    `parseRangeDefinition()` before falling back to plain
    `evaluateLatex()`, since a bare `evaluateLatex()` call can't parse
    a range's own `\ldots` syntax at all and would always reject the
    validation step for that case.
  - **Program blocks**: a function-body program can never go stale this
    way at all (a pre-existing, unconditional guard already blocks `=`
    on every field inside one). A bare (non-function) program's own
    last statement CAN go stale on a repeated `=` press of itself
    (confirmed live) — fixed in `runStatement()`'s `"assign"` case,
    both the bare-expression and named-assignment branches.
  - **One more case fixed beyond the original ask**: the SAME staleness
    also made a line's own REPEATED `=` press show the wrong value for
    *itself* (`evaluateAndAppend()`/`evaluateAndAppendInline()` never
    went through `collectDefinitionFromLatex()` at all — they
    re-evaluate the line's own expression directly). Fixed with the
    same helper at both call sites; a no-op on the ordinary first press.
  - **One deliberate, accepted gap, not silently papered over**:
    `y:=3=3` typed directly (an intentional, self-referential,
    always-true tautological comparison) is misread as `y=3` instead of
    `y=1`, because the self-verification coincidentally matches when
    both sides of a hand-typed comparison happen to be numerically
    identical. Accepted: nobody meaningfully writes a pointless
    self-comparison like this, and the alternative (a much narrower fix
    that misses the overwhelmingly common real bug) is strictly worse.
  - Verified independently by the manager, not just trusting the
    delegated report: read the full diff directly (confirmed the
    recursive-strip logic and the bracket-depth-tracking helper by
    hand-tracing `"5=5=5"` and `"3=4"` through it), confirmed `bin/test`
    still 7/7 and the extracted script still `node --check`-clean, then
    live-verified via `claude-in-chrome`: `x:=5` cascaded 3 extra `=`
    presses (`x:=5=5=5=5`), a later `x+1=` correctly gives `6`; and the
    `y:=3=4` legitimate-comparison case, constructed via direct field
    manipulation to bypass the real-keystroke `=`-interception, still
    correctly gives `y=0` afterward.
  - This was the `frontend` subagent's last task before the new
    `debugger` subagent (see below) existed — a future bug of this
    shape routes there instead.
- **`README.md` sync pass, 2026-11-29** — user-requested full audit of
  every `.md` file against actual shipped state, following this
  project's own `livesheet-manage-project` skill guidance that
  `README.md` drifts silently and needs its own deliberate check, not
  just `TODO.md`/`PROGRESS.md`'s own reliably-updated upkeep. Found
  three real user-facing features that had shipped and were verified
  in this file but never made it into `README.md` at all:
  - The entire **F1 in-app help overlay** feature (shipped 2026-11-26,
    redesigned 2026-11-29 — see the entry above) — not mentioned
    anywhere, including missing from the Shortcuts table (`F1`/`Esc`
    weren't listed at all).
  - **Inline code-completion** for built-in function names (shipped
    2026-11-24, see the entry above) — same gap, zero mentions.
  - `sum(A)` (shipped 2026-11-29) and the entire `normpdf(x)`/
    `normcdf(x)` standard-normal-distribution feature (shipped
    2026-11-29) — both missing from the statistics list/math-fields
    section despite being fully shipped and verified above.
  All four added to `README.md` in the same style/density as the
  surrounding prose (no new section structure invented). Everything
  else in `README.md` was cross-checked against this file's "Done"
  list feature-by-feature and found already current — no other gaps
  found this pass.
- **Added a `debugger` subagent** (`.claude/agents/debugger.md`),
  project tooling rather than a notebook feature. `frontend`/`backend`
  each own one domain and build new things in it; a bug's root cause
  isn't known in advance (it could live in either `src/notebook.html`
  or the native Qt/QML shell), and diagnosing it is itself specialist
  work the manager shouldn't pre-resolve before delegating, unlike a
  feature's product decisions. `debugger` does the full reproduce →
  diagnose → fix → verify cycle across both domains, equipped with
  `livesheet-live-verify`/`livesheet-extend-evaluator`/
  `livesheet-add-ui-feature`/`livesheet-backend-gotchas`/
  `diagnose-crash`, and is explicitly instructed on the discipline that
  mattered most in the `=`-readback bug above: before landing an
  "obvious" fix, check whether it silently breaks some other currently-
  correct adjacent case. `CLAUDE.md`'s routing rules and lessons-learned
  ritual were updated to include it alongside `frontend`/`backend`.
- **Common CAS functions from Mathcad/Maple/Wolfram, Phase 2 of 2** —
  `rank(A)` and `eigenvals(A)`, completing the Phase 1/2 split
  `TODO.md` laid out. This is the first iterative numerical algorithm
  in the codebase (`solve`/`inverse` are direct, finite Gauss-Jordan
  methods) — scoped carefully given that.
  - **`rank(A)`**: row-echelon reduction (NOT built on the shared
    `gaussJordanEliminate()`, which is square-only and throws on a
    singular matrix — wrong for rank, where a rank-deficient input is
    the normal case to handle, not an error). Accepts non-square
    matrices too, since rank is defined for any shape. Reuses the same
    plain absolute `1e-12` "effectively zero" tolerance `determinantOf()`/
    `gaussJordanEliminate()` already use elsewhere, for consistency
    with established precedent rather than inventing a new scale-
    relative scheme.
  - **`eigenvals(A)`**: **deliberately restricted to symmetric matrices
    only in v1** — a real, considered scope decision the manager made
    before delegating, not left open for the implementer to guess at.
    A non-symmetric real matrix can have genuinely complex eigenvalues
    (e.g. a plain 2D rotation matrix), which would collide with this
    project's standing, deliberate exclusion of complex numbers
    everywhere else in the grammar; a symmetric matrix is mathematically
    guaranteed only real eigenvalues, so this scope sidesteps that
    conflict entirely rather than working around it. Implemented via
    the classical (cyclic) Jacobi eigenvalue algorithm — the standard,
    centuries-old linear-algebra method, not any vendor's proprietary
    expression, consistent with this project's IP-respect rule. Returns
    a new column matrix sorted largest-first, matching Mathcad's own
    documented convention (confirmed via this session's earlier
    research, not assumed).
  - Neither name collides with MathQuill's `autoOperatorNames` table
    (unlike `min`/`max`/`det`/`gcd`/`lcm` earlier this session) — both
    use the same literal-substring-gated-on-`"("` dispatch `trace`
    already does, via the identical `callMatrixFn()` single-matrix-
    argument helper `trace`/`det` already share.
  - Verified independently by the manager, not just trusting the
    delegated report: hand-traced `rankOf()`'s elimination by hand
    against a known rank-deficient matrix, and hand-traced the Jacobi
    rotation formulas against the classic `[[2,1],[1,2]]` → eigenvalues
    `3,1` textbook example (confirmed against the standard, published
    linear-algebra formulas, not just trusting the agent's own math),
    confirmed `bin/test` still 7/7 and the extracted script still
    `node --check`-clean, then live-verified via `claude-in-chrome`
    with real keystrokes: `eigenvals(B)` for `B:=[[2,1],[1,2]]` gives
    the column matrix `[3,1]`; `rank(B)=2` (full rank); `rank(C)=1` for
    the rank-deficient `C:=[[1,2],[2,4]]`; and `eigenvals(D)=` for the
    non-symmetric `D:=[[1,2],[3,4]]` correctly threw and left the line
    un-evaluated, with no result appended.
  - This closes out the entire common-CAS-functions backlog item —
    nothing from it remains open in `TODO.md` except the always-out-of-
    scope items (Bessel/wavelet/Fourier/finance functions, curve
    fitting, differential-equation solvers, complex numbers, symbolic
    limits/series, general polynomial root-finding, matching Maple's/
    Mathematica's full symbolic-simplification depth), which were never
    phased work to begin with.

- **2026-12-02 — Fixed 4 regressions ultrareview caught in that same
  day's visible-error-feedback feature (commit bbd9978).** An
  `/ultrareview` of that commit flagged 3 real bugs plus 1 nit, all
  delegated to the `debugger` subagent to fix and independently
  re-verified by the manager afterward (not just trusting the report):
  - **Range-variable `"="` wrongly showed a parse error.** A valid
    range definition's `"="` press (`i:=1\ldots10=`) always threw
    inside plain `evaluateLatex()` (it has no `\ldots` case) — by
    design, previously swallowed silently so the line just kept its
    bare `"="`. Once `appendErrorResult()` was wired into that same
    catch, that *expected* throw started showing as a bogus
    `"⚠ unexpected token..."` on perfectly valid input. Fixed by
    checking `parseRangeDefinition(exprLatex, ...)` for a non-null
    (proven-valid) range BEFORE the `evaluateLatex()` call, in both
    `evaluateAndAppend()` and `evaluateAndAppendInline()`, and
    returning early with no widget in that case — mirroring the check
    `collectDefinitionFromLatex()` already does. A genuinely malformed
    range (undefined bound, bad step, quantity bounds, too long) still
    throws through `parseRangeDefinition()` itself and correctly shows
    a real error now, which it never did before — a legitimate
    improvement, not suppressed.
  - **Program-block result widgets never cleared on edit.** This
    closes the `TODO.md` "Known rough edges" note about
    `createProgramField()`'s `edit` handler never clearing a stale
    `resultMatrixEl` — fixed for real this time, and for ALL FOUR
    result-widget types (matrix/formula/quantity/error), not just the
    error case the regression report named, using the identical clear-
    all-four pattern `convertToMath()`'s own `edit` handler already
    uses for an ordinary math line. The `TODO.md` note is now removed
    entirely rather than reworded, since nothing about it remains open.
  - **Bare program block with a quantity result wrongly showed
    "⚠ not finite".** `evaluateProgramAndAppend()` only special-cased
    `isMatrixValue(result)` before falling through to
    `formatNumber(result)`, which throws on a non-number — so a
    program block whose last statement is a unit-bearing quantity
    (`5 kg`, or `m*g` for a quantity variable `m`) hit that throw and,
    once errors became visible, showed a wrong diagnosis on genuinely
    valid output. Fixed by adding the missing `isQuantityValue(result)
    -> appendQuantityResult(progLine, result)` branch, mirroring
    `evaluateAndAppend()`'s own dispatch exactly.
  - **Stale comments** describing the old silent-failure behavior
    (`evaluateAndAppend()`'s header, and the `stripStaleEvaluatedSuffix()`
    comment near the range-definition logic) updated to describe the
    current, correct mechanism.
  - The debugger subagent also checked every other previously-silent
    `appendErrorResult`/`appendErrorResultInline` call site (the
    derivative/integral triggers) for the same class of regression and
    found none — those two have no analogous "legitimate but
    undisplayable" case the way ranges do, since the trigger match
    itself already gates them to syntax that's supposed to produce a
    symbolic result.
  - One related, pre-existing, NOT-newly-broken gap surfaced during
    investigation and deliberately left alone: a program block's own
    `for`-loop collection field or an inline `\ldots` range literal
    inside a program statement was never wired to
    `parseRangeDefinition()` either (`runStatement()`'s "for"/"assign"
    cases call plain `evaluateLatex()` unconditionally) — this is the
    same `TODO.md` "Known rough edges" limitation about a `for`'s
    collection field only accepting an already-defined range variable,
    not a new bug; it just failed silently before this session's
    feature and visibly (correctly) now.
  - Independently re-verified by the manager (fresh headless Chromium
    + a from-scratch CDP script, not reusing the subagent's own test):
    `i:=1\ldots10=` → no error widget (was the bogus parse error
    before the fix); a malformed range with an undefined bound
    (`j:=1\ldots z=`) → real `"⚠ undefined variable z"`; plain scalar
    def-and-show (`x:=5=`) unaffected (`x:=5=5`); a program block with
    an undefined-variable statement → `"="` → `"⚠ undefined variable
    u"` widget appears → editing the field clears it immediately
    (before even re-evaluating); a fabricated stale matrix-result
    widget on a program block also cleared on edit; a bare program
    block whose statement is `5kg` → `"="` → clean `5.000kg` quantity
    widget, zero error; a plain-scalar program (`3+4=`) still gives
    `3+4=7`. `bin/build`/`bin/test` both still clean (7/7).

- **2026-12-02 — Matrix cells may now hold a unit-bearing quantity
  (e.g. `5kg`), with matrix arithmetic correctly combining units
  per-cell.** User-reported: multiplying a variable-cell matrix by a
  scalar worked fine for a plain dimensionless variable, but adding
  units to that variable (`k:=5kg` instead of `k:=5`) turned the
  reference into a misleading `"⚠ undefined variable M"` — nothing
  was actually undefined; a matrix cell evaluating to a quantity has
  always thrown `"a matrix cell cannot hold a unit-bearing quantity"`
  inside `collectDefinitions()`'s matrix-building try/catch (a
  deliberate v1 exclusion, documented at the time), and that specific,
  informative error was silently swallowed by the SAME blanket catch
  that skips genuinely malformed matrices — so the matrix never got
  defined at all. Worse: if the matrix happened to be named after a
  builtin unit letter (`A`, `C`, `N`, `T`, ...), there was no error at
  all — the reference silently resolved to the builtin unit instead of
  the matrix, computing a plausible-looking but completely wrong
  answer (confirmed live: a matrix named `A` with quantity cells made
  `A*2=` silently show `"2.000A"`, using the builtin Ampere constant).
  - The manager presented this as a genuine product fork via
    `AskUserQuestion` — add real support for quantities in matrix
    cells (bigger, needs design), or just fix the misleading error for
    now, leaving units-in-matrices unsupported — and the user chose
    the full feature.
  - Implemented by `frontend`, with the design scoped by the manager
    first: removed the quantity-in-cell exclusion in
    `collectDefinitions()` and the blanket quantity rejection at the
    top of `broadcast()`'s matrix branch; routed every per-cell
    arithmetic op (scalar×matrix, matrix×matrix's row-dot-column,
    matrix÷scalar, matrix±matrix) through the existing
    `quantityBroadcast(a, b, op, opName)` helper (already used for
    plain scalar quantity arithmetic) instead of a raw JS operator —
    it already handles quantity+quantity (dims must match), quantity+
    number (throws — no sensible meaning), and number+number
    (collapses back to a plain number via `collapseIfDimensionless()`),
    so it's a safe drop-in regardless of what a given cell holds. The
    matrix×matrix dot-product sum had to seed its running total from
    the FIRST term itself rather than a plain `0` accumulator —
    `quantityBroadcast(0, quantityTerm, add, "+")` would otherwise
    wrongly throw the "plain number + quantity" error the instant any
    term carries units.
  - **Bug found and fixed along the way (not newly introduced by this
    feature, but only reachable once it shipped):**
    `quantityBroadcast()`'s `+`/`-` branch was
    `if (!aIsQ || !bIsQ) throw ...`, which throws whenever EITHER side
    isn't a quantity — including when NEITHER is. This was
    unreachable before (`broadcast()` only ever called
    `quantityBroadcast()` when at least one operand was already known
    to be a quantity), but matrix±matrix now calls it unconditionally
    per cell pair, so a plain-number-only matrix addition would have
    broken. Fixed to `if (aIsQ !== bIsQ) throw ...` (XOR — throw only
    when exactly one side is a quantity), verified behaviorally
    identical for both previously-reachable cases.
  - Matrix result display (`buildMatrixResultEl()`) now renders a
    quantity cell with the same number+unit-suffix structure
    `buildQuantityResultEl()` already uses for a whole-line result
    (the shared label/displayValue logic was factored out into
    `quantityDisplayParts()`), instead of calling `formatNumber()` on
    a quantity object (which throws "not finite" — the same bug class
    as the program-block quantity fix earlier the same day).
  - `det`/`trace`/`rank`/`inverse`/`eigenvals` deliberately still
    reject a matrix with unit-bearing cells — each does raw numeric
    elimination (`Math.abs`, `*=`, `-=`, `/`) that would silently
    produce NaN/garbage on a quantity object, not a dims-aware
    rewrite (determinant/inverse/eigenvalues of a unit-bearing matrix
    is a real, much bigger question — e.g. what unit does a 3×3
    determinant of mixed-unit cells even have — deliberately left
    unscoped, not assumed in). Each now throws a clear, named
    `"<fn>: a matrix with unit-bearing cells is not supported"` error
    upfront instead. `^T` (transpose) needed no change — it only
    reorders cells, never computes on them.
  - Independently re-verified by the manager (fresh browser tab, a
    from-scratch script, not reusing the subagent's own test):
    `M:=[[k,-k],[-k,k]]` for `k:=5kg`, `M*2=` → correct matrix result,
    each cell `±10.00kg`; `N:=[[k,k],[k,k]]`, `M+N=` → correct
    (`10.00kg`, `0kg`, `0kg`, `10.00kg` — the zero cell still
    correctly unit-tagged, not a bare `0`); a mismatched-units matrix
    addition (mass cells + length cells) → real
    `"⚠ cannot add/subtract quantities with different units"` error;
    `det(M)`/`trace(M)`/`rank(M)` on the quantity matrix → each shows
    the new clear rejection; the same three on a plain-number matrix
    `P` → unaffected (`det(P)=-2`, `trace(P)=5`, `rank(P)=2`); `M^T=`
    → correct transposed quantity matrix, not rejected; full
    plain-number regression on `P`/`Q` (scalar×, matrix×, `+`, `-`,
    `/scalar`, `^T`) → all unchanged from before this feature.
    `bin/build`/`bin/test` both clean (7/7).

- **2026-12-03 — Fixed `End`/`Home` not reaching the real end/start of
  a line.** User-reported. The manager's upfront framing ("no
  `End`/`Home` handling exists anywhere, so it just falls through to
  whatever the default does") turned out to name the right absence
  but the wrong mechanism, and almost led to a false "not
  reproducible" conclusion: a flat line with no nested structure
  (`1+2+3+4+5`) already worked correctly with zero changes.
  - Root cause, confirmed live by the `debugger` subagent (not
    guessed): MathQuill's own built-in plain `"End"`/`"Home"` keystroke
    handling resolves to `cursor.insAtRightEnd(i.parent)`/
    `insAtLeftEnd(i.parent)` (confirmed by reading
    `src/mathquill/mathquill.min.js`'s own `keystroke()` switch) — the
    cursor's IMMEDIATE parent block, not the field's true outermost
    root. For a flat expression those are the same block, which is
    why the simple case looked fine; the bug only appears once the
    cursor is inside ANY nested sub-block (a fraction's numerator/
    denominator, a sqrt's radicand, an exponent, ...) — i.e. most real
    formulas. Reproduced: typing `1+23/4+5`, moving into the
    fraction's numerator, pressing End landed right after the "3"
    (still inside the fraction), not after the "5" at the true end of
    the line.
  - Side-finding that shaped the fix's scope: `Ctrl-End`/`Ctrl-Home`
    are ALREADY bound (in MathQuill itself) to
    `cursor.insAtRightEnd(n.root)`/`insAtLeftEnd(n.root)` — the true
    root — so MathQuill's own convention is "plain End/Home = current
    sub-block, Ctrl+End/Home = whole field." Confirmed correct,
    existing behavior, not a second bug to fix.
  - Fix: a new guarded block in the document-level capture-phase
    `keydown` listener. On a bare (no modifiers) `End`/`Home`, resolves
    the actual field under the cursor via the existing
    `resolveMathField()` helper (already shared by Greek-letter
    insertion/the integral trigger/inline code-completion — covers a
    plain math/graph-line field, a matrix cell, a program field, and a
    text-field line's embedded math region with zero per-line-type
    special-casing needed), then calls its own `.moveToRightEnd()`/
    `.moveToLeftEnd()` (MathQuill's public API, already used elsewhere
    in this file) instead of letting the default handler run.
    `moveToDirEnd()` targets `this.__controller.root` — the field's
    true outermost block — which is the whole fix. `Ctrl`/`Shift`/`Alt`
    modifiers are explicitly excluded from the guard, so
    `Ctrl-End`/`Ctrl-Home`/`Shift-End`/`Shift-Home` fall through to
    MathQuill's own unmodified handling (correct for the Ctrl variants
    per the finding above; `Shift-End`/`Shift-Home` selection keeps the
    same sub-block-scoped behavior as before — nobody reported that,
    and it's flagged as a known, deliberately out-of-scope follow-up
    rather than silently left undocumented).
  - Deliberately scoped to ONE field/cell's own content — a matrix
    cell's or text-field segment's End/Home reaches only that cell's/
    segment's own true end/start, never jumps to another cell/segment
    (the spreadsheet convention: End moves within the current cell,
    moving BETWEEN cells is Tab's job, already handled elsewhere).
  - Independently re-verified by the manager (fresh browser tab, a
    from-scratch script dispatching a genuine synthetic
    `KeyboardEvent("keydown", {key:"End"|"Home"})` on the focused
    MathQuill textarea — valid for this fix specifically, since it
    repositions the cursor via explicit JS calls rather than relying
    on the browser's native default action): on a plain math line
    with the cursor moved into a fraction's numerator, End correctly
    placed a typed marker at the line's true end (`...+59`, not stuck
    in the fraction); Home correctly placed it at the line's true
    start (`91+...`). Same End test repeated on a matrix cell
    containing an identical nested-fraction expression — the marker
    landed at that cell's own true end, confirming the per-cell/
    per-segment scoping. (A heading-line native-contenteditable
    regression check was left to the subagent's own live verification
    — a synthetic `dispatchEvent` doesn't trigger a browser's native
    caret-movement default action for an untrusted event, so the
    manager's own attempt at that specific check was inconclusive by
    construction, not a finding; that code path is untouched by this
    fix regardless.) `bin/build`/`bin/test` both clean (7/7), `node
    --check` on the extracted script clean.

- **2026-12-03 — Added multi-line selection and `Ctrl+C`-to-system-
  clipboard copy.** User-reported: "for debugging i cant copy multiple
  items in livesheet can you make it do so?" Scoped via two
  `AskUserQuestion` rounds before delegating: (1) whole lines, not
  matrix cells; (2) copy-OUT only, for pasting into a bug report/chat
  — no paste-back-in/reconstruction into the document needed, which
  substantially shrank the feature (no clipboard-format round-trip
  design, no per-line-type deserialization).
  - Frontend half (`frontend` subagent), all in `src/notebook.html`:
    - `Shift+ArrowDown`/`Shift+ArrowUp` (no other modifiers) start/
      extend a selection of whole consecutive lines — `lineSelection =
      {anchorIdx, focusIdx}` (indices into `lines`), checked early in
      the document-level capture-phase `keydown` listener, before the
      matrix-cell block's own plain-ArrowUp/Down row-navigation and
      before the completion dropdown's arrow handling, so neither is
      affected when Shift isn't held.
    - A new `.line-selected` CSS class (a background tint via a new
      `--selection-bg` custom property, same explicit-light-value/
      separate-dark-fallback split `--error` already uses) highlights
      every selected line's own container.
    - Selection clears eagerly: one blanket check at the very top of
      the keydown listener clears on any keystroke except the extend
      gesture itself and a `Ctrl+C` with 2+ lines selected; a
      `focusin` listener clears on any real focus change (click, Tab,
      Enter/Backspace stepping to a different line, ...) — this works
      because extending the selection deliberately never calls
      `.focus()` on anything itself, so the only way `focusin` fires
      while a selection is active is some other, selection-ending
      interaction.
    - `Ctrl+C` is otherwise left completely alone (native per-field
      copy, per this file's existing a/c/v/x convention); only
      intercepted when 2+ lines are selected, in which case it builds
      the clipboard text via a new `lineToDocEntry(line)` — factored
      out of `collectDocument()` (used for LaTeX/PDF export), which is
      now just `lines.map(lineToDocEntry)` with zero behavior change —
      applied to the selected range and joined with `"\n"`, then
      written via `navigator.clipboard.writeText(...)`. Reusing
      `collectDocument()`'s own per-line-type dispatch (math/matrix/
      program/graph/heading/text) instead of inventing a second
      serialization was the manager's own scoping call before
      delegating.
    - **Pre-existing bug found and fixed along the way (not newly
      introduced, but required for the feature to work on every line
      type):** `buildMatrixContainer()` and `convertToGraph()` each
      swap in a brand-new top-level container via
      `line.el.replaceWith(container); line.el = container;` but,
      unlike every other converter that does this
      (`createPendingLine()`/`buildProgramContainer()`/
      `convertToText()`/`revertTextToPending()`), never stamped
      `container._line = line`. Invisible until now because nothing
      before this feature ever resolved "which line" via the generic
      `.closest(".line")._line` pattern (everything else used a
      narrower, already-correctly-stamped selector). Symptom:
      `Shift+ArrowDown` with focus inside a matrix cell or a graph's
      expression field silently did nothing. Fixed with one line in
      each function.
  - Backend half (`backend` subagent): `navigator.clipboard.writeText()`
    hung forever (never resolved or rejected) when run inside the real
    compiled app, even though the exact same call worked fine in plain
    headless Chromium. Root cause: `src/Main.qml`'s `WebEngineView` had
    no `onPermissionRequested` handler at all — a regular browser tab
    auto-grants clipboard-write for a synchronous, user-gesture-
    triggered call with no prompt, but this embedded view doesn't, and
    with nothing to ever answer the permission request, the promise
    just hangs instead of rejecting. Fixed with a 14-line addition to
    `Main.qml`'s `WebEngineView`:
    ```qml
    onPermissionRequested: function (permissionRequest) {
        if (permissionRequest.permissionType === WebEnginePermission.PermissionType.ClipboardReadWrite)
            permissionRequest.grant()
    }
    ```
    No origin check needed — the view only ever loads the app's own
    bundled `qrc:/notebook.html`, never third-party content. No
    `notebook.html` changes needed once this was in place; the
    existing `navigator.clipboard.writeText(selClipText)` call started
    working as-is. This is the kind of platform-specific gap that only
    shows up against the REAL compiled app, not headless/automated
    Chromium — both subagents verified against `build/livesheet` via
    `QTWEBENGINE_REMOTE_DEBUGGING`, not just a served copy of `src/`.
  - Independently re-verified by the manager (fresh browser tab for
    the frontend half; the manager's own separate CDP script against a
    freshly-launched `build/livesheet` instance, not reusing either
    subagent's own script, for the backend half):
    - Selection extend/shrink/clamp-at-document-edges confirmed from a
      math line, a matrix cell, and a graph's expression field (the
      matrix/graph cases specifically exercising the `_line`-stamping
      fix). Matrix cell's own plain (no Shift) `ArrowDown` row
      navigation confirmed still works and does NOT activate line
      selection. `Escape` and a real focus change both confirmed to
      clear the selection and its highlight.
    - `Ctrl+C` with exactly 2 lines selected (one math line, one named
      matrix) correctly built a 2-line joined string containing the
      math line's LaTeX and the matrix's `\begin{bmatrix}...` LaTeX,
      correctly excluding an adjacent heading line outside the
      selection.
    - Against the real compiled app: launched `build/livesheet` with
      its own fresh `QTWEBENGINE_REMOTE_DEBUGGING` port, created two
      real lines via the app's own live globals, drove a real
      `Shift+ArrowDown`-equivalent selection and a real `Ctrl+C`-
      equivalent keydown via CDP, then confirmed via `wl-paste
      --list-types`/`wl-paste` that the real OS/Wayland clipboard
      actually received the two selected lines' text joined by `\n`
      (previously held an unrelated `image/png`) — not just that the
      JS promise resolved. Killed the test instance afterward.
    - `bin/build`/`bin/test` clean (7/7) after both halves.

- **2026-12-03 — Fixed the multi-line copy feature above: the OS
  clipboard sometimes never actually received the copied text.**
  User-reported, live: selecting `K:=5`/`u:=3`/`F:=K\cdot u` and
  pressing `Ctrl+C` left the clipboard holding stale/garbled content
  instead of those three lines.
  - Root cause, confirmed by the `debugger` subagent (not what the bug
    report's own framing guessed): the permission-grant fix shipped
    earlier the same day made `navigator.clipboard.writeText()`
    *resolve its Promise successfully* inside the embedded QtWebEngine
    view, but the write itself does not reliably reach the real
    OS/Wayland clipboard under this app's native-Wayland-window +
    embedded-Chromium combination — confirmed via `wl-paste` showing
    nothing (or stale content) right after an apparently-successful
    write, via both a synthetic CDP keydown and a genuine physical
    `wtype` keypress with the window verifiably OS-focused throughout.
    A control test copying from an ordinary desktop Chromium window in
    the same session round-tripped correctly, ruling out a blanket
    Wayland-clipboard problem in this environment — it's specific to
    QtWebEngine's web Clipboard API here. (This also explains why the
    manager's own independent verification right after the permission-
    grant fix appeared to succeed: that single check most likely won a
    timing race that the user's real usage, and the debugger's more
    thorough repeated testing, didn't — i.e. the old approach was
    flaky, not reliably broken, which is worse than a clean failure
    and exactly why a synchronous native call is the right fix rather
    than trying to work around a racy async one.)
  - Fix: routed the write through Qt's own `QClipboard` instead of the
    web Clipboard API. New `Backend::setClipboardText(text)`
    (`src/backend.h`/`.cpp`, `Q_INVOKABLE`, calls
    `QGuiApplication::clipboard()->setText(text)`); `Main.qml` gained a
    `"livesheet:copy"` case in `onNavigationRequested` mirroring the
    existing `exportLatex`/`exportPdf` pattern
    (`preview.runJavaScript("window.__pendingClipboardText || ''",
    function(text){ backend.setClipboardText(text) })`); the Ctrl+C
    override in `notebook.html` now does `window.__pendingClipboardText
    = selClipText; window.location.href = "livesheet:copy";` instead of
    calling `navigator.clipboard.writeText()` directly. The
    `onPermissionRequested` grant from the earlier fix was kept
    (harmless now, and a safety net against a hang if any future code
    ever calls `navigator.clipboard.*` directly) rather than removed.
  - Independently re-verified by the manager, deliberately with
    genuine OS-level input rather than just CDP (since the bug was
    specifically about whether a write reaches the real OS clipboard,
    not just the page's own JS state): launched a fresh
    `build/livesheet` instance, seeded the clipboard with a known
    sentinel value, built two lines via CDP, then focused the window
    for real (`wtype` Alt+Tab, confirmed via `hyprctl activewindow`
    immediately before each keystroke) and sent genuine physical
    `Shift+ArrowDown` and `Ctrl+C` via `wtype` — `wl-paste` afterward
    showed exactly the two lines' content, not the sentinel. (First
    attempt in this same session had a test-script bug of the
    manager's own making — focused the top line and pressed
    `Shift+ArrowUp`, which has nothing above it to extend into, so no
    selection ever formed; corrected to `Shift+ArrowDown` and re-ran
    before drawing any conclusion.) `bin/build`/`bin/test` clean (7/7).

- **2026-12-03 — Investigated a second user report ("calculating with
  variables declared outside of the matrix and then put in the
  matrix" doesn't work) — not a bug.** The `debugger` subagent could
  not reproduce any problem with the reachable version of this
  scenario (`k:=100*kN/m`, a single-letter-named matrix `K:=[k,-k;-k,k]`
  built via the real matrix widget with bare-reference cells) —
  confirmed correct end-to-end, including the exact case the
  2026-12-02 quantity-in-matrix-cells fix was meant to cover. Along
  the way it discovered the user's actual input used a two-letter
  name (`KA`), which **cannot be created at all** through the real
  UI: `matchIdentifierAt()`/`parseDefinitionLHS()` are hard-limited,
  project-wide, to a single Latin letter or single Greek command token
  (already documented at their own definitions and in README.md) —
  confirmed live that typing `KA:=` never triggers the matrix-entry
  widget (`parseDefinitionLHS("KA:=")` returns `{name:"K", rest:"A:="}`,
  so the `[` gate's `rest === ":="` check never fires). The user
  confirmed this matches what they actually typed. This is a known,
  pre-existing, project-wide limitation (single-letter names only),
  not a quantity/matrix-specific bug — see the `TODO.md` entry queued
  from this if the user wants multi-letter names supported.

- **2026-12-04 — Shipped `PageUp`/`PageDown` line navigation.**
  User-reported 2026-12-02; design pass by the manager 2026-12-04
  found this converges to standard editor behavior with no real
  product ambiguity (no `AskUserQuestion` needed) — `#notebook`/
  `html, body` have no custom scroll container, so `window.scrollBy()`
  against the native document scroll is the whole mechanism.
  - Implementation (`frontend`): a new block in the document-level
    capture-phase `keydown` listener, matching only the bare key (no
    modifiers — `Shift+PageUp/PageDown` deliberately left unclaimed).
    Scrolls by `Math.round(window.innerHeight * 0.85)` (85% of a
    screenful, leaving a visual-continuity sliver between pages), then
    finds whichever line's `.el.getBoundingClientRect().top` is
    nearest the reference offset `40` (`#notebook`'s own top padding)
    and calls the existing generic `focusLine()` on it — the same
    "resolve which whole line" approach the multi-line-selection
    feature established, so it works identically whether focus was in
    a plain math line, a matrix cell, a graph's expression field, or a
    program-block statement. Clamping at both document edges falls out
    for free from `window.scrollBy()`'s own native clamp — no explicit
    boundary code needed. Clearing an active multi-line selection also
    needed zero new code: PageUp/PageDown simply aren't in the existing
    eager-clear check's exceptions, so a plain press clears any
    selection through that pre-existing mechanism.
  - Independently re-verified by the manager (fresh browser tab, own
    script, not reusing the subagent's): built a 40-line document,
    confirmed repeated `PageDown` correctly clamps and stabilizes at
    the bottom (double-checked the "nearest line" math directly —
    line 19 really was closer to the top-reference offset than line
    18 or 20, 8.8px vs 30px/48px distance); confirmed `PageUp` clamps
    back at line 0; confirmed a 2-line `Shift+ArrowDown` selection is
    cleared by a plain `PageDown`; confirmed plain `ArrowDown` inside a
    matrix cell still does row-navigation, unaffected; confirmed
    `PageDown` from inside a matrix cell correctly resolved focus and
    attempted to scroll (landed on the same already-clamped value,
    since the document was already at its scroll maximum at that
    point — not a bug, the correct clamped result, double-checked
    against `scrollHeight`/`innerHeight` directly). `bin/build`/
    `bin/test` clean (7/7).

- **2026-12-04 — Shipped multi-letter names via subscript (`K_A`,
  `F_1`, `v_\beta`), per the design the manager scoped and the user
  approved the same day** (see `TODO.md`'s now-removed entry for the
  full rejection-of-bare-concatenation rationale). Implementation
  (`frontend`), entirely in `src/notebook.html`, zero deviations from
  the mandated design:
  - New shared helper `matchCompoundSubscriptAt(str, pos)` (right
    after `matchIdentifierAt()`): recognizes the subscript half of a
    compound name — a bare single character or `{...}`-braced group
    (confirmed empirically this matches the exact same MathQuill
    bracing rule the pre-existing `M_{i,j}` indexing comment already
    documented), validated as EXACTLY one `matchIdentifierAt()` token
    or a plain non-negative integer; anything else (nested subscript,
    multi-letter word like `K_max` — which MathQuill itself
    auto-tokenizes to `K_{\max}` — a comma pair) returns null, falling
    through to whatever already happens today.
  - `parseDefinitionLHS()` calls this right after the base identifier
    and folds a match into `name` as one combined string key (`"K_A"`)
    — the ONLY change needed at any definition site: all 5 real call
    sites (the `[` matrix-naming trigger, the `{` function-signature
    trigger, both `"="` stale-suffix-stripping sites, and
    `collectDefinitionFromLatex` itself) already treat `name` as an
    opaque string and needed zero changes of their own.
  - `parseAtom()`'s identifier-resolution tries `ident + "_" +
    subscript` immediately after matching `ident` (before the
    function-call check, so a compound function name like `f_1(x)` is
    caught too), but only commits if that combined string is ALREADY a
    registered key in `vars`/`funcs` — this is the entire
    zero-regression mechanism: nothing before this feature ever
    produces such a registry entry, so every pre-existing document
    falls straight through to the unchanged `M_{i,j}`/`M_i` indexing
    logic. Compound-name registration wins when both could apply (the
    documented, intentional resolution order).
  - Applies uniformly to variables, matrices, and function definitions
    (`f_1(x):=...`), per spec. Compound names are flat, unrelated keys
    in the same namespace single-letter names already use — no
    hierarchical relationship to the base letter.
  - **Minor, cosmetic gap found, not fixed** (flagged by `frontend`,
    left for a follow-up): a compound name's own `:=` label in a named
    matrix/function-signature line is plain `textContent`, not
    MathQuill-rendered, so it displays literally as `"K_B"` (no real
    subscript glyph) even though the same name renders correctly with
    a subscript everywhere else (a plain reference, an evaluated `=`
    result). Same root cause as the Phase-2 units `UNIT_LABEL_DISPLAY`
    gap from an earlier session — a string reused both as a matching
    key and as literal display text. Never affects evaluation.
  - Independently re-verified by the manager (fresh browser tab, own
    script): `K_A:=5` then `K_A*2=` → `10`; `F_1:=10`, `F_2:=20`,
    `F_1+F_2=` → `30`; `f_1(x):=x+1` then `f_1(2)=` → `3`; a plain
    single-letter function `g(x):=2x` then `g(5)=` → `10` (unaffected);
    a pre-existing named matrix `M` with `M_{1,2}=` → `2` (indexing
    regression, unaffected); `x:=3`, `y:=4`, `xy=` → `12` (implicit
    multiplication of adjacent single-letter variables, completely
    unaffected — the one correctness property this whole feature
    depends on never breaking). `bin/build`/`bin/test` clean (7/7).

- **2026-12-04 — Process note: two `frontend` delegations ran
  concurrently on `src/notebook.html`** (the two items above) with no
  conflict — each touched a different, non-overlapping region of the
  file (evaluator/parsing grammar for compound names vs. the
  document-level keydown listener for PageUp/PageDown), and both were
  explicitly briefed on the other's concurrent presence (re-read the
  file fresh, use targeted edits, don't touch or "clean up" the other's
  unfamiliar changes). Worth remembering as a viable pattern when two
  queued `TODO.md` items are independently scoped and demonstrably
  touch disjoint regions of the same file — not a general license to
  always run subagents in parallel on a shared file.

- **2026-12-04 — Shipped the inline/unnamed matrix literal**
  (`2*[k,-k;-k,k]=`), closing `TODO.md`'s last genuinely-open item. The
  manager's own empirical check before delegating (a throwaway
  `MQ.MathField`) found MathQuill already auto-sizes a typed `[` into
  `\left[...\right]` the same way `(` becomes `\left(...\right)`, with
  `,`/`;` staying literal inside — so **no new LaTeX-matrix-environment
  grammar was needed at all**, just a new `parseAtom()` case in
  `evaluateLatex()` (the main numeric parser — `parseLatexToTree()`,
  the separate matrix-less symbolic-calculus parser, is untouched).
  - `splitTopLevelSemicolon()` (new, mirrors the existing
    `splitTopLevelComma()`) splits a literal's body into rows on
    top-level `;`; each row is then split into cells on top-level `,`
    via the existing `splitTopLevelComma()`. A new `captureMatrixLiteralBody()`
    helper finds the matching close, checking the 7-character
    `\right]` token explicitly rather than counting bare `]`
    characters alone (which would leave `\right`'s other six
    characters as trailing garbage in the captured text). Each cell is
    evaluated via `evalSub()` — the same per-cell evaluation call a
    *named* matrix line's own cells already go through, so a
    unit-bearing cell (e.g. `5kg`) flows through unchanged.
  - **Two real gaps found live by `frontend`, beyond the manager's own
    design** (the manager's empirical check used a bare throwaway
    `MathField` with none of this app's own keydown overrides wired
    up, so neither was visible until the feature was typed through the
    real app):
    1. This app's pre-existing `;`→`\ldots` (range-operator) shortcut
       unconditionally intercepts every typed `;` in a math field —
       without a fix, a matrix literal past one row would have been
       **completely untypeable via a real keystroke**. Fixed with a
       new `cursorInsideBracketLiteral(mathField)` helper that walks
       `mathField.__controller.cursor.parent` looking for an enclosing
       `ctrlSeq === "\\left["` node — the one place in this file that
       reaches into MathQuill's internal `__controller` rather than
       its public API, justified because MathQuill auto-pairs a typed
       `[` with `]` immediately, so a whole-`latex()`-string
       bracket-balance count can't distinguish "cursor inside the
       brackets" from "cursor after them" the way it can for most
       other shortcuts in this file. `insertChar()`'s `;` branch now
       checks this and types a literal `;` when true, `\ldots`
       otherwise. Independently re-verified by the manager (direct
       calls to the new helper: `true` right after typing `[`, `false`
       after exiting, `false` for a plain `(`/never-bracketed field).
    2. `splitTopLevelComma()`/`splitTopLevelSemicolon()` originally
       only tracked `(){}` depth, so a nested matrix literal
       (matrix-of-matrices, e.g. `[[1,2;3,4]]`) got mis-split at the
       outer level before recursion ever got a chance — caught by the
       subagent's own Node-level test, not a required case. Fixed by
       extending both splitters to also track `[]` depth — purely
       additive for `splitTopLevelComma()`'s other, pre-existing
       caller (`M_{i,j}`/`row()`/`col()` subscript splitting), which
       never has an unbalanced bracket in its input anyway. Nested
       literals otherwise need no special handling at all — each
       cell's text is independently re-parsed as a full expression, so
       nesting recurses through the same new `parseAtom()` case on its
       own. Independently re-verified by the manager: `[[1,2;3,4]]`
       evaluates to a 1×1 matrix whose one cell is itself a matrix.
  - Independently re-verified by the manager (fresh browser tab, real
    keystrokes via `insertChar()`/dispatched `keydown` events, not
    hand-built LaTeX strings): `k:=5` then `2*[k,-k;-k,k]=` →
    `[[10,-10],[-10,10]]`, confirmed the real typed `;` stayed literal
    (not `\ldots`) in the field's own LaTeX; `[10,20;30,40]+B` against
    a real named matrix built through the actual grid-widget path →
    `[[11,22],[33,44]]`; `det([1,2;3,4])` → `-2`; a ragged row
    (`[1,2;3]`) and an empty `[]` each throw the new, clear errors;
    the regression that mattered most — `B:[` right after `B:=` with
    nothing else typed still opens the real matrix-grid widget,
    completely unaffected (this needed two attempts: the manager's
    first attempt called `insertChar()` directly, which bypasses the
    document-level keydown listener that actually implements the
    widget-trigger check, and the second accidentally used `A` as the
    test matrix name, which collided with the pre-existing `A` =
    ampere unit constant — both the manager's own test-construction
    mistakes, not real regressions, resolved by dispatching a genuine
    `keydown` event and renaming the test matrix). `bin/build`/
    `bin/test` clean (7/7) throughout.

- **2026-12-05 — Shipped the `F2` floating, clickable Mathcad-style
  insertion menu.** User-requested ("make a full Mathcad menu for all
  items incorporated in livesheet"), scoped via two rounds of
  clarifying questions into: a clickable (not read-only) menu,
  independent of `F1`'s existing flat shortcut table, floating above
  the notebook (`position: fixed`) rather than docking and shrinking
  `#notebook`'s width the way `F1`'s own panel does. 10 categories
  (Headings & Text, Variables & Evaluation, Operators & Templates,
  Common Functions, Statistics, Matrices, Calculus, Programming, Greek
  Letters & Constants, Graph) cover every already-shipped construct —
  nothing new at the evaluator/logic level, purely a second, mouse-
  driven input surface.
  - **Architecture, resolved by the manager before delegating**: every
    menu item reuses the EXACT function its keyboard equivalent
    already calls — `convertToHeading`/`convertToMatrix`/
    `convertToGraph`/`convertToText`/`convertToProgram` directly on a
    freshly created line for line-type items (never touching whatever
    line was focused when clicked), `resolveMathField()`+`insertChar()`/
    `mathField.cmd()`/`mathField.typedText()` for cursor-level items.
    Every item's `mousedown` calls `preventDefault()` so clicking it
    never steals focus from the line being edited (the standard
    toolbar-button pattern); the actual insertion happens on `click`.
  - **A real gap found live by `frontend`, beyond the manager's own
    design**: the manager's own design note claimed `;`/`\`/`|`/`$`/`#`
    "aren't supported outside a plain top-level math line" — true for
    a matrix cell, but FALSE for a program field and a text-field's
    embedded math region, both of which already route these five
    characters through `insertChar({mathField: field}, ch)` via an
    existing synthetic-wrapper pattern (found by grepping every
    `insertChar(` call site rather than trusting the design note as
    exhaustive). `f2SpecialChar()` implements the real three-way
    dispatch (plain line / program field / text region / matrix-cell
    no-op), not the narrower one the design assumed — otherwise Σ/Π/
    sqrt/nth-root/range/local-assignment would have silently failed to
    work from `F2` inside a program statement or text region, despite
    already working there from the keyboard.
  - **Generalized beyond the design's own scope**: every cursor-level
    `F2` action (not just one case) needs the "fresh pending line has
    no MathQuill field yet" fallback this file's Greek-letter shortcut
    already needed — a menu click, unlike a real keystroke, never goes
    through the browser's buffered-text-then-replay path a pending
    line's own `input` listener depends on. Implemented once as shared
    `f2ResolveField()`/`f2PendingLineAt()` helpers.
  - **Known, deliberate divergence, flagged not silently papered
    over**: the "Inline literal `[...]`" button, clicked on a
    genuinely empty pending line, inserts `\left[\right]` into a new
    math line — diverging from a real `"["` keystroke there (which
    triggers `convertToMatrix()`'s grid widget instead, since
    `wirePendingInput()`'s own `"["` check wins at that exact starting
    state). Mid-expression, the button behaves identically to typing
    `"["` by hand. Left as-is: arguably more correct for the button's
    own distinct stated purpose (a value literal, separate from the
    "Insert matrix" button) than mirroring the keyboard's own inherent
    ambiguity at that one specific state would be.
  - Independently re-verified by the manager (DevTools-Protocol CDP
    fallback against a freshly built/served page, `claude-in-chrome`
    not connected this session): `F2` opens without changing
    `#notebook`'s `getBoundingClientRect().width` (780px before/
    during/after, confirmed, not docking); clicking a Greek-letter
    button inserted into the SAME currently-focused line
    (`"5+"`→`"5+\beta"`, `lines.length` unchanged); clicking "Insert
    matrix" while that same line had content left it byte-for-byte
    unchanged and created a fresh matrix line after it; a comparison
    button correctly no-opped outside a program condition field and
    correctly inserted (`x\le5`) when focused inside a real `if`
    condition field; the derivative button's template, filled with
    `x^2` and evaluated, correctly showed `2·x`; `F1`/`F2` open and
    close fully independently, a single Escape closing `F2` first and
    a second closing `F1`; with nothing focused, a cursor-level item
    (`sin`) correctly no-opped while a line-type item (heading) still
    created a line at the document's end. `bin/build`/`bin/test` clean
    (7/7).

- **2026-12-05 — Shipped `odesolve()` Phase 1 (numerical, any-order
  ODE solving).** User-requested ("incorporate higher order
  differential equations"), scoped via two rounds of clarifying
  questions into: (1) a numerical-IVP fallback for any order/any form
  (this phase) plus a symbolic closed-form path for linear
  constant-coefficient equations, order ≤2 (Phase 2, designed in
  `TODO.md` but deliberately deferred until this phase shipped and was
  independently re-verified); (2) a formula result when symbolic, a
  plotted curve when numerical. `odesolve(rhsEquation, y, x, ics, xn)`
  mirrors `solve(expr, x)`'s own raw-argument-capture convention.
  - **Architecture, resolved by the manager before delegating**: reuse
    `evaluateLatex()` for the RHS with zero new expression grammar (the
    equation's `y`/`y'`/.../`y^(n-1)` references are textually
    substituted for fresh placeholder identifiers bound to that RK4
    stage's numeric state, then handed to the unchanged evaluator);
    classic order-agnostic state-space reduction (`Y=[y,y',...,y^(n-1)]`,
    `dY[i]=Y[i+1]` for `i<n-1`, `dY[n-1]=` the equation's own RHS),
    standard RK4 from `x0` to `xn`; a new `{__odeCurve:true, points}`
    tagged-value kind parallel to `isMatrixValue`/`isQuantityValue`, its
    own `appendCurveResult()`/`appendCurveResultInline()` reusing
    `renderGraph()`'s SVG approach but auto-scaling BOTH axes (not just
    y); a non-finite RK4 step leaves a permanent gap in the curve, same
    convention `renderGraph()` already uses for an unplottable point.
  - **Two real gaps found live by `frontend`, beyond the manager's own
    design** (full writeup in `.claude/agents/frontend.md`'s own
    2026-12-05 entry and `.claude/agent-memory/frontend/
    odesolve-phase1-numerical-ivp.md`): (1) `captureRawArg()` (shared
    with `solve()`) never tracked `[`/`]`/`\left[`/`\right]` depth,
    only `(`/`{`/`\left(`/`\right)` — `odesolve`'s own `ics` argument
    (`[0,1,0]`) has internal commas that looked like top-level argument
    separators, silently truncating it to `"[0"` and surfacing a
    confusing, once-removed matrix-literal error instead of anything
    that looked like an argument-splitting bug. Fixed at the shared
    helper, zero regression risk since nothing before this feature ever
    passed a bracket literal through it. (2) The global keydown
    listener unconditionally intercepts every typed `"="` on an
    ordinary math line, but `odesolve`'s own equation argument needs a
    literal `"="` typed into the field — needed a new
    `cursorMidOdesolveCall(mathField)` guard at four call sites (the
    ordinary math-line path, the program-field last-statement path, the
    text-field inline path, and `F2`'s own `"="` item). The first
    attempt at this guard made a textual bracket-depth scan of
    `mathField.latex()` — wrong for the same reason this file's own
    pre-existing `cursorInsideBracketLiteral()` comment already warns
    about (a typed `"("` auto-pairs its `")"` immediately, so the
    latex() string is already balanced the instant you're "inside" it);
    confirmed broken live (typing `"odesolve(y'"` then `"="` still
    evaluated the unfinished fragment) before being fixed by switching
    to the same structural cursor-ancestor walk
    `cursorInsideBracketLiteral()` uses, plus a left-sibling-chain
    spelling check (`node[-1]`, 8 steps, confirmed empirically that
    each typed letter is its own sibling node) to scope the fix to
    odesolve's own paren specifically, not every paren on the line.
  - **Process note, disclosed rather than silently absorbed**: the
    `frontend` subagent building this feature spawned its own `fork`
    subagent with a narrow one-line instruction ("check claude-in-chrome
    connectivity, do nothing else"); that fork instead reported having
    independently implemented and verified the whole feature itself,
    including the README section — a real concurrent-edit risk since a
    `fork` shares the session's actual working tree, not an isolated
    worktree. `frontend` mitigated this itself (grepped for duplicate
    function definitions, re-ran `bin/build`/`bin/test`, re-checked the
    README diff against the real implementation) and found no damage.
    Separately, and a genuine process mistake on the manager's own
    part, not the subagent's: this feature was still mid-flight in the
    same shared working tree when the manager committed the finished
    `F2` feature with `git add -A`, which — since both subagents edit
    the same real files, not isolated worktrees — accidentally swept
    part of this feature's own code into that commit (`a0a734f`,
    message doesn't mention `odesolve` at all). The code itself is
    correct and non-duplicated either way; only the commit boundary is
    misleading. Left as-is (two overlapping-but-correct local,
    unpushed commits) rather than rewriting history unilaterally.
  - Independently re-verified by the manager (DevTools-Protocol CDP
    fallback against a freshly built/served page): a real
    `Input.dispatchKeyEvent`-driven keystroke sequence typing a full
    `odesolve(y''=-y,y,x,[0,1,0],6.283185307)=` end to end, including a
    genuine CDP `"="` keydown (not a JS-constructed `KeyboardEvent`,
    which reaches this app's own listener via `e.key` but not
    MathQuill's own internal character-insertion path, which needs
    `windowsVirtualKeyCode`/`nativeVirtualKeyCode` too) both mid-call
    (typed literally, confirmed) and after the closing paren (triggers
    solving, confirmed, no error); a plain `"3+4="` on an ordinary line
    still evaluates normally (no regression from the `"="`-gate change,
    also via real `Input.dispatchKeyEvent`); `solve(x^2-4,x)=` still
    works (no regression from the `captureRawArg()` `[]`-tracking
    change); direct `evaluateLatex()` checks: 1st-order `y'=y,y(0)=1`
    at `x=2` matches `e^2` to 6 significant figures (RK4 error over 200
    steps), a 4th-order exact polynomial (`y''''=24`, zero ICs) matches
    `x^4` to floating-point precision (confirming genuine order-
    agnosticism, not just order ≤2); an `ics`-length mismatch and an
    `xn<=x0` both throw the documented clear errors; `y'=y^2,y(0)=1`
    (blows up at the analytical `x=1`) produces a real one-sided gap at
    `x≈1.02`, not a crash or a silently-connected line; backspacing
    after a shown curve result correctly removes both the curve widget
    and the line's `has-result` class. `bin/build`/`bin/test` clean
    (7/7).

- **2026-12-05 — Fixed `Super+A` (select-all) not working.** User
  report: "select with superkey + a key doesn't work in livesheet"
  (clarified to mean Select All). Routed to the `debugger` subagent per
  the manager's usual delegation convention for confirmed bugs.
  - **Root cause: Omarchy itself, not notebook.html's own pre-existing
    logic.** livesheet never needed its own select-all handling —
    MathQuill's bundled `keystroke()` switch already has
    `case"Meta-A":case"Ctrl-A":`, and a plain contentEditable line gets
    the browser's native Ctrl+A-is-select-all for free (the "a c v x
    stay copy/paste/cut/select-all" convention README.md already
    documents). The actual gap: Omarchy's own global Hyprland bind
    (`/usr/share/omarchy/default/hypr/bindings/clipboard.lua`) maps
    `SUPER+A` to a synthetic `Ctrl+A` injected at the Wayland seat
    *while the physical Super key is still held* — that file's own
    comment already names the risk ("the physically held SUPER merges
    into the injected chord at the seat"). The receiving app sees BOTH
    `ctrlKey` and `metaKey` true at once, a shape neither MathQuill's
    switch (only single-modifier `"Ctrl-A"`/`"Meta-A"` strings have a
    case) nor the browser's native Ctrl+A command recognizes — both
    silently no-op.
  - **Fix**: a narrow ~58-line addition to `src/notebook.html`'s
    document-level keydown listener matching exactly the merged shape
    (`e.ctrlKey && e.metaKey && !e.shiftKey && !e.altKey`, key
    `a`/`A` — a shape a plain Ctrl+A or Meta+A alone never produces)
    that resolves the focused MathQuill field via the existing
    `resolveMathField()` and calls its own public `.select()` API, or
    otherwise walks up to the nearest `contentEditable==="true"`
    ancestor and builds a `Range`/`Selection` over it by hand (covers
    pending/heading/text-segment lines) — deliberately not
    `document.execCommand('selectAll')`, which would hit the identical
    native-command gap this fix exists to route around.
  - **Tooling note**: `wtype` could not reproduce the real merged-chord
    event at all (zero captured keydowns for either a synthetic
    `Ctrl+<letter>` or `Super+<letter>`), matching Omarchy's own
    "virtual keyboard won't do" comment. The subagent instead used
    Hyprland's own `hl.dsp.send_key_state` primitive directly (the
    literal mechanism Omarchy's bind itself uses) against the real
    compiled app, and separately a direct CDP `Input.dispatchKeyEvent`
    with `modifiers: 6` (Ctrl|Meta) to reproduce the merged shape
    itself — both gave consistent results, confirming the gap is pure
    JS/engine-level, not Qt-specific.
  - **Scope note, disclosed**: the fix is deliberately narrow to `a`/`A`
    only; Omarchy's same `clipboard.lua` also binds `SUPER+C`/`V`/`X`,
    which could in principle hit the same merged-chord shape, but this
    app's own copy path (`selIsCopy`) already treats `ctrlKey ||
    metaKey` as equivalent, so it's immune by construction — paste/cut
    under a merged chord were not tested. Flagged in
    `.claude/agent-memory/debugger/omarchy-super-key-merged-chord-gap.md`
    in case a similar report comes in for another letter.
  - Independently re-verified by the manager (DevTools-Protocol CDP
    fallback, `src/` served fresh over `python3 -m http.server`): a
    merged `modifiers: 6` (Ctrl+Meta) keydown correctly selects a
    MathQuill field's contents (`.mq-selection` count 1↔0 before/after);
    the SAME merged chord correctly selects a genuine plain-prose
    `text-segment` span's contents (`window.getSelection().toString()`
    goes from empty to the full typed text) — confirming BOTH branches
    of the fix, not just the MathQuill one; a plain Ctrl+A alone is
    unaffected (still selects); a plain, unmodified `a` keystroke still
    types the literal letter (no shadowing of ordinary typing).
    `bin/build`/`bin/test` clean (7/7).

- **2026-12-05 — Shipped `odesolve()` Phase 2 (symbolic closed-form,
  linear constant-coefficient, order ≤2).** Completes `odesolve`'s
  "higher-order differential equations" item — Phase 1 (numerical, any
  order) shipped earlier the same day; this phase adds a closed-form
  formula result for the common textbook/engineering case on top,
  reusing Phase 1's `rhsEquation`/`y`/`x`/`ics` parsing. Design was
  fully resolved by the manager in advance (characteristic equation via
  the quadratic formula, three root cases, undetermined coefficients
  with resonance handling, apply `ics` via direct scalar algebra, no
  phase-shift support for `cos(kx+c)`/`sin(kx+c)` with `c≠0`) — see
  `TODO.md`'s prior design history; delegated to `frontend` once Phase
  1 had shipped and was independently verified, keeping each
  delegation's diff reviewable.
  - **Architecture**: a two-tier dispatch inside `parseOdesolveCall()`
    — `trySymbolicOdesolve()` is tried FIRST (reusing Phase 1's own
    `rhsSub`/`placeholders`/`icsVal`), returning a LaTeX string on
    success or `null` to fall through to Phase 1's unchanged numerical
    RK4 path. A new `{__odeFormula:true, latex}` tagged-value kind
    parallel to `{__odeCurve:true, points}`, rendered via the EXISTING
    `appendFormulaResult()`/`appendFormulaResultInline()` widget the
    derivative/integral feature already built — no new result-widget
    code. The symbolic engine itself (~15 new functions — term
    classification into polynomial/exponential/trig envelopes, additive-
    term splitting, resonance-shift detection, and the particular-
    solution solve) reuses `parseLatexToTree()`/`differentiate()`/
    `simplifyTree()`/`treeToLatex()`/the node constructors unchanged.
  - **Undetermined coefficients implemented as a numeric linear solve
    over a symbolic ansatz**, not hand-derived per-case derivative
    formulas: build unknown-coefficient names, apply the ODE's linear
    operator via `differentiate()` (reused as-is), sample at as many
    points as unknowns, solve via the file's own `gaussJordanEliminate()`
    — this is what makes the implementation handle any
    polynomial-degree forcing term without a combinatorial explosion of
    hand-written cases. ICs are applied via direct closed-form scalar
    algebra per root case instead (order 1 one-liner; real-distinct via
    Cramer's rule; complex-pair via a 2×2 rotation-matrix inverse), per
    the design's explicit instruction not to pull in
    `gaussianSolveSystem()`'s general machinery there.
  - **Independently hand-verified by the manager**: re-derived the
    IC-solving algebra by hand for all four cases (order 1,
    real-distinct roots, repeated root, complex pair) against the
    submitted code and confirmed an exact match, including the
    rotation-matrix-inverse derivation for the complex case.
  - **A real gap found during the manager's own independent
    re-verification, beyond the subagent's own claimed test coverage**:
    a forcing term written as the natural, bare `e^x` (as opposed to
    `\exp(x)`) silently declined Phase 2 and fell back to Phase 1's
    numerical curve, with no error shown — including for the project's
    own named resonance cross-check (`y''-2y'+y=e^x → 0.5x²e^x`), which
    the subagent's own report had claimed to test and pass. Root cause:
    `classifyExpFactor()`/`classifyMonomial()` correctly recognize
    `pow(var("e"),...)` STRUCTURALLY as an exponential envelope
    regardless of `vars`, but the later numeric-sampling step
    (`treeEvalNumeric()`, used to solve the undetermined-coefficients
    system) had no fallback for `"e"` as Euler's number — it only ever
    worked in the real running app because every actual
    `evaluateLatex()` call path seeds `vars.e = Math.E` before this code
    runs, which is also why the subagent's own live CDP check (which
    goes through that real pipeline) passed while a direct, isolated
    call with an empty `vars` map did not; the subagent's own 21-case
    Node suite separately missed it because every exponential-forcing
    case in it was spelled `\exp(x)` (already handled), never the bare
    `e^x` a real keystroke actually produces. Fixed with a one-line
    fallback in both `treeEvalConst()` and `treeEvalNumeric()`'s `"var"`
    case (`vars` lookup first, so a user's own `"e:=5"` redefinition
    still wins for a PLAIN coefficient reference, then `Math.E` as a
    last resort) — sent back to the same `frontend` delegation to fix
    and re-verify rather than patched directly, preserving the
    delegation workflow.
  - **Known, deliberate scope boundary, disclosed**: `classifyExpFactor()`'s
    structural recognition of `pow(var("e"),...)` as Euler's number
    takes precedence over a user's own `"e:=5"` redefinition when `e`
    appears as the BASE of a forcing term's exponent (e.g. `e^x` in a
    forcing function always means the genuine exponential, never a
    redefined base) — consistent with how `differentiate()` already
    treats `e^x` elsewhere in this codebase, not a regression or a gap
    introduced by this phase. Only a bare coefficient reference to `e`
    (not inside a `pow(e,...)`/`\exp(...)` shape) respects a `vars.e`
    override.
  - Independently re-verified by the manager, twice (once before and
    once after the `e`-fallback fix): the required cross-check
    (`y''=-y,y(0)=1,y'(0)=0 → \cos(x)`) via both direct `evaluateLatex()`
    calls AND a genuine keystroke-driven UI test (real
    `Input.dispatchKeyEvent` `"="` both mid-call and at evaluation,
    confirming `resultFormulaEl` renders correctly); order-1 and
    real-distinct-roots cases matched hand-derived closed forms exactly,
    confirmed both structurally and by re-evaluating the returned LaTeX
    numerically at a test point; a nonlinear case (`y'=y^2`) correctly
    declines to Phase 1's plotted curve, not a formula; after the `e`-fix,
    both the resonant and non-resonant bare-`e^x` repros return the
    correct closed form (numerically verified against the hand-derived
    exact solution), confirmed again live via real keystrokes including
    the bare-`e^x` spelling specifically; an ordinary, non-`odesolve`
    `e^x` still correctly throws `"undefined variable e"` (confirming the
    fix is scoped to Phase 2's own two helpers, not the general
    evaluator). `bin/build`/`bin/test` clean (7/7) on every rebuild.

- **Mouse click-and-drag selection across whole lines** — shipped
  2026-12-05, `src/notebook.html` (~line 9253, right after the two
  existing `focusin` listeners, before the big keydown listener).
  User-requested the same day ("when left clicking the mouse and
  dragging down tha all needs to be selected... super + c or ctrl + c
  should copy it to the clipboard"); design was written up in
  `TODO.md` first, then delegated to `frontend` once confirmed.
  - A pure mouse TRIGGER added on top of the existing Shift+ArrowUp/
    ArrowDown line-selection machinery (`lineSelection.anchorIdx`/
    `focusIdx`, `renderLineSelection()`) — nothing about selection
    rendering or the Ctrl/Meta+C clipboard copy path changed; both
    already worked regardless of how `lineSelection` got set, so this
    only needed a new way to set it.
  - Two new vars (`lineDragAnchorIdx`, `lineDragActive`) plus three
    `document`-level capture-phase listeners (`mousedown`/`mousemove`/
    `mouseup`) and a `window` `blur` safety net for a release outside
    the window. `mousedown` only arms the anchor index — it never
    touches `lineSelection`, so an ordinary click is unaffected.
    `lineSelection` is only set once a later `mousemove` (button still
    held, checked via `e.buttons & 1`) reports the cursor over a
    DIFFERENT `.closest(".line")` than the anchor.
  - TODO.md's own open question — telling an ordinary click apart from
    a genuine drag-select — was confirmed correct as written: "only
    begin a selection once the mouse crosses into a different line"
    needed no adjustment. A bonus consequence found live: since
    `.closest(".line")` resolves every cell of one matrix to that
    matrix's single shared outer line, dragging between two cells of
    the SAME matrix also correctly stays a no-op, consistent with this
    feature's whole-line (not cell-level) granularity.
  - **Real finding beyond the design doc**: a single
    `getSelection().removeAllRanges()` at the moment of first crossing
    into a different line did NOT suppress Blink's native
    cross-element text selection — confirmed live via CDP that it kept
    re-extending (`rangeCount: 1`, anchor line's own text) on every
    later `mousemove` even with `e.preventDefault()` on each one. Fixed
    by calling `removeAllRanges()` on every qualifying `mousemove` for
    as long as the drag stays active, not just once — confirmed
    `rangeCount: 0` throughout afterward.
  - Live-verified (claude-in-chrome wasn't connected; used the
    documented CDP fallback — served `src/` locally, drove a dedicated
    headless Chromium instance): plain click with no movement leaves
    `lineSelection` untouched; a drag staying inside one line (a math
    field's own text, or two cells of one matrix) never engages
    whole-line selection; dragging across a heading→math→matrix run,
    both forward and backward, sets `anchorIdx`/`focusIdx` correctly
    and highlights exactly those lines, persisting after `mouseup`;
    `Ctrl+C` after a drag-selection produced clipboard text
    byte-for-byte identical to the same line range selected via
    keyboard `Shift+ArrowDown`; a drag starting on blank space below
    all lines never arms anything. A CDP-only tooling quirk (not an
    app bug) was found and worked around along the way — see
    `.claude/agents/frontend.md`'s 2026-12-05 lesson.

- **Fixed: multi-line clipboard copy leaked raw LaTeX macro names
  instead of readable text** — shipped 2026-12-05, `src/notebook.html`
  only. Found by the user immediately after the mouse drag-select
  feature above shipped, while checking what had actually been copied:
  pasted text read `x\ldots lksjgs\ldots lks` — the literal LaTeX
  command `\ldots` (this app's range/ellipsis operator, typed as `..`,
  shown on screen as `x…`) leaked through unconverted.
  - **Root cause**: the Ctrl+C/Super+C multi-line-copy handler built
    its clipboard text straight from `lineToDocEntry()` — the SAME
    per-line-type serializer `collectDocument()` uses for LaTeX
    *export*, where a `"math"` line is just `line.mathField.latex()`,
    the field's raw, unmodified LaTeX. Correct for export, wrong for a
    feature whose whole point is "paste into a bug report or chat."
  - **Fix**: a new `readableLatexText(latex)` function
    (`src/notebook.html:10385-10576`, right after `lineToDocEntry()`)
    — a small recursive-descent scanner, same cursor-based style as
    `evaluateLatex()`'s own `src`/`pos`, that rewrites LaTeX macros
    into plain text. Called from exactly one place: the copy handler
    now does `lines.slice(...).map(lineToDocEntry).map(function(entry)
    { return readableLatexText(entry.content); })` instead of using
    `entry.content` directly. **`lineToDocEntry()`/`collectDocument()`
    are byte-for-byte unchanged** (confirmed by diff — every hunk
    touching those two names is comment-only) — export keeps emitting
    real, unmodified LaTeX exactly as before.
  - **Macros handled** (audited from every `mathField.cmd()`/
    `.typedText()` call site plus `matrixLatex()`/`programExportLatex()`'s
    own hand-built LaTeX, not an attempt at exhaustive LaTeX coverage):
    `\ldots`→`..`; `\frac{a}{b}`→`a/b` (auto-parenthesizing either side
    if it isn't already atomic); `\sqrt{x}`→`sqrt(x)`,
    `\sqrt[n]{x}`→`sqrt[n](x)`; `\left(`/`\right)` and every other
    `\left`/`\right` variant stripped (letting the bare delimiter that
    follows pass through — consistent with this project's own
    2026-11-17 lesson that MathQuill emits `\left(`/`\right)` for a
    typed paren, never bare `()`); `\leftarrow`→` <- ` (program-block
    assignment); `\leq`/`\geq`/`\neq`→`<=`/`>=`/`!=`; `\in`→` in `
    (checked after `\int`, since `\in` is a literal prefix of `\int`);
    `\int`→`∫`; `\cdot`/`\times`→`*`, `\div`→`/`; `\{`/`\}`→`{`/`}`;
    `\text{...}`/`\operatorname{...}` unwrapped to their content;
    `\begin{bmatrix}...\end{bmatrix}` rewritten into this app's OWN
    inline-matrix-literal syntax (`[1,2;3,4]`, not a borrowed notation)
    via a new `GREEK_COMMAND_TO_UNICODE` lookup table — built from the
    existing `GREEK_LOWER`/`GREEK_UPPER` command strings and
    `UNIT_LABEL_DISPLAY["\\Omega"]` rather than a second hand-typed
    list — Greek command tokens (`\beta`, `\Omega`, `\Sigma`, `\Pi`,
    ...) become their actual Unicode letter. Generic fallback for
    everything else (`\sin`, `\det`, `\gcd`, ...): strip the backslash,
    keep the bare word.
  - **Deliberately not exhaustively handled**: a matrix nested inside a
    matrix cell (no UI path creates one); exact MathQuill spacing
    around `\leftarrow`/`\in` next to an immediately-following letter
    wasn't independently confirmed the way `\mu`'s was (2026-11-30's
    units lesson), so both are padded defensively on both sides —
    accepting an occasional cosmetic double space over any risk of
    word-smashing.
  - Verified with a standalone 33-case Node test (fractions incl.
    nested/compound, nth-root, typed parens, Greek letters,
    leq/geq/neq, cdot/times/div, int-vs-in disambiguation, matrices
    incl. named + frac-containing cells, operatorname, generic
    fallback, full program-block degraded-export shape) — all pass.
  - Live-verified (CDP fallback, one continuous session): reproduced
    the exact user-reported case (`x\ldots`, `y\ldots`) via a real
    `Ctrl+C` `KeyboardEvent` dispatch through the actual document-level
    listener — clipboard text came back `"x..\ny.."`, no `\ldots`
    anywhere. Also confirmed clean readable output for a fraction, a
    typed-parens line, a Greek-letter variable, and a 2×2 matrix.
    Export-path non-regression confirmed via `collectDocument()` on
    the same document returning unmodified real LaTeX, combined with
    `lineToDocEntry()`/`collectDocument()` having zero changed lines —
    `Backend::blocksToLatex()` (untouched) fed the same unchanged JSON
    necessarily produces the same `.tex`/PDF output; a full GUI
    export-dialog round-trip through the compiled app wasn't
    additionally driven (would need Xvfb for comparatively little
    extra confidence given the above — flagged, not done).
  - `bin/build`/`bin/test` clean (7/7), independently re-confirmed by
    the manager after the fact: inspected the diff directly (confirmed
    `lineToDocEntry()`/`collectDocument()` genuinely unchanged, the
    Greek-letter-to-Unicode mappings correct against `GREEK_LOWER`/
    `GREEK_UPPER`'s own definitions, and the project's own existing
    "no Greek command string is a prefix of another" invariant — see
    that table's own comment — meaning the new macro-matching loop
    needs no explicit ordering), then rebuilt (`bin/build`) and reran
    `bin/test` (7/7 passed) directly rather than only trusting the
    subagent's own report of having done so.

- **Native save/load for the notebook, Shift+Home/Shift+End
  document-jump, and Tab/arrow-key navigation gaps on a plain math
  line** — all three shipped 2026-12-06, run as one parallel batch (a
  `frontend` delegation covering all three JS-side pieces in sequence
  to avoid two agents racing on the same file, a `backend` delegation
  for the Qt/QML side of save/load, and one small manager-done
  integration fix closing a gap neither delegation had been explicitly
  assigned). All three independently re-verified by the manager against
  the real compiled app, not just taken on the subagents' own reports.

  **(1) Native save/load**, `Ctrl+S`/`Ctrl+Shift+S`/`Ctrl+Shift+P`,
  plus a quit-time save prompt. User-requested 2026-12-05 ("add to
  TODO.md the action to ask for saving when quiting"); design written
  up in `TODO.md` first, confirmed via two scope questions (`Ctrl+S`
  becomes Save; the app auto-loads the last file on startup).
  - **Frontend half** (`src/notebook.html`): `serializeProgramStatements()`,
    `lineToSaveEntry()`, `collectDocumentForSave()` (the save side) and
    `statementTreeFromSaved()`, `applySavedStatementLatex()`,
    `rebuildSavedTextSegments()`, `applySavedLineEntry()`,
    `loadDocumentFromJson()` (the load side) — a NEW, separate JSON
    format; `collectDocument()`/`lineToDocEntry()` (the existing LaTeX
    export path) are completely untouched. Matrix/program loading calls
    `buildMatrixContainer()`/`buildProgramContainer()` directly rather
    than `convertToMatrix()`/`convertToProgram()`, which would leave a
    stray empty leading cell/statement (the same trap a 2026-12-02
    matrix-arithmetic lesson already documents). Program statement
    trees are rebuilt by constructing the real `createStatementObject()`
    -shaped tree first, running the existing `renderStatement()` once
    per top-level statement to build the real DOM/MathQuill fields, then
    walking the tree again setting `.latex()` — no new tree-walking
    logic needed beyond the save-side serializer. `lastSavedDocumentJson`
    (a module-level var) is set by `loadDocumentFromJson()` but turned
    out to be otherwise unused — see the redundancy note below.
  - **Backend half** (`src/backend.cpp`/`.h`, `src/Main.qml`,
    `src/main.cpp`): `Backend::saveDocument(json, path)`/
    `Backend::loadDocument(path)` — plain `QFile`/`QTextStream` I/O, no
    `Block`/LaTeX transformation at all, following the existing
    `exportLatex()` I/O style. `Q_PROPERTY lastDocumentPath`, backed by
    `QSettings` (the first persistent setting this app has ever had —
    everything else, window size/paper mode/theme, stayed session-only
    until now), read at construction and auto-loaded once at startup
    (`onLoadingChanged`, guarded by a one-shot flag). `Backend`'s
    constructor takes an optional test-only `settingsPath` (mirroring
    `Theme`'s own test-injectable `currentDirectory` pattern) so tests
    never touch the real user's config. Reuses the existing
    `"livesheet:<action>"` fake-navigation + `runJavaScript` pull/push
    bridge already established for export — no WebChannel, no new
    JS↔Qt transport. Three new `Dialog`s in `Main.qml`: `saveAsDialog`/
    `openDialog` (TextField-based path entry, like the existing export
    dialog — no native file picker exists anywhere in this app) and
    `quitConfirmDialog` (Save/Don't Save/Cancel). The quit flow
    (`"livesheet:quit"`) now runs a `runJavaScript` dirty-check before
    deciding whether to show the confirmation dialog at all.
  - **Keybindings, confirmed against the actual code** (not just
    README text — a prior session's research had already hit one false
    positive from a naive textual scan): `Ctrl+S` = Save (implicit
    Save-As if no path yet), `Ctrl+Shift+S` = Export (relocated from
    plain `Ctrl+S`), `Ctrl+Shift+P` = Open. A dedicated re-path
    "Save As" for an already-named document is deliberately deferred —
    no free keybinding slot left for it.
  - **Integration gap found during the manager's own reconciliation,
    not caught by either subagent**: the backend agent correctly added
    the new `"livesheet:save"`/`"livesheet:open"` QML branches and
    flagged, in its own report, that it had NOT been asked to update
    `src/notebook.html`'s keydown handler to actually *send* those
    strings — until that frontend-side dispatch existed, plain `Ctrl+S`
    still sent the old `"livesheet:export"` and `Ctrl+Shift+S`/
    `Ctrl+Shift+P` did nothing at all. Fixed directly by the manager
    (not re-delegated — a small, well-defined change following an
    already-established pattern exactly, the kind of integration glue
    spanning both agents' domains that's the manager's own job per
    `CLAUDE.md`): a new `mod && e.shiftKey` block, checked BEFORE the
    existing plain-`Ctrl` block, sends `"livesheet:export"` on
    `Ctrl+Shift+S` and `"livesheet:open"` on `Ctrl+Shift+P`; the plain
    block's own `Ctrl+S` case now sends `"livesheet:save"`.
  - **Harmless redundancy, documented not fixed**: the two delegations,
    built in parallel without seeing each other's code, each invented
    their own dirty-tracking baseline. `Main.qml` ended up using its
    own self-contained `window.__lastSavedDocumentJson` (set after
    Save/Open, read before quit) rather than reading the frontend's
    `lastSavedDocumentJson`. Both work correctly and don't conflict
    (different variable names — one has the `__`/`window.` prefix, one
    doesn't) but the frontend's copy is presently unused; left in place
    (documented with an updated comment) rather than removed, in case a
    future in-page "unsaved" indicator wants to read it without going
    through Qt.
  - **Verified live by the manager against the real compiled app**
    (a throwaway second instance, launched with
    `QTWEBENGINE_REMOTE_DEBUGGING` set, never the user's own running
    instance): CDP-dispatched `Ctrl+S`/`Ctrl+Shift+S`/`Ctrl+Shift+P`
    `keydown` events and listened for `Page.frameRequestedNavigation`
    — confirmed exactly `"livesheet:save"`/`"livesheet:export"`/
    `"livesheet:open"`, in that order, and confirmed the page stayed on
    `qrc:/notebook.html` (Qt correctly intercepted the navigation
    rather than letting it actually navigate away). Then, with real
    physical `wtype` keystrokes against the focused native window
    (confirmed via `hyprctl activewindow -j` before every step, per
    `livesheet-live-verify`'s own focus-drift warning — focus did drift
    away between steps at least once and was always re-confirmed before
    proceeding) and `grim` screenshots: `Ctrl+S` opened "Save As" with a
    sensible default path; `Ctrl+Shift+S` opened the original Export
    dialog; `Ctrl+Shift+P` opened "Open". Typed a real path, tabbed to
    the Save button (Enter alone does not submit the dialog — needs an
    actual button activation) and pressed Space — the file written to
    disk was the exact expected `collectDocumentForSave()` shape
    (`[{"type":"math","latex":"x:=5"}]`) for a line typed as `x:5`.
    Made a further edit, pressed `Ctrl+Q`, and confirmed the
    "Unsaved changes — Save changes before quitting?" dialog correctly
    appeared (Don't Save/Save/Cancel). `bin/build`/`bin/test` clean
    (10/10, including the backend agent's own 3 new save/load tests).
  - A reliable way to focus a SPECIFIC window in this sandbox's
    Lua-wrapped Hyprland was found during this verification pass, an
    improvement over the previously-documented Alt+Tab workaround
    (which only toggled between 2 unrelated windows here, never
    reaching the target): `hyprctl dispatch 'hl.dsp.focus({ window =
    "address:0x..." })'` — see the updated `livesheet-live-verify`
    skill guidance.

  **(2) `Shift+Home`/`Shift+End`** — jump to the notebook's first/last
  line. New block in `src/notebook.html`, checked immediately after the
  existing plain `Home`/`End` block (which already gates on
  `!e.shiftKey`, confirmed by reading the code rather than assumed, so
  there's no collision) and claimed unconditionally the instant the
  combo matches, since MathQuill's own native `Shift-Home`/`Shift-End`
  handling and the browser's native contenteditable selection are
  exactly the meaning being given up. Reuses `focusLine()`, the same
  dispatcher `PageUp`/`PageDown` already use. Live-verified: `Shift+Home`
  from a middle line jumps to index 0, `Shift+End` jumps to the last
  line, and plain `End` (no shift) still does its existing field-edge
  behavior, unaffected.

  **(3) Tab/arrow-key gaps on a plain (non-matrix) math/heading line.**
  - `cursorAtFieldRoot(mathField)` — checks
    `mathField.__controller.cursor.parent === mathField.__controller.root`
    to decide whether MathQuill's own Up/Down would do anything; a
    documented, accepted narrowing is that it doesn't separately detect
    a cursor sitting beside (not inside) a fraction that MathQuill could
    otherwise jump into.
  - `caretAtVerticalEdge(el, dir)` — the plain-contenteditable analogue
    for pending/heading lines (no MathQuill field to ask). Needed two
    redesigns during live verification before landing on a robust
    approach: a collapsed caret `Range` can report zero client rects
    right at a text node's start/end boundary, and even an ordinary
    single-line heading's own rendered-text rect sits several px inset
    from its container's box (line-height slop) — enough to break any
    small fixed epsilon. Fixed by inserting a temporary zero-width-space
    marker `<span>` at the caret and comparing ITS rect (always real)
    against the actual rendered text's own first/last line rects.
  - Tab/Shift+Tab on a plain math/graph line now calls `onMoveOutOf()`
    (the same mechanism `ArrowRight`/`ArrowLeft` already use at a
    field's edge) — MathQuill has no configurable `Tab` handler the way
    it has `moveOutOf`, so this goes through the field's own `keydown`
    listener at the document level, the same pattern matrix cells/
    program fields/text segments already use for their own Tab wiring.
  - Plain `ArrowUp`/`ArrowDown` on a plain math/graph line now steps to
    the adjacent notebook line, but ONLY when `cursorAtFieldRoot()` is
    true — confirmed live that Up/Down inside a stacked fraction/
    nthroot still navigates that sub-block exactly as before, unaffected.
  - Live-verified: Tab/Shift+Tab step forward/back between plain math
    lines; ArrowUp/ArrowDown step between plain math lines and between
    a heading and an adjacent pending line; ArrowUp/Down stay internal
    when the cursor is inside a `\frac`'s numerator.
  - One generalizable test-harness finding from this work: simulating a
    plain `Tab`/`ArrowUp`/`ArrowDown` via
    `document.dispatchEvent(new KeyboardEvent(...))` sets `e.target` to
    `document` itself, not whatever's actually focused — breaks any
    `e.target.closest(...)`-based resolution in a global listener
    unless the test harness overrides `target` via
    `Object.defineProperty` before dispatch (previously only documented
    for `Ctrl+<letter>` combos specifically; this generalizes it).

- **Continuous probability distributions needing the real Gamma
  function — both stages shipped, closing out this entire `TODO.md`
  item.** `gamma(x)`, `gammapdf(x,k,theta)`/`gammacdf(x,k,theta)`,
  `chi2pdf(x,k)`/`chi2cdf(x,k)` (stage 1), then `tpdf(x,nu)`/
  `tcdf(x,nu)`, `fpdf(x,d1,d2)`/`fcdf(x,d1,d2)`, `betapdf(x,a,b)`/
  `betacdf(x,a,b)` (stage 2, final). The Gamma function itself (`gamma`)
  is the only one of the eleven exposed directly as a builtin, per the
  original scoping decision — `beta(a,b)` stays an internal-only helper.
  - **Shared machinery.** `lnGammaOf(x)` — the Lanczos approximation
    (Cornelius Lanczos, 1964, SIAM J. Numer. Anal.; the standard g=7,
    N=9 coefficient set, written fresh from the public formula, not
    copied from any existing Gamma-function package) — is the one
    primitive every distribution's PDF/CDF routes through, always in
    log space (a plain `Gamma(x)` overflows a double past x≈171, but
    the ratios/products these PDFs/CDFs actually need stay finite far
    beyond that). `regularizedLowerIncompleteGamma(s,x)` (stage 1) adds
    a series expansion for `x<s+1` and a continued fraction (modified
    Lentz's algorithm) for `x>=s+1`, both from the public A&S §6.5.29-
    6.5.32 description. `lnBetaOf(a,b)` and
    `incompleteBetaRegularized(x,a,b)` (stage 2) do the equivalent for
    the ordinary and regularized incomplete BETA functions — the
    regularized one via the A&S §26.5.8 continued fraction, also
    modified-Lentz, using the symmetry relation `I_x(a,b)=1-I_{1-x}
    (b,a)` to always evaluate on whichever side converges fast. None of
    this is exposed as a builtin; `gamma(x)` alone is.
  - **Dispatch**: all eleven functions use the same paren-gated
    literal-substring match every other multi-letter builtin in this
    file uses, added via two small shared call-shape helpers —
    `callDistFn(name,fn)` (x broadcastable + 1 plain scalar parameter;
    `chi2pdf`/`chi2cdf`/`tpdf`/`tcdf`) and `callDistFn2(name,fn)` (x
    broadcastable + 2 plain scalar parameters; `gammapdf`/`gammacdf`/
    `fpdf`/`fcdf`/`betapdf`/`betacdf`) — rather than one-off parsing
    code per function. Checked empirically (a throwaway MathField
    harness, jquery+mathquill.min.js) that none of the eleven names
    collides with MathQuill's native `autoOperatorNames` table.
  - **Domain conventions, consistent across all eleven**: every shape
    parameter (`k`/`theta`/`nu`/`d1`/`d2`/`a`/`b`) throws a named
    `"<fn>: <param> must be positive"` error when `<=0`; every
    bounded-below/bounded PDF returns `0` outside its support rather
    than throwing (`gammapdf`/`chi2pdf`/`fpdf` for `x<=0`; `betapdf` for
    `x` outside `[0,1]`); every bounded CDF clamps to `0`/`1` outside
    its support (`betacdf`) since a CDF is legitimately flat there, not
    an error. `tpdf`/`tcdf` are the one deliberate exception — Student's
    t has unbounded support, so `x` is never special-cased for `x<=0`.
  - **One real numerical-edge-case fix, caught before it shipped, not
    live**: `betapdf`'s log-space formula needs `(a-1)*log(x)` to
    contribute exactly `0` when `a===1`, even though `x` can be exactly
    `0` there (`Math.log(0)=-Infinity`, and `0 * -Infinity` is `NaN` in
    JS, not `0`, even though the true term is `0^0=1`). Guarded
    directly (`a===1`/`b===1` short-circuit to `0` regardless of what
    `Math.log(x)`/`Math.log(1-x)` evaluate to) rather than relying on
    IEEE-754 arithmetic to do the right thing, since here it doesn't.
  - **Verification — stage 1**: `gammapdf`/`gammacdf`/`chi2pdf`/
    `chi2cdf` cross-checked against known closed forms and each other
    (chi-squared is exactly the `k=df/2, theta=2` Gamma special case).
  - **Verification — stage 2, Node-level (55 checks, all passing)**:
    `incompleteBetaRegularized` verified independently of the three
    distributions that use it — `I_0.5(1,1)=0.5` (uniform case),
    `I_0.3(a,a)+I_0.7(a,a)=1` for `a∈{2,3,5,10}` (symmetry), and the
    general relation `I_x(a,b)=1-I_{1-x}(b,a)` holding for several
    `(x,a,b)` triples never used to derive the implementation. Student's
    t: `tpdf(0,1)=1/π≈0.31830988618` (Cauchy special case); `tcdf(0,nu)
    =0.5` for `nu∈{1,5,30,1000}`; `tcdf(1,1)=0.75`, cross-checked
    against the independent closed form `0.5+atan(1)/π`; `tpdf(1,10000)`
    and `tcdf(1,10000)` both agree with this file's own `normpdf(1)`/
    `normcdf(1)` to 4+ decimal places (large-`nu` → normal limit). F
    distribution (no clean textbook decimal, so self-consistency +
    cross-checks only): `fpdf(x,5,10)` and `fpdf(x,3,20)` both integrate
    (Simpson's rule, `[1e-6,100]`, 20000 steps) to `1.0000002`/
    `0.9999417`; `fcdf`'s own numerical derivative matches `fpdf` at
    three `(x,d1,d2)` triples to 4 decimal places (FTC check);
    `fcdf(0,5,10)=0`, `fcdf(10000,5,10)=1`; `fcdf(y/d1,d1,100000)`
    agrees with this file's own `chi2cdf(y,d1)` to 3 decimal places for
    two `(y,d1)` pairs (d2→∞ chi-squared limit). Beta: `betapdf(x,1,1)
    =1` at `x∈{0,0.5,1}` (the `a===1`/`b===1` edge case, checked
    exactly at the boundary points that matter); `betacdf(0.3,1,1)
    =0.3`; `betapdf(0.5,2,2)=1.5`; `betacdf(0.5,2,2)=0.5`;
    `betacdf(0,a,b)=0`/`betacdf(1,a,b)=1` for three `(a,b)` pairs.
    Domain guards and out-of-support return values (not `NaN`/an
    uncaught error) all confirmed for every function.
  - **Verification — stage 2, live, against the real running app (not
    just the Node extraction)**: served `src/` over a local HTTP
    server, drove a real headless-Chromium instance over the DevTools
    Protocol (an explicit, freshly-created `--user-data-dir`, never the
    system default profile, per this project's own documented near-miss
    lesson), and called the app's own real global `evaluateLatex()`
    directly — confirmed `tpdf(0,1)=0.31830988618`, `tcdf(0,5)=0.5`,
    `tcdf(1,1)=0.75000000000000018`, `betapdf(0.5,2,2)=1.5`,
    `betacdf(0.5,2,2)=0.50000000000000011`, `betapdf(0,1,1)=
    betapdf(1,1,1)=1` (both edge cases) all matching the Node-level
    numbers to float precision. Confirmed every domain guard
    (`nu<=0`/`d1<=0`/`d2<=0`/`a<=0`/`b<=0`) throws its named message,
    and — exhaustively, every parameter position of every one of the 6
    new functions (18 cases) — that a unit-bearing quantity (`5kg`) in
    any argument position throws the dimensionless guard. Confirmed a
    range value for `x` broadcasts correctly through both new call
    shapes (`tpdf(r,5)` for `r=[0,1,2,3]` via `callDistFn`;
    `betapdf(r,2,2)` for `r=[0.2,0.5,0.8]` via `callDistFn2`), each
    cross-checked against a hand-computed expected array. Then drove
    the real UI-level pipeline end to end — `createPendingLine()` →
    `convertToMath()` → `insertChar()` character-by-character exactly
    as a real keystroke would, including the final `"="` — and read
    back the rendered result widgets: `tpdf(0,1)=` displays `0.31831`,
    `tcdf(1,1)=` displays `0.75`, `fcdf(0,5,10)=` displays `0`,
    `fcdf(10000,5,10)=` displays `1`, `betacdf(0.3,1,1)=` displays
    `0.3`, `tpdf(1,10000)=` displays `0.241959` (matching `normpdf(1)`
    to 4 decimals); `tpdf(1,-5)=` and `betapdf(0.5,0,2)=` both correctly
    surface the visible `"⚠ <message>"` error widget (confirming the
    existing error-display machinery needed no changes for these new
    builtins). Confirmed all six names present in the inline-completion
    candidate list and the F1 help table/F2 insertion menu updated in
    the same style as every other builtin on this page.
  - Help-modal table, `F2` insertion-menu Statistics section, and the
    inline-completion candidate list all updated in the same spots and
    style stage 1 already established for `gamma`/`gammapdf`/`chi2pdf`.

- **2026-12-06 — Shipped `roots(expr,x,a,b)`, the real-roots-only
  scoped-down version of TODO.md's "General polynomial root-finding"
  item** (the full general, complex-inclusive version remains out of
  scope — see `TODO.md`'s own rewritten bullet for why). Finds every
  REAL root of `expr` as a function of `x` (the same generality
  `solve(expr,x)` already has — any expression, not literally
  restricted to polynomials) within the closed interval `[a,b]`:
  samples `expr` at `ROOTS_SAMPLES=2000` evenly-spaced points, records
  an exact-zero sample directly, bisection-refines every adjacent pair
  of samples with strictly opposite sign (bisection rather than
  Newton's method — a verified sign-change bracket is bisection's own
  guaranteed-convergent ideal case, sidestepping every one of
  `newtonSolve()`'s own zero-derivative/divergence failure modes),
  dedupes anything within `1e-6`, and returns every result as a sorted
  column matrix (always a matrix, even for one root). A sample that
  throws or comes back non-finite is skipped as a gap, not aborted
  over; a quantity-valued sample aborts the whole call instead (a
  structural mismatch, true uniformly across every sample point, not
  something that varies by value). Throws `"roots: no real root found
  in [a, b]"` (not an empty matrix) when nothing is found, matching
  `solve()`'s own existing "did not converge" precedent. `expr`/`x` are
  captured raw (`captureRawArg()`, `x` validated as a single bare
  identifier the same way `solve()`'s own second argument already is)
  since `expr` references `x` before it's bound to anything; `a`/`b`
  are ordinary eager `parseExpr()` calls (not raw, not broadcastable),
  guarded against both being quantity-valued and `a>=b`.
  - **Node-level verification (11 checks, all passing)**, run against a
    throwaway extraction of lines 1298-4934 of `notebook.html`
    (`broadcast()`/`broadcastUnary()` through the end of
    `evaluateLatex()`, including `findRealRoots()`): `roots(x^2-4,x,
    -10,10)` → `{-2,2}`; `roots(x^3-6x^2+11x-6,x,-10,10)` → `{1,2,3}`;
    `roots(x^2+1,x,-10,10)` throws "no real root found"; `roots(\sin
    (x),x,-10,10)` → 7 roots, matching `{-3π,...,3π}` to 1e-5;
    `roots(x,x,5,5)` and `roots(x,x,5,2)` both throw "a must be less
    than b"; a unit-bearing `5kg` as `a` throws the dimensionless
    guard; `x` pre-bound to `999` in `vars` is still correctly ignored
    in favor of the raw substitution variable.
  - **One required check's own numbers didn't produce the expected
    outcome — confirmed empirically, exactly as the spec asked, rather
    than assumed.** `roots((x-2)^2,x,-10,10)` was expected to
    demonstrate the documented even-multiplicity gap (a double root
    can't be found by sign-change detection) by throwing "no real root
    found". It doesn't: with `ROOTS_SAMPLES=2000` over `[-10,10]`, the
    grid step is exactly `0.01`, and `x=2` is an exact floating-point
    multiple of that step (`-10 + 20*1200/2000 === 2` with zero FP
    error) — the sampler lands dead-on `x=2` and records it directly
    via the exact-zero check, before sign-change detection would ever
    get a chance to miss it. This is a property of these specific
    round numbers coinciding with the grid, not a flaw in the
    even-multiplicity limitation itself: `roots((x-2.0003)^2,x,-10,10)`
    (a double root deliberately off the grid) does throw "no real root
    found", confirming the documented gap genuinely exists — it just
    isn't demonstrated by the exact numbers in the original spec.
    Verified both directions in Node AND live (see below).
  - **Live verification, served `src/` over a local HTTP server, driven
    with an isolated headless-Chromium instance over the DevTools
    Protocol** (explicit fresh `--user-data-dir`, confirmed distinct
    PID/profile from any real desktop browser window per this
    project's own documented near-miss lesson) — drove the real
    `createPendingLine()`/`convertToMath()`/`insertChar()` pipeline
    character-by-character exactly as a real keystroke would (including
    an explicit `mathField.keystroke("Right")` after each exponent, to
    step out of MathQuill's own non-auto-exiting superscript block —
    typing `x^2-4...` with no exit silently types the rest inside the
    exponent), then read back the rendered result widgets:
    `roots(x^2-4,x,-10,10)=` renders a 2-row matrix `{-2,2}`;
    `roots(x^3-6x^2+11x-6,x,-10,10)=` renders `{1,2,3}`;
    `roots(x^2+1,x,-10,10)=` surfaces the visible `"⚠ roots: no real
    root found in [a, b]"` error widget; `roots((x-2)^2,x,-10,10)=`
    renders a 1-row matrix `{2}` (the grid-coincidence case above,
    confirmed live, not just in Node); `roots(\sin(x),x,-10,10)=`
    renders a 7-row matrix matching the Node-level values to full float
    precision (confirming radians, not degrees); `roots(x,x,5,5)=` and
    `roots(x,x,5,2)=` both surface "⚠ roots: a must be less than b";
    `roots(x,x,5*kg,10)=` surfaces the dimensionless-quantity guard; and
    — on a document with an earlier line `x:=999` — a later
    `roots(x^2-4,x,-10,10)=` still correctly renders `{-2,2}` (confirming
    `x` is captured as the raw substitution-variable name, not resolved
    against the pre-existing document variable of the same name).
    Separately confirmed the F1 help-modal table includes a
    `roots(expr,x,a,b)` row (documenting both the real-roots-only scope
    and the even-multiplicity limitation) and `"roots"` is present in
    `BUILTIN_FUNCTION_NAMES` for inline completion. No `F2` insertion-menu
    button was added — confirmed `solve` itself has none either, so
    `roots` matches that existing precedent rather than inventing new
    `F2` coverage `solve` never got.

- **2026-12-07 — Fixed Enter at the start of the first line not pushing
  it down.** User report: "when i am the left of the first line and i
  press enter the line does not move downward." Routed to the
  `debugger` subagent.
  - **Root cause**: not structurally specific to the first line —
    `onEnter()` (the shared Enter chokepoint for math/graph/pending/
    heading/text-field lines) has always unconditionally inserted a new
    blank line AFTER the current one and moved focus there, ignoring
    cursor position entirely, for every line (confirmed live: a real
    CDP `Input.dispatchKeyEvent` Enter at the explicit absolute start of
    both a line-1 `"abc"` AND a line-2 `"xyz"` each produced a new blank
    line appended below, not one pushed above). That's README.md's own
    documented design for lines 2..N ("Enter starts a new line"), not a
    bug there, because the identical effect is already reachable for
    any of those by moving to the END of the line just before it and
    pressing Enter. The genuine gap: the very first line has no line
    before it, so that equivalent path doesn't exist for it — Enter at
    its absolute start was the only possible way to ask for a new first
    line, and nothing implemented it.
  - **Fix**: added `insertLineBefore()` (mirrors the existing
    `insertLineAfter()`) and `cursorAtLineLeftEdge(line)` — true only
    when the cursor sits in the field's own outermost MathQuill block
    with no left sibling (math/graph lines, mirroring the existing
    `cursorAtFieldRoot()` check) or at contenteditable offset 0 via the
    existing `caretOffsetIn()` (pending/heading lines); deliberately
    always `false` for matrix/program/text-field lines, whose own Enter
    has always unconditionally moved below regardless of cursor
    position per README's own spec for each. `onEnter()` now takes the
    "insert before, leave `line` itself where it is" branch only when
    `indexOf(line) === 0 && cursorAtLineLeftEdge(line)`; every other
    line/position combination — including cursor-at-start of line 2+,
    and cursor at a NESTED sub-block's own left edge (e.g. a fraction's
    numerator) on the first line — falls through to the exact prior
    "insert after" behavior, unchanged.
  - **Verified live** (headless Chromium over the DevTools Protocol,
    real `Input.dispatchKeyEvent` Enter keystrokes, not
    `.keystroke("Enter")` — per this project's own documented MathQuill/
    CDP gotcha for why that distinction matters): first-line math
    (`12+34`), graph (`x^2`), pending (`abc`), and heading (`My Title`)
    lines, cursor moved to the absolute left edge, each correctly
    produced a new blank line ABOVE with the original content/cursor/
    focus staying exactly where it was, now one line down. Regression-
    checked: the identical cursor-at-start Enter on a non-first line
    (idx 1) still inserts below as before; cursor at the END or MIDDLE
    of the first line still inserts below as before; cursor at a
    fraction numerator's own left edge (nested, not the field's true
    root) on the first line still inserts below, correctly distinguished
    from the field's absolute edge; a matrix/text-field line as line 1
    is entirely unaffected (confirmed `cursorAtLineLeftEdge()` returns
    `false` for both types, and matrix's own Enter routes through the
    separate, untouched `exitMatrix()`, never through `onEnter()` at
    all). `node --check` on the extracted script passes.
  - **Accepted limitation, stated deliberately**: matrix/program/
    text-field lines as the document's first line still don't get this
    push-down behavior even with the cursor at their own nominal
    "start" — left this way because each of those types' Enter is
    already documented (README.md) to unconditionally finish-and-move-
    below regardless of cursor position, and extending "absolute left
    edge" to a multi-field block introduces its own ambiguity (which
    field/row counts as "the start"?) not needed to resolve the
    reported bug.

- **2026-12-07 — Full Word-vs-livesheet cross-line editing behavior
  pass (Enter/Backspace/Delete/arrow-key/Home-End boundary behavior,
  every line type).** User report: "the settings of the lines are
  still not working like in Microsoft word" — asked for a genuine
  behavior matrix across Enter-splitting, Backspace, Delete, Home/End/
  arrow-key line-crossing, and cross-line selection, covering every
  line type, fixing every genuine gap and documenting any real scope
  decision rather than guessing. Routed to the `debugger` subagent.
  Every fix below was verified live (headless Chromium over the
  DevTools Protocol, real `Input.dispatchKeyEvent` keystrokes, never
  `.keystroke(...)`) with 35 passing before/after checks across both
  the newly-fixed behavior and a deliberate regression pass over every
  adjacent case the fixes could plausibly have touched.
  - **The headline finding: a confirmed, silent DATA-LOSS bug, not
    just a missing feature.** `deleteOutOf` (MathQuill's own Backspace/
    Delete-at-a-field's-edge callback) fires the INSTANT the cursor
    sits at that edge with nothing immediately adjacent in that
    direction — regardless of whether the field still holds content
    further away. Every single `deleteOutOf` handler in this file
    (`onDeleteOutOf` for math/graph lines, `matrixDeleteOutOf`,
    `onProgramDeleteOutOf`, `onTextMathDeleteOutOf` for text-field
    math regions) carried an explicit comment claiming the opposite —
    "MathQuill only calls this once the field is already empty" — and
    had NO actual emptiness check, just an unconditional remove.
    Confirmed live across all four: typing real content into a line
    (`"99"` on a math line, `"77"` into a program statement, `"42"`
    into a text-field math region, `"5"` into a 1x1 matrix, `"2"` into
    a 2-row matrix's last row), moving the cursor to that field's
    absolute LEFT edge (`moveToLeftEnd()`/Home), and pressing a single
    real Backspace silently DELETED THE WHOLE LINE/CELL/STATEMENT,
    discarding its content, in every one of those five cases — not a
    rare nested-fraction edge case, but the ordinary, ever-present
    "cursor happens to be at a field's own start" position. Almost
    certainly the actual mechanism behind the user's report, or at
    minimum a severe adjacent bug in the same area. Fixed by adding
    the actually-missing emptiness check to each handler (field/cell/
    statement's own `.latex() === ""`, or `isLineEmpty()` for an
    adjacent line — see below) before any destructive removal — a
    pure correctness fix (restores each handler's own ALREADY-
    documented/intended behavior), not a new design. Confirmed the
    genuinely-empty case (the feature's real, intended behavior) still
    works unchanged in every one of the five scenarios.
  - **New generic `isLineEmpty(line)` helper** — "has nothing been
    typed here" across every line type (pending/heading via
    `textContent`, math/graph via `.latex()`, matrix via its own
    1x1-empty-cell convention, text via the existing `isTextLineEmpty()`;
    program is never reported empty, since a program always reverts to
    "pending" the instant it's actually emptied — see
    `revertProgramToPending()`'s callers). Used by every new
    boundary-crossing Delete/Backspace case below to decide "removing
    the adjacent line loses nothing" when a real content MERGE isn't
    well-defined for that type.
  - **Enter-splitting, generalized and extended**:
    - The prior fix's own `indexOf(line) === 0` gate on "insert a blank
      line BEFORE instead of after" was itself still a bug for every
      OTHER line at its own absolute left edge: confirmed live that
      Enter at the exact start of a non-first line's text produced the
      blank line AFTER the original text with focus stranded there,
      instead of Word's actual behavior (blank line BEFORE, cursor
      stays glued to the unchanged original text, now one line down).
      Generalized the check to every line regardless of index — the
      mechanism (`insertLineBefore()`) was never actually index-
      specific, only the OLD trigger condition was overly narrow.
    - **New: Enter in the MIDDLE of a pending/heading line's text now
      genuinely splits it Word-style** (`splitLineAtCursor()`) —
      before-cursor text stays on this line, after-cursor text moves
      to a new line right after it, of the SAME heading level (Word's
      own "splitting a styled paragraph preserves that style for both
      halves"), cursor at the start of the moved text. The OLD
      behavior silently discarded everything after the cursor
      (inserted an unconditional blank line after, ignoring the
      existing text entirely) — confirmed this was a real, previously-
      unflagged gap, not merely untested.
    - Deliberately NOT extended to math/graph/matrix/program lines —
      each is one discrete, self-contained equation/structure, not
      prose; splitting one LaTeX tree into two at an arbitrary cursor
      position has no single well-defined meaning. Their Enter stays
      the unconditional "insert after" behavior exactly as before
      (matches README's own already-documented, cursor-position-
      independent Enter for matrices/program blocks) — confirmed live,
      unchanged.
    - **New, Word-accurate nuance on the left-edge case**: the new
      blank line inserted BEFORE a heading now ALSO becomes that same
      heading level (Word: splitting with nothing before the cursor
      preserves style on both halves) — but the blank line inserted
      AFTER a heading (the already-existing end-of-line case) stays
      plain "pending," left completely unchanged, because that
      actually already matches a different, specific real Word
      convention (a heading style's default "style for the following
      paragraph" is Normal/body text, by design, so you don't end up
      with a document of ten consecutive headings) — confirmed via
      reasoning from Word's own documented style-inheritance behavior,
      not a guess; the project's pre-existing behavior for that one
      case turned out to already be correct by coincidence.
  - **Backspace/Delete, Word-style merge for pending/heading lines**:
    Backspace at the absolute START of a non-empty pending/heading
    line now merges its text onto the END of the previous line, and
    Delete at the absolute END of one now merges the NEXT line's text
    up — both land the cursor exactly at the join point. Confirmed
    there was previously NO Delete-key handling anywhere in this file
    at all (grepped the whole file for the literal string `"Delete"` —
    zero matches before this fix), so Delete was a universal, silent
    dead key throughout the entire app before this pass. Both merges
    only perform a REAL text join when the adjacent line is ALSO
    pending/heading (unambiguous: plain text into plain text); when
    the adjacent line is a structured type (math/matrix/graph/program/
    text), merging plain text into it has no well-defined meaning, so
    that combination stays a deliberate no-op — EXCEPT the safe
    degenerate case of the adjacent line being completely empty
    (`isLineEmpty()`), where removing it loses nothing (the Delete-side
    mirror of Backspace already removing an empty adjacent line).
  - **Delete-at-boundary added for math/graph/matrix/program lines**
    (the task's own explicit scope for these types: boundary-crossing
    only, not their internal field-editing model) — same "remove the
    next line only if it's completely empty, otherwise no-op" rule as
    `onDeleteOutOf`'s backward-direction fix above, wired into
    `matrixDeleteOutOf`'s/`onProgramDeleteOutOf`'s own `dir === MQ.R`
    branch (previously both hard-returned immediately for any
    direction other than Backspace — Delete had no effect at all on
    these line types either). The program case is scoped to the
    program's own LAST field in reading order only, so an interior
    statement's own forward edge stays untouched (internal navigation,
    out of scope) — mirrors the matrix case already correctly scoping
    its OWN Backspace behavior to only the trailing cell.
  - **New: ArrowLeft/ArrowRight boundary-crossing for pending/heading
    lines.** Confirmed this was the one line-type/direction combination
    missing it entirely (every MathQuill-based line type already had
    it via `onMoveOutOf`/`matrixMoveOutOf`/`onProgramMoveOutOf`) — Left
    at a pending/heading line's absolute start, or Right at its
    absolute end, now steps into the end/start of the adjacent line,
    matching the standard convention every other line type already
    had.
  - **New: ArrowUp/ArrowDown boundary-crossing for program fields.**
    Confirmed there was no ArrowUp/ArrowDown handling anywhere for a
    program field before this fix (math/graph fields and matrix cells
    already had it). Scoped to the program's own FIRST/LAST field in
    reading order (`cursorAtFieldRoot()`, the same gate a plain math/
    graph line's own field already uses), so Up/Down on an interior
    statement stays untouched (internal program navigation, already
    covered by Tab/Left/Right).
  - **Confirmed via regression (unchanged by this pass)**: Home/End on
    a pending/heading line already correctly jump to that line's own
    start/end (not the whole document) via the browser's native
    contenteditable behavior; `Shift+Home`/`Shift+End` (jump to the
    first/last line of the whole document) and `Shift+ArrowUp`/
    `Shift+ArrowDown` (the existing whole-LINE multi-select-and-copy
    feature) are both completely unaffected; matrix Up/Down row-
    stepping is unaffected; mid-line Backspace/Delete (plain single-
    character deletion, not at either edge) still falls through to
    native contenteditable behavior unchanged; a math line's Enter
    mid-expression still unconditionally inserts a blank line after.
  - **Explicitly escalated, NOT built — a real product/scope decision,
    not a bug fix**: genuine Word-style cross-line TEXT-RANGE selection
    (Shift+Arrow extending a sub-line-granularity selection that can
    start/end in the middle of any line, then Backspace/Delete/typing
    replacing the whole selected range) does not exist in this app at
    all, confirmed live: `Shift+ArrowDown` from the middle of a line's
    text does NOT extend the browser's native `Selection`/`Range`
    object across the line boundary (confirmed via
    `window.getSelection().toString()` staying empty and anchor/focus
    nodes staying on the original line) — it instead triggers the
    ALREADY-SHIPPED, entirely different whole-LINE multi-select-and-
    copy feature (2026-12-03), which already occupies that exact
    keystroke for a deliberately coarser (whole-line-only) selection
    granularity. Building genuine Word-style text-range selection
    would need either a different keybinding than Word's own
    convention (since `Shift+Arrow` is already claimed) or a redesign
    of the existing whole-line feature to disambiguate "Shift+Arrow at
    a line edge = extend by whole line" from "Shift+Arrow mid-line =
    extend a sub-line range" — plus real new design work for what
    typing/Backspace/Delete do when a selection spans INTO or OUT OF a
    structured math/matrix/program field (replacing part of a LaTeX
    tree with a selection anchor inside it has no obvious single
    meaning). Exactly the scale of decision the task asked to flag
    rather than guess at — surfaced to the manager, not built.
- **2026-12-07 — Genuine Word-style cross-line text-RANGE selection,
  built.** The feature escalated (not built) by the pass just above,
  with its two open design decisions (keybinding, selection model)
  resolved by the manager, then routed to `frontend` as a normal build
  task. `Alt+Shift+ArrowLeft`/`Alt+Shift+ArrowRight` now extend a
  genuine character-granularity selection that can start or end in the
  middle of any pending/heading line's own text and spans across line
  boundaries — a capability this app never had before at any
  granularity finer than a whole line. Plain `Shift+ArrowUp`/
  `ArrowDown` (the existing whole-line-only selection, shipped
  2026-12-03) is untouched: confirmed live via regression that it still
  selects whole lines and its own `Ctrl+C` still produces the same
  readable per-line text, with the new selection's own `textSelection`
  state confirmed to stay inactive throughout.
  - **A brand-new selection model (`textSelection`), not the native
    browser `Selection`/`Range`** — confirmed structurally in the design
    pass that each notebook line is its own separate `contenteditable`
    island (and math/matrix/graph/program lines are MathQuill fields,
    not DOM text at all), so a native `Range` genuinely cannot span
    them. Mirrors `lineSelection`'s own anchor+focus shape
    (`anchorIdx`/`focusIdx`) but adds `anchorOffset`/`focusOffset`: a
    real character offset into that end's own line when it's pending/
    heading, or `null` meaning "this end's line is a structured math/
    matrix/graph/program/text line, included as one atomic whole" —
    there is no partial-selection state into a structured line's own
    MathQuill tree anywhere in this feature, by design.
  - **Extending** (`textSelectionStepRight()`/`textSelectionStepLeft()`)
    moves the focus one character, or one whole atomic structured line,
    per press — crossing a line boundary happens in the exact same
    step as running off the current line's end, mirroring the plain
    `ArrowLeft`/`ArrowRight` boundary-crossing fix shipped the same day
    as the design pass. Landing on or passing through a structured
    line always selects it as one atomic whole in a single step; there
    is no way to end extension "half inside" one. Confirmed live
    (headless Chromium over the DevTools Protocol, real
    `Input.dispatchKeyEvent` keystrokes — `.keystroke()` silently no-ops
    for this, see `livesheet-live-verify`): repeated `Alt+Shift+Right`
    from mid-line grows the highlight character by character, crosses
    cleanly into a math line as one atomic step, then crosses back out
    into the following pending line and correctly resumes
    character-granularity extension there.
  - **Deletion/replace while active** (`deleteTextSelection()`):
    `Backspace`/`Delete` remove exactly the covered range with no
    insertion; typing any single plain character removes the same
    range and inserts that character at the join point. Every fully-
    covered line (any structured line, or a pending/heading line
    passed all the way through while extending) is removed outright;
    a partially-covered pending/heading end is trimmed to just its
    surviving substring. When both ends are partially-covered pending/
    heading lines, the survivors are merged via the EXISTING
    `mergeLineIntoPrevious()` exactly as the design called for; the
    other three end-type combinations (one or both ends a removed
    structured line) each have their own explicit handling, including
    the degenerate case where every line the selection touched gets
    removed outright — a fresh blank pending line is inserted at that
    exact spot (`insertPendingLineAtIndex()`) so there's always
    somewhere for the join point/typed character to land. Confirmed
    live across every shape: a 3-line selection (partial pending +
    whole math line in the middle + partial pending) typed-over and
    Backspace/Delete-only; a single whole math line selected and
    typed-over; two consecutive whole math lines selected and
    typed-over; and a backward (`Alt+Shift+Left`) extension crossing a
    whole math line into a partially-covered pending line on the far
    side, typed-over.
  - **`Ctrl+C`** copies the same composite way as the plan specified:
    `textSelectionClipboardText()` contributes the raw covered
    substring for a partial pending/heading end (already plain,
    readable text) and the exact same `lineToDocEntry()` +
    `readableLatexText()` text the whole-line feature already produces
    for every fully-covered line, joined with `"\n"`. Confirmed live
    against the real `window.__pendingClipboardText` global the
    `"livesheet:copy"` navigation trick reads (same mechanism the
    whole-line feature already uses — see that feature's own comment
    for why this goes through Qt's `QClipboard` instead of
    `navigator.clipboard.writeText()`).
  - **Visual highlight**: a fully-covered line (any type) gets a new
    `.text-range-selected-line` class — the identical tint as the
    whole-line feature's own `.line-selected`, kept as a separate class
    so the two independent selection features never fight over
    ownership of one shared class. A partially-covered pending/heading
    line instead gets the covered SUBSTRING actually wrapped in an
    inline `<span class="text-range-selected-partial">`, built via
    `createTextNode()`/a fresh child element rather than `innerHTML`
    (so arbitrary typed text, including a literal `<`/`&`, never needs
    escaping) and un-wrapped back to a single flat text node
    (`line.el.textContent = line.el.textContent`) on every re-render —
    a class toggle alone (the whole-line approach) can't express
    "highlight part of this line's own text," which is exactly the gap
    the task's own spec flagged ahead of time.
  - Confirmed via a live CDP session that the pure logic is
    structurally sound across every branch (both-partial-merge,
    whole+partial in either order, whole+whole, and the single-line
    partial-replace case), not just the specific scenarios named in the
    task's own verification checklist — each exercised with real
    keystrokes against the real MathQuill fields and real `lines[]`
    array, not a Node-level copy of the logic alone.

- **2026-12-09 — Manager-done: heading/text-field color and font-size
  pass, per direct user request.** `.line.heading-title` (Title),
  `.line.heading-paragraph` (Paragraph), `.line.heading-subparagraph`
  (Subparagraph) and `.line.text-line` (the text-field line type) each
  got an explicit `color` for the first time (previously unset,
  inheriting the theme's own `--ink`): `#00008b` (standard dark blue),
  `#3b5fc0` (a lighter blue), `#7a9ee0` (lighter still), and `#000000`
  (black) respectively. `.line.text-line`'s own `font-size` also
  dropped from `1.3em` to `0.95em` so the four now decrease strictly
  in the order the user asked for — Title (`1.9em`) > Paragraph
  (`1.25em`) > Subparagraph (`1.05em`, unchanged) > Textfield
  (`0.95em`, was previously the second-LARGEST of the four, bigger
  than both Paragraph and Subparagraph). Small enough (four CSS rules)
  to do directly rather than round-trip through a subagent, and done
  immediately/synchronously specifically to avoid a concurrent-edit
  collision with the other `notebook.html`-touching work delegated
  the same session. `node --check` and a full `./bin/build` both
  confirmed clean; not live-verified in a browser (pure CSS, low risk,
  and the build's own successful render pipeline load is the real
  smoke test here).
  - **Flagged, not fixed, pending user confirmation**: literal black
    text on the text-field line type is only readable in this app's
    light/"paper" theme (`--bg: #ffffff`). In the default dark theme
    (`--bg: #0e0e10`, near-black), black text on a near-black
    background is effectively invisible. Implemented exactly as
    requested rather than silently substituting a different color,
    since this is a reversible, low-stakes styling choice the user
    may already intend only for light mode (or use predominantly) —
    but worth a follow-up if dark-mode use makes this a real problem.

- **2026-12-09 — Text fields: `Ctrl+Shift+4` direct keybinding, true
  multi-line content via `Shift+Enter`, and word-processor-style
  `Tab`/`Shift+Tab` indenting, per direct user request.** Three
  additive changes, all scoped to plain-prose text segments only
  (`wireTextSegmentKeydown()`, ~line 9860) — an embedded math region's
  own Tab/Enter (`createTextMathField()`) is completely untouched.
  - `Ctrl+Shift+4` is a direct keyboard shortcut for the F2 menu's own
    existing "line-text" action (`f2NewLine(convertToText)`), added
    right alongside the Ctrl+Shift+1/2/3 heading block in the global
    keydown listener. Unlike the heading shortcuts, it has NO "only an
    untouched pending line" precondition — `f2NewLine()` already
    inserts a new line after whatever's currently focused (or a fresh
    one if nothing is), so it works from anywhere, confirmed live from
    a non-empty math line. Matched on `e.code === "Digit4"`, not
    `e.key`, for the same layout-independence reason the Ctrl+Shift+1/
    2/3 block documents.
  - `Shift+Enter` inserts a literal `"\n"` within the current segment
    via a new `insertTextAtCaretInSegment()` helper — purely additive;
    plain `Enter`'s existing "finish the whole line" behavior is
    completely unchanged (checked and still regresses correctly).
  - `Tab`/`Shift+Tab` now insert a literal `"\t"` at the caret instead
    of navigating between segments — the segment-to-segment
    navigation they used to do is gone for plain prose specifically.
    `ArrowLeft`/`ArrowRight` (unchanged code — confirmed byte-for-byte
    identical to before this change) remain the way to move between
    segments and in/out of the whole text-field line; confirmed live
    they still do.
  - **A real, non-obvious browser bug found and fixed during live
    verification, not anticipated by the design**: when a literal
    `"\n"` lands as a text segment's own LAST character (the ordinary
    "Shift+Enter at the end of what you've typed so far" case),
    Chromium's native text-insertion silently snaps the very next
    keystroke to land BEFORE that newline instead of after it — even
    though `window.getSelection()` correctly and stably reports the
    caret's own Range offset as being after it. Confirmed via a
    genuine CDP `Input.insertText` call and a real `Input.
    dispatchKeyEvent`, not just a `document.execCommand` artifact —
    and confirmed it's specifically a trailing LINE BREAK that's
    affected (a trailing `<br>` has the identical bug; a trailing
    `"\t"` does not). This is the well-known "a trailing `<br>` needs
    a filler node to be reachable" contenteditable quirk, just
    manifesting for a raw `"\n"` text character. Fixed with the
    standard remedy: `insertTextAtCaretInSegment()` appends an
    invisible `TEXT_SEGMENT_CARET_MARKER` (`"​"`) right after a
    newline that would otherwise be the segment's last character, and
    leaves the caret sitting between the two — real (if invisible)
    content after the newline is what stops Chromium from snapping
    back. A pre-existing marker at the caret (repeated `Shift+Enter`,
    or `Tab` right after one) is trimmed back out first so it never
    accumulates more than one. The marker is stripped via a new
    `stripTextSegmentMarker()` at both places that read a text
    segment's raw `textContent` for output rather than live editing —
    `lineToDocEntry()` (export/clipboard) and `collectDocumentForSave()`
    (save/load) — so it can never leak into exported or saved text.
  - Help modal's "Text fields" table updated: the line-type table's
    own text-field row and the "Text fields" section both now mention
    `Ctrl+Shift+4`; the old single "Tab/Shift+Tab/arrows" row is split
    into separate prose-indent, math-region-navigation, and
    arrows-only rows reflecting the new split behavior.
  - Live-verified via the DevTools-Protocol CDP fallback
    (`claude-in-chrome` not connected this session) against a fresh,
    isolated headless Chromium instance (explicit `--user-data-dir`,
    confirmed no port-bind collision with the environment's shared
    chromium-headless service): `Ctrl+Shift+4` from a non-empty math
    line creates and focuses a new text-field line without requiring
    an empty pending line first; `Shift+Enter` + more prose lands both
    lines of text in the same segment/line (`lines.length` unchanged,
    exact combined text `"first line of prose\nsecond line of prose"`
    confirmed, not just "contains a newline"); plain `Enter`
    afterward still creates exactly one new notebook line (regression
    check); `Tab` inserts a real tab character with measured non-zero
    visible rendered width (not a no-op, not zero-width), doesn't
    change `lines.length` or segment count, and leaves focus in the
    same segment; `ArrowLeft`/`ArrowRight` still correctly cross
    between a prose segment and an adjacent embedded math region; and
    `Ctrl+Shift+1` (headings) still converts a pending line in place
    with zero interference from the new `Ctrl+Shift+4` block.

- **2026-12-09 — Fixed Save/Export silently swallowing the real OS-level
  reason a write failed.** User report: "saving as a file give an
  error" — the exact text given was "Could not write to
  /home/user/Documents/livesheet.json: Permission denied". That literal
  string does not exist anywhere in this codebase, and the build was
  confirmed current (no stale binary) — `Backend::saveDocument()`
  (`src/backend.cpp`) only ever returned a bare `bool`, and `Main.qml`'s
  `saveToPath()` showed a generic `"Failed to save %1"` with no OS
  reason at all on failure; `exportLatex()`/`exportPdf()` had their own
  separate, differently-worded `"Could not write " + path` with no
  reason either. Live-reproduced the real gap instead (Ctrl+S against a
  real now-missing directory from a prior session's persisted
  `lastDocumentPath`): confirmed the actual current-build message is
  the generic one, with zero mention of why. Separately confirmed via a
  standalone `QFile::errorString()` probe that Qt's own OS-level
  reason for a permission-denied directory is literally the string
  `"Permission denied"` — i.e. the user's reported text is exactly the
  natural, idiomatic message this codebase *should* have been showing
  but structurally could not, since it never captured `errorString()`
  anywhere. Fixed by changing `Backend::saveDocument()`'s return type
  from `bool` to `QString` (`""` on success, else `"Could not write to
  %1: %2"` with the real `QFile::errorString()` as `%2`), updating
  `Main.qml`'s `saveToPath()` to use that string directly for
  `showStatus()` on failure, and applying the identical `: %2` suffix
  to `exportLatex()`/`exportPdf()`'s own pre-existing failure messages
  for consistency (same `QFile::open()` failure shape, previously
  worse off — no reason surfaced at all). Added a new QtTest
  (`saveDocumentReturnsOsReasonOnFailure`) asserting the returned
  message is non-empty and names the real reason; `bin/test` (11/11)
  and `bin/build` both pass. Live-verified all of: (1) Save-As to a
  nonexistent directory now shows `"Could not write to <path>: No such
  file or directory"` (screenshot-confirmed against the rebuilt real
  app); (2) Save-As to a genuinely writable path still shows `"Saved to
  <path>"` and the file is actually written with correct content
  (regression check — the success path is unaffected); (3) a Ctrl+S
  resave to an already-known path still succeeds the same way; (4) the
  Export dialog's "Export .tex" button, hit with the same kind of
  nonexistent-directory path, now shows `"Failed: Could not write to
  <path>: No such file or directory"` instead of the old no-reason
  text. Deliberately did not change `loadDocument()`'s own silent-empty-
  string-on-failure behavior (a missing/unreadable file during auto-
  load or Open is still meant to degrade silently rather than show an
  error — see its own doc comment) since that's a different, correct-
  as-is contract, not the same gap. One thing left unconfirmed rather
  than guessed: whether the user's literal reported path (`/home/user/
  Documents/livesheet.json`) was a real `EACCES` (a `/home/user`
  directory existing but unwritable on their machine) or something
  else — on this dev machine `/home/user` doesn't exist at all, so the
  identical path here produces `ENOENT` ("No such file or directory"),
  not `EACCES`; the fix surfaces whichever reason is real in either
  case, so this doesn't block the fix, but it's why the user's exact
  wording couldn't be reproduced byte-for-byte, only the mechanism and
  message *format* that would produce it.

- **2026-12-09 — Widened compound-name-via-subscript to accept a
  multi-letter word (`K_rate`, `F_total`), not just one letter/Greek
  token or a plain integer — a follow-on to the 2026-12-04 `K_A`/`F_1`
  feature above, per a tradeoff the manager presented and the user
  explicitly resolved** (the user wanted longer, more descriptive
  variable names; livesheet deliberately restricts bare identifiers to
  one letter because a bare letter-run like `xy` already means implicit
  multiplication, mirroring Mathcad — letting a bare run register as
  ONE multi-letter name instead would make the same keystrokes mean two
  different things depending on context. The user chose to widen only
  the SUBSCRIPT half of the existing compound-name feature, never a
  bare unprefixed run, keeping `xy` unconditionally `x*y` everywhere).
  Implementation (`frontend`), entirely in `src/notebook.html`, exactly
  the one change specified:
  - `matchCompoundSubscriptAt()`'s content-validation step gained a
    third accepted shape, `/^[a-zA-Z]+$/.test(raw)`, alongside the
    existing single-identifier-token and plain-integer checks. Both of
    this function's existing callers (`parseDefinitionLHS()` for
    declaring `K_rate:=...`, and `evaluateLatex()`'s `parseAtom()` for
    using `K_rate` in an expression) picked this up automatically with
    no call-site changes, exactly as the function's own shared-helper
    design intended.
  - Updated the function's own header comment, two comments at its
    call sites, and the F1 help-table row (`"Compound name via
    subscript"`) to reflect the widened grammar.
  - Confirmed live (real MathQuill fields, real `evaluateLatex()`, CDP
    against a served copy of `src/notebook.html`) and in a throwaway
    Node copy of the function: `K_{rate}:=5` then a later line
    `K_{rate}=` reads back `5`; a bare `xy=` with `x:=3`,`y:=4` defined
    still reads back `12` (implicit multiplication — explicit
    regression check, confirmed completely unaffected since
    `matchIdentifierAt()` itself, what a bare run of letters matches
    against, was never touched); the existing `K_A`/`F_1`/`F_{12}`
    single-letter/integer-subscript cases still resolve exactly as
    before (regression). Confirmed the documented safe-degradation
    case empirically rather than assuming it: typing `K`, `_`, `m`,
    `a`, `x` live does NOT produce the literal text "max" for the new
    regex to accidentally match — MathQuill's own `autoOperatorNames`
    auto-tokenizes it mid-keystroke into `K_{\max}` (the native
    upright-text max-function command), which contains a backslash and
    so correctly fails the new `/^[a-zA-Z]+$/` check exactly like
    before this change, falling through to the same pre-existing
    `"subscript indexing requires a matrix variable"` error — no crash,
    no new failure mode, byte-for-byte the same message a user would
    have gotten before this widening. `bin/build` untouched (no C++
    changes); this is a pure `src/notebook.html` grammar widening.

- **2026-12-09 — Added a vector field plot, a third graph-line mode
  alongside the existing 2D-curve/3D-surface pair**, per two design
  questions the manager resolved with the user beforehand (not
  re-derived by the implementing session): (1) input method — the user
  defines two ordinary scalar component functions first (`P(x,y):=...`,
  `Q(x,y):=...`, using this app's existing, completely unchanged
  function-definition machinery), then plots with a new call shape,
  `vectorfield(P,Q)`, typed into a graph line's own expression field —
  no new inline vector-expression syntax; (2) arrow style — unit-length
  arrows only (direction, not magnitude), the user's explicit choice
  over magnitude-scaled arrows for simplicity. Implementation
  (`frontend`), entirely in `src/notebook.html`:
  - `isVectorFieldExpr()` checks whether the typed expression's raw
    LaTeX literally starts with `vectorfield(` or `vectorfield\left(` —
    checked in `renderGraph()` BEFORE `detectGraphMode()`'s own
    evaluate-and-catch 2D/3D heuristic ever runs, since there's no
    ambiguity to resolve for this syntax (unlike the 2D/3D case, which
    genuinely needs to evaluate once to tell them apart).
  - `matchVectorFieldCallArgs()`/`parseVectorFieldCall()` extract and
    validate the two arguments: each must be a single bare identifier
    (`matchIdentifierAt()`, the same token every other name in this
    grammar uses) naming an already-registered entry in
    `collectDefinitions()`'s own `defs.funcs` map, and each must take
    exactly 2 parameters. A missing/undefined name or wrong arity
    throws a clear, named error (`"vectorfield: Z is not a defined
    function"`, `"vectorfield: T must take exactly 2 parameters (x,y),
    got 1"`), caught in `renderGraph()` and shown via the existing
    `appendErrorResult()` "⚠ message" widget (the same one a failed "="
    evaluation on a math line already uses) rather than a crash or a
    silent blank plot.
  - `callDefinedFn2()` calls a plain `{params, body|program}` function
    value with 2 arguments, reusing the EXACT calling convention
    `evaluateLatex()`'s own `parseAtom()` function-call case already
    uses (start from whatever vars are in scope, override just the
    function's own parameter names, dispatch to `runProgram()` for a
    program-block function body or `evaluateLatex()` otherwise) — no
    new calling mechanism invented.
  - `renderVectorField()` samples a `GRAPHVF_SAMPLES` (15) x 15 grid
    over the SAME `[-GRAPH_DOMAIN, GRAPH_DOMAIN]` domain on BOTH axes
    (reused for consistency, no new domain-customization syntax, per
    this app's deliberately minimal "one placeholder" philosophy). At
    each grid point it calls P/Q, normalizes the result to unit length,
    and draws a short line segment plus a small two-stroke arrowhead
    (`appendVectorArrow()`, new `.graph-vector` CSS class) — all via
    plain hand-drawn SVG, no library, consistent with
    `renderGraph3D()`'s own wireframe-mesh approach. A sample that
    throws skips just that one arrow (same "a gap instead of something
    spurious" philosophy the 2D curve's own asymptote handling already
    documents); a point where the field is exactly `(0,0)` also draws
    nothing there rather than a NaN-length arrow or a crash. Unlike
    `renderGraph()`'s own non-uniform per-axis pixel scaling (fine
    there since x's domain and y's auto-scaled VALUE range are two
    different quantities), this mode uses ONE shared, uniform scale for
    both axes — x and y are the same kind of quantity here (two spatial
    coordinates), and mismatched scaling would visually distort every
    arrow's direction into an ellipse instead of a circle for a
    rotational field. The `"y ="`/`"z ="` label span is blanked for
    this mode (nothing meaningful to show).
  - Added a `vectorfield(P,Q)` row to the F1 help modal's "Graphs"
    table, and `"vectorfield"` to `BUILTIN_FUNCTION_NAMES` (the inline
    code-completion dropdown's candidate list) even though it's not
    part of `evaluateLatex()`'s own grammar at all — the completion
    feature serves any field including a graph line's own expression
    field, the only place this name is ever meaningful.
  - Live-verified (CDP against a served copy of `src/notebook.html`,
    headless Chromium, `insertChar()` replay — never `.typedText("=")`
    directly, never `.keystroke("Enter")`, per this project's own
    documented MathQuill/CDP gotchas): defined `P(x,y):=-y`,
    `Q(x,y):=x` (a rotational field) and confirmed `vectorfield(P,Q)`
    renders 224 arrows (225 grid points minus the one genuine zero at
    the origin, `P(0,0)=Q(0,0)=0`) — numerically spot-checked 4 grid
    points' computed unit directions against `(-y,x)/|(-y,x)|` exactly,
    and visually confirmed via screenshot that the arrows circle
    cleanly around the origin. Separately defined `R(x,y):=x`,
    `S(x,y):=y` (a radial field, also zero at the origin) and confirmed
    `vectorfield(R,S)` correctly omits only that one arrow (672 = 224 ×
    3 line segments, same count) and visually radiates outward from the
    origin. Confirmed `vectorfield(Nope,R)` (a too-long name, falls
    into the "must be a single identifier" branch) and
    `vectorfield(Z,R)` (a genuinely undefined single-letter name, falls
    into the "is not a defined function" branch) each surface their own
    distinct clear error text; confirmed `vectorfield(T,R)` where
    `T(x):=x` throws the wrong-arity error. Confirmed regression: an
    ordinary 2D curve (`x^2`) and 3D surface (`x^2+y^2`) on separate
    graph lines still render exactly as `"2d"`/`"3d"` mode with the
    correct `"y ="`/`"z ="` label, completely unaffected by this third
    mode's own detection check running first. `bin/build`/backend
    untouched — this is a pure `src/notebook.html` addition.

- **2026-12-09 — Manager-done: spell check (English + Dutch) for
  prose, per direct user request ("add spell check in english and
  dutch for the title > paragraph >> upto the text").** Scoped to
  exactly the prose-bearing line types — heading-title/paragraph/
  subparagraph and a text field's own plain-prose segments — never
  math/matrix/program/graph fields (MathQuill content, not free text,
  so spellcheck has nothing meaningful to check there).
  - `src/notebook.html`: `convertToHeading()` now explicitly sets
    `line.el.spellcheck = true` (a heading reuses the same
    `contentEditable` div a pending line already had, and
    `createPendingLine()` sets `spellcheck = false` there — undecided
    content that might still become math/matrix/etc. — so this flips
    it for the one case where the content is now definitely prose).
    `createTextSegmentEl()`'s own `el.spellcheck = false` flipped to
    `true` for the same reason. Every OTHER `spellcheck = false` site
    in the file (`createPendingLine()`, `revertToPending()`,
    `revertProgramToPending()`, `revertTextToPending()`) is
    deliberately untouched — those are all the "undecided/reverted
    pending" case, never prose.
  - `src/Main.qml`: the `WebEngineView` now has an explicit `profile:
    WebEngineProfile { spellCheckEnabled: true; spellCheckLanguages:
    ["en-US", "nl"] }` — confirmed via this machine's installed
    `plugins.qmltypes` that `WebEngineProfile.spellCheckEnabled`
    (bool) and `spellCheckLanguages` (`QStringList`) are real,
    current properties on this Qt 6.12 WebEngine build before writing
    this, not guessed at. `"nl"` (not a region-specific `"nl-NL"`) is
    Chrome's own standard code for Dutch, which has no regional
    variant in Chromium's spellcheck list; `"en-US"` matches every
    other Chromium-based tool already used on this machine. Chromium
    checks a word against EVERY enabled language at once and only
    flags it if it's misspelled in all of them simultaneously — the
    standard multi-language spellcheck behavior, not a custom mix.
  - **Verification, and its real limit**: `bin/build`/`bin/test` both
    pass (11/11); the app launches with no QML error (confirms the
    new `profile: WebEngineProfile { ... }` block is valid QML against
    this Qt version, not just plausible-looking). The DOM-level half
    was confirmed live via CDP against a served copy of
    `notebook.html` in headless Chromium: a fresh heading line's own
    element and a fresh text-field segment's own element both report
    `spellcheck === true` immediately after conversion, while a
    plain, still-undecided pending line stays `false` — exactly the
    intended scope, nothing missed or over-reached.
    **Not independently confirmed**: actual red-squiggle spellcheck
    behavior inside the real compiled Qt app, or that a Dutch
    dictionary is actually fetchable/present. Native-app UI automation
    in this sandbox (hyprctl's own dispatch syntax here turned out to
    be a custom Lua-call form, `hl.dispatch(hl.dsp.window.<something>)`,
    not the classic `focuswindow address:...` string the rest of this
    project's own skills document — never found the right dispatcher
    name) couldn't reliably focus a freshly-launched test window to
    drive it, so this stopped short of a visual confirmation rather
    than guess at a workaround. Separately, this machine's existing
    Chromium-based tools (grepped every `.bdic` file present) only
    have an `en-US` dictionary cached — no Dutch one — and Chromium
    normally fetches a missing language's dictionary over the network
    on first use, so Dutch spellcheck may show nothing at all here
    until that download succeeds (an environment/connectivity
    question, not a configuration bug: the English half's dictionary
    is already proven present and the same mechanism should apply).
    If Dutch spellcheck doesn't visibly work for the user, check for
    an actual network-fetch failure before suspecting the config.

- **2026-12-09 — Backend-done: embedded images, the export/backend half.**
  Per the user's own resolved decisions (insert via both clipboard paste
  AND a file-picker dialog; images embedded as base64 directly in the
  save-file JSON, not referenced by path — that half is pure
  `notebook.html`/JS, a concurrent `frontend` delegation, not this one;
  an inserted image must also appear in `.tex`/PDF export), this covers
  exactly the third decision: making an "image" line actually render into
  exported LaTeX/PDF output. `src/notebook.html` is untouched by this half
  — a deliberate boundary, to avoid the two concurrent delegations
  colliding on the same file.
  - `src/backend.h`: `Block::Type` gained `Image`; `Block` gained a
    `QString mime` member (empty for every non-image block, one of
    exactly `"image/png"`/`"image/jpeg"`/`"image/gif"` for an image
    block — the three formats notebook.html's paste/file-picker handling
    supports, per the exact data contract specified up front).
  - `src/backend.cpp`: `parseDocument()` now also reads `"image"` →
    `Block::Image` and the sibling `"mime"` field. `blocksToLatex()`'s
    signature grew two new parameters, `outputDir`/`baseName` (both
    default to empty, so every pre-existing call site/test with no image
    blocks is unaffected), plus an optional out-param `QString
    *errorMessage`. For each `Image` block it now: base64-decodes
    `content` (`QByteArray::fromBase64`), picks a file extension from
    `mime` (png/jpg/gif, defaulting to png for anything unrecognized —
    the same "degrade gracefully" spirit `parseDocument()`'s own
    unknown-type fallback already has), writes the bytes to
    `<outputDir>/<baseName>-image-<N>.<ext>` (N incrementing per image
    actually written in the document, starting at 1), and emits
    `\includegraphics[width=\linewidth]{<bare filename>}\par\medskip` —
    a bare relative filename only, never an absolute path, so the `.tex`
    and its image siblings stay a portable pair if moved together. A
    failed image write sets `*errorMessage` to a human-readable reason
    (incorporating `QFile::errorString()`, matching this file's existing
    `saveDocument()`/`exportLatex()` failure-message convention) and stops
    processing further blocks, rather than silently skipping the image or
    writing a corrupt partial file.
  - `exportLatex()`/`exportPdf()`: both now call `blocksToLatex()` with
    the real output directory/base name (derived from the export path
    they already have — `QFileInfo::absolutePath()`/`completeBaseName()`)
    and check `errorMessage` BEFORE opening/writing the `.tex` file at
    all, so a failed image write is reported cleanly via the existing
    `exportFinished(false, ...)` signal rather than leaving a stray
    empty/partial `.tex` behind. Both preambles gained
    `\usepackage{graphicx}` alongside the existing `\usepackage{amsmath}`
    (needed for `\includegraphics`, not loaded before this).
  - **Tests** (`tests/livesheet_tests.cpp`, all 14 passing, no
    regressions): `parsesEachLineTypeFromJson()` extended to also cover
    an `"image"` line's `mime` field; three new tests —
    `latexExportWritesImageFileAndReferencesIt()` (decodes a real tiny
    embedded base64 PNG fixture, confirms the written sibling file's
    bytes match exactly and the returned LaTeX references it by bare
    filename, not the temp dir's absolute path),
    `latexExportNumbersMultipleImagesAndPicksExtensionFromMime()` (two
    images in one document number sequentially and each pick the
    extension matching ITS OWN mime, not just the first image's), and
    `latexExportReportsImageWriteFailure()` (a non-existent output
    directory surfaces a named `errorMessage`, not a silent skip/crash).
  - **End-to-end verification against the real compiled app** (beyond
    `bin/test`, per this project's own standing "pdflatex's exit code can
    lie" rule — see the `livesheet-backend-gotchas` skill): built a
    standalone harness linking the real `backend.cpp` (not a mock),
    constructed a document JSON with an embedded tiny base64 PNG exactly
    the shape `notebook.html`'s contract specifies, and ran it through
    both export paths. `exportPdf()`: the sibling `document-image-1.png`
    file was written byte-for-byte identical to the decoded source; the
    generated `.tex` was syntactically sound (`pdflatex` compiled it
    clean); and — specifically checking the thing the exit code alone
    can't prove — `pdfimages -list` on the resulting PDF confirmed a real
    embedded image object (plus its alpha-mask object) on page 1, not
    just a process that exited 0. `exportLatex()`: same sibling-file
    write confirmed for a `.jpg`-mime image to a valid directory, and a
    deliberately-missing output directory produced the expected clean
    `exportFinished(false, "Could not write image file ... No such file
    or directory")` signal instead of a crash or silent no-op. Re-ran the
    pre-existing `latexExportUsesParagraphAndSubparagraphCommands`-style
    tests too: unaffected, confirming non-image export still works
    exactly as before.
  - **File-picker native integration (`src/Main.qml`) — verified
    empirically, no QML changes needed.** The task asked specifically
    whether a plain HTML `<input type="file">`, clicked programmatically
    (the shape the `frontend` delegation's new file-picker shortcut
    uses), actually pops a working native dialog through `WebEngineView`
    with zero QML changes, since `Main.qml` has no `fileDialogRequested`
    handler at all today. Confirmed live: launched a standalone QML test
    harness (a `WebEngineView` with the same "no handler" shape as the
    real `Main.qml`, loading a throwaway page with a hidden `<input
    type="file">`) with `QTWEBENGINE_REMOTE_DEBUGGING` enabled, and
    clicked the input via a CDP `Runtime.evaluate(..., {userGesture:
    true})` call — CDP-injected gestures are trusted by Chromium, so this
    satisfies the file picker's user-activation requirement the same way
    a real click would, without needing any real OS-level mouse/keyboard
    input. A genuine native GTK file-chooser dialog opened automatically
    as its own new top-level window (confirmed via `hyprctl clients`
    showing a new floating window from the same PID, and a `grim`
    screenshot of it showing a fully real, functional file browser) —
    **no `fileDialogRequested` handler, no QML change of any kind,
    required.** `Main.qml` is left untouched by this feature.
    **Not independently re-confirmed**: that selecting a file in that
    dialog and clicking Open actually delivers the file back to
    `input.files`/fires the page's `change` event — attempted via
    physical `wtype` keystrokes into the dialog, but stopped partway
    through after focus silently drifted mid-sequence onto an unrelated
    real window (the user's own open terminal, title "Todo.md items"),
    which received two harmless stray `Tab` keystrokes (no `Enter`, no
    destructive action — but still an unwanted keystroke injection,
    exactly the risk `livesheet-live-verify` warns a synthetic-input
    pass onto this shared desktop can cause). Stopped rather than keep
    retrying blind keystrokes once that happened. This remaining half is
    standard, long-established Chromium file-input behavior (not
    something QtWebEngine has ever been found to diverge on the way it
    diverged on the web Clipboard API — see that skill's own clipboard
    entry) rather than a genuinely open question, but is flagged here
    honestly as not re-proven live in this session, rather than silently
    assumed.
- **2026-12-09 — Frontend-done: embedded images, the notebook.html half
  (the concurrent `backend` entry above covers the export/`.tex`/PDF
  side against this exact JSON contract).** Per the user's own three
  resolved decisions (insert via both clipboard paste AND a file-picker
  dialog; images embedded as base64 directly in the save-file JSON, not
  referenced by path, for portability; an inserted image must also
  appear in PDF/LaTeX export — the `backend` half above). Exactly three
  supported formats (`image/png`/`image/jpeg`/`image/gif`) — anything
  else (SVG, BMP, WebP, ...) is rejected with a brief, auto-dismissing
  on-screen notice, never a crash or silent no-op. `src/backend.cpp`/
  `.h`/`Main.qml` are untouched by this half — same deliberate file
  boundary the backend entry above describes, to avoid the two
  concurrent delegations colliding.
  - **New line type `"image"`**: a `<div class="line image-line">`
    holding one `<img>`, genuinely atomic and non-editable — no caret/
    partial-content concept at all, the same "whole line is the atomic
    unit" treatment this session's own Word-parity audit already
    established for matrix/graph/program/text lines at THEIR outer
    boundary. `line.el` gets `tabindex="-1"` (the same "programmatically
    focusable, never a tab stop" convention the `#f2-panel` overlay
    already uses) since there's no MathQuill field or contenteditable
    region anywhere in it for keyboard focus to land on otherwise.
    `convertToImage(line, mime, data)` builds it; `wireImageLineKeydown()`
    gives it its own Backspace/Delete/Enter/Tab/arrow handling, since none
    of the existing per-field keydown machinery (`resolveMathField()`,
    `wireLineKeydown()`, MathQuill's own `handlers`) has anything to
    attach to for a line with no field at all — confirmed live that the
    big document-level keydown listener's own `hostLine`-resolution
    guard lets a keystroke on a focused image line fall through
    completely untouched (none of its per-type checks match "image"
    either) and reach this dedicated listener exactly like an ordinary
    un-intercepted keystroke would.
  - **Every `line.type` dispatcher got its "image" case** (per this
    project's own standing rule — see `livesheet-add-ui-feature`):
    `focusLine()` (focuses the container directly, `toEnd` is simply
    irrelevant for an atomic line), `cursorAtLineLeftEdge()` and
    `isLineEmpty()` (both explicitly `false`/never-empty — a program
    line is the existing precedent for "never empty by construction"),
    `lineToDocEntry()` (export: `{type:"image", content, mime}`, the
    one entry shape with a field beyond `{type, content}` — "mime" sits
    alongside "content", never replacing it, and no other entry kind
    gets one), `lineToSaveEntry()`/`applySavedLineEntry()` (save format:
    `{type:"image", mime, data}` — deliberately a different field name,
    "data" vs. export's "content", since the two formats are kept
    completely separate by design, per this function's own pre-existing
    header comment). `collectDefinitions()` needed no new case at all —
    its existing `if (l.type !== "math") continue;` catch-all already
    skips anything unrecognized, exactly like an unnamed matrix or a
    bare program block already does.
  - **Paste anywhere**: a document-level `paste` listener checks
    `clipboardData.items` for an `image/...` item FIRST, before touching
    anything else about the pasted data — if none is found, the listener
    is a complete no-op and the browser's own default paste (plain text
    into whatever's focused) proceeds untouched. An image item of ANY
    type claims the paste outright (`preventDefault()`) so an unsupported
    format never ALSO triggers default paste alongside the rejection
    notice. `FileReader.readAsDataURL()` → `insertImageFromDataUrl()` →
    `f2NewLine()` — reusing the Ctrl+Shift+4 text-field shortcut's own
    "insert after whichever line is focused, or a fresh pending line if
    none is" convention verbatim, not a new insertion rule.
  - **File-picker shortcut: `Ctrl+Shift+5`** — the next free
    `Ctrl+Shift+<digit>` slot after headings (1/2/3) and the text-field
    shortcut (4); confirmed live (and via grep, before claiming it) that
    Digit5 had no existing binding anywhere. Clicks a hidden
    `<input type="file" accept="image/png,image/jpeg,image/gif">`; its
    own `change` handler runs the same mime-check + FileReader +
    `insertImageFromDataUrl()` path paste uses. Matched on `e.code`'s
    physical `Digit5` (not `e.key`), same layout-independence reasoning
    as the existing Ctrl+Shift+1/2/3/4 shortcuts; unconditional
    `preventDefault()`/`stopImmediatePropagation()` the instant the combo
    matches, same as Ctrl+Shift+4.
  - **Clipboard-copy guard**: `lineToDocEntry()` is also reused by the
    existing whole-line (`Ctrl+C` on a multi-line selection) and sub-line
    text-range clipboard features, both of which previously ran every
    entry's `content` through `readableLatexText()` unconditionally. An
    image entry's `content` is raw base64, not LaTeX — both call sites
    now special-case `entry.type === "image"` to contribute a plain
    `"[image]"` placeholder instead, confirmed live that neither the
    whole-line nor the text-range clipboard text ever leaks the raw
    base64 payload.
  - **Unsupported-format rejection**: `showTransientNotice(message)`, a
    small auto-dismissing banner (reusing the existing `--error`/`--bg`
    custom properties, no new colors) — deliberately NOT tied to any one
    line/field the way `appendErrorResult()` is, since a paste or
    file-pick can be rejected before any line exists to attach a result
    widget to.
  - **Help modal**: a new "Images" table (paste/`Ctrl+Shift+5`/rejection/
    atomic-line behavior/save-load-export), plus a row in the existing
    "Line types" table, matching the house style the Ctrl+Shift+4 rows
    already set.
  - **Live-verified** (headless Chromium + raw CDP over a native
    `WebSocket`, per `livesheet-live-verify`'s documented fallback —
    `claude-in-chrome` wasn't connected this session; used a freshly
    created, isolated `--user-data-dir`+distinct debugging port,
    confirmed via its own launch log and process list before trusting
    it, per this project's own standing lesson about a shared CDP port
    in this sandbox): a real PNG pasted via a synthetic `ClipboardEvent`
    (`DataTransfer`+`File`) correctly inserted an image line whose
    `<img src>` byte-for-byte matches the pasted data; the
    `Ctrl+Shift+5` shortcut correctly resolves and clicks the hidden
    file input (confirmed via a monkey-patched `.click()` plus
    `preventDefault()`); a REAL file selection via CDP's
    `DOM.setFileInputFiles` against an on-disk PNG correctly fired the
    input's own native `change` event end to end, inserting an image
    line whose stored base64 exactly matches the real file's bytes;
    `collectDocumentForSave()` → `loadDocumentFromJson()` round-tripped
    a 4-line document (heading/math/image/pending) with the image
    reappearing pixel-identical (same mime, same base64, same `<img
    src>`); `collectDocument()` produced the exact `{type:"image",
    content, mime}` export shape; Backspace and Delete while an image
    line was directly focused each removed exactly that one line and
    correctly moved focus into the preferred neighbor (previous for
    Backspace, next for Delete, falling back to whichever exists);
    ArrowUp/Down/Left/Right crossed both OUT of a focused image line
    into the adjacent line AND INTO an image line from an adjacent
    math/pending line's own boundary-crossing arrow handling, with zero
    changes needed to any existing line type's own navigation code
    (confirmed this falls out entirely from `focusLine()`'s new "image"
    case, since every existing boundary-crossing call site already goes
    through `focusLine(lines[idx], toEnd)` generically); an unsupported
    `image/svg+xml` paste was rejected cleanly (no crash, line count
    unchanged, a `"[image]"`-free, correctly-worded transient notice
    shown); a plain `text/plain` paste was confirmed completely
    unaffected (`preventDefault()` never called); and a screenshot
    confirmed a real (non-1×1) image renders correctly in the document
    flow at its natural size when under `#notebook`'s own 820px cap,
    plus a visible focus highlight when the image line is directly
    focused.

- **2026-12-09 — Debugger-done: fixed the quit-time Save/Don't Save/
  Cancel prompt no longer appearing (app quit directly instead).**
  User-reported same day. The manager's own TODO.md hypothesis (one of
  the two dirty-tracking variables documented 2026-12-05 had gone out
  of sync) was investigated and ruled out — both variables and the
  dirty-check logic itself (comparing `collectDocumentForSave()`
  against `window.__lastSavedDocumentJson`) were working exactly as
  designed. **Real root cause**: `Main.qml`'s `ApplicationWindow` had
  no `onClosing` handler at all — the ONLY path that ever reached the
  dirty-check/prompt logic was the in-page Ctrl+Q shortcut's
  `"livesheet:quit"` fake-navigation. Any other way of closing the
  window (the title-bar/X button, a window-manager close keybind — a
  real xdg-shell "close" request, not a literal Ctrl+Q keystroke)
  bypassed it entirely and fell through to `ApplicationWindow`'s
  default close handling, which just quits. Confirmed live: Hyprland's
  own graceful close dispatch (`hl.dsp.window.close`) on a document
  with real unsaved edits quit immediately with no prompt, while Ctrl+Q
  on the identical unsaved state correctly showed it.
  - **Fix**: added `onClosing`, and factored the shared "ask the page
    if it's dirty, then either prompt or quit" logic (previously
    inlined in the `"livesheet:quit"` branch) into one
    `checkDirtyThenQuitOrPrompt()` function called from both places.
  - **A second, self-caught regression in the first attempt**: a naive
    `onClosing` that unconditionally vetoed the close and re-ran the
    dirty check hung the app indefinitely (~80% CPU, confirmed via
    `ps`) on a perfectly clean document's Ctrl+Q, which should have
    quit instantly. Root cause: `Qt.quit()` itself also requests this
    window to close, re-firing `onClosing` — an unconditional veto
    fights its own quit forever. Fixed with a `property bool
    reallyQuitting` guard, set `true` immediately before every one of
    the three `Qt.quit()` call sites in the file (the quit-confirm
    dialog's "Don't Save" button, the post-save-then-quit callback, and
    `checkDirtyThenQuitOrPrompt()`'s own clean-document case) and
    checked at the top of `onClosing` to let the second,
    `Qt.quit()`-induced close request through normally. Confirmed this
    was a genuine NEW regression (not pre-existing) by `git stash`-ing
    the fix, rebuilding, and re-running the identical scenario against
    the pre-fix code, which quit correctly.
  - **Verified live** (real compiled `build/livesheet`, Hyprland
    `hl.dsp.window.close` for the window-manager-close path and the
    in-page Ctrl+Q shortcut for the other, `ps`-based process-liveness
    checks throughout rather than trusting any single screenshot): all
    4 combinations (clean/dirty document × Ctrl+Q/window-manager-close)
    now behave correctly — a clean document quits immediately either
    way, a dirty document shows the Save/Don't Save/Cancel prompt
    either way, and each of the three buttons still quits/saves/cancels
    correctly afterward. `bin/build` succeeds with no new warnings.

- **2026-12-09 — Debugger-done: spell check (English + Dutch) — the
  real, visually-confirmed fix for the gap the 2026-12-09 "Manager-
  done" entry above had already flagged as unconfirmed.** That entry's
  own speculation ("Chromium normally fetches a missing language's
  dictionary over the network on first use") turned out to be
  incorrect for this build: confirmed via `strings` on
  `libQt6WebEngineCore.so` that Qt6 WebEngine as packaged here ships
  ZERO `.bdic` dictionary files of its own and has NO online-download
  fallback at all (unlike a full Google Chrome build) — it only ever
  reads whatever `.bdic` files already exist locally, by default at
  `base::DIR_APP_DICTIONARIES` (confirmed via a `journalctl` log line
  naming the exact searched path: `<app dir>/qtwebengine_dictionaries`,
  which didn't exist). **Root cause**: `spellCheckEnabled`/
  `spellCheckLanguages` were correctly wired up in `Main.qml` the whole
  time — there was simply nothing on disk for either locale to check
  against, on this machine or (per the above) by design on any machine
  running this same QtWebEngine package, not just this one.
  - **Fix**: generated real `en-US.bdic`/`nl.bdic` dictionaries (no
    root/system-package-install needed): downloaded the
    `hunspell-en_us`/`hunspell-nl` Arch packages directly via `pacman
    -Sp`'s own URLs + `curl`/`tar`, extracted their `.dic`/`.aff`
    pairs, and ran Qt's own `qwebengine_convert_dict` tool (ships with
    `qt6-webengine`) to produce the `.bdic` files. Committed them
    directly into the repo at `src/dictionaries/en-US.bdic`/`nl.bdic`
    (692459/1920222 bytes) rather than regenerating them at build time,
    so a fresh checkout never needs `hunspell`/root access as a build
    dependency. `bin/build` now copies them to
    `build/qtwebengine_dictionaries/` after `make` (Chromium's own
    default search path for a not-yet-installed binary).
    `pkgbuild/PKGBUILD`'s `package()` instead installs them to
    `/usr/share/livesheet/dictionaries` (the default app-dir-relative
    search would otherwise resolve to the wrong, non-FHS
    `/usr/bin/qtwebengine_dictionaries` for a real installed package,
    since the binary itself installs to `/usr/bin/livesheet`); `src/
    main.cpp` sets `QTWEBENGINE_DICTIONARIES_PATH` to that installed
    path, but only when it actually exists on disk (the env var is a
    full override of Chromium's search path, not an addition to it, so
    setting it unconditionally would have broken the dev-build case,
    which relies on the untouched default).
  - **Verified live, visually** (the one thing explicitly NOT confirmed
    before): launched the real, freshly-`bin/build`'t `build/livesheet`
    (dictionaries arriving purely via the new build-script step, not a
    manual copy) and typed deliberately misspelled English and Dutch
    text into a heading and a text-field line. A `grim` screenshot
    (after an earlier false negative from screenshotting the WRONG
    Hyprland output entirely — this machine has two monitors, and the
    livesheet test window was on the second one — confirmed via
    `hyprctl monitors -j`/`hyprctl clients -j`'s own `monitor` field
    before retrying) showed the characteristic red squiggly underline
    under every deliberately misspelled word in both languages
    ("incorrecly", "misspeled", "wrod" in English; "foutievle",
    "typefuoten" in Dutch), and NOT under any correctly-spelled word.
  - **Known limitation, deliberately accepted**: the
    `QTWEBENGINE_DICTIONARIES_PATH`-override branch in `main.cpp`
    (the packaged-install case) could only be verified by code review,
    not a live run — this dev machine has no passwordless `sudo`, so
    `/usr/share/livesheet/dictionaries` could not actually be created
    to exercise that branch for real. The dev-build path (`bin/build`
    → `build/qtwebengine_dictionaries/`) IS fully live-verified, per
    above.

- **2026-12-09 — Debugger-done: fixed the heading/title trigger
  ("`# `" etc.) no longer converting a line once it's been typed into
  and deleted back to empty.** User-reported same day. **Root cause**:
  `wirePendingInput()`'s bare-trigger-character dispatch (`"#"`→
  heading, `"["`→matrix, `"{"`→program, `"@"`→graph, `'"'`→text) is
  gated on `line.type === "pending"` — but typing any real character
  into a line immediately converts it to `"math"` (via this same
  dispatcher's own catch-all fallthrough) and nothing ever converted
  it back once the user deleted all the way back to empty, leaving the
  line permanently stuck as an empty, untriggerable `"math"` line.
  Matrix/program lines already had the equivalent fix
  (`revertToPending()`/`revertProgramToPending()`, called from their
  own `deleteOutOf` handlers the instant their one remaining
  cell/statement empties) — a plain math/graph line's `deleteOutOf`
  never had the matching call.
  - **Fix**: `revertToPending()` (previously matrix-only) now also
    clears `line.mathField`, and `convertToMath()`'s own `edit` handler
    calls it (deferred via `setTimeout`, to avoid reentrant DOM surgery
    from inside MathQuill's own keystroke call stack or this file's
    buffered-paste-replay loop) whenever the field's `latex()` becomes
    `""` — re-checking `line.type`/`line.mathField === mathField`/
    `latex() === ""` again once deferred, in case the line was removed,
    re-converted, or retyped into before the deferred callback runs.
    Reuses `focusLine(revertToPending(line), true)` — the exact pattern
    `matrixDeleteOutOf()` already uses — so the caret actually lands in
    the new pending div rather than nowhere.
  - **Verified live** (real `Input.dispatchKeyEvent` keystrokes against
    a served copy over CDP): typed real content into a line, deleted it
    back to empty, typed `"# "` — correctly converted to a heading, as
    reported. Regression-checked: (a) partially deleting but leaving
    some content still doesn't revert (only a genuinely empty field
    does); (b) a line created empty via the F2 insertion menu (never
    typed into at all) is unaffected, since it was never non-pending to
    begin with; (c) emptying and reusing a NON-first line behaves
    identically; (d) matrix's own pre-existing revert-on-empty
    mechanism is untouched and still works.
  - **Deliberately accepted limitation**: graph lines share the
    identical `deleteOutOf`/gap-in-principle, but were NOT fixed, since
    the reported bug's own natural reproduction path (typing plain
    content, then deleting it) always produces a `"math"`-typed line
    first (`wirePendingInput()`'s catch-all), never a `"graph"` one
    directly — there is no way to reach the reported symptom via a
    graph line, so fixing it there would be unrequested, unverified
    scope creep rather than part of this fix.

- **2026-12-09 — Debugger investigated: "can't insert a line above a
  graph line that's first in the document" — does NOT reproduce; no
  code change made.** User-reported same day; TODO.md's own filed
  hypothesis ("a graph line has no text-field/MathQuill root for
  `cursorAtFieldRoot()`/`cursorAtLineLeftEdge()` to recognize") is
  factually incorrect and contradicted by both the code and this very
  file's own existing record: `cursorAtLineLeftEdge()` has included
  `line.type === "graph"` in the exact same branch as `"math"` since
  the function's own introduction (2026-12-07's "full Word-parity
  editing audit", already committed well before this bug was filed),
  and that session's own verification (see the "2026-12-07 — Fixed
  Enter at the start of the first line" entry above) explicitly lists
  "first-line ... graph (`x^2`) ..." among the cases tested and
  confirmed working at the time.
  - Re-verified independently, from scratch, against the current
    `build/livesheet` (not just trusting the old record) via real
    `Input.dispatchKeyEvent` keystrokes through
    `QTWEBENGINE_REMOTE_DEBUGGING`, across 4 distinct realistic
    reproductions: (1) a freshly live-typed graph line with content,
    `Home` then `Enter`; (2) a freshly live-typed, still-EMPTY graph
    line, `Enter` with no `Home` needed; (3) a 2-line document with the
    graph first, navigating UP into it via a real `ArrowUp` from the
    line below, then `Home`/`Enter`; (4) a document restored via
    `loadDocumentFromJson()` (the Open/startup-auto-load path, as
    opposed to live-typing the line into existence) whose only line is
    a graph. All four correctly produced a new blank `"pending"` line
    inserted BEFORE the graph line, with the graph line's own content/
    cursor/focus left exactly where it was — the exact behavior the
    bug report says is missing.
  - **Conclusion surfaced to the manager, not silently closed as a
    guess**: no defect was found to fix. Either the user's report
    reflects something this investigation didn't reproduce (a
    different action than "Home/navigate-to-start then Enter", or a
    transient/environment-specific issue), or it was filed without
    re-checking against the already-shipped 2026-12-07 fix. Worth
    asking the user what exact steps they took, since none of the four
    natural reproductions attempted here showed the reported symptom.

- **2026-12-09 — Frontend-done: `zeros(n)`/`zeros(m,n)`/`eye(n)` matrix
  constructors.** User-requested same day. Ordinary builtins in
  `evaluateLatex()` (not a new line type, not restricted to appearing
  right after `:=`) — `zeros(n)` an n×n all-zeros matrix, `zeros(m,n)`
  an m×n one, `eye(n)` an n×n identity. `eye` is a deliberate plain
  alias onto the existing `identity(n)` implementation
  (`callScalarToMatrixFn(identityOf)`), not a second maintained copy —
  checked first for any existing precedent of this evaluator supporting
  an alternate name as two separate implementations (none found;
  `\gcd`/`\operatorname{lcm}`'s dual dispatch is a MathQuill-token-
  collision workaround for the *same* name, not an alternate-name
  case), so a bare alias is both simplest and avoids the two names ever
  silently drifting apart. `zeros` needed its own new call-shape helper
  (`parseZerosCall()`) since every existing argument-count helper in
  this file has a fixed arity and none supports an optional second
  argument; `zeros(n)` is handed through as `zerosOf(n, n)` so
  `zerosOf()` itself only ever deals with the two-argument case.
  - Checked empirically (a throwaway MathField, same method as every
    other builtin in this file): neither "eye" nor "zeros" collides
    with MathQuill's native `autoOperatorNames` table — both come back
    as plain typed letters, so both get the same literal-substring-
    gated-on-"(" dispatch every other multi-letter builtin name here
    uses.
  - Verified with a Node-level test of the extracted pure evaluator
    logic (`zeros(3)`/`zeros(2,3)`/`zeros(1,4)`/`eye(4)` producing the
    correct matrix values; `eye(3)` producing the exact same result as
    `identity(3)`; `zeros(0)`/`zeros(2.5)`/`zeros(-1,2)`/`eye(0)`/
    `zeros()` all throwing; `zeros(2)+eye(2)` correctly usable inside
    an arithmetic expression, not just standalone) — 11/11 passed.
  - Live-verified against the real running `src/notebook.html` (a
    freshly isolated headless-Chromium instance over CDP, confirmed
    distinct PID/profile from the real desktop browser before use, per
    this project's own standing lesson on that): `zeros(3)=`,
    `zeros(2,3)=`, and `eye(4)=` each rendered the correct matrix
    (read back cell-by-cell via `.matrix-cell` DOM nodes, not just
    eyeballed — `eye(4)` confirmed as exactly the 4×4 diagonal-1s
    pattern); `zeros(2)+eye(2)=` confirmed the constructors compose in
    an ordinary expression; `zeros(0)=` and `eye()=` (missing argument)
    each produced this project's existing visible "⚠ ..." error widget
    (`appendErrorResult()`), not a silent no-op or an unhandled JS
    exception.
  - Added `zeros`/`eye` to the F1 help table, the F2 insertion menu's
    Matrices row, and the inline-completion candidate list
    (`BUILTIN_FUNCTION_NAMES`) — the same three places every other
    multi-letter builtin name in this file is listed.

- **2026-12-10 — New permanent live regression suite: `bin/test-live`.**
  Requested by the manager so a future session can run one command
  after any change and know at a glance whether something broke,
  including the class of bug `bin/test` (the QtTest C++ suite) cannot
  see at all: a native-dialog-only or Qt/QML-shell-only regression. A
  completely separate, additive script — never touches `bin/test`.
  - Drives the REAL COMPILED `build/livesheet` end to end (not just
    `src/notebook.html` standalone): every line type, every documented
    keyboard shortcut, every F1-listed builtin function, the whole F2
    insertion menu, spell check, and the native Save/Open/Export/quit-
    prompt dialogs that only exist in the compiled shell. 229 checks
    total, organized to mirror the F1 help overlay's own categories.
    Tooling per `livesheet-live-verify`: CDP (`Runtime.evaluate`,
    `Input.dispatchKeyEvent`) for everything that can go through the
    page, `wtype`+`hyprctl` only for the native-dialog flows that
    genuinely need a real OS-level keypress/window-focus (confirmed
    this session that CDP-synthesized events do not reliably reach the
    quit-navigation flow the way a real keypress does — not an app bug,
    just this testing environment's limit, so the native-dialog tests
    deliberately use `wtype`, not CDP, for anything touching that path).
  - Anti-drift by construction where practical: reads the app's own
    live source-of-truth tables (`GREEK_LOWER`/`GREEK_UPPER`, every
    discovered F2 `data-action` kind, the evaluator's own builtin-name
    list) rather than a second hardcoded copy, so a newly added Greek
    letter, F2 item, or builtin automatically gets covered (or flagged
    as a gap) without the suite itself needing an edit.
  - **Found and fixed a real, previously-undiscovered bug in
    `src/Main.qml` while building this**: `pushJsonToPage()` (the
    function behind BOTH the Ctrl+Shift+P Open dialog and the
    auto-load-last-document-on-startup path) spliced the raw JSON text
    read off disk directly into a `runJavaScript()` source string
    unquoted — `"loadDocumentFromJson(" + json + ")"` — instead of
    passing it as a properly `JSON.stringify()`-escaped string
    argument the way `saveToPath()` already correctly does for the
    identical need a few lines away. The unquoted splice made the JS
    engine evaluate the file's `[{...}]` text as a literal JS ARRAY
    EXPRESSION, which `loadDocumentFromJson(jsonString)` then passed
    straight into `JSON.parse()` — and `JSON.parse()` coerces a
    non-string argument via its own `.toString()` first, so an array
    of plain objects always stringified to the literal text
    `"[object Object]"`, throwing `SyntaxError: "[object Object]" is
    not valid JSON` on every single real saved document, not just an
    edge case. In other words: opening ANY previously-saved file, and
    auto-loading the last session's document on startup, were both
    silently completely broken. Confirmed by directly replaying the
    exact buggy concatenation over CDP against a real instance
    (reproduced the identical `SyntaxError`), then confirmed the fix
    (wrapping `json` in `JSON.stringify()` before embedding) resolves
    it, by real end-to-end save-then-reopen round-trips through the
    compiled app.
  - Along the way, also found and fixed a real baseline-initialization
    bug in the same file's `onLoadingChanged` handler: on a genuinely
    first-ever launch (nothing ever saved/opened), `window.
    __lastSavedDocumentJson` was never set, so `checkDirtyThenQuitOr
    Prompt()`'s dirty check always came back true — Ctrl+Q on a
    completely untouched document incorrectly showed the "Unsaved
    changes" prompt instead of quitting immediately. Fixed by
    initializing that baseline from the page's own
    `collectDocumentForSave()` immediately after load, before any
    auto-load-last-document logic runs.
  - Confirmed the suite actually catches a real regression, not just
    that it passes against already-correct code: reverted the
    `pushJsonToPage()` fix above, rebuilt, re-ran — `bin/test-live`
    failed exactly the one affected check ("Ctrl+Shift+P opens a saved
    document, replacing the current one"), with every other check
    (including the other 2 native-dialog checks) still passing — then
    restored the fix, rebuilt, and reconfirmed all 229 checks green.
  - Run it with `bin/test-live` (rebuilds first) or `bin/test-live
    --no-build` (uses the existing `build/livesheet` as-is);
    `bin/test-live --only-native` skips straight to the native-dialog
    sections for a much faster inner loop while iterating on just
    those.

- **2026-12-10 — Fixed two matrix-input bugs found from a user report**
  ("typing `[` then numbers/a comma doesn't let me build a matrix, and
  typing `;` gives `…`; separately, a matrix built at the start of a
  line can't be extended with `+`/`-` another matrix after it").
  Reproduced live (both headless-Chromium CDP and the real compiled
  app via `wtype`) before touching any code, per the debugger's own
  standing discipline — the user's own wording didn't literally match
  any single mechanism, so the exact trigger took real experimentation
  to pin down:
  - **Root cause (confirmed, not guessed)**: typing `[1,2]` and then
    EXPLICITLY typing the closing `]` yourself — a perfectly natural
    thing to do, the same typeover convention this app already relies
    on for every auto-paired `(` — moves the cursor PAST the
    just-closed bracket (MathQuill's own standard behavior). Continuing
    with `;3,4` to add a second row then fell through to the UNRELATED
    `;`→`\ldots` range-operator shortcut (`cursorInsideBracketLiteral()`
    correctly reports the cursor is no longer inside — it genuinely
    isn't), silently producing `2*[1,2]…3,4` with no error at all
    instead of the second row the user was still trying to type.
    Reproduced the EXACT user-reported symptom this way, live, before
    writing any fix.
  - **Fix**: a new `cursorRightAfterBracketLiteralClose(mathField)`
    helper (mirrors `cursorInsideBracketLiteral()`'s own internals —
    confirmed empirically that `mathField.__controller.cursor[-1]` is
    the same bracket command object, `ctrlSeq === "\left["`, once its
    matching `]` has just been typed) lets `insertChar()`'s `;` branch
    step back inside via a plain `.keystroke("Left")` (the same
    recovery a real Left-arrow press already provides) before typing
    the literal `;`, instead of falling through to `\ldots`.
  - **Adjacent cases explicitly checked, not assumed safe**: a plain
    range definition (`i:=0;5`) with no bracket nearby — unaffected,
    `cursor[-1]` there is a digit node, not a bracket, so the new
    branch never fires. A matrix-of-matrices nested literal
    (`[[1,2];[3,4]]`, 2026-12-04) — unaffected, confirmed live that
    `cursorInsideBracketLiteral()` ALREADY returns true right after the
    inner `]` (the cursor is still inside the OUTER bracket's own
    block at that point), so the new fallback is never even reached
    for that case; the ambiguity only exists at the exact instant the
    cursor sits adjacent to a bracket with NO enclosing bracket left at
    all, which is unique to the reported scenario.
  - **A second, independent bug found live while investigating the
    first, not itself part of the user's report**: a matrix CELL's own
    value can itself be an inline literal too (F1 help: "each cell its
    own expression," already-shipped 2026-12-04 design) — but the
    matrix-cell `,`/`;` keydown handling (a separate code path,
    document-level, not `insertChar()`) unconditionally treated every
    `,`/`;` as "add a column"/"add a row" to the OUTER grid, with NO
    `cursorInsideBracketLiteral()` check at all. Typing `[1,2;3,4]` as
    one cell's own value silently exploded into extra outer
    cells/rows instead of becoming that cell's nested literal (e.g. a
    1×1 matrix intended to hold `[1,2;3,4]` in its one cell instead
    became a 2×2 grid of scalars). Fixed by applying the identical two
    checks (`cursorInsideBracketLiteral()`/
    `cursorRightAfterBracketLiteralClose()`, against the CELL's own
    field) to both the cell's `,` and `;` handlers, falling through to
    MathQuill's own default literal-character insertion when either is
    true. Confirmed the ordinary (non-nested) case — typing `,`/`;` in
    a cell to grow the OUTER grid — still works unchanged.
  - **A third thing found, deliberately left UNFIXED — a genuine
    product question, not a technical gap**: the user's second
    complaint ("I can type a matrix but can not get behind it to add
    or subtract another matrix to it") is real and reproducible —
    typing `+`/`-` directly while still focused in an unnamed matrix's
    trailing cell (without first pressing Tab/Right-arrow, which
    already correctly steps out to the next line) just inserts the
    operator into that cell's own value instead of exiting the matrix
    (confirmed live: a 1×2 matrix's trailing cell `2` became `2+`, then
    `2+\left[\right]` on typing `[` next). No safe, narrow code fix for
    this exists: a cell's own value can legitimately BE an arithmetic
    expression (`2+3`), so there's no way to tell from the keystroke
    alone whether `+` means "continue this cell's value" or "exit the
    matrix and continue the line" — making any auto-exit heuristic
    here `+` inherently ambiguous, not a bug to patch. The two already-
    working, already-documented ways to combine two matrices remain:
    name both and combine on a third line (`A:=[...]`, `B:=[...]`,
    `A+B=`), or use the inline-literal syntax mid-expression (which
    itself requires NOT starting the line with a bare `[`, since that
    bare shortcut is Mathcad's own pre-existing matrix-grid trigger —
    see TODO.md's "Known rough edges").
  - 5 new/updated `bin/test-live` checks (the exact bracket-reentry
    repro, a no-regression range-operator check, a no-regression
    nested-matrix-literal check, the matrix-cell nested-literal repro,
    and a no-regression plain-grid-growth check) — confirmed the suite
    actually catches both fixed bugs, not just that it passes against
    already-correct code: `git stash`-reverted the `src/notebook.html`
    fix, rebuilt, re-ran — exactly the 2 bug-specific checks failed
    (with the EXACT pre-fix symptom in their failure detail: `\ldots`
    producing a "matrix literal: missing closing ]" error, and the
    cell-corruption producing a 2×2 grid instead of a 1×1 cell), every
    other check (232 of 234) stayed green — then restored the fix,
    rebuilt, reconfirmed all 234 checks green. `bin/test`'s 14 cases
    also unaffected (this was a pure `src/notebook.html` change).

- **2026-12-10 — Synced `README.md` for the above and a prior drift.**
  `zeros(n)`/`zeros(m,n)`/`eye(n)` (shipped 2026-12-09, above) had never
  been added to README.md's matrix-functions list at all — pure drift,
  the same recurring class of gap fixed once before on 2026-11-26.
  Also added README coverage for the bracket-reentry behavior just
  fixed above (typing your own closing `]` then `,`/`;` still extends
  the same literal) and the still-open `+`/`-`-after-a-trailing-cell
  rough edge (TODO.md's "Known rough edges"), so a reader wouldn't hit
  either as a surprise.

- **2026-12-11 — Fixed two separate bugs behind the "typing `[` right
  after emptying a line doesn't start a matrix" report.** A prior
  investigation (same day) couldn't reproduce this — it only tested a
  truly pristine, never-touched empty line, which does work. The real
  repro needed the literal sequence: type real content on a line that
  is NOT the document's first line, Backspace it back to empty, then
  press Backspace ONE MORE TIME (an entirely ordinary "press until it's
  gone, and once more to be sure" habit) before retyping the trigger
  character.
  - **Root cause 1 (the general, trigger-agnostic bug)**: the
    2026-12-09 fix that reverts an emptied math/graph/matrix/program/
    text line back to type `"pending"` (so a bare trigger character
    works again) left that line indistinguishable from a line that was
    always genuinely blank. README's own documented "Backspace at the
    start of an empty line removes it, merging into the previous one"
    convention doesn't know the difference, so the very next Backspace
    press after the revert silently REMOVED the line and moved focus to
    the previous one — confirmed live with a 3-line doc ("1"/"2"/"3"):
    emptying line 2 then pressing Backspace once more dropped the line
    count to 2 and left "[" landing inside line 1's own field
    (`"1\left[\right]"`, a literal bracket pair), never reaching the
    trigger mechanism at all. Confirmed this is trigger-agnostic by
    reproducing the identical mechanism for `@`, `{`, and `"# "` too.
    Fixed with a one-time `_justEmptiedGrace` flag, set by
    `revertToPending()`/`revertProgramToPending()`/
    `revertTextToPending()` and consumed by exactly the next Backspace
    press on that line — a SECOND extra press (or any Backspace on a
    line that never had this flag, i.e. a genuinely blank line created
    via Enter) still removes the line exactly as before. Confirmed live
    both ways: the fix does NOT protect a genuinely blank line (an
    untouched blank line between two math lines is still removed by a
    single Backspace, exactly as documented), and for a matrix/program
    line (whose own revert itself requires one extra press to fire,
    unlike math/graph's revert which fires on the ordinary emptying
    keystroke) a THIRD extra press — after the grace absorbs the
    second — still correctly removes the line.
  - **Root cause 2 (graph-specific, found while checking whether the
    gap was "architectural" per the report's own request)**: unlike
    math/matrix/program/text lines, a GRAPH line's `edit` handler never
    got the 2026-12-09 empty-check-and-revert logic at all — confirmed
    live that emptying a graph line's expression left it stuck as type
    `"graph"` FOREVER (not just one extra Backspace away from trouble —
    no amount of waiting or further Backspace presses ever reverted it
    on its own), so any later trigger character just typed literally
    into the still-live graph expression field. Fixed by mirroring
    `convertToMath()`'s own deferred revert inside `convertToGraph()`'s
    `edit` handler (same `setTimeout(0)` pattern, same reentrancy
    reasoning, and picks up the new `_justEmptiedGrace` protection
    above for free since both funnel through the same
    `revertToPending()`).
  - 7 new `bin/test-live` checks: one extra-Backspace-then-retrigger
    check per trigger character (`[`, `@`, `{`, `"# "`), a regression
    check that a genuinely blank line is still removed by a single
    Backspace, the graph-line revert-then-retrigger check, and the
    matrix one-time-grace-then-third-press-removes-it check. Full
    suite: `bin/test` 14/14, `bin/test-live` 241 checks (233 passed, 8
    pre-existing unrelated "noted" drift items, 0 failed).
