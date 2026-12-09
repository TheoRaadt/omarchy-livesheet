---
name: feedback-shared-cdp-port-9333
description: This sandbox has a long-lived, shared chromium-headless CDP service already bound to port 9333 across sessions — check the launching process's own log for a bind error, and never send Browser.close to an endpoint you haven't confirmed is your own instance
metadata:
  type: feedback
---

Confirmed 2026-12-07 while live-verifying the text-range-selection
feature: launching `chromium --headless=new
--remote-debugging-port=9333 --user-data-dir=<fresh dir>` can silently
fail to bind port 9333 (`bind() failed: Address already in use (98)`
in the launching process's own stdout/stderr) while still printing a
"DevTools listening on ws://..." line and returning a working-looking
`curl localhost:9333/json/version` response — because "localhost"
resolves IPv4 first, landing on a DIFFERENT, already-running
chromium-headless process this environment keeps alive across
sessions (profile path `~/.config/chromium-headless/scoped_dir*`,
confirmed via `json/list` showing 200+ historical notebook.html tabs
spanning many past ports/timestamps — clearly reused session over
session, not freshly spun up each time).

**Why:** picking the same port number by habit (9333, or any other
previously-used value) risks silently operating on this shared service
instead of an isolated instance, even with a fresh `--user-data-dir` —
the port bind failure is invisible unless you specifically check the
launching command's own log, since `curl`/`json/list` both still
return perfectly normal-looking responses from the OTHER process.

**How to apply:** after launching a headless Chromium for CDP-based
live-verify work, grep its own log for "bind() failed" before trusting
`json/list`'s apparent freshness as proof of isolation (the existing
"check PID/profile-path, not extension count" isolation-verification
lesson, filed 2026-12-06, still applies — this adds "and check the
launch log too, since a port collision doesn't show up in json/list at
all"). If the service turns out to be this long-lived shared one, that
in itself isn't dangerous to use (it's clearly meant to be reused for
exactly this kind of work) — just: (1) only create/close tabs you
yourself opened via `PUT /json/new`, (2) use `Page.close` on your own
tab's own websocket to clean up, NEVER `Browser.close` (confirmed: in
this Chrome version, `Browser.close` sent over a page-level websocket
only closed that one page/target, not the whole shared service — but
don't rely on that being true in general; just never send it to an
endpoint you haven't independently confirmed is your own isolated
instance), and (3) don't bother mass-cleaning the historical leftover
tabs from past sessions — that's pre-existing, shared, and out of
scope for any one session's own verification work.
