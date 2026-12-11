# livesheet

A one-window, keyboard-only math notebook for Omarchy. There's no raw
markup to see — you type directly into a live, textbook-rendered canvas
(powered by MathQuill). Every construct here is also reachable with the
mouse via `F2`'s clickable insertion menu, entirely optional — see
below.

## How it works

Each line starts out undecided and becomes one of these the moment you
type into it:

- `# ` at the start of a line → a document **Title** (large, centered)
- `## ` → a **Paragraph** heading (bold)
- `### ` → a **Subparagraph** heading (bold italic)
- Anything else → a **live math field**

If your keyboard layout doesn't produce `#` on `Shift+3`, `Ctrl+Shift+1`/
`Ctrl+Shift+2`/`Ctrl+Shift+3` do the same three conversions on an empty
line, regardless of layout (see the Shortcuts table below).

Inside a math field:

- Numbers, letters, and operators render as proper math as you type
  (MathQuill)
- `:` becomes `:=` — for defining a variable, e.g. `a:2` renders as `a := 2`.
  Variable, function, and matrix names are all a single Latin letter or
  a single Greek letter (see Greek letters below) — a two-letter name
  like `KA:=` doesn't become a definition at all, it's just typed as
  literal text. For a compound name, use a subscript instead:
  `K_A:=5`, `F_1:=10`, or `K_rate:=2` (the subscript itself must be a
  single letter, a plain integer, or a plain multi-letter word — a
  nested subscript like `K_{A_1}` still doesn't count). `K` and `K_A`
  are two completely independent names, not a "K with a sub-part A"
  relationship.
- The same shortcut also defines a single-letter **function** of one or
  more single-letter parameters, e.g. `f(x):x^2+4` renders as
  `f(x) := x^2 + 4`, or `f(x,y):\sqrt{x^2+y^2}` renders as
  `f(x,y) := \sqrt{x^2+y^2}`. Call it later with a number or expression
  per parameter, e.g. `f(4)` followed by `=` gives `= 20`, or
  `f(2,3)` followed by `=` gives `= 3.605551`
- `;` (Mathcad's own shortcut for its range operator) defines a **range
  variable** when used in place of `:=`'s value, e.g. `i:0;5` renders as
  `i := 0…5` — the integers 0 through 5. `i:0,2;10` renders as
  `i := 0,2…10` for a step of 2 (0, 2, 4, ..., 10) instead of 1. Any
  formula that uses a range variable evaluates once per value in the
  range, the same as Mathcad: with `i := 0…5` defined, `i^2` followed by
  `=` gives `= 0, 1, 4, 9, 16, 25` rather than a single number
- `$` and `#` (Mathcad's own bare shortcuts for its summation/product
  operators) insert **Σ**/**Π**, which sum/multiply the expression typed
  right after them over whatever range variable it contains, e.g. with
  `i := 0…5` defined, `$i^2` followed by `=` gives `= 55`
  (0+1+4+9+16+25) and `#i` (with `i := 1…4`) followed by `=` gives
  `= 24` (1·2·3·4). Σ/Π bind tightly, like unary minus, to just the next
  term — summing a multi-term expression needs explicit parens, e.g.
  `$(i+1)=`
- `/` opens a fraction: two empty, stacked placeholders (numerator and
  denominator) that you fill in with numbers or variables, moving between
  them with **Tab** / **Shift+Tab**
- `\` inserts a square root with an empty radicand
- `Shift+\` (`|`) inserts an nth root: an index placeholder and a radicand
  placeholder, also connected by **Tab** / **Shift+Tab**
- `=` evaluates everything typed so far on the line into a number, e.g.
  the cube-root template filled with `3` and `27` followed by `=` shows
  `= 3`. It also resolves variables defined on earlier lines — `a:3` then
  `b:27` then the *a*-th root of `b` followed by `=` also gives `3`. If
  evaluation fails (an undefined variable, an incompatible matrix shape,
  ...), the specific reason is shown right after the `=` (e.g. `⚠
  undefined variable x`) instead of nothing appearing to happen
- `e` and `π` (type `π` via `Ctrl+P`, see Greek letters below) are
  built-in constants — no definition needed, e.g. `e=` gives
  `= 2.718282` and `\pi=` gives `= 3.141593`. Still ordinary identifiers
  otherwise: defining your own `e:5` on an earlier line shadows the
  constant for every line after it, the same as any other definition
- A scalar times a named matrix (`2*A` or `A*2`, either order — see
  matrices below) multiplies every cell elementwise, and a named matrix
  divided by a scalar (`A/2`) divides every cell elementwise. Two named
  matrices multiplied together (`A*B`) is real linear-algebra matrix
  multiplication (row times column) — for an m×n matrix times a p×q
  matrix, `n` must equal `p`, and the result is m×q; a dimension
  mismatch gives a clear error naming both counts. Two named matrices
  added or subtracted (`A+B`, `A-B`) is elementwise, requiring identical
  dimensions on both sides — a mismatch gives a clear error naming both
  shapes. Still unsupported, because neither has a single standard
  mathematical meaning: a scalar divided by a matrix (`2/A`), and one
  matrix divided by another (`A/B` — ambiguous between a left-inverse
  `A*B^-1` and right-inverse `B^-1*A` reading, which differ since matrix
  multiplication isn't commutative; write either explicitly via `^-1`
  if you need it). A scalar added to or subtracted from a matrix is
  likewise unsupported — there's no standard meaning for that either.
  A matrix cell may itself hold a unit-bearing quantity (e.g. `5kg`) —
  all of the above (`+`, `-`, scalar-or-matrix `*`, scalar `/`) combine
  units per-cell the same way plain quantity arithmetic already does,
  so `A+B` with mismatched per-cell units throws a clear error, same as
  mismatched dimensions. `det`/`trace`/`inverse`/`rank`/`eigenvals`
  (below) don't attempt a dims-aware version of themselves and instead
  reject a matrix with unit-bearing cells outright — determining what
  unit a determinant or eigenvalue of mixed-unit cells would even have
  is a much bigger, unscoped question
- Common named functions evaluate directly, no definition needed:
  `sin cos tan sec csc cot`, their inverses (`arcsin arccos arctan arcsec
  arccsc arccot`), the hyperbolic versions (`sinh cosh tanh sech csch
  coth`) and their inverses (`arcsinh arccosh arctanh arcsech arccsch
  arccoth`), plus `ln` (natural log), `log` (base 10), and `exp`. Just
  type the name — MathQuill renders it upright automatically, the same
  as `sin` always has — e.g. `sin(0)` followed by `=` gives `= 0`, and
  `sin(i)` with a range variable `i` defined broadcasts the same way any
  other operator does, e.g. `= 0, 0.841471, 0.909297, 0.14112` for
  `i := 0…3`
- `!` right after a number is **postfix factorial** (not a function
  call, matching standard math notation and this app's own `^T`/`^-1`
  postfix-on-an-atom convention for matrices) — `5!` followed by `=`
  gives `= 120`. Binds tighter than unary minus and `^` on either side:
  `-5!` is `-(5!)` (`= -120`, not `(-5)!`, which would error — factorial
  requires a non-negative integer), and `2^3!` is `2^(3!)` (`= 64`, not
  `(2^3)!`). `choose(n, k)` (combinations, `nCr`) and `permute(n, k)`
  (permutations, `nPr`) take two plain non-negative integers; `k > n`
  returns `0` rather than erroring (the standard convention, matching
  Python's `math.comb`/`math.perm`), e.g. `choose(5,2)=` gives `= 10`
  and `permute(5,2)=` gives `= 20`
- `floor(x)` / `ceil(x)` round down/up to the nearest integer.
  `round(x)` is **round-half-away-from-zero** (symmetric), a deliberate
  choice over JS's own native rounding, which rounds `.5` toward
  `+Infinity` and would otherwise give the surprising `round(-2.5) = -2`
  — this app gives `round(-2.5) = -3` instead, matching ordinary
  calculator/common-sense rounding. `mod(a, b)` is **true mathematical
  modulo** (the result's sign always matches the divisor `b`), not JS's
  native `%` (whose result's sign matches the dividend `a`) — e.g.
  `mod(-7,4) = 1`, not `-3`. `gcd(a, b)` / `lcm(a, b)` take any two
  integers (negative allowed) and use the standard absolute-value
  convention — e.g. `gcd(-12,18) = 6`, never a negative result
- `normpdf(x)` / `normcdf(x)` are the density/cumulative distribution of
  the **standard normal** (mean 0, stdev 1) at `x` — e.g. `normcdf(0)`
  followed by `=` gives `= 0.5` and `normpdf(0)` gives `= 0.398942`.
  Broadcasts over a range variable the same as any other function. A
  general version taking its own mean/stdev isn't supported yet — pass
  an already-standardized `z` instead
- `Ctrl+<letter>` / `Ctrl+Shift+<letter>` insert a lowercase/uppercase
  Greek letter (Mathcad's own convention — see the Shortcuts table
  below for the full mapping), usable as an ordinary variable name,
  function name, or function parameter just like a Latin letter, e.g.
  `Ctrl+B` then `:5` defines `β := 5`. Works as literally the first
  keystroke on a brand-new line too — it converts the line to a math
  field and inserts the letter in one step, the same as typing any
  other character first would
- **Enter** starts a new line; **Backspace** at the start of an empty line
  removes it and returns you to the end of the previous one

`[` at the start of a line starts a **matrix** instead of a math field:

- `,` adds another column (cell) to the current row
- `;` finishes the row and starts a new one below it
- **Tab** / **Shift+Tab**, or the **arrow keys**, move between cells —
  Left/Right cross into the adjacent cell once you reach the edge of the
  current one's content, Up/Down jump a row at the same column
- At the matrix's outer edge, the same keys step out to the notebook line
  before/after it. Stepping out forward (Tab, ArrowDown, Right) always
  lands somewhere — it creates a new line if none exists yet, the same as
  Enter. Stepping out backward (Shift+Tab, ArrowUp, Left) only moves to a
  line that's already there
- **Backspace** on an empty trailing cell removes it; backspacing the very
  last cell of a 1×1 matrix turns the line back into a plain empty line,
  ready to become whatever you type next (a heading, a math line, or
  another matrix)
- **Enter** finishes the matrix and starts a new notebook line below it
- Typing `+`/`-` directly while still focused in the matrix's own trailing
  cell doesn't exit it — it extends that cell's own value instead (a
  cell's value can legitimately be an expression like `2+3`, so the
  keystroke alone can't tell the two apart). **Tab**/**Shift+Tab** or the
  arrow keys are the only way to step out and continue typing an
  expression after the matrix

Matrix cells hold plain numbers, variables, or expressions — including
one that evaluates to a unit-bearing quantity (e.g. `5kg`) — but they
don't support the `:`, `\`, `|`, or `=` shortcuts the way a regular
math line does. Exported as a standard `\begin{bmatrix}...\end{bmatrix}`.

`A:[` on a math line showing exactly `A:=` (nothing else typed yet)
names the matrix that follows, the same way `A:3` becomes `A := 3` —
a **named matrix** is a real value later lines can use:

- `det(A)` (determinant), `trace(A)` (sum of the diagonal), `A^T`
  (transpose), and `A^-1` (inverse, Gauss-Jordan elimination) — the
  last two are typed as an ordinary exponent, Mathcad's own
  convention, not a function call. All four require a square matrix
  except transpose. `det`/`trace`/`A^-1` (and `rank`/`eigenvals`
  below) reject a matrix with any unit-bearing cell with a clear
  error — `A^T` is the one exception, since transposing just
  reorders cells without computing on them
- `solve(expr, x)` solves a single equation for `x` (Newton's method);
  `solve(A, b)` solves the linear system `Ax = b` for a named matrix
  `A` and column vector `b` — which call you get depends on whether
  the second argument is already a matrix-bound variable
- `roots(expr, x, a, b)` finds every **real** root of `expr` (any
  expression in `x`, not restricted to polynomials) within the closed
  interval `[a, b]` — sign-change bracketing plus bisection, returned
  as a new column matrix, one root per row. Misses a root of even
  multiplicity (e.g. `(x-2)^2` never changes sign) and any complex
  roots — both out of scope for v1
- `mean(A)`, `median(A)`, `mode(A)`, `variance(A)` (population,
  divide-by-`n`), `stdev(A)`, `min(A)`, `max(A)`, `range(A)` (`max(A) -
  min(A)`), `quantile(A, p)` (`p` in `[0,1]`), `percentile(A, p)` (`p`
  in `[0,100]`, same formula), `skewness(A)`, `kurtosis(A)`, and
  `sum(A)` — statistics a range variable's own values accept too,
  reading a matrix flattened row-major. `sum` of an empty collection is
  `0` (unlike every sibling function here, for which "of nothing" is
  undefined and throws). `mode` breaks a frequency tie by
  returning the smallest tied value, not a list of every tied value.
  `quantile`/`percentile` interpolate linearly between order statistics
  (Hyndman & Fan's "Type 7" method — the default in both R's
  `quantile()` and NumPy's `numpy.quantile`). `skewness`/`kurtosis` use
  the unadjusted Fisher-Pearson form — population, not sample-corrected,
  the same convention `variance`/`stdev` already use, not the
  sample-size-adjusted correction Excel/SPSS/Minitab apply — and
  `kurtosis` is *excess* kurtosis (normal distribution → 0, matching
  SciPy/pandas's default, not raw kurtosis's → 3)
- `covariance(A, B)` (population, divide-by-`n`, same convention as
  `variance` above) and `correlation(A, B)` (Pearson's r) take TWO
  equal-length collections — a mismatched length is a clear error, not
  a silent truncation to the shorter one. `correlation` is unaffected
  by the population-vs-sample choice (those factors cancel in the
  ratio); either throws if either collection has zero variance
  (undefined correlation)
- `A_{i,j}` (typed as a subscript) is the scalar element at row `i`,
  column `j`, 1-indexed; `A_i` is the `i`-th element when `A` is a
  single row or column (an error otherwise, telling you to use
  `A_{i,j}` instead). If `A_i` (or `A_1`, etc.) happens to also be a
  compound name you defined separately (see the variable-naming note
  above), that definition wins over indexing — they share the same
  subscript syntax, but a real defined name always takes priority
- `row(A, i)` / `col(A, j)` return a new matrix — just that row or
  column of `A`, 1-indexed — e.g. to sum a matrix's second row via a
  program block's `for` loop: `for x \in row(A,2)`
- `dot(A, B)` is the dot product of two equal-length vectors (a
  mismatched length is a clear error, same convention `covariance`/
  `correlation` use). `cross(A, B)` is the 3D cross product, defined
  only for exactly 3-element vectors (any other length errors rather
  than generalizing to a different dimension) — returns a new 3×1
  column matrix, same orientation `col()` already uses for a single
  column. `norm(A)` is a vector's Euclidean norm/magnitude
  (`sqrt(dot(A,A))`); v1 is vectors only, not a general matrix
  (Frobenius) norm
- `identity(n)` (or the equivalent, more common alternate name
  `eye(n)` — a plain alias, not a separate implementation) returns a
  new `n`×`n` identity matrix; `n` must be a positive integer.
  `zeros(n)` returns an `n`×`n` matrix of zeros; `zeros(m,n)` (two
  arguments) returns an `m`×`n` matrix of zeros instead
- `rank(A)` returns the matrix's rank (row-echelon reduction, counting
  non-zero pivot rows) — unlike `det`/`trace`/`inverse`, it accepts a
  non-square matrix too, since rank is defined for any shape. An entry
  within `1e-12` of zero (the same absolute tolerance `det`/`inverse`
  already use elsewhere) is treated as zero, so ordinary floating-point
  round-off noise doesn't get counted as an extra pivot
- `eigenvals(A)` returns a new column matrix of `A`'s eigenvalues,
  largest first (Mathcad's own documented sort convention), via the
  classical (cyclic) Jacobi eigenvalue algorithm. v1 only accepts a
  **symmetric** matrix — anything else is a clear error, not an
  attempt — because a non-symmetric real matrix can have genuinely
  complex eigenvalues (e.g. a plain 2D rotation matrix), which this
  app's grammar excludes everywhere else; a real symmetric matrix is
  guaranteed to have only real eigenvalues, so this scope sidesteps
  that conflict rather than working around it
- A result that's itself a matrix (`A^T`, `solve(A,b)`, `row(A,i)`, ...)
  displays as a real typeset matrix next to the `=`, not a flat list

None of this applies to the bare `[` on a fresh pending line with no
`name:=` in front — that's still just a typeset widget, not a value
(the one `[` context that opens the matrix-grid editor above).

Typed anywhere else — mid-expression, like `2*[k,-k;-k,k]=` — `[...]`
is a real **inline matrix literal**: rows separated by `;`, cells by
`,` (the same separators the grid widget itself uses for new rows/
cells), each cell its own full expression. It's a real value the
moment it's typed, usable with everything above (`2*[1,2;3,4]+A`,
`det([1,2;3,4])`, ...) without ever naming it first. Indexing directly
off a literal (`[1,2;3,4]_{1,1}`) isn't supported — name it first if
you need that.

Typing your own closing `]` doesn't finish the literal for good — a
`,`/`;` typed right after it still extends that same literal with
another cell/row, exactly as if the cursor had stayed inside (the same
holds for a matrix cell's own nested `[...]` literal). This also means
a bare `;` right after a different, already-closed `[...]` literal (or
anywhere else with no bracket literal open) is the unrelated `…`
(ellipsis/range) shortcut instead, same as always.

`@` at the start of a line (Mathcad's own bare shortcut for inserting an
X-Y plot) starts a **graph** instead of a math field:

- Type the expression to plot in terms of `x` right after the `y =`, e.g.
  `x^2`, or call a function defined on an earlier line, e.g. `f(x)`
- The plot updates live as you type, over a fixed `x ∈ [-10, 10]` domain
  with the y-axis auto-scaled to fit — there's no separate placeholder for
  the axis limits, unlike a real Mathcad X-Y plot
- A part of the curve that can't be evaluated (dividing by zero, an
  undefined reference, ...) leaves a gap instead of a spurious straight
  line across it, the same way a real graph doesn't connect across an
  asymptote
- The same field also plots a **3D surface** `z = f(x, y)` instead,
  automatically — if the expression actually uses `y` as a second free
  variable (rather than leaving it unused, or using an earlier `y := ...`
  definition as an ordinary value), the label switches live from `y =`
  to `z =` and the plot becomes a wireframe mesh. Try `x^2+y^2` for a
  paraboloid. Sampled on a much coarser 15×15 grid than the 2D curve's
  201 points (a dense wireframe just looks like noise, and it's an
  N² cost instead of 2D's N), projected with a fixed isometric
  projection and auto-scaled/centered to the computed z-range. A grid
  point that can't be evaluated leaves a gap in the mesh lines through
  it, same principle as the 2D asymptote case, just per mesh segment
- **Enter** finishes the graph and starts a new line below it;
  **Backspace** on an empty expression removes the graph, same as an
  empty math line
- Exported as just the defining equation (`y = ...` or, for a 3D
  surface, `z = ...`, as a normal display equation) rather than a
  plotted image — turning sampled points into an actual embedded plot in
  the `.tex`/`.pdf` output would need a real plotting package (e.g.
  `pgfplots`), which is out of scope here
- `vectorfield(P, Q)`, with `P(x,y)`/`Q(x,y)` two previously-defined
  functions, plots a **vector field** instead: a grid of unit-length
  arrows over the same fixed domain, each pointing in the field's
  direction at that point (magnitude is deliberately not encoded in
  arrow length, to keep the grid readable)

Typing `d`, `/`, `d`, a variable name, then the expression to
differentiate (in Leibniz notation, e.g. `d/dx(x^2)` — the `/` opens an
ordinary fraction, you're just filling in `d` over `d<var>`) followed
by `=` gives the **symbolic derivative** as a formula, not a number
at a point, e.g. `d/dx(x^2)` followed by `=` shows `2x`, and
`d/dx\sin(x^2)` shows `\cos(x^2)\cdot2x`. Covers polynomials (power
rule), `sin`/`cos`/`tan`, `exp`/`ln`/`log`, and the chain rule for
compositions of these — not a general computer-algebra system.

`Ctrl+Shift+I` inserts an **indefinite integral** template (`\int(...)dx`
— fill in the integrand between the parens, with the differential
variable already in place after); followed by `=` gives the symbolic
antiderivative, e.g. filling in `1/x` gives `\ln(x)`, and `\sin(3x)`
gives `-\cos(3x)/3`. Covers the same standard forms as the derivative
above, plus linear substitution (`∫f(ax+b)dx`) for simple
compositions — general substitution, `\tan`/`\ln`/`\log` integrals,
and anything needing integration by parts are out of scope and leave
the line unevaluated rather than guessing.

`odesolve(rhsEquation, y, x, ics, xn)` numerically solves an **ordinary
differential equation of any order**, given initial conditions, and
plots the solution as a curve:

- `rhsEquation` is the equation itself, e.g. `y''=-y` or
  `y'''=f(x,y,y')` — the left side must be the unknown function `y`
  (the second argument, any single-letter/Greek name) followed by one
  or more literal prime marks; the number of primes is the equation's
  order. The right side can be any expression in `x` (the third
  argument, the independent variable) and in `y`/`y'`/.../one order
  below the left side's own — an ordinary RK4 numerical integration
  under the hood, so there's no restriction to linear or
  constant-coefficient equations the way a closed-form solver would
  need
- `ics` is `[x0, y0, y0', ..., y0^(n-1)]` — the starting point plus one
  value per derivative order, one more entry than the equation's own
  order; a mismatched count is a clear error
- `xn` is the upper bound to integrate out to (`xn` must be greater
  than `ics`'s own `x0`)
- `=` plots the result as a curve, auto-scaled on both axes to fit the
  computed points — e.g. `odesolve(y'=y,y,x,[0,1],2)` followed by `=`
  plots the familiar `e^x` growth curve from `(0,1)` to `(2,e²)`
- A point the numerical integration can't continue past (a genuine
  singularity, e.g. `y'=y^2` from `y(0)=1`, which blows up in finite
  `x`) leaves the curve stopping there rather than a crash or a
  silently wrong connected line — once that happens the solution
  can't resume on the far side, the same way a real finite-time
  blow-up works
- This is purely numerical (v1) — no closed-form/symbolic solving yet,
  unlike the derivative/integral features above

`{` at the start of a line (or right after `f(x):=`, making it that
function's body) starts a **program block** — a real sequence of
statements, for short algorithms that don't fit in a single
expression:

- Inside a statement, `:` means **local assignment** (`x\leftarrow
  expr`, Mathcad's own program-scoped assignment symbol — distinct
  from the worksheet-level `:=` everywhere else) rather than defining a
  sheet-wide variable
- `Ctrl+Shift+R` inserts a **for** loop (iterating a range variable, a
  named matrix flattened, or one row/column of a named matrix via
  `row()`/`col()` — see matrices above), `Ctrl+Shift+W` a **while**
  loop, `Ctrl+Shift+N` an **if/otherwise** conditional, and
  `Ctrl+Shift+B`/`T`/`E` insert **break**/**continue**/**return** — any
  number of loops/`if`s, and any of them can nest inside another's
  body, to any depth
- A program evaluates to its **last statement's value**, unless an
  earlier `return` exits it first — e.g. a bare program block with
  `s\leftarrow0`, a `for i` loop adding `i` into `s`, then a trailing
  `s`, followed by `=`, sums the loop
- Comparisons (`<`, `>`, `=`, `\leq`, `\geq`, `\neq`) work inside a
  `for`/`while`/`if`'s own condition field — they're not available on
  an ordinary math line otherwise
- **Tab**/arrow keys navigate between a program's fields; **Enter**
  adds another statement in the current sequence; **Backspace** on an
  empty statement removes it (emptying a bare program's only statement
  reverts the line back to pending, same as a 1×1 matrix). Backspace on
  an empty `for`/`while`/`if` also removes the whole loop/`if`, but
  only while it's still untouched since you inserted it — once you've
  typed anything into it anywhere, Backspace just moves between fields
  instead, so real work is never silently discarded
- As a function's body (`f(x):={...`), call it afterward exactly like
  any other function, e.g. `f(5)` followed by `=`

Typing a unit symbol right after a number attaches **physical units**
to it, e.g. `5*kg` or `3ft`:

- `+`/`-` require matching dimensions (mixing incompatible units, e.g.
  `5kg+3m`, is a clear error); `*`/`/`/`^` combine or scale them, e.g.
  `2kg*9.8(m/s^2)=` gives `= 19.6 N` and `10m/2s=` gives `= 5 m/s`
- Dividing by a compatible unit converts and strips the unit entirely,
  e.g. `(3*ft)/m=` gives a plain number
- Single-letter units — `m s A K N g J W V F T H C` (meter, second,
  ampere, kelvin, newton, gram, joule, watt, volt, farad, tesla, henry,
  coulomb) and `Ctrl+Shift+O`'s Ω (ohm) — are shadowable by a
  same-named `name:=` definition, exactly like `e`/`π`
- Multi-letter units — `mol cd Pa Hz Wb` (mole, candela, pascal, hertz,
  weber) plus `ft in mi` (length), `lb oz` (mass), `hr` (time), and
  `gal` (US liquid gallon) — are permanently reserved and never
  shadowable
- An SI prefix composes with almost any unit above by typing it
  immediately in front: `n` (nano, ×10⁻⁹), `u` or the real Greek `µ`
  (micro, via `Ctrl+M` then the unit, ×10⁻⁶), `m` (milli, ×10⁻³), `c`
  (centi, ×10⁻²), `k` (kilo, ×10³), `M` (mega, ×10⁶), `G` (giga, ×10⁹)
  — e.g. `kN` (kilonewton), `kPa`, `MHz`, `ns`, `uF`/`µF`, `mN`. `kg`,
  `cm`, `mm`, and `km` are just this mechanism applied to `g`/`m`, not
  separate special cases. Composed units are permanently reserved too,
  never shadowable
- No Celsius/Fahrenheit or other additive-offset units — only
  multiplicative unit scaling (Kelvin only, for temperature)
- A physical-quantity result always displays in **engineering
  notation to 4 significant figures** — mantissa between 1 and 1000,
  exponent a multiple of 3 (e.g. `k:=110kN/m` then `k=` shows
  `110.0×10³ kg/s²`), with no `×10⁰` suffix when the exponent is zero
  (e.g. `5*kg=` shows `5.000 kg`). This is specific to quantity
  results — plain numbers, matrix entries, and statistics still show
  their ordinary unformatted value

`"` at the start of a line, or `Ctrl+Shift+4` from anywhere, starts a
**text field** — plain prose with any number of live, embedded math
regions in it (Mathcad's own text-region convention), e.g. "Given
radius `r:=5`, area is `A:=\pi r^2` which gives `A=` when evaluated."
all on one line:

- Type directly into the prose the same way you would a heading — no
  rich formatting (bold/italic/lists), just plain, spell-checked (see
  below) text that can also span multiple visual lines
- `Shift+Enter` inserts a line break within the prose without finishing
  the field (plain `Enter` still finishes the whole field and starts a
  new notebook line below it, same as every other line type); `Tab`
  inserts a literal tab character (word-processor convention — it
  indents, it doesn't navigate)
- `Ctrl+Shift+M` inserts a live math field at the cursor, wherever it
  is — inside the prose (splitting it there) or right after an
  existing math region. That field supports exactly the same `:=`,
  function-definition, and `=` evaluation an ordinary math line does,
  and its own `Tab`/arrow keys still navigate between regions (only a
  plain-prose segment's `Tab` was repurposed to indent)
- A `:=` typed into one region is visible to any later region on the
  **same** line, and to every line below it — document order, left to
  right, same rule an ordinary math line's definitions already follow
- The **arrow keys** at a segment's edge move between the text and math
  regions, stepping out to the notebook line before/after at the outer
  edge
- **Backspace** right after a math region steps into it first, rather
  than deleting it outright — only once that region is actually empty
  does a further Backspace remove it (merging the surrounding text
  back together). Backspace at the very start of an otherwise-empty
  text field removes the whole line, same as any other empty line
- Exported as plain text with each math region wrapped as inline LaTeX
  math (`\(...\)`), in reading order — not its evaluated result,
  same convention a plain math line's export already follows

Headings and text-field prose are spell-checked as you type (English
and Dutch, both active at once — a word has to be misspelled in
*both* dictionaries to get underlined), the same way any native text
field would be. Math/matrix/program fields are never spell-checked —
there's no prose there to check.

Pasting an image (PNG/JPEG/GIF), or `Ctrl+Shift+5` from anywhere to
open a file picker instead, inserts it as its own line right after
whichever line is focused:

- An image line is **atomic** — no caret, no partial content.
  `Backspace`/`Delete` while it's the line directly focused removes it
  outright; arrow keys step to the line before/after it, same as every
  other line type's outer-edge navigation
- Any format other than PNG/JPEG/GIF (SVG, BMP, WebP, ...) is rejected
  with a brief on-screen notice — nothing gets inserted, and an
  ordinary text paste is completely unaffected either way
- Stored as base64 directly inside the save file (not a path reference)
  so a saved document stays a single, portable file, and included in
  PDF/LaTeX export too — written out as a sibling image file next to
  the `.tex`/`.pdf` and referenced via `\includegraphics`

`F1` opens an in-app **keyboard reference** — a compact cheat sheet
covering every section above as key→action tables, docked to the right
of the window rather than a popup dialog: the notebook stays fully
visible and live/editable in the remaining space the whole time it's
open, so you can look at both side by side instead of one blocking the
other. `F1` again, `Esc`, or the `×` button close it.

`F2` opens a second, independent panel: a floating, clickable
**insertion menu** covering the same ground as the keyboard reference
above, but every item is a button — clicking one inserts that
construct at the cursor exactly the way its keyboard shortcut would
(a heading, a matrix, a Greek letter, a statistics function, a program
statement, ...). Unlike `F1`'s docked panel, this one truly floats
(its own border and shadow, positioned over the notebook) and never
shrinks the notebook's own width. It opens/closes independently of
`F1` — `F2` again, `Esc`, or its own `×` button close it. Clicking a
line-type item (a heading, a matrix, ...) always creates a fresh line
rather than touching whatever's currently focused; clicking anything
else inserts into the math field you were just editing, without
stealing focus from it.

As you type a built-in function's name (2+ letters), a small
autocomplete dropdown appears at the cursor listing matches (e.g.
typing "de" suggests `det`); **Up**/**Down** moves the highlight,
**Enter**/**Tab** finishes typing the highlighted match (plus the
following `(`), and **Escape** dismisses it leaving what you've typed
untouched.

## Shortcuts

| Key      | Action   |
|----------|----------|
| `Ctrl+S` | Save (to the native JSON file; a dialog the first time, silent after) |
| `Ctrl+Shift+S` | Export to `.tex`/`.pdf` |
| `Ctrl+Shift+P` | Open a saved file |
| `Ctrl+Q` | Quit (prompts Save/Don't Save/Cancel if there are unsaved changes) |
| `Ctrl+L` | Toggle a dark sheet look (vs. the default white-paper/black-ink) — session-only, not remembered between launches |
| `F1`     | Open/close the keyboard reference |
| `F2`     | Open/close the clickable insertion menu (independent of `F1`) |
| `Esc`    | Close whichever of the keyboard reference/insertion menu is open (the insertion menu first, if both are) |
| `Ctrl+Shift+1` | On an empty line: convert to a Title heading (layout-independent alternative to `# `) |
| `Ctrl+Shift+2` | On an empty line: convert to a Paragraph heading (layout-independent alternative to `## `) |
| `Ctrl+Shift+3` | On an empty line: convert to a Subparagraph heading (layout-independent alternative to `### `) |
| `Ctrl+Shift+4` | Start a text field, from anywhere (layout-independent alternative to `"`) |
| `Ctrl+Shift+5` | Insert an image via a file picker, from anywhere (the other way in is pasting one) |
| `Ctrl+Shift+I` | Insert an indefinite-integral template |
| `Ctrl+Shift+R` | Inside a program block: insert a `for` loop |
| `Ctrl+Shift+W` | Inside a program block: insert a `while` loop |
| `Ctrl+Shift+N` | Inside a program block: insert an `if`/`otherwise` |
| `Ctrl+Shift+B` | Inside a program block: insert `break` |
| `Ctrl+Shift+T` | Inside a program block: insert `continue` |
| `Ctrl+Shift+E` | Inside a program block: insert `return` |
| `Ctrl+Shift+M` | Inside a text field: insert a live math region at the cursor |
| `Shift+Enter` | Inside a text field's prose: insert a line break without finishing the field |
| `Shift+Home`/`Shift+End` | Jump to the notebook's first/last line |
| `Shift+↓`/`Shift+↑` | Select a run of whole consecutive lines |
| `Alt+Shift+←`/`Alt+Shift+→` | Select a range of text within and across pending/heading lines (finer-grained than the whole-line selection above) |
| `Ctrl+C` (with a selection active) | Copy the selection to the system clipboard as readable text — for pasting elsewhere (a bug report, a chat), not for pasting back into the notebook |
| `PageDown`/`PageUp` | Scroll about one screenful and refocus whichever line lands near the top |

### Greek letters

`Ctrl+<letter>` for lowercase, `Ctrl+Shift+<letter>` for uppercase, in a
math field, graph expression, or matrix cell. `a c v x` stay copy/paste/
cut/select-all (within a single field — `c` is only ever the multi-line
copy above when 2+ whole lines are selected) and plain `s q l` stay the
app shortcuts above, so none of those six get a Greek mapping; `Ctrl+Shift+S`/`Ctrl+Shift+P` are also left
unmapped even though plain `s`/`q`/`l` are reserved only in their
unshifted form — **Σ**/**Π** already mean something specific to this app
(the summation/product shortcuts above), so letting them double as plain
variable names too would make `Σ := 5` followed by `Σ+1` silently
misevaluate instead of failing loudly.

| Lowercase | Letter | | Lowercase | Letter | | Lowercase | Letter |
|---|---|---|---|---|---|---|---|
| `Ctrl+B` | β | | `Ctrl+J` | ξ | | `Ctrl+R` | ρ |
| `Ctrl+D` | δ | | `Ctrl+K` | κ | | `Ctrl+T` | τ |
| `Ctrl+E` | ε | | `Ctrl+M` | μ | | `Ctrl+U` | υ |
| `Ctrl+F` | φ | | `Ctrl+N` | ν | | `Ctrl+W` | χ |
| `Ctrl+G` | γ | | `Ctrl+O` | ω | | `Ctrl+Y` | ψ |
| `Ctrl+H` | η | | `Ctrl+P` | π | | `Ctrl+Z` | ζ |
| `Ctrl+I` | ι | | | | | | |

| Uppercase | Letter | | Uppercase | Letter | | Uppercase | Letter |
|---|---|---|---|---|---|---|---|
| `Ctrl+Shift+G` | Γ | | `Ctrl+Shift+J` | Ξ | | `Ctrl+Shift+F` | Φ |
| `Ctrl+Shift+D` | Δ | | `Ctrl+Shift+U` | Υ | | `Ctrl+Shift+Y` | Ψ |
| `Ctrl+Shift+Q` | Θ | | `Ctrl+Shift+L` | Λ | | `Ctrl+Shift+O` | Ω |

## Save, open, and export

`Ctrl+S` saves the whole notebook to a native, round-trippable JSON file
(a dialog the first time, the same path silently after); `Ctrl+Shift+P`
opens one back up. Quitting (`Ctrl+Q`) with unsaved changes prompts
Save/Don't Save/Cancel first. The last file used reloads automatically
the next time the app starts.

`Ctrl+Shift+S` opens a small dialog to export the notebook instead —
headings as LaTeX sectioning commands, math lines as centered display
equations, inserted images as `\includegraphics` — to a `.tex` file, or
straight to a compiled `.pdf` via `pdflatex`. Export is a one-way,
read-only snapshot; it's `Ctrl+S`'s save file that's the real, editable
document.

## Build

```sh
bin/build      # qmake6 + make -> build/livesheet
bin/test       # backend unit tests (JSON parsing, LaTeX export), offscreen
bin/test-live  # full live regression suite: drives the real compiled
               # app (every line type, shortcut, builtin, and native
               # dialog) with real keystrokes; needs a Linux/Wayland/
               # Hyprland desktop, see the script's own header comment
bin/install    # makepkg -fsi, adds it to the app launcher
```

Requires `qt6-base`, `qt6-declarative`, `qt6-webengine`, `qt6-wayland`,
`xdg-desktop-portal`, and `texlive` (for PDF export).

## Notes

This app skips Omarchy's usual translation layer (`qsTr`/i18n catalogs) —
it's a single-user tool, not a published app, so keeping scope down took
priority. The live theme accent (`Theme`) is still followed. The whole
notebook lives in the WebEngineView (`src/notebook.html`); Qt/QML only
hosts the window and handles native save/open/export and the spell
checker's own dictionaries.
