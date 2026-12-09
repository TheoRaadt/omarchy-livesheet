---
name: xdg-config-home-isolate-qsettings-live-test
description: Live-testing a QSettings-dependent native dialog (e.g. the first-ever-save path) while another real instance of the app may already be running needs an isolated XDG_CONFIG_HOME, not editing/resetting the shared settings file
metadata:
  type: feedback
---

When live-verifying a backend change that depends on `QSettings` state
(e.g. `Backend::lastDocumentPath`, which gates whether Save goes
straight to a known path or opens the Save-As dialog), check first
whether another real instance of the app is already running
(`pgrep -af livesheet`, cross-check start time against the session —
an instance started well before this session began is very likely the
actual user's own, not a leftover test process). If one is, it shares
the same real `~/.config/<app>/<app>.conf` `QSettings` backing file —
never reset, blank, or edit that file to force a test scenario (e.g.
to get `lastDocumentPath` back to empty so the Save-As/first-save path
can be exercised), since the other instance may depend on its current
contents.

Confirmed working alternative (2026-12-09, livesheet's native save/
load feature): launch the throwaway test instance with
`XDG_CONFIG_HOME=<a fresh scratch directory>` set in its environment
before `./build/livesheet`. `QSettings`'s default (`QSettings()`, no
explicit path — see `Backend::settings()`) resolves under
`XDG_CONFIG_HOME` on Linux, so this gives the test instance a
genuinely empty settings store (reproducing "never saved before")
without ever touching the real one, while an address-targeted
Hyprland focus call (per `livesheet-live-verify`) still keeps
keystrokes correctly isolated to the right window the whole time.

See [[cdp-stale-cache-tab-reuse]] for a different "don't let session-
local state mask whether you're testing current code" trap in the
same family (stale Chromium page cache rather than stale app
settings).
