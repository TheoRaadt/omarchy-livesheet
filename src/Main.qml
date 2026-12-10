import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import QtWebEngine

// The whole window is really just one WebEngineView (`preview`, below)
// hosting src/notebook.html, which owns all typing and rendering. This
// file's only other job is the small native Export dialog it pops up.
ApplicationWindow {
    id: win
    width: 1000
    height: 760
    minimumWidth: 480
    minimumHeight: 360
    visible: true
    title: "livesheet"
    color: "#0e0e10"

    Material.theme: Material.Dark
    Material.accent: theme.accent
    Material.roundedScale: theme.radius

    // Bug fix, 2026-12-09 (user-reported: the quit-time Save/Don't Save/
    // Cancel prompt had stopped appearing at all): the ONLY path that ever
    // ran checkDirtyThenQuitOrPrompt() below was the in-page Ctrl+Q
    // shortcut's "livesheet:quit" fake-navigation (see
    // onNavigationRequested further down) — there was no onClosing handler
    // on this window at all, so ANY other way of closing it (the window's
    // own title-bar/X button, a window-manager "close window" keybind,
    // anything that sends a real close request rather than a literal
    // Ctrl+Q keystroke inside the focused page) went straight through
    // ApplicationWindow's own default close handling, which just closes
    // (and, being the only window, quits) immediately — never asking the
    // page anything. Confirmed live: a real Hyprland graceful close
    // request (`hl.dsp.window.close`, the same xdg-shell "close" signal a
    // title-bar close button sends) on a document with real unsaved edits
    // quit the app immediately with no prompt, while Ctrl+Q on the exact
    // same unsaved state correctly showed it — proving the dirty-tracking
    // itself was never actually broken, only reachable from one of the
    // (at least) two ways this app can be closed.
    //
    // `reallyQuitting` guards against a real, confirmed reentrancy bug
    // found WHILE verifying this very fix: Qt.quit() turns out to ALSO
    // request this window close (it does not just tear down the event
    // loop directly, despite that being the natural-seeming assumption,
    // and despite the already-existing pendingQuitAfterSave/Save-button
    // flow elsewhere in this file having called Qt.quit() from inside a
    // runJavaScript callback for days without anyone noticing this) —
    // so a naive onClosing that unconditionally set close.accepted=false
    // and re-ran the dirty check on EVERY close request sent Qt.quit()
    // back into onClosing again, forever: confirmed live as the app
    // surviving indefinitely at ~80% CPU after a Ctrl+Q on a perfectly
    // clean (not dirty) document, which should have quit immediately
    // with no dialog at all. Setting `reallyQuitting = true` immediately
    // before the one real Qt.quit() call (in checkDirtyThenQuitOrPrompt()
    // below) and short-circuiting onClosing when it's already true breaks
    // the cycle: the SECOND, Qt.quit()-induced close request is let
    // through via the default accept instead of being vetoed again.
    property bool reallyQuitting: false

    onClosing: function (close) {
        if (reallyQuitting) return
        close.accepted = false
        checkDirtyThenQuitOrPrompt()
    }

    // --- Save/load state -------------------------------------------------
    // See TODO.md's "Native save/load for the notebook" entry for the full
    // design. backend.lastDocumentPath (a real QSettings-backed Q_PROPERTY,
    // see backend.h) is the single source of truth for "the file Ctrl+S
    // writes to without asking" — empty means "never saved/opened yet",
    // and it's also what survives a restart for the auto-load-on-startup
    // requirement (wired up in the WebEngineView's onLoadingChanged below).
    property bool pendingQuitAfterSave: false
    property bool didAutoLoad: false

    // Pushes `json` (the raw JSON TEXT just read off disk — a plain
    // QString/JS string holding JSON source, e.g.
    // '[{"type":"math","latex":"x:=12345"}]') into the page via
    // loadDocumentFromJson() (notebook.html), then re-derives the
    // save/quit dirty-check baseline from the page's OWN
    // collectDocumentForSave() rather than trusting the raw file text
    // verbatim — so a harmless re-serialization difference (key order,
    // whitespace) right after a load never shows up as a spurious
    // "unsaved changes" prompt a moment later. window.__lastSavedDocumentJson
    // is a plain global THIS file owns and updates itself — deliberately,
    // so this side never has to depend on guessing notebook.html's own
    // internal dirty-tracking variable's exact name.
    //
    // Bug fix, 2026-12-10 (found by bin/test-live — every real "open a
    // saved document" attempt was silently broken, including the
    // auto-load-on-startup path, which shares this same function):
    // `json` must be run through JSON.stringify() before being
    // embedded in the runJavaScript source string below, exactly like
    // saveToPath() already correctly does for this same "embed a
    // string as a JS string literal" need a few lines down. Without
    // it, the raw JSON text was spliced into the source UNQUOTED, so
    // "loadDocumentFromJson(" + json + ")" became (for this example)
    // the literal source `loadDocumentFromJson([{"type":...}]);` —
    // the braces/brackets get evaluated as a real JS ARRAY expression
    // by the OUTER script, not passed through as the STRING
    // loadDocumentFromJson(jsonString) itself expects to JSON.parse().
    // JSON.parse() coerces a non-string argument via its own
    // .toString() first, and an array of plain objects stringifies to
    // the literal text "[object Object]" — confirmed live, this threw
    // `SyntaxError: "[object Object]" is not valid JSON` every single
    // time, for any real saved document, not just an edge case.
    function pushJsonToPage(json) {
        preview.runJavaScript(
            "loadDocumentFromJson(" + JSON.stringify(json) + "); " +
            "window.__lastSavedDocumentJson = JSON.stringify(collectDocumentForSave());")
    }

    // The one save path both Ctrl+S (already-named document) and the
    // Save-As dialog (first-ever save, or a quit-time save with nothing
    // named yet) funnel through. Pulls the full-fidelity save-format
    // document from the page, hands it to Backend::saveDocument() for a
    // plain file write, and on success remembers `path` as the new
    // lastDocumentPath (persisted via QSettings) and refreshes the dirty-
    // check baseline. pendingQuitAfterSave lets the quit-confirmation
    // dialog's own "Save" button reuse this exact function and just quit
    // once the async save actually finishes, instead of duplicating the
    // save logic there too.
    function saveToPath(path) {
        preview.runJavaScript("JSON.stringify(collectDocumentForSave())", function (json) {
            // backend.saveDocument() returns "" on success, or a message
            // that already includes the real OS-level reason (via
            // QFile::errorString(), e.g. "Permission denied") on failure —
            // see backend.h's own comment on why this is a QString return
            // rather than a bare bool.
            var error = backend.saveDocument(json, path)
            var ok = error === ""
            if (ok) {
                backend.lastDocumentPath = path
                preview.runJavaScript("window.__lastSavedDocumentJson = " + JSON.stringify(json) + ";")
            }
            showStatus(ok ? qsTr("Saved to %1").arg(path) : error, ok)
            if (pendingQuitAfterSave) {
                pendingQuitAfterSave = false
                // reallyQuitting = true first — see onClosing's own
                // comment: Qt.quit() requests this window close too, and
                // without this guard that re-enters onClosing forever.
                if (ok) { reallyQuitting = true; Qt.quit() }
            }
        })
    }

    // Opens `path`. A missing/unreadable file (backend.loadDocument()
    // returning "") is treated as "nothing to load" and left silent rather
    // than wiping whatever's currently in the notebook.
    function openFromPath(path) {
        var json = backend.loadDocument(path)
        if (json !== "") {
            pushJsonToPage(json)
            backend.lastDocumentPath = path
        } else {
            showStatus(qsTr("Could not open %1").arg(path), false)
        }
    }

    // Shared by BOTH ways this app's close can be requested (the in-page
    // Ctrl+Q "livesheet:quit" fake-navigation, and this window's own
    // onClosing above, for a window-manager-initiated close) — see
    // onClosing's own comment for why a single shared function matters
    // here. Asks the page itself whether there's anything unsaved
    // (comparing its own collectDocumentForSave() against the
    // window.__lastSavedDocumentJson baseline this file maintains — see
    // pushJsonToPage()/saveToPath() above) and only interposes the
    // three-way confirmation dialog if so. collectDocumentForSave() might
    // not exist yet if this lands before the frontend half of save/load
    // does, in which case this degrades to the old "always quit
    // immediately" behavior rather than erroring.
    function checkDirtyThenQuitOrPrompt() {
        preview.runJavaScript(
            "typeof collectDocumentForSave === 'function' ? " +
            "JSON.stringify(collectDocumentForSave()) !== (window.__lastSavedDocumentJson || '') : false",
            function (dirty) {
                if (dirty) quitConfirmDialog.open()
                // reallyQuitting = true first — see onClosing's own
                // comment: Qt.quit() requests this window close too, and
                // without this guard that re-enters onClosing forever.
                else { reallyQuitting = true; Qt.quit() }
            })
    }

    // Transient feedback for an action with no dialog of its own to show a
    // result in — most Ctrl+S saves (to an already-known path) never open
    // any dialog at all, so this is the only way a write failure would
    // ever be visible.
    function showStatus(message, ok) {
        statusLabel.text = message
        statusLabel.color = ok ? "#8f8" : "#f88"
        statusLabel.visible = true
        statusHideTimer.restart()
    }

    Label {
        id: statusLabel
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.margins: 12
        z: 100
        visible: false
        padding: 8
        background: Rectangle { color: "#202024"; radius: 6 }
    }
    Timer {
        id: statusHideTimer
        interval: 2500
        onTriggered: statusLabel.visible = false
    }

    // Opened by the page itself via the Ctrl+Shift+S / "livesheet:export"
    // navigation trick below (relocated from plain Ctrl+S, which is now
    // Save — see saveAsDialog/openDialog/quitConfirmDialog below for the
    // rest of the save/load feature). Both buttons ask the page for the
    // whole document as JSON (via collectDocument(), defined in
    // notebook.html) and hand it to the matching Backend method — this is
    // the pre-existing, deliberately lossy one-way export, NOT the new
    // full-fidelity save/load path, and stays completely untouched by it.
    Dialog {
        id: exportDialog
        anchors.centerIn: parent
        modal: true
        title: qsTr("Export")
        standardButtons: Dialog.Close
        width: 420

        // Give keyboard focus to the path field on open, and back to the
        // notebook page on close, so typing never has to find its way
        // back there manually.
        onOpened: exportPath.forceActiveFocus()
        onClosed: preview.forceActiveFocus()

        ColumnLayout {
            anchors.fill: parent
            spacing: 12

            TextField {
                id: exportPath
                Layout.fillWidth: true
                placeholderText: qsTr("/path/to/document.pdf")
                text: backend.homeDirectory + "/document.pdf"
            }
            RowLayout {
                spacing: 8
                Button {
                    text: qsTr("Export .tex")
                    onClicked: preview.runJavaScript("JSON.stringify(collectDocument())", function (json) {
                        backend.exportLatex(json, exportPath.text.replace(/\.pdf$/, ".tex"))
                    })
                }
                Button {
                    text: qsTr("Export .pdf")
                    highlighted: true
                    onClicked: preview.runJavaScript("JSON.stringify(collectDocument())", function (json) {
                        backend.exportPdf(json, exportPath.text)
                    })
                }
            }
            Label {
                id: exportStatus
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                color: "#9aa"
            }
        }
    }

    // Backend.exportLatex()/exportPdf() both emit this when they're done
    // (success or failure); shows the result under the export buttons.
    Connections {
        target: backend
        function onExportFinished(success, message) {
            exportStatus.text = success ? qsTr("Saved to %1").arg(message) : qsTr("Failed: %1").arg(message)
            exportStatus.color = success ? "#8f8" : "#f88"
        }
    }

    // Shown only on the very first save of a not-yet-named document
    // (Ctrl+S with no lastDocumentPath yet) — acts as an implicit
    // "Save As" for that one case, same convention exportDialog already
    // uses (a plain TextField path entry, not a native system file
    // picker — nothing else in this app uses one, so this follows suit
    // rather than introducing a third pattern). A dedicated re-path
    // "Save As" for an ALREADY-named document is deliberately out of
    // scope — see TODO.md's "Native save/load for the notebook" entry.
    Dialog {
        id: saveAsDialog
        anchors.centerIn: parent
        modal: true
        title: qsTr("Save As")
        standardButtons: Dialog.Cancel
        width: 420

        onOpened: saveAsPath.forceActiveFocus()
        onClosed: preview.forceActiveFocus()

        ColumnLayout {
            anchors.fill: parent
            spacing: 12

            TextField {
                id: saveAsPath
                Layout.fillWidth: true
                placeholderText: qsTr("/path/to/document.json")
                text: backend.homeDirectory + "/document.json"
            }
            Button {
                text: qsTr("Save")
                highlighted: true
                onClicked: {
                    saveAsDialog.close()
                    saveToPath(saveAsPath.text)
                }
            }
        }
    }

    // Ctrl+Shift+P ("livesheet:open" below): load a previously saved
    // .json document, replacing whatever's currently in the notebook.
    Dialog {
        id: openDialog
        anchors.centerIn: parent
        modal: true
        title: qsTr("Open")
        standardButtons: Dialog.Cancel
        width: 420

        onOpened: openPath.forceActiveFocus()
        onClosed: preview.forceActiveFocus()

        ColumnLayout {
            anchors.fill: parent
            spacing: 12

            TextField {
                id: openPath
                Layout.fillWidth: true
                placeholderText: qsTr("/path/to/document.json")
                text: backend.lastDocumentPath !== "" ? backend.lastDocumentPath : backend.homeDirectory + "/document.json"
            }
            Button {
                text: qsTr("Open")
                highlighted: true
                onClicked: {
                    openDialog.close()
                    openFromPath(openPath.text)
                }
            }
        }
    }

    // Ctrl+Q ("livesheet:quit" below) with unsaved changes pending: the
    // standard Save / Don't Save / Cancel three-way. "Cancel" is Dialog's
    // own standardButtons.Cancel, which just closes this dialog without
    // ever calling Qt.quit() — aborting the quit entirely, same as if
    // Ctrl+Q had never been pressed.
    Dialog {
        id: quitConfirmDialog
        anchors.centerIn: parent
        modal: true
        title: qsTr("Unsaved changes")
        standardButtons: Dialog.Cancel
        width: 360

        ColumnLayout {
            anchors.fill: parent
            spacing: 12

            Label {
                text: qsTr("Save changes before quitting?")
                wrapMode: Text.Wrap
                Layout.fillWidth: true
            }
            RowLayout {
                spacing: 8
                Layout.alignment: Qt.AlignRight
                Button {
                    text: qsTr("Don't Save")
                    onClicked: {
                        quitConfirmDialog.close()
                        // reallyQuitting = true first — see onClosing's
                        // own comment: Qt.quit() requests this window
                        // close too, and without this guard that
                        // re-enters onClosing forever.
                        reallyQuitting = true
                        Qt.quit()
                    }
                }
                Button {
                    text: qsTr("Save")
                    highlighted: true
                    onClicked: {
                        quitConfirmDialog.close()
                        pendingQuitAfterSave = true
                        if (backend.lastDocumentPath !== "") {
                            saveToPath(backend.lastDocumentPath)
                        } else {
                            saveAsPath.text = backend.homeDirectory + "/document.json"
                            saveAsDialog.open()
                        }
                    }
                }
            }
        }
    }

    // The app's entire surface: the notebook page fills the window.
    WebEngineView {
        id: preview
        anchors.fill: parent
        url: "qrc:/notebook.html"

        // Spell check for prose (headings, text-field segments — see
        // notebook.html's own spellcheck attribute on those elements;
        // math/matrix/program fields never set it, so Chromium's
        // spellchecker has nothing to check there regardless of this
        // profile-level setting). Both languages checked simultaneously,
        // per the user's own request — Chromium underlines a word only
        // if it's misspelled in EVERY enabled dictionary at once. "nl"
        // (not a region-specific "nl-NL"/"nl-BE") is Chrome's own
        // standard code for Dutch; "en-US" matches every other
        // Chromium-based tool already used in this environment. Needs
        // each language's actual .bdic dictionary file to be fetched
        // (normally downloaded on first use, the same way the system's
        // own existing Chromium installs already have "en-US" cached) —
        // see this feature's own PROGRESS.md entry for whether that
        // succeeded live in a sandboxed/offline environment.
        profile: WebEngineProfile {
            spellCheckEnabled: true
            spellCheckLanguages: ["en-US", "nl"]
        }

        // The page routes Ctrl+S, Ctrl+Shift+S, Ctrl+Shift+P, and Ctrl+Q
        // through a fake navigation to "livesheet:..." because it owns
        // every keystroke (it's the only input surface), so plain QML
        // Shortcuts would never see them. request.reject() cancels the
        // fake navigation itself — the page never actually goes anywhere.
        onNavigationRequested: function (request) {
            const target = request.url.toString()
            if (target === "livesheet:save") {
                // Ctrl+S: write straight to the known current path. On a
                // never-saved document (lastDocumentPath still empty),
                // there's nothing to write to yet, so this acts as an
                // implicit "Save As" instead.
                request.reject()
                if (backend.lastDocumentPath !== "") {
                    saveToPath(backend.lastDocumentPath)
                } else {
                    saveAsPath.text = backend.homeDirectory + "/document.json"
                    saveAsDialog.open()
                }
            } else if (target === "livesheet:open") {
                request.reject()
                openPath.text = backend.lastDocumentPath !== "" ? backend.lastDocumentPath : backend.homeDirectory + "/document.json"
                openDialog.open()
            } else if (target === "livesheet:export") {
                // Relocated to Ctrl+Shift+S — see exportDialog's own
                // comment above.
                request.reject()
                exportDialog.open()
            } else if (target === "livesheet:quit") {
                // See checkDirtyThenQuitOrPrompt() below (shared with
                // onClosing, further down) for what this actually does.
                request.reject()
                checkDirtyThenQuitOrPrompt()
            } else if (target === "livesheet:copy") {
                // The multi-line-selection Ctrl+C override (notebook.html)
                // stashes the text it wants copied on this global first,
                // precisely so it's still there once this async
                // runJavaScript round-trip gets to it. See backend.h's
                // setClipboardText() comment for why this goes through
                // Qt's own clipboard instead of the page calling
                // navigator.clipboard.writeText() itself.
                request.reject()
                preview.runJavaScript("window.__pendingClipboardText || ''", function (text) {
                    backend.setClipboardText(text)
                })
            }
        }

        // Without the forceActiveFocus(), the window can open with
        // keyboard focus nowhere in particular, so the first few
        // keystrokes get lost. didAutoLoad guards the auto-load itself so
        // it only ever runs once per launch, even if this fires more than
        // once (e.g. a future page reload) — lastDocumentPath is "first
        // run ever" when empty, per the user's own explicit choice that a
        // never-saved app starts blank rather than prompting for a file.
        onLoadingChanged: function (info) {
            if (info.status === WebEngineView.LoadSucceededStatus) {
                preview.forceActiveFocus()
                if (!didAutoLoad) {
                    didAutoLoad = true
                    // Bug fix, 2026-12-10 (found by bin/test-live, which
                    // this comment exists specifically to explain):
                    // establish the dirty-check baseline against the
                    // document's OWN actual starting state (a bare
                    // "[{type:pending}]" on a true first-ever launch,
                    // with nothing to auto-load below) before maybe
                    // overwriting it with a loaded file's content.
                    // Without this, window.__lastSavedDocumentJson stays
                    // undefined forever on a document that's never been
                    // saved/opened even once, and
                    // checkDirtyThenQuitOrPrompt()'s own
                    // "!= (baseline || '')" comparison then always
                    // reports dirty (a nonempty collectDocumentForSave()
                    // against the empty-string fallback) — confirmed
                    // live: Ctrl+Q on a freshly launched, completely
                    // untouched document showed the "Unsaved changes"
                    // prompt every time, never the immediate-quit path.
                    preview.runJavaScript(
                        "window.__lastSavedDocumentJson = JSON.stringify(collectDocumentForSave());")
                    if (backend.lastDocumentPath !== "") {
                        var json = backend.loadDocument(backend.lastDocumentPath)
                        if (json !== "") pushJsonToPage(json)
                    }
                }
            }
        }

        // Kept even though nothing currently calls
        // navigator.clipboard.* from the page (the Ctrl+C-to-system-
        // clipboard feature in notebook.html goes through
        // backend.setClipboardText() / Qt's own QClipboard instead — see
        // that feature's own comment for why: a granted
        // navigator.clipboard.writeText() call was found to resolve its
        // Promise successfully inside this embedded view without the
        // write ever reaching the real OS/Wayland clipboard). Without
        // this handler at all, an unanswered permission request leaves
        // the page's Promise hanging forever instead of resolving or
        // rejecting, which is strictly worse than today's "resolves but
        // doesn't actually land" gap — so this stays as a safety net for
        // any future navigator.clipboard.* call, rather than removing it
        // now that its one original caller is gone. The page is always
        // our own bundled notebook.html, never third-party content, so
        // there's no need to check the request's origin before granting.
        onPermissionRequested: function (permissionRequest) {
            if (permissionRequest.permissionType === WebEnginePermission.PermissionType.ClipboardReadWrite)
                permissionRequest.grant()
        }
    }
}
