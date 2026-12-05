---
name: livesheet-live-verify
description: How to live-verify a change to livesheet's src/notebook.html (or a native Qt/QML dialog/shortcut it bridges to) by actually driving the real MathQuill-based page or compiled app with synthetic keystrokes and reading back the result, instead of trusting a Node-level copy of the logic alone. Covers the preferred tooling order (claude-in-chrome, then a documented DevTools-Protocol fallback, wtype against the compiled Qt app only for a genuinely native-level question like "does something intercept this key before notebook.html's own JS" or "does this keybinding actually open the right native dialog"), this sandbox's non-obvious hyprctl dispatch syntax and a reliable address-targeted window-focus method (plus its focus-stealing/drift risk to a real human's own typing), a Tab+Space fallback for a Qt TextField-based dialog whose button Enter doesn't submit, and the specific MathQuill/CDP gotchas that make a live test look like a false app bug if you don't know them. Use this skill whenever testing or verifying ANY change to src/notebook.html — a new keyboard shortcut, a new line type, a new evaluator rule — before claiming a change works, and especially whenever claude-in-chrome reports "Browser extension is not connected."
---

# Live-verifying livesheet (src/notebook.html)

## Why this exists

Every real bug ever found in livesheet's frontend (`src/notebook.html`)
was caught by driving the actual running page with real keystrokes —
none were caught by a Node-level copy of the evaluator logic alone,
and none would have been caught by code review. A pure-function copy
of the evaluator only proves the *algorithm* is right; it says
nothing about whether MathQuill actually produces the LaTeX the
algorithm assumes, or whether the DOM wiring (focus, event handlers,
CSS cascade) connecting a keystroke to that algorithm is correct. This
project's evaluator logic has consistently been right on the first
attempt while the DOM wiring around it consistently wasn't — so for
any change touching MathQuill, line types, keyboard shortcuts, or CSS
theming, do **both**: a throwaway Node-level test of the pure logic
(fast, precise, catches algorithm bugs), and a real live test per this
skill (catches everything else, and is the one that's caught every
bug so far).

## Tooling order — try these in order, don't skip to the last one

1. **`claude-in-chrome`**, driving a copy of `src/` served over HTTP
   (`python3 -m http.server` from the `src/` directory). Real keyboard
   events, real DOM/console inspection, and doesn't touch the compiled
   Qt app at all.
2. **If `claude-in-chrome` reports "Browser extension is not
   connected"**: don't give up on live DOM verification, and don't
   fall back to `wtype` against the compiled app either (see why,
   below). Use the DevTools-Protocol fallback in the next section —
   it needs no extra dependencies.
