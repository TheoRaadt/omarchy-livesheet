---
name: text-fields-line-type
description: Data model, keybindings, and scope decisions behind the text-field line type (plain prose with embedded live math regions) in src/notebook.html
metadata:
  type: project
---

Shipped 2026-11-27: Mathcad's text-region convention — a notebook line
of plain prose with any number of live, embedded MathQuill fields
interspersed in it, per the manager's own pre-resolved design
decisions. Full detail (including the MathQuill/live-testing findings
that drove several choices) is in `.claude/agents/frontend.md`'s
2026-11-27 dated lessons entry — this memory is the quick-reference
summary.

**Trigger**: `"` on a fresh pending line (an unmodified character, so
it goes through the ordinary buffered-replay path, same as `[`/`{`/
`@` — no fresh-pending-line modifier-key gap to work around here,
since the line-type trigger itself isn't Ctrl-anything).

**Line type**: `"text"`. `line.segments` is a flat, ordered array of
`{type:"text", el}` (a small contenteditable span, wired by
`wireTextSegmentKeydown()`) and `{type:"math", el, field}` (a MathQuill
field in a `.text-math-field` container span, wired by
`createTextMathField()`). INVARIANT: `segments[0]` is always type
`"text"` (possibly empty) — every structural change preserves this;
"the whole line is empty" is exactly `segments.length === 1 &&
segments[0]` is an empty text segment (`isTextLineEmpty()`). Two math
regions CAN sit directly adjacent (no enforced alternation).

**Keybinding**: `Ctrl+Shift+M` inserts a live math region at the
cursor — confirmed unclaimed (structural shortcuts use I/R/W/N/B/T/E;
Greek uppercase uses G/D/Q/L/J/U/F/Y/O). Guarded unconditionally
(`preventDefault`/`stopImmediatePropagation` the instant it matches,
regardless of whether a target resolves) since a full browser's own
Ctrl+Shift+M (profile switcher) has no equivalent UI in this embedded
QtWebEngineView to begin with, and nothing else in the app has any use
for the combo either way.

**Backspace at a math region's edge**: steps INTO the region first
(mirrors this app's `moveOutOf` convention); only an already-EMPTY
field's Backspace (MathQuill's own `deleteOutOf`) removes the whole
region, re-merging the two now-adjacent text segments and landing the
caret at the exact merge point. A deliberate two-step ("clear it, then
delete it") so real content is never destroyed by a single stray
Backspace.

**Variable scope (decision #6, the trickiest correctness point)**:
`collectDefinitions(line, uptoSegmentIndex)` — a new OPTIONAL second
parameter, not a parallel function. The existing "lines strictly
before `line`" loop is untouched; the new parameter adds one extra
pass over `line`'s OWN segments (up to the given index), only when
`line.type === "text"`. This is what makes a `:=` in an earlier
embedded region of the SAME line visible to a later region of that
same line — confirmed live end-to-end with the feature's own spec
example (`r:=5` in one region, `A:=\pi r^2` in a later region of the
same line, correctly evaluating to 78.539816).

**`resolveMathField()` got a `.text-math-field` case** (alongside its
existing `.program-field`/`.matrix-cell` cases) — this alone is what
makes Greek letters, the integral trigger, and inline code-completion
all work inside an embedded region, with zero changes to any of those
three features. Confirmed live (`Ctrl+P` inside an embedded region
correctly inserted `\pi`).

**Export**: `collectDocument()`'s `"text"` case joins `line.segments`
left to right, wrapping each math region's own typed LaTeX (never its
evaluated result) as `\(...\)` — `src/backend.cpp`'s `Block::Text`
passes this straight through unmodified, and plain LaTeX's `\(...\)`
needs no extra package. Confirmed via `blocksToLatex()` before
picking this wrapping, not assumed.

**A genuine, PRE-EXISTING bug was found (not introduced by this
feature)** while live-testing decision #6 — see
[[collectdefinitions-equals-bug]] for the full writeup and repro. Not
fixed here; flagged to the manager as a separate, dedicated fix.
