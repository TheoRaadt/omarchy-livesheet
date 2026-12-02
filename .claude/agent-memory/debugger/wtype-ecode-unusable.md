---
name: wtype-ecode-unusable
description: wtype cannot deliver a meaningful KeyboardEvent.code for any key — never trust a wtype-driven test of an e.code-based shortcut
metadata:
  type: feedback
---

`wtype` (the Wayland synthetic-keystroke CLI this project's live-verify
workflow uses against the compiled `build/livesheet` app) cannot
deliver a meaningful `KeyboardEvent.code` for ANY key, under any
circumstance — this is a structural property of how it works, not
occasional flakiness.

**Why:** wtype builds a fresh, empty XKB keymap per process invocation
and assigns each new keysym it needs to type the next free keycode
slot, starting at 9. Chromium (and therefore QtWebEngine) derives the
DOM `code` field from the raw numeric keycode via a fixed
evdev-position lookup table — it does not care what keysym wtype
mapped onto that slot. So `code` comes back as "whichever slot
happened to be allocated next," with zero relationship to the actual
key requested. Confirmed empirically: typing five different characters
in a single `wtype` call produced `code: "Escape", "Digit1", "Digit2",
"Digit3", "Digit4"` in that exact sequence, regardless of which
characters they were. `e.key` is unaffected and always comes back
correct through wtype — only `e.code` is unusable.

**How to apply:** before concluding a native-app bug from a failed
wtype-driven test of a keyboard shortcut, check whether the feature
branches on `e.code` (a physical-position match — used deliberately in
this codebase for layout independence, e.g. the Ctrl+Shift+1/2/3
heading shortcut, [[mq-root-block-width-trap]]'s sibling case). If so,
wtype's result proves nothing either way. Instead launch the compiled
app with `QTWEBENGINE_REMOTE_DEBUGGING=<port> build/livesheet`, connect
via CDP to its page target exactly like the headless-Chromium recipe,
and use `Input.dispatchKeyEvent` with an explicit `code` field — this
still exercises the real WebEngineView/Chromium embedding and real page
JS, it just supplies the one field wtype structurally cannot. Combine
with a `document`-capture-phase probe `keydown` listener (installed via
`Runtime.evaluate`) to independently confirm nothing native swallows
the event before the page's own JS sees it.

This is now also recorded in the `livesheet-live-verify` skill's own
gotchas list, so it should surface automatically in any future session
that loads that skill — this memory is the "why it matters / how it
was found" companion, not a duplicate.
