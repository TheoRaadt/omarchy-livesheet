---
name: mouse-drag-line-selection
description: Mouse click-and-drag whole-line selection (mousedown/mousemove/mouseup trigger on top of existing Shift+Arrow lineSelection state) — design, verification, and the continuous-removeAllRanges fix
metadata:
  type: project
---

Implemented 2026-12-05 in `src/notebook.html` (~line 9253, right after the
two existing `focusin` listeners, before the big keydown listener). Per
TODO.md's "Mouse click-and-drag selection across whole lines" item.

Shape: `lineDragAnchorIdx`/`lineDragActive` (two plain vars) plus three
`document`-level capture-phase listeners (`mousedown`/`mousemove`/
`mouseup`) and one `window` `blur` safety net. mousedown just arms
`lineDragAnchorIdx` to the index of whatever `.closest(".line")._line`
is under the press — never touches `lineSelection` itself, so a plain
click is unaffected. Only once a later mousemove (button still held,
`e.buttons & 1`) reports a DIFFERENT `.line` than the anchor does it set
`lineSelection.anchorIdx`/`focusIdx` and call the existing
`renderLineSelection()` — reusing 100% of the existing Shift+Arrow
selection machinery and the existing Ctrl/Meta+C copy override
unchanged, confirmed by a live clipboard-text diff between a mouse-drag
selection and a keyboard Shift+ArrowDown selection over the identical
line range (byte-identical).

**Why:** user-requested 2026-12-05, follow-up confirmed "implement it
now." TODO.md had already written up the design and flagged one open
UX question (see below).

**Key empirical finding (the one real surprise)**: a single
`window.getSelection().removeAllRanges()` call at the moment of first
crossing into a different line is NOT enough to suppress Blink's native
cross-element text selection, even with `e.preventDefault()` called on
every subsequent mousemove while the drag is active. Confirmed live via
CDP (`rangeCount` stayed 1, `text` was the anchor line's own content,
even several mousemoves after the one-time clear). Fix: call
`removeAllRanges()` on EVERY qualifying mousemove for as long as the
whole-line drag is active, not just once at the crossing. After that
fix, confirmed `rangeCount: 0` throughout a multi-line drag.

**Other live-verified behaviors** (all via a served copy of `src/` +
headless Chromium CDP, in ONE continuous script/session — see the
feedback memory on why that matters):
- Plain click, no movement: `lineSelection` untouched (anchorIdx/
  focusIdx stay null) — zero behavior change confirmed.
- Drag that stays within one line (tested on a math field via its own
  text, and on two cells of the SAME matrix line) never engages
  whole-line selection — `.closest(".line")` resolving every matrix
  cell to the shared outer line is exactly what makes the "same line"
  check also correctly cover "different cell, same matrix."
- Drag crossing 3 lines (heading/math/matrix) sets anchorIdx/focusIdx
  correctly in both directions (down and up/backward), highlights
  exactly the right lines via the existing `.line-selected` class, and
  persists after mouseup (selection isn't cleared on button release,
  same as the keyboard gesture — it's cleared later by the existing
  generic `focusin`-clears-selection listener).
- A drag starting on blank space below all lines (no `.line` under the
  mousedown) never arms anything, even if it later moves over a real
  line — a deliberate, untested-in-TODO.md edge case, not a bug.

**How to apply:** if this ever needs revisiting (e.g. extending to
drag-select partial text within a line, or touchscreen support), start
from this same anchor/active-flag shape rather than redesigning —
it was verified correct in all the shapes the manager's spec asked for.
