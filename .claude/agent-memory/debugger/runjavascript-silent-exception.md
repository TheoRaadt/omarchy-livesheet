---
name: runjavascript-silent-exception
description: Qt WebEngineView's runJavaScript() swallows an uncaught in-page exception silently — a dialog flow completing with no visible error is not proof the JS it triggers afterward actually succeeded
metadata:
  type: feedback
---

Qt's `WebEngineView.runJavaScript(code)` (no callback, or a callback that
ignores errors) does not surface an uncaught exception thrown by `code`
anywhere visible — no console output to the app's own stdout/stderr, no
QML signal, nothing. The native dialog around it can complete its own
visual flow perfectly (opens, accepts input, closes with no error
shown) while the JS it was supposed to trigger threw and never ran.

**Why:** found diagnosing `Main.qml`'s `pushJsonToPage()` bug
(2026-12-10, see `[[debugger]]`'s own 2026-12-10 lessons-learned entry
for the full bug). A manual step-by-step repro — focus window, Ctrl+Shift+P,
screenshot, type path, screenshot, Tab, Space, screenshot — looked
successful at every single visual checkpoint (dialog opened correctly,
field updated correctly, dialog closed cleanly), yet the document never
actually loaded. The dialog's own flow was never where the bug was; a
`runJavaScript()` call downstream of it was throwing a `SyntaxError` on
every invocation, completely invisibly.

**How to apply:** when a native-dialog-triggered JS action "does
nothing" despite the dialog itself behaving correctly, don't trust the
dialog's visual completion as evidence the triggered JS ran — check the
actual downstream state directly (e.g. re-query the page's own data via
CDP `Runtime.evaluate`), or better, replay the exact JS string the native
code constructs directly over CDP with `returnByValue`/`exceptionDetails`
read back, to surface an exception the native bridge itself would never
show you.
