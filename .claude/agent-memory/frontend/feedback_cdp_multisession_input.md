---
name: feedback-cdp-multisession-input
description: CDP Input.dispatchMouseEvent/dispatchKeyEvent silently stop reaching page listeners on a SECOND WebSocket session reconnecting to an already-used tab — run all live-verify steps in one continuous script/session
metadata:
  type: feedback
---

When live-verifying `src/notebook.html` via the DevTools-Protocol
fallback (`livesheet-live-verify` skill), do every `Input.
dispatchMouseEvent`/`Input.dispatchKeyEvent`-driven check inside ONE
continuous Node script/WebSocket session per page load, not split
across several separate script invocations that each open their own
new WebSocket connection to the SAME already-loaded tab.

**Why:** confirmed live (2026-12-05, verifying mouse drag-select) —
`Runtime.evaluate` keeps working correctly across separate CDP sessions
reconnecting to the same tab, but `Input.dispatchMouseEvent` and
`Input.dispatchKeyEvent` do not: the FIRST script to connect to a freshly
loaded page gets its synthetic mouse/keyboard events delivered to the
page's own `document`-level listeners correctly; every SUBSEQUENT script
that opens a fresh WebSocket to that same already-used tab has its
`Input.dispatch*` calls silently no-op — confirmed by installing a raw
instrumented `mousedown`/`mousemove`/`mouseup` listener directly via
`Runtime.evaluate` and seeing it receive ZERO events, even though the
exact same dispatch calls worked moments earlier in the first script.
This is NOT an app bug and not fixed by `Page.bringToFront()` or
checking `document.hasFocus()` (both reported healthy while input was
still silently dropped) — it's a CDP/session-reuse quirk independent of
anything livesheet does. Re-verified by also testing on a second,
completely separate headless Chromium instance (different port, fresh
profile) — same failure pattern on the second connection to an
already-used tab, ruling out "stale/shared chromium-headless instance"
as the cause too.

**How to apply:** open the tab once, then do the ENTIRE sequence of
build-state + mouse/keyboard dispatch + assertions for a given test in
one script connecting once. If you need to re-verify after an edit to
notebook.html, open a genuinely NEW tab (`PUT /json/new?<url>`) for the
fresh page load rather than reusing the old tab/session, and keep that
new script self-contained too. Don't debug "why did my second script's
drag produce no selection" as if it were a logic bug in the feature
under test — check first whether it's actually this reuse limitation by
testing in a single combined script.