3. **`wtype` against the compiled Qt app is a last resort, not a
   default** — it has caused a real safety incident in this project:
   `hyprctl`'s focus-switch call reported success while the monitor's
   actual focus silently stayed on the terminal running the Claude
   Code session itself, sending synthetic keystrokes into that
   session's own chat input instead of into livesheet. It's also been
   observed to silently drop a typed `-` character, and the terminal
   running Claude Code can regain window focus mid-test and swallow
   keystrokes with no error. None of this is a livesheet bug — it's
   this specific Hyprland/Wayland environment — but `notebook.html` is
   pure static HTML/JS with no build step, so there is no actual
   reason to touch the compiled app for a frontend-only change. Reach
   for the compiled app only when the thing under test genuinely needs
   the Qt/QML shell (the export dialog, theme-accent reading, native
   window chrome, **or whether something NATIVE — not notebook.html —
   intercepts a given key before the page's own JS ever sees it**, e.g.
   confirming `F1` isn't claimed by some Qt/QML shortcut or a
   Chromium-core accelerator the way `Ctrl+Shift+R`/hard-reload is —
   this specific question is unanswerable against a plain
   `notebook.html` copy in a regular browser tab, since that's a
   different host entirely).

   **If you do reach for it, this environment's `hyprctl dispatch`
   needs its own non-obvious syntax** — plain classic dispatcher
   strings (`hyprctl dispatch focuswindow title:livesheet`) fail with a
   Lua parse error here; this sandbox's Hyprland wraps `dispatch` in a
   Lua layer.

   **Reliable fix, confirmed 2026-12-06 (supersedes an earlier,
   less reliable Alt+Tab-based workaround)**: get the target window's
   address (`hyprctl clients -j`, match by `pid` — launch the test
   instance yourself so you know its pid, e.g.
   `QTWEBENGINE_REMOTE_DEBUGGING=<port> build/livesheet & disown`, or
   `grep pid` the `clients -j` output for the right `class`), then:
   `hyprctl dispatch 'hl.dsp.focus({ window = "address:0x..." })'`
   (found by grepping Omarchy's own Lua config at
   `/usr/share/omarchy/default/hypr/*.lua` for real `hl.dsp.*` call
   examples rather than guessing the form — `hl.dsp.focus({ window =
   "address:" .. w.address })` is the exact pattern Omarchy's own
   workspace-switcher code uses). This reliably focused the right
   window every time it was tried. **The previously-documented
   `wtype -M alt -k Tab -m alt` (Alt+Tab) fallback is NOT reliable for
   reaching a specific window**: confirmed live that with 3+ windows
   open, it only toggled between the 2 most-recently-active ones and
   never reached a freshly-launched third window at all, however many
   times it was pressed — don't keep retrying it expecting it to cycle
   further; switch to the `hl.dsp.focus` address-targeted form instead.

   Regardless of which method focuses the window: **never trust a
   dispatch/focus call's own reported success — always confirm via an
   independent query (`hyprctl activewindow -j`) AND a `grim`
   screenshot showing the actual expected content landed in the actual
   livesheet window**, not just that some command returned 0 or that
   `activewindow -j` briefly showed the right pid. A screenshot showing
   the right rendered content is strictly stronger proof than any API
   return value, and is what actually catches a silent focus-steal if
   one happens anyway — confirmed live 2026-12-06: `activewindow -j`
   reported the right pid immediately after a focus call, but a `grim`
   screenshot taken a few hundred milliseconds later (after a Python
   subprocess startup delay) showed a COMPLETELY different window's
   content, because focus had already silently drifted back to another
   always-on-top-feeling window in the gap. Minimize the gap between
   the focus call and whatever reads/sends real input, and re-screenshot
   immediately after any delay before trusting the state.

   **One confirmed check doesn't cover the rest of a multi-step
   sequence**: focus has been observed to drift away again *between*
   two later `wtype` calls in the same verification pass, with no error
   from either one — confirming it once at the start is not enough.
   Re-run `hyprctl activewindow -j` immediately before every `wtype`
   call that matters, not just the first, and re-focus
   (`hl.dsp.focus`) right before each one too if anything else on the
   desktop might be grabbing focus back (confirmed to happen here).

   **This can redirect a real human's keystrokes into the test window
   by accident** — confirmed live 2026-12-06: forcing focus onto a
   throwaway test instance briefly pulled focus away from whatever the
   actual user was typing into on their own machine, and a fragment of
   their real typing landed in the test document instead (caught only
   because it produced unexpected text in a result that was then
   actually read back and double-checked, not because of any error).
   Treat this as a real, if rare, side effect of any focus-forcing
   verification step, not just a theoretical risk: keep such sessions
   short, avoid repeated/unnecessary focus-forcing once the needed
   checks are done, and verify unexpected-looking text in a result
   rather than assuming your own script produced it.

   **A Qt `TextField`-based dialog's `Save`/`Open` button is often NOT
   submitted by pressing Enter in the field** — confirmed live
   2026-12-06 on this app's new Save-As/Open dialogs (plain `TextField`
   + a separate button, the same pattern the pre-existing export
   dialog already uses): `wtype -k Return` after typing a path did
   nothing. With no native mouse-click tool available in this sandbox
   (no `xdotool`/`ydotool`/`wmctrl`), `wtype -k Tab` once to move focus
   from the field to the button, then `wtype -k space` to activate it,
   worked correctly. Try this Tab+Space sequence for any
   TextField-plus-button Qt dialog in this app before assuming Enter
   should have worked or reaching for a mouse-click tool that isn't
   installed here.

## The DevTools-Protocol fallback (when claude-in-chrome isn't connected)

