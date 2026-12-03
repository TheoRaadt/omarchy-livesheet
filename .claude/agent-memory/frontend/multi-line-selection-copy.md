---
name: multi-line-selection-copy
description: Shift+ArrowUp/Down multi-line selection + Ctrl+C-to-OS-clipboard (copy-out only) — design, the pre-existing _line-stamp bug it exposed, and the blocking QtWebEngine clipboard finding
metadata:
  type: project
---

Built 2026-12-03: select whole consecutive notebook lines with
Shift+ArrowUp/Down (anchor at the focused line, extend by one per
press) and copy them as readable text to the real OS clipboard with
Ctrl+C when 2+ lines are selected — explicitly copy-OUT only, for
pasting into a bug report/chat, never reconstructed back into the
document. State: `lineSelection = {anchorIdx, focusIdx}` (indices into
`lines`, both null when inactive) plus `.line-selected` CSS class.

**Why this exists**: the user wanted a fast way to grab a few lines'
worth of document and paste them into a chat message when reporting a
bug — nothing else in the app could do this (Ctrl+A/C/V/X are
deliberately left as each MathQuill field's own native per-field
copy/paste).

## Design decisions made during implementation (not pre-specified)

- **Selection extension deliberately never moves actual DOM focus** —
  only the state + `.line-selected` highlight change. This is what
  lets a single `focusin` listener (`if (lineSelectionActive())
  clearLineSelection();`) handle requirement "clear on focus-change-by-
  other-means" for free, instead of enumerating every path (click,
  Tab, Enter/Backspace stepping to another line, ...).
- **Eager-clear lives at the very top of the keydown listener**, before
  even the F1 check — clears on literally everything except the two
  keystrokes that must survive it (the Shift+Arrow extend gesture, and
  Ctrl+C while 2+ lines are selected). This is what makes "clearing
  eagerly" cheap: no other branch in the (huge) keydown listener had
  to be taught to clear it.
- **Ctrl+C override only fires at count >= 2** — a 1-line (or 0-line)
  "selection" falls through to native per-field copy untouched, and
  critically the eager-clear logic's `isCopyGesture` check is keyed on
  the event's *shape* (Ctrl+C) not the count, so a native copy on a
  trivial 1-line selection doesn't itself destroy the selection state.
- **`collectDocument()` was refactored into `lineToDocEntry(line)`**
  (the per-line dispatch) + `collectDocument() { return
  lines.map(lineToDocEntry); }`, so the Ctrl+C override reuses the
  exact same per-line-type serialization over just the selected range
  instead of duplicating it. Zero behavior change to export.

## Real bug found and fixed along the way (not part of the ask, but
required to make the new feature work for every line type)

`buildMatrixContainer()` (both `convertToMatrix`/`convertMathToMatrix`)
and `convertToGraph()` each create a **brand-new** top-level `<div
class="line ...">` container via `line.el.replaceWith(container);
line.el = container;` — but neither ever stamped `container._line =
line`, unlike every other converter that does this
(`createPendingLine`, `buildProgramContainer`, `convertToText`,
`revertTextToPending`). This was invisible until now because nothing
else in the codebase resolves "which line is this element in" via the
generic `.closest(".line")._line` pattern — every existing feature
uses a more specific selector with its own correctly-stamped
reference (`.matrix-cell`'s own `cellEl._line`, `.program-field`,
`.text-math-field`, `.math-line, .graph-line`). This new feature is
the first thing to need "resolve ANY line type from an arbitrary
descendant," and that's what exposed it: a Shift+ArrowDown pressed
while focus was inside a matrix cell or a graph's expression field
silently failed to activate/extend the selection at all (fell through
to the matrix-cell's own plain-arrow row-navigation instead, since
`e.target.closest(".line")._line` came back `undefined`). Fixed by
adding `container._line = line;` to both functions, mirroring the
established convention. See `src/notebook.html`'s
`buildMatrixContainer()` (~line 5435) and `convertToGraph()` (~line
6467) for the two fixed call sites, each with a dated comment
explaining why.

**Generalizes**: `focusLine()`/`collectDocument()`/
`collectDefinitions()` aren't the only "every line type needs a case"
dispatchers in this file — `_line` stamping on each line type's own
*top-level* container is effectively one too, just never exercised
before because nothing needed the generic form. Any future feature
that resolves "which line" via plain `.closest(".line")._line` should
assume this is now fixed for all 8 current line types (confirmed live
for math/matrix/graph/program; heading/pending/text already had it).

## Critical finding: `navigator.clipboard.writeText()` hangs forever
inside the real compiled QtWebEngine app — confirmed, not guessed

