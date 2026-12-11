---
name: chromium-wrapper-injects-flags
description: /usr/bin/chromium is an Omarchy wrapper script that injects its own default flags (extensions, password-store, ozone overrides) on top of whatever you pass — a `ps aux` listing showing unexpected extra flags on a chromium process you just launched is not evidence it's a different, pre-existing instance.
metadata:
  type: feedback
---

`/usr/bin/chromium` on this machine is NOT the raw chromium binary — it's a
Bash wrapper script (`file /usr/bin/chromium` shows "Bourne-Again shell
script") that builds up its own `flags=()` array (Omarchy default
extensions like copy-url/yt-dlp/whatsapp-slim, `--password-store=gnome-
libsecret`, ozone-platform overrides, etc.) and appends whatever you passed
on top. Launching `chromium --headless=new --remote-debugging-port=9333
...` for a one-off CDP test session produces a `ps aux` entry with many
MORE flags than you specified.

**Why this matters**: mid-session, seeing a `ps aux` match for your chosen
debug port with a long tail of unfamiliar flags looks exactly like "this
port is already owned by some other, pre-existing system/extension-backed
browser instance I should NOT touch" — which is the right instinct in
general (see this file's own `livesheet-live-verify` skill's warnings
about not disrupting a real user's session), but wrong specifically here:
it's still the process you started, just dressed up by the wrapper.

**How to apply**: before concluding a chromium process on a port you
picked is NOT yours and leaving it running, check `readlink -f
/usr/bin/chromium` and `file` it — if it's this wrapper script, the extra
flags are expected noise, not proof of a separate owner. Cross-check
instead by: (a) the process start *time* against when you ran your launch
command, and (b) whether `curl .../json/version` on your chosen port
responds the way your own launched instance should (an about:blank tab
list, a title you recognize). Once confirmed it's yours, it's safe to
`pkill -f "remote-debugging-port=<port>"` to clean it up at the end of a
session — don't leave throwaway headless instances running indefinitely
just because `ps aux` looked unfamiliar.