No puppeteer/playwright install needed — Node 21+ has a native
`WebSocket` global, which is all this requires.

1. Serve the directory: `python3 -m http.server <port>` from `src/`.
2. Launch headless Chromium in the background:
   `chromium --headless=new --no-sandbox --disable-gpu
   --remote-debugging-port=<cdp-port> --remote-allow-origins=*
   about:blank`
3. Open a tab: `PUT http://localhost:<cdp-port>/json/new?<url>` —
   **PUT, not GET**. A GET returns a plain-text "unsafe HTTP verb"
   error instead of JSON, which then throws a confusing `JSON.parse`
   error one layer removed from the real cause if you don't notice the
   error string first.
4. Connect to the tab's `webSocketDebuggerUrl` and wait for
   `Page.loadEventFired` before evaluating anything.
5. Drive the page via `Runtime.evaluate`. `notebook.html`'s `<script>`
   block has **no IIFE wrapper**, so every top-level function/var
   (`lines`, `evaluateLatex`, `createPendingLine`, `convertToMath`,
   `insertChar`, `renderGraph`, ...) is a real global — you can call
   the app's actual internal functions directly, which drives the real
   MathQuill field and real evaluator exactly as a live keystroke
   would. This is strictly better than a Node-level copy for "does the
   real DOM/MathQuill state behave as expected," but still isn't a
   substitute for the Node-level test of the pure logic — do both.

If you need to debug why a page failed to load at all under this
recipe (not just "a function threw"), note that `--dump-dom` does
**not** surface console/uncaught-error output — a missing-dependency
crash during page setup just looks like "the page didn't load," not
like an error. Re-run with `--enable-logging=stderr --v=1` and grep
stderr for `"CONSOLE"` to see what actually happened in-page.

## Gotchas that will make a correct test look like an app bug

