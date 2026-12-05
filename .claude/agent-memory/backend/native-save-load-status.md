---
name: native-save-load-status
description: Status of native save/load (backend half) as of 2026-12-05 — what landed, what's still missing before it works end to end
metadata:
  type: project
---

Backend half of native save/load landed 2026-12-05 (parallel delegation
with a `frontend` agent building the JS half from the same written
contract, per `TODO.md`'s "Native save/load for the notebook" entry).

**What's implemented and verified (QtTest + `bin/build`):**
- `Backend::saveDocument(json, path)` / `Backend::loadDocument(path)` —
  raw file write/read, no JSON parsing on the C++ side (`src/backend.cpp`).
- `Backend::lastDocumentPath` — a `QSettings`-backed `Q_PROPERTY` (first
  persistent setting this app has ever had; `app.setOrganizationName
  ("livesheet")` added to `src/main.cpp` so the default `QSettings()`
  constructor resolves deterministically).
- `Main.qml`: `saveAsDialog`/`openDialog`/`quitConfirmDialog` (TextField-
  based, matching `exportDialog`'s existing style — no native file
  picker anywhere in this app), `onNavigationRequested` branches for
  `"livesheet:save"`/`"livesheet:open"`, the quit-time dirty check, and
  startup auto-load via `backend.lastDocumentPath`.
- Keybinding mapping CONFIRMED free by reading `notebook.html`'s actual
  `GREEK_UPPER`/`GREEK_LOWER` tables (not just README text): `Ctrl+S` =
  Save, `Ctrl+Shift+S` = Export (moved off plain `Ctrl+S`), `Ctrl+Shift+P`
  = Open.

**What's still missing (confirmed via grep, not yet in `notebook.html`
as of 2026-12-05):** `collectDocumentForSave()`, `loadDocumentFromJson()`
— the frontend's half. AND, separately, `notebook.html`'s keydown
handler itself still needs its own edit to actually send
`"livesheet:save"`/`"livesheet:open"` on `Ctrl+S`/`Ctrl+Shift+P` (today
it still sends `"livesheet:export"` on plain `Ctrl+S`) — that's a THIRD
piece, distinct from the two JS functions, and wasn't in either agent's
explicit scope as written. Whoever reconciles both halves needs to
either add it themselves or hand it back to frontend.

**Integration contract QML owns (not notebook.html):** the dirty-check
baseline lives at `window.__lastSavedDocumentJson`, set/maintained
entirely from `Main.qml`'s own `pushJsonToPage()`/`saveToPath()` — NOT
something `notebook.html` is expected to maintain itself. This was a
deliberate choice to decouple from the frontend's internal variable
naming (see `[[parallel-build-integration-blind-spot]]`).
