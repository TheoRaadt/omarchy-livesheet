---
name: git-stash-prove-new-regression
description: when a bad behavior shows up mid-fix, git stash the in-progress change, rebuild, and re-run the same scenario to prove new-vs-pre-existing instead of reasoning about it
metadata:
  type: feedback
---

When a freshly-observed bad behavior turns up while live-testing a
fix-in-progress, don't just reason about whether it's a NEW regression
from the change or something pre-existing — prove it directly:
`git stash push -- <file>`, rebuild, and re-run the exact same
scenario against the pre-fix code.

**Why:** used while fixing livesheet's quit-time dirty-check prompt
(2026-12-09) — a first-attempt `onClosing` handler made the app hang
indefinitely on a clean document's Ctrl+Q. It would have been easy to
assume this was some other, unrelated pre-existing issue and go looking
in the wrong place; stashing the change and rebuilding showed the
pre-fix code quit correctly in the identical scenario, conclusively
proving the hang was a genuine new regression from the fix itself (see
`[[qt-quit-refires-onclosing]]` for the actual mechanism), not
something to chase elsewhere.

**How to apply:** any time a live-verification session surfaces an
unexpected bad behavior partway through a fix, reach for `git stash`
+ rebuild + re-test BEFORE spending time theorizing about root cause —
it's cheap and removes the "is this even related to what I just
changed" uncertainty immediately.