- **`insertChar(line, "=")` is what actually evaluates and appends a
  result — `mathField.typedText("=")` is NOT.** Calling `typedText`
  directly bypasses `insertChar`'s own `ch === "="` special-casing and
  silently inserts a bare `"="` with no evaluation. Always drive a
  special trigger character (`"="`, `"@"`, etc.) through `insertChar`
  (or replay a whole string through it one character at a time, the
  same way `convertToMath()`'s own buffered replay does) — plain
  `typedText`/`cmd` calls are fine only for literal content between
  special characters.
- **A real `Enter` keystroke cannot be simulated with
  `.keystroke("Enter")`, and often not with a JS-constructed
  `KeyboardEvent` either.** `.keystroke("Left")`/`.keystroke("Right")`
  work fine through MathQuill's own API, but `.keystroke("Enter")`
  silently does nothing — confirmed even on an already-working,
  ordinary math line, not just a custom field. The real mechanism
  needs a genuine CDP `Input.dispatchKeyEvent` with `type:"keyDown"`
  (not `"rawKeyDown"` — that variant never fires the matching
  keypress/input Chromium normally synthesizes for a character key)
  plus `windowsVirtualKeyCode`/`nativeVirtualKeyCode: 13` and
  `text`/`unmodifiedText: "\r"`. A plain `document.dispatchEvent(new
  KeyboardEvent(...))` also fails for this one key even with
  `which`/`keyCode` passed to the constructor, because those two
  properties are getter-only on a real `KeyboardEvent` in modern
  Chromium — constructor values for them are silently ignored — and
  this bundled MathQuill build's own internal listener reads
  `e.which`/`e.keyCode`, not the modern `e.key`.
- **A real `Ctrl+<letter>` keydown CAN be simulated**, just not with
  `.keystroke()`: construct a `KeyboardEvent` with `ctrlKey: true` and
  the right `key`, override its `target` via
  `Object.defineProperty(evt, "target", {value: el})`, then
  `document.dispatchEvent(evt)` — this app's own shortcut listener is
  on `document` in capture phase and reads `e.key`, so it sees the
  event regardless of what it was dispatched from. This only works
  because the listener reads `e.key`; it's a different mechanism than
  the Enter case above (whose listener reads `e.which`/`e.keyCode`) —
  don't assume one trick covers both.
- **`wtype` cannot deliver a meaningful `KeyboardEvent.code` for ANY
  key, ever — this isn't occasional flakiness, it's how wtype's
  virtual-keyboard allocation structurally works.** wtype builds a
  fresh, empty XKB keymap per process and assigns each NEW keysym it
  needs the next free keycode slot starting at 9 (confirmed by typing
  five different characters in one `wtype` call and reading back
  `e.code` for each via a CDP probe: `'1'`\=\>`code:"Escape"`,
  `'a'`\=\>`code:"Digit1"`, `'!'`\=\>`code:"Digit2"`, `'q'`\=\>
  `code:"Digit3"`, `'Z'`\=\>`code:"Digit4"` — a plain incrementing
  counter, with ZERO relationship to the actual key requested, because
  Chromium derives `code` from the raw numeric keycode via a fixed
  evdev-position table, and wtype's assigned keycode is just "whichever
  slot was next," not the keysym's real position on any layout).
  `e.key` is unaffected and always comes back correct through wtype —
  only `e.code` is structurally unusable. **If the feature under test
  branches on `e.code` (a physical-position match, used deliberately
  for layout-independence — see the Ctrl+Shift+1/2/3 heading shortcut),
  wtype cannot test it at all, full stop; a failure through wtype here
  is not evidence of an app bug.** Use CDP's `Input.dispatchKeyEvent`
  against the real running app instead (works even outside headless
  Chromium: launch the compiled app with
  `QTWEBENGINE_REMOTE_DEBUGGING=<port> build/livesheet`, then connect
  to `http://localhost:<port>/json/list`'s page target exactly like the
  headless-Chromium recipe above) with an explicit `code` field — this
  still exercises the real WebEngineView/Chromium embedding and real
  page JS, it just supplies the one field wtype cannot. Combine with a
  `document`-capture-phase probe listener (confirms nothing native
  swallows the event first) to fully answer "does something intercept
  this key" without wtype's `code` limitation ever entering the picture.
- **Testing a guard that deliberately lets a normally-intercepted key
  fall through to MathQuill's own default handling needs a real CDP
  `Input.dispatchKeyEvent` with `windowsVirtualKeyCode`/
  `nativeVirtualKeyCode` set — a plain JS-constructed `KeyboardEvent`
  is NOT enough, even though it's enough to test the interception
  DECISION itself.** Confirmed verifying `odesolve()`'s
  `cursorMidOdesolveCall()` guard (2026-12-05): this app's own
  document-capture-phase listener reads `e.key`, so a plain
  `document.dispatchEvent(new KeyboardEvent({key:"="}))` correctly
  reaches it and correctly exercises the guard's intercept-or-not
  branch. But when the guard correctly decides NOT to intercept (to
  let a literal `"="` type into `odesolve`'s own equation argument),
  "not intercepting" just means no `preventDefault()` was called —
  MathQuill's OWN internal character-insertion handling still has to
  actually run, and that reads the legacy `e.which`/`e.keyCode`
  (same mechanism the Enter-key note above documents), which a plain
  `KeyboardEvent` constructor can't set (they're getter-only). A test
  using only `document.dispatchEvent` will show the guard's decision
  looks right (nothing evaluated) while silently missing that NO
  character was typed at all — only a genuine CDP
  `Input.dispatchKeyEvent` (`windowsVirtualKeyCode: 187`/
  `nativeVirtualKeyCode: 187`, `text`/`unmodifiedText: "="` for this
  key) actually inserts the character and proves the fallthrough path
  really works end to end.
- **Any throwaway test page that loads `mathquill.min.js` must load
  `jquery.min.js` first**, exactly as `src/notebook.html`'s own
  `<head>` does. This bundled MathQuill build depends on jQuery and
  throws partway through its own top-level setup if `$`/`jQuery` isn't
  defined yet — before it ever sets `window.MathQuill` — so the
  failure looks like "MathQuill is not defined" / a script-loading
  problem, not a missing dependency, unless you check for it directly.
- **Don't trust the minified `mathquill.min.js` source to tell you
  what function names it auto-recognizes** (`autoOperatorNames`, e.g.
  whether `sech`/`csch`/`arcsec` render upright automatically). Its
  startup code expands a short hardcoded list (`sin cos tan sec cosec
  csc cotan cot ctg`) into every `arc`-/`h`-/`ar`- combination
  *programmatically at load time*, so the real default table is far
  larger than the literal strings visible in the source. Verify
  empirically instead: load the project's real `mathquill.min.js` (and
  `jquery.min.js` first) in a throwaway page, create a `MathField`,
  call `.typedText("name(2)")`, and read back `.latex()`. Also note
  `MQ.config({autoOperatorNames: "..."})`'s setter **replaces** the
  whole table with only the names given — it does not extend the
  default list, so "adding" a short string of just the names you think
  are missing would silently drop every other default name (`gcf`,
  `Pr`, `injlim`, ...).
- **For a feature with no single keybinding that assembles it end to
  end** (program blocks' statement trees are the clearest example — a
  real `for`/`while`/`if` body is built from several separate
  keystrokes: `Ctrl+Shift+R`, typed field content, `Enter` for each
  sibling statement, ...), building the test tree directly via the
  app's own internal constructors (`createStatementObject()`,
  `createProgramField()`, `runStatementList()`, etc. — real globals,
  per the no-IIFE note above) and then running the REAL interpreter/
  evaluator/MathQuill fields against it is a legitimate, faster middle
  ground between a full keystroke-driven UI test and a Node-level
  logic copy — it still exercises the real interpreter and real
  MathQuill fields, it just skips reproducing the UI-insertion
  keybinding sequence itself. Only safe when that keybinding sequence
  isn't what's actually under test (it wasn't, for testing a `for`
  loop iterating `row()`/`col()` — the insertion keybindings were
  unrelated, already-shipped code).