Verified per `livesheet-live-verify`'s CDP recipe, but against the
**real compiled app** (`QTWEBENGINE_REMOTE_DEBUGGING=9333 build/
livesheet`, connected via Node's native WebSocket), not headless
Chromium: calling `navigator.clipboard.writeText("...")` directly from
`Runtime.evaluate` with `awaitPromise: true` **never resolves or
rejects** — the call hung past a 120s timeout with zero response. This
is NOT the same failure mode as a permission-denied rejection (which
would at least settle the promise) — it genuinely hangs, consistent
with QtWebEngine's `Permissions.ClipboardReadWrite` (or similar)
permission request sitting unanswered forever, because
`src/Main.qml`'s `WebEngineView` has **no `onPermissionRequested`
handler at all** (confirmed by reading the file — grepped for
"clipboard"/"PermissionRequest"/"featurePermission", found nothing).
A regular browser tab usually auto-grants `clipboard-write` for a
synchronous call from a trusted user-gesture handler without ever
prompting; QtWebEngine evidently does NOT extend that same default
to this embedded view, and with no handler to answer the permission
request either way, the returned Promise is left to never settle.

Confirmed via the real OS clipboard too (`wl-paste --list-types` /
`wl-paste -t text/plain` on this Wayland session): after the call, the
clipboard still held whatever it held before (an old PNG from an
unrelated earlier screenshot) — the write never actually landed.

**This is backend-shaped work, not something I (frontend) should
silently patch around.** Per the task's own explicit instruction, I
stopped here and reported it rather than guessing at a Qt/QML or
Backend change. The two candidate fixes, for whoever picks this up
next:
1. Add an `onPermissionRequested` (or whatever the current Qt6
   WebEngine API calls it) handler in `src/Main.qml` that auto-grants
   a clipboard-write permission request from the page's own origin —
   simplest, stays entirely in the QML layer, no new QWebChannel
   surface needed, if QtWebEngine's actual clipboard-write mechanism
   then correctly reaches the real OS/Wayland clipboard once granted.
2. If (1) doesn't actually reach the system clipboard either (worth
   verifying before assuming it does — QtWebEngine's web-facing
   Clipboard API and Qt's own `QGuiApplication::clipboard()` are not
   guaranteed to be the same code path under the hood, especially
   under Wayland), add a small new `Backend` method (mirroring the
   existing `exportLatex`/`exportPdf` QWebChannel bridge pattern) that
   calls `QGuiApplication::clipboard()->setText(...)` directly from
   C++, with the page calling that instead of
   `navigator.clipboard.writeText()`.

Either way: **the JS half of this feature (selection, highlighting,
clearing rules, building the joined text via `lineToDocEntry`) is
fully built, live-verified, and correct — only the final
clipboard-write call itself is blocked**, confirmed by directly
monkey-patching `navigator.clipboard.writeText` in a headless-Chromium
test (not the real app) to intercept and inspect the exact text that
would be written — it was correct for every tested case (2 lines, 3
lines, a mix of math/matrix/graph/program types, heading correctly
excluded).

**Update 2026-12-03 (debugger agent) — root cause fully resolved, via
option 2 above, not option 1.** A user bug report (clipboard showing
garbled/stale content, e.g. pasting old "K :=" / "u :=" / "$$" instead
of the real selected lines) traced back to exactly the risk this memo
already flagged: the `onPermissionRequested` grant (added after this
memo was written) made `navigator.clipboard.writeText()`'s Promise
resolve successfully, but the write still never reached the real OS/
Wayland clipboard — confirmed directly with `wl-paste` showing nothing
right after a "successful" write, reproduced with both a synthetic CDP
keydown AND a genuine physical `wtype` keypress with the window
verifiably OS-focused (`hyprctl activewindow` + a `grim` screenshot of
the actual rendered content), while an ordinary desktop Chromium
window's Ctrl+C in the same session round-tripped through `wl-paste`
fine — so a resolved Promise from this API is not evidence a write
landed, specifically under this app's native-Wayland-window +
embedded-Chromium combination. Fixed by adding
`Backend::setClipboardText()` (`QGuiApplication::clipboard()->setText()`)
and routing notebook.html's Ctrl+C override through the same
`window.location.href = "livesheet:..."` trick `exportLatex`/
`exportPdf` already use, instead of calling
`navigator.clipboard.writeText()` at all. Live-verified after the fix:
`wl-paste` showed the exact correct joined text for both a 3-line and
a 2-line selection. The `onPermissionRequested` grant itself was left
in place (as a safety net for any future `navigator.clipboard.*`
caller — an unanswered request hangs the Promise forever, which is
worse than today's "resolves but silently doesn't land" gap) but its
comment was corrected since it no longer describes this feature's own
path.

See also [[multi-line-ui-dispatcher-lesson]] for the `_line`-stamping
gap as a generalizable pattern.
