---
name: qt-quit-refires-onclosing
description: Qt.quit() also requests the current window's own close, re-firing onClosing — an unconditional veto there loops forever
metadata:
  type: feedback
---

`Qt.quit()` does not just tear down the event loop directly — it also
requests every top-level window (here, just the one `ApplicationWindow`)
to close, which re-fires that window's own `onClosing` handler.

**Why:** confirmed while fixing livesheet's quit-time Save/Don't Save/
Cancel prompt (2026-12-09): a first-attempt `onClosing` that
unconditionally set `close.accepted = false` and re-ran the dirty
check sent the resulting `Qt.quit()` (clean-document case) right back
into `onClosing` again, forever — the app survived indefinitely at
~80% CPU on a Ctrl+Q that should have quit instantly, with no dialog
ever shown. This is easy to miss because the bug only manifests on the
*clean*-document path (the one that calls `Qt.quit()` directly rather
than opening a dialog first), so testing only the dirty/prompt path
looks fully correct.

**How to apply:** any `onClosing` handler that itself calls
`Qt.quit()` (directly, or via a callback it triggers — e.g. a
save-then-quit flow) needs an explicit guard flag: set it `true`
immediately before every `Qt.quit()` call site in the file, and check
it at the top of `onClosing` to let that second, self-induced close
request through unvetoed. There is no other way to tell a genuine new
close request apart from `Qt.quit()`'s own resulting one. Also:
`[[git-stash-prove-new-regression]]` was the technique used to confirm
this was a NEW regression from the fix-in-progress rather than
something pre-existing, before spending more time chasing it.
