---
name: test-live-needs-background-run
description: bin/test-live's full run (with a rebuild) can exceed the Bash tool's default 120s foreground timeout, silently killing the suite mid-run and orphaning its spawned native build/livesheet test instance — always launch it with run_in_background (or nohup+poll) and --no-build when the binary is already current.
metadata:
  type: feedback
---

Running `bin/test-live` as a plain foreground Bash call (no `run_in_background`,
default timeout) can get killed by the tool's own timeout before the suite
finishes — it rebuilds the app, launches real headless-Chromium web-content
checks, THEN launches the real compiled `build/livesheet` for the slower
native-dialog section (save/open, export, quit-prompt). The web-content
section alone looked like clean, complete output (a normal list of
`[PASS]` lines with no error), which made an in-progress kill look
indistinguishable from a genuinely short, fully-finished run — the only
tell was a leftover orphaned `build/livesheet` process (reparented to
`systemd --user`) still alive seconds later with no `node` process left
for it to belong to.

**How to apply**: launch it as `nohup ./bin/test-live [--no-build] >
logfile 2>&1 & disown`, capture the PID, then poll with a `kill -0 $PID`
loop (or the `Monitor` tool) until it exits, rather than trusting a
foreground call's returned output alone as proof of completion. Use
`--no-build` whenever you haven't touched `src/`/`livesheet.pro` since the
last build — the rebuild step is most of what pushes the full run past a
short foreground timeout. After a run that might have been cut short,
always check `pgrep -af build/livesheet` for an orphan before trusting
"no output = still fine" and moving on; kill any orphan found (it's
always one you or the suite started, never a real user's own session).
