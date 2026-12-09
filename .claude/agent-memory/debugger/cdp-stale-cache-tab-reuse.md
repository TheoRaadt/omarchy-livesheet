---
name: cdp-stale-cache-tab-reuse
description: Chromium's headless CDP /json/new can serve a cached (pre-edit) copy of notebook.html for the same URL even after the file changed on disk — bust the cache with a changing query string on every tab after an edit
metadata:
  type: feedback
---

When live-verifying a `src/notebook.html` edit via the
`livesheet-live-verify` skill's DevTools-Protocol fallback (serve `src/`
with `python3 -m http.server`, open a new tab per test with `PUT
.../json/new?http://localhost:<port>/notebook.html`), reusing the exact
same URL across multiple `/json/new` calls can silently return
Chromium's own cached (pre-edit) copy of the page, even though the
Python HTTP server is serving the latest bytes from disk (confirmed via
a direct `curl` to the same URL — the server was never the stale
layer, Chromium's HTTP cache was).

**Why: ** confirmed 2026-12-07 while fixing the "Enter at the start of
the first line doesn't push it down" bug — a brand-new function I'd
just added (`cursorAtLineLeftEdge`) came back `ReferenceError: ... is
not defined` in a freshly-opened tab on the identical URL used for an
earlier test, even though `node --check` on the extracted script and a
direct read of the file both confirmed the function existed on disk.
The symptom disappeared immediately after appending a changing query
string (`?v=<timestamp>`) to the URL.

**How to apply:** append a changing query string (e.g.
`?v=$(date +%s)`) to the URL on every `/json/new` call made AFTER the
file under test has been edited — not just the very first load of a
session. This failure mode is especially dangerous when the edit is to
an EXISTING function rather than a brand-new one: a brand-new function
at least throws a loud `ReferenceError`, but an edit to an
already-existing, identically-named function would silently test the
OLD logic with no error at all, making the test pass or fail for the
wrong reason with no visible signal that anything was stale.

See [[enter-key-first-line-push-down]] for the session this came from.
