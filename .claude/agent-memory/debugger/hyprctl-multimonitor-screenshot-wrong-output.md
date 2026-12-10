---
name: hyprctl-multimonitor-screenshot-wrong-output
description: a grim screenshot showing the wrong window's content even right after activewindow confirms correct focus can mean the screenshot targeted the wrong monitor output, not a focus-drift bug
metadata:
  type: feedback
---

On a multi-monitor machine, `grim -o <output>` screenshotting the
wrong output entirely looks identical to the already-documented
focus-drift gotcha (window correctly focused per `hyprctl
activewindow -j`, but the screenshot shows some other window's
content) — don't assume drift without first checking which monitor is
actually in play.

**Why:** hit live (2026-12-09) investigating livesheet's spellcheck
fix — `hyprctl monitors -j`'s JSON array was indexed as `[0]` to pick
"the" monitor name, which happened to be `DP-10` on this two-monitor
machine, while the actual livesheet test window was on `DP-12`. Every
screenshot taken that way showed whatever was really on `DP-10`
(variously this very Claude Code session's own terminal, and an
unrelated VS Code window) — never the target app — no matter how many
times focus was re-confirmed via `hyprctl activewindow -j` immediately
beforehand, because the window WAS correctly focused; the screenshot
just pointed at the wrong physical display.

**How to apply:** before trusting any `grim` screenshot as evidence
(working or broken), cross-check the target window's own `hyprctl
clients -j` entry for its `monitor` field against `hyprctl monitors
-j`'s own list of names — pick the monitor NAME matching that index,
never assume array index 0 is "the" monitor on a machine that might
have more than one. This is a distinct failure mode from the
already-documented focus-drift gotcha (where focus itself silently
moves between the dispatch call and the screenshot) — both produce
the identical symptom (wrong window's content in the screenshot) but
need different fixes, so check monitor targeting first since it's the
simpler thing to rule out.
