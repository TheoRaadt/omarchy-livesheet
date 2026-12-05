---
name: parallel-build-integration-blind-spot
description: When this agent and frontend build two halves of one feature in parallel from a written contract, nothing catches a drift between them until the real app runs both halves together
metadata:
  type: feedback
---

When the manager splits a feature across backend (QML/C++) and
frontend (`notebook.html`) and runs both in parallel against a written
JSON/function-name contract instead of live coordination, there is NO
automatic check that the two sides actually agree — `bin/build` and
`bin/test` each only exercise one side's own code in isolation.
`preview.runJavaScript(expr, callback)` swallows a JS `ReferenceError`
silently and just calls back with `undefined` — it does not surface a
build error, a console error, or even a rejected promise. A wrong
function name or a missing global on either side will build clean,
pass all unit tests, and only show up once someone actually drives the
real compiled app with both halves present.

**Why:** discovered while implementing the backend half of native
save/load (`[[native-save-load-status]]`) in parallel with a frontend
agent — at the time this half was built, `notebook.html` had none of
`collectDocumentForSave()`/`loadDocumentFromJson()` yet (confirmed via
grep), so the QML side was necessarily writing code against a contract
it couldn't verify against real JS.

**How to apply:** after both halves of a split feature land, don't
mark it done on a green `bin/build`/`bin/test` alone — run the real
app and exercise the actual integration path end to end (same
standard `livesheet-backend-gotchas`/`livesheet-live-verify` already
set for `pdflatex`/theme-following, just extended to "a same-session
parallel-build boundary" as another case where QtTest alone isn't
enough). When writing the QML side of a cross-boundary JS call whose
other half doesn't exist yet, prefer owning any shared mutable state
(like a dirty-check baseline) entirely on the QML side rather than
depending on guessing the frontend's internal variable name — see how
`window.__lastSavedDocumentJson` was kept entirely under `Main.qml`'s
own control for exactly this reason.