- **One passing live check is not reliable evidence for an effect
  that crosses the Qt/web boundary asynchronously** (a page's
  JS Promise reaching into a native OS resource like the real
  clipboard, not just the page's own DOM/JS state). Confirmed
  2026-12-03: a `WebEngineView` clipboard-permission fix was verified
  live right after shipping — synthetic CDP Ctrl+C, checked the real
  OS clipboard via `wl-paste`, got exactly the expected text — and
  reported working. The underlying mechanism (`navigator.clipboard.
  writeText()` resolving its Promise inside the embedded view without
  reliably reaching the real Wayland clipboard) was still broken; that
  one passing check had most likely won a timing race, and a user hit
  the real failure shortly after. **How to apply**: for any fix whose
  effect crosses an async boundary into a different runtime, don't
  treat one passing live check as proof the mechanism is sound — rerun
  it a few times, or better, prefer a synchronous bridge over an async
  one when verifying (and when fixing — see `livesheet-backend-
  gotchas`'s `WebEngineView`-clipboard entry for the concrete case this
  came from).
- **Test a brand-new line's very first keystroke separately from "a
  line that already has one character typed."** A modifier-key
  shortcut (`Ctrl+<letter>`) behaves differently on a genuinely fresh
  `pending` line than an unmodified-character shortcut does, because
  holding Ctrl suppresses the browser's normal text insertion — no
  character lands, no `input` event fires, so the buffered-replay path
  plain-character shortcuts rely on never runs for a Ctrl combo. Don't
  assume a shortcut that works after typing-then-backspacing a
  throwaway character also works as the literal first keystroke; test
  both cases explicitly.
- **Don't eyeball a `computer` tool click's coordinates off a
  screenshot and assume it landed.** A fresh empty `.line.pending` div
  sits lower than its line's visual top (confirmed: a screenshot
  "looked like" the line started around y=20-30, but
  `getBoundingClientRect()` put its actual top at y=50) — clicking
  above it focuses nothing, and a subsequent `type` action then goes
  nowhere (no MathQuill field ever gets created, `document.
  activeElement` stays `BODY`) while still returning a success message,
  since the tool reports that it dispatched the keystrokes, not that
  anything meaningful received them. Always get the target's own
  `getBoundingClientRect()` via `javascript_tool` first and click a
  coordinate actually inside it, then confirm with `document.
  activeElement.className` before trusting a `type` call that follows
  — don't infer success from the click/type calls' own return values.
