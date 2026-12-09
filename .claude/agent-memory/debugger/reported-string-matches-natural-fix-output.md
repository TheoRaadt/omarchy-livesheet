---
name: reported-string-matches-natural-fix-output
description: A user-reported error string missing from the repo isn't proof of a false report; check if it matches the correct fix's natural output first
metadata:
  type: feedback
---

User reported Save showing "Could not write to /home/user/Documents/livesheet.json: Permission denied" (2026-12-09). That string matched nothing in src/, and the build was current. Backend::saveDocument() only ever returned bool, never captured QFile::errorString() anywhere, so the real current UI could only show a generic "Failed to save %1". A standalone QFile probe (open inside a chmod 000 dir) showed errorString() for EACCES is literally "Permission denied" - the user's text is exactly what "Could not write to %1: %2" with errorString() as %2 would produce, even though no code assembled it yet.

Lesson: when a reported string fails every grep, check whether it matches the natural output of the fix that SHOULD exist (read what information is silently discarded - an error object, exit code, reason string captured but never surfaced) before concluding stale build or user error. A format match is evidence of a real gap, not of a fabricated report.
