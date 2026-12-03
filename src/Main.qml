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

    // Opened by the page itself via the Ctrl+S / "livesheet:export"
    // navigation trick below. Both buttons ask the page for the whole
    // document as JSON (via collectDocument(), defined in notebook.html)
    // and hand it to the matching Backend method.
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

    // The app's entire surface: the notebook page fills the window.
    WebEngineView {
        id: preview
        anchors.fill: parent
        url: "qrc:/notebook.html"

        // The page routes Ctrl+S and Ctrl+Q through a fake navigation to
        // "livesheet:..." because it owns every keystroke (it's the only
        // input surface), so plain QML Shortcuts would never see them.
        // request.reject() cancels the fake navigation itself — the page
        // never actually goes anywhere.
        onNavigationRequested: function (request) {
            const target = request.url.toString()
            if (target === "livesheet:export") {
                request.reject()
                exportDialog.open()
            } else if (target === "livesheet:quit") {
                request.reject()
                Qt.quit()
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

        // Without this, the window can open with keyboard focus
        // nowhere in particular, so the first few keystrokes get lost.
        onLoadingChanged: function (info) {
            if (info.status === WebEngineView.LoadSucceededStatus)
                preview.forceActiveFocus()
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
