---
name: text-range-selection
description: Genuine Word-style cross-line text-RANGE selection (Alt+Shift+Left/Right) — textSelection model, atomic-structured-line sentinel pattern, CDP shared-chromium-service gotcha hit while verifying it
metadata:
  type: project
---

Built 2026-12-07: `Alt+Shift+ArrowLeft`/`ArrowRight` extend a genuine
character-granularity selection that can start/end mid-line and span
line boundaries, alongside the pre-existing whole-line-only
`lineSelection` (`Shift+ArrowUp`/`ArrowDown`, shipped 2026-12-03, left
completely untouched). New `textSelection` state: `{anchorIdx,
anchorOffset, focusIdx, focusOffset}` — offset is a real character
index for a pending/heading line end, or `null` meaning "this end's
line is a structured math/matrix/graph/program/text line, included as
one atomic whole." `textSelectionStepRight()`/`Left()` do the
character/atomic-line stepping; `deleteTextSelection()` handles
Backspace/Delete/typed-char replace (reuses `mergeLineIntoPrevious()`
for the both-partial-ends case, per the manager's spec); `renderTextSelection()`
highlights via a new `.text-range-selected-line` whole-line class plus
an actual DOM-wrapped `<span class="text-range-selected-partial">` for
the covered substring of a partial end. Full writeup in PROGRESS.md's
2026-12-07 entry.

**Why:** TODO.md had this escalated-not-built from an earlier
Word-vs-livesheet behavior pass (2026-12-07, debugger subagent) with
two risk-bearing design calls (keybinding, selection model) explicitly
left for the manager to resolve before delegating — both were already
resolved in TODO.md by the time this was picked up, so no re-derivation
was needed, just implementation.

**How to apply:** if asked to extend this further (e.g. supporting
`Alt+Shift+ArrowUp`/`Down`, or letting the selection reconstruct back
INTO the document via paste rather than copy-out-only), re-read
TODO.md's now-removed bullet via `git log -p` / PROGRESS.md's
2026-12-07 entry first — the "atomic structured line, no partial
state" and "mirrors lineSelection's anchor+focus shape" decisions were
deliberate, not placeholders.

**Reusable pattern**: when a selection/range model mixes fine-grained
positions (character offsets) with atomic units (whole elements) along
one conceptual axis, represent the atomic case as a sentinel (`null`)
for the SAME position field rather than a parallel boolean — collapses
the covered-vs-partial branching in both rendering and deletion to one
check instead of two. See [[livesheet-manage-project]] for the
scope-bounding convention that produced the two pre-resolved decisions
this task built against.

**CDP gotcha hit while live-verifying** (full version in
`.claude/agents/frontend.md`'s 2026-12-07 entry): this environment has
a long-lived, shared chromium-headless CDP service already bound to
port 9333 (confirmed via `json/list` showing 200+ historical tabs from
past sessions) — a fresh `chromium --headless=new
--remote-debugging-port=9333 --user-data-dir=<new dir>` launch can
silently fail to bind that port (`bind() failed: Address already in
use`) while still looking like it started successfully, because
`curl localhost:9333/...` then just talks to the pre-existing shared
service instead. Always grep the launching process's own log for a
bind error, not just check `json/list`'s apparent freshness, when
reusing a previously-used port number. Also: `Browser.close` sent over
a page-level (not Browser-level) websocket only closed that one tab in
this Chrome version — use `Page.close` for "I'm done with my tab,"
never `Browser.close`, against any CDP endpoint not independently
confirmed to be your own isolated instance.
