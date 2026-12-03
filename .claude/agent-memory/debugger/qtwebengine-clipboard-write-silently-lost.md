---
name: qtwebengine-clipboard-write-silently-lost
description: navigator.clipboard.writeText() can resolve its Promise successfully inside livesheet's embedded QtWebEngine view without the write ever reaching the real OS/Wayland clipboard
metadata:
  type: project
---

Found 2026-12-03 debugging a user report that Ctrl+C-to-system-clipboard
(the multi-line-selection copy feature, see
`.claude/agent-memory/frontend/multi-line-selection-copy.md`) pasted
garbled/stale content ("K :=" / "u :=" / "$$" instead of the real
selected lines).

**The trap**: once `src/Main.qml`'s `onPermissionRequested` grants
`ClipboardReadWrite`, `navigator.clipboard.writeText()` called from
`src/notebook.html` resolves its Promise with no error — but that is
NOT evidence the text actually landed on the real OS clipboard. Under
this app's specific combination (a genuinely native-Wayland top-level
Qt window hosting an embedded QtWebEngine/Chromium view), the write
can silently fail to reach the compositor's real `wl_data_device`
clipboard that `wl-paste` and every other app read.

**How this was proven, not guessed** (resolving a Promise is weak
evidence either way, so don't stop at that):
- Checked `wl-paste` directly after a "successful" `writeText()` call
  — it showed nothing, both when the write was triggered by a
  synthetic CDP `KeyboardEvent` dispatch AND by a genuine physical
  `wtype` keypress.
- Confirmed the window was genuinely the OS-focused window the whole
  time via `hyprctl activewindow -j` (not just assumed) plus a `grim`
  screenshot showing the real rendered page content, to rule out "the
  write never even reached the page" as an alternative explanation.
- Control test: an ordinary **desktop** Chromium window's own Ctrl+C,
  in the exact same Wayland session, round-tripped through `wl-paste`
  correctly right after — ruling out "this sandbox's Wayland clipboard
  is just broken" as the explanation. The gap is specific to
  QtWebEngine's web Clipboard API under this embedding, not the
  environment generally.

**The fix, and why it works**: route the write through Qt's own
`QClipboard` (`QGuiApplication::clipboard()->setText()`) via a new
`Backend::setClipboardText()`, reached from notebook.html through the
same `window.location.href = "livesheet:..."` fake-navigation trick
`exportLatex`/`exportPdf` already use (`src/Main.qml`'s
`onNavigationRequested`) — NOT through `navigator.clipboard.writeText()`
at all. Qt's clipboard goes through the same native-Wayland QPA
plumbing the top-level window itself already uses correctly.

**Generalizes**: any FUTURE livesheet feature that wants to touch the
real OS clipboard (read or write) from notebook.html's JS should go
through a `Backend`/`QClipboard` bridge like this one, not
`navigator.clipboard.*` directly — the web API is not trustworthy in
this specific embedding, confirmed, not assumed. If a future Qt/
WebEngine version fixes this upstream, the `Backend` bridge still
isn't wrong to keep (it's a legitimate thin wrapper either way); don't
"simplify" back to `navigator.clipboard.*` without re-verifying with
`wl-paste` first per the recipe above.
