---
name: cdp-screenshot-clip-absolute-coords
description: Page.captureScreenshot's clip rect is document-absolute, not viewport-relative — a clip built straight from getBoundingClientRect() only works on an unscrolled page
metadata:
  type: feedback
---

CDP's `Page.captureScreenshot({ clip: {x,y,width,height,scale} })` expects
`x`/`y` in document-absolute (scroll-independent) coordinates.
`getBoundingClientRect()` alone returns viewport-relative coordinates —
the two only coincide when `window.scrollY === 0`.

**Why:** found while building `bin/test-live`'s spell-check pixel check
(2026-12-10). A clipped screenshot built from a bare
`getBoundingClientRect()` passed every time in an isolated quick repro
(fresh page, first content, nothing scrolled) and silently captured a
blank white region every time it ran as the real suite's last test (by
then thousands of pixels of prior content, genuinely scrolled) — this
looked exactly like "the feature stopped rendering," not "the test is
pointed at the wrong coordinates," and wasted real debugging time before
a full-page (uncropped) screenshot proved the actual content was still
rendering correctly all along.

**How to apply:** whenever building a `clip`-scoped CDP screenshot, add
`window.scrollX`/`window.scrollY` to the element's `getBoundingClientRect()`
before passing it as the clip rect. More generally: a screenshot-based
(or any state-reading) check that passes in a quick isolated repro but
fails specifically when run as part of a larger suite is a strong signal
the check itself is position/state-dependent on what ran before it, not
that the feature under test is flaky — audit the check's own assumptions
(scroll position, element count, timing budget) before suspecting the app.
