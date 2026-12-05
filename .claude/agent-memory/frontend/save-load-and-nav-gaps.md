---
name: save-load-and-nav-gaps
description: collectDocumentForSave()/loadDocumentFromJson() JSON contract, Shift+Home/End document jump, and Tab/ArrowUp/Down gaps on plain math/graph/heading/pending lines
metadata:
  type: project
---

Shipped 2026-12-06 (frontend JS half only — a separate `backend` agent
built the Qt/QML half in parallel against the same agreed contract, see
TODO.md's "Native save/load" entry for the full shape).

**Save/load**: `collectDocumentForSave()`/`lineToSaveEntry()` (near
`collectDocument()`, kept completely separate from the export path) and
`loadDocumentFromJson()`/`applySavedLineEntry()` are the round-trip
pair. Program-block statement trees serialize via
`serializeProgramStatements()` (mirrors `runStatementList()`/
`runStatement()`'s own recursive shape) and reconstruct via
`statementTreeFromSaved()` + `applySavedStatementLatex()` — build the
real `createStatementObject()`-shaped tree with each field's latex
stashed under a `_saved*` key, call `renderStatement()` once per
top-level statement (which creates the real DOM+MathQuill fields), THEN
walk the tree a second time setting `.latex()` now that fields exist.
Matrix/program loading uses `buildMatrixContainer()`/
`buildProgramContainer()` directly, NOT `convertToMatrix()`/
`convertToProgram()` (those add their own starter cell/statement, which
would leave a stray empty leading one once the saved cells/statements
are added too — see 2026-12-02's matrix-arithmetic-test lesson for the
original instance of this same trap). `lastSavedDocumentJson` (module
global, near `lineSelection`) is the dirty-tracking state — Qt is meant
to set it directly via `runJavaScript("lastSavedDocumentJson =
JSON.stringify(collectDocumentForSave());")` right after a successful
Save, no new JS function needed for that half.

**Shift+Home/Shift+End**: unconditional jump to `lines[0]`/
`lines[lines.length-1]` via `focusLine()`, in the global keydown
listener right after the existing plain-Home/End block (which already
gates on `!e.shiftKey`, so no collision). Repurposes what was
previously MathQuill's/the browser's own in-field-selection meaning —
a deliberate, user-approved trade-off, not an oversight.

**Tab/ArrowUp/ArrowDown gaps**: a plain math/graph line's field had no
Tab handling at all (MathQuill has no configurable Tab option) and no
Up/Down line-stepping; a plain pending/heading line (no MathQuill field
at all) had the same Up/Down gap. Fixed in the `hostLine` block
(Tab/Shift+Tab via `onMoveOutOf()`; ArrowUp/Down gated on
`cursorAtFieldRoot()`) and a separate generic `.closest(".line")`-based
block for pending/heading (gated on `caretAtVerticalEdge()`). See
[[frontend.md's 2026-12-06 lessons entry]] for the two non-obvious
helper-function designs (`cursorAtFieldRoot()`'s MathQuill-internal
bubble-ancestor check, `caretAtVerticalEdge()`'s zero-width-marker-span
measurement trick) and the CDP `e.target` dispatch gotcha that made
every one of these look broken during live verification until traced.

Full live verification (CDP, headless Chromium): a from-scratch
document exercising every line type including a nested for/if program
block round-tripped byte-for-byte through save→load→save, the reloaded
program block's `for`/`if` actually ran correctly via `runProgram()`
(sum 1..5 = 15), Shift+Home/End jumped correctly from a middle line,
plain End still behaved as a no-op regression check, Tab/Shift+Tab and
ArrowUp/Down stepped correctly on plain math lines, ArrowDown/Up inside
a `\frac`'s numerator correctly did NOT step lines (internal nav
preserved), and ArrowDown/Up correctly stepped between a heading and a
pending line. `./bin/build`/`./bin/test` both clean (10/10 backend
tests passing, including the backend agent's own save/load tests).
