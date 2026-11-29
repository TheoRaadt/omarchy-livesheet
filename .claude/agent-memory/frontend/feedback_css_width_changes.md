---
name: feedback-css-width-changes
description: When a task shrinks/resizes a panel or container, verify its existing internal CSS (tables, nowrap, etc.) at multiple realistic window widths, not just one comfortable viewport
metadata:
  type: feedback
---

Whenever a task narrows a container's own width (e.g. redesigning a
centered modal into a side dock, per the F1 help-overlay redesign,
2026-11-29), re-verify every piece of *existing* internal CSS inside it
at several realistic widths (e.g. 900/1024/1280/1600px), not just one.
A spec instruction like "keep the panel's internal styling as-is" is
about preserving appearance/intent, not license to skip checking that
styling still behaves at the new size — `table-layout: auto` combined
with `white-space: nowrap` on a `<code>` span containing several
space-separated names silently pushed an entire table column off-
screen (invisible, not just visually cramped) at completely ordinary
window widths, only because the panel was now much narrower than
before. A screenshot at one large viewport, or reading the diff, would
not have caught this — it only showed up from a `getBoundingClientRect`
sweep across several widths. See [[feedback_live_verification]] for the
CDP-driving mechanics, and `.claude/agents/frontend.md`'s 2026-11-29
entry for the full fix (table-layout: fixed + relaxing nowrap).

**Why**: shrinking a container is exactly the kind of change where
"it builds, the diff looks right, one screenshot looks right" still
hides a real, user-facing break — this project's own verification
standard (live-test the actual DOM, not just the diff) exists
specifically for this class of bug.

**How to apply**: after any container-width change, sweep a few
realistic widths via `Emulation.setDeviceMetricsOverride` + a
`getBoundingClientRect` check for "does any cell/column/element extend
past its intended container's right edge" — don't rely on a single
screenshot at whatever viewport happened to be open. Also: a CDP
viewport override does NOT persist across a websocket disconnect/
reconnect to the same tab — keep the override, navigate, and all
measurements that depend on it inside one script/session.
