#pragma once

#include <QObject>
#include <QSettings>
#include <QString>
#include <QVector>

// The notebook page (notebook.html) owns the document: an ordered list of
// lines, each a Title, Paragraph or Subparagraph heading, plain Text, or a
// Math line (already given to us as LaTeX via MathQuill's .latex()). Export
// receives that list as JSON — {"type": "...", "content": "..."} per line —
// gathered in JS and handed here only when the user asks to export. This is
// deliberately lossy (a matrix's shape, a program block's statement tree,
// etc. all flatten to a single LaTeX string) — fine for producing readable
// LaTeX, not a faithful round trip.
//
// Save/load (saveDocument()/loadDocument() below) is a completely separate,
// NEW path that does NOT go through Block/parseDocument() at all: the
// frontend's own collectDocumentForSave()/loadDocumentFromJson() (in
// notebook.html) already build/consume a full-fidelity JSON structure, so
// this side is just a raw file write/read of whatever text they hand it.
class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString homeDirectory READ homeDirectory CONSTANT)
    // The last file saveDocument()/loadDocument() was pointed at, persisted
    // via QSettings so the app can auto-load it again on the next launch —
    // this is the first persistent setting this app has ever had (window
    // size, paper mode, and theme are all explicitly session-only). WRITE is
    // exposed so Main.qml can just assign backend.lastDocumentPath = path
    // after a successful save/open, the same way any other writable
    // Q_PROPERTY works from QML.
    Q_PROPERTY(QString lastDocumentPath READ lastDocumentPath WRITE setLastDocumentPath NOTIFY lastDocumentPathChanged)

public:
    struct Block {
        enum Type { Title, Paragraph, Subparagraph, Text, Math, Image };
        Type type;
        QString content;
        // Only meaningful when type == Image: "image/png", "image/jpeg",
        // or "image/gif" — the exact three formats notebook.html's
        // paste/file-picker image insertion supports (see its own data
        // contract). Empty string for every other block type.
        QString mime;
    };

    // `settingsPath`, like Theme's own test-injectable `currentDirectory`,
    // lets a test point QSettings at a throwaway temp file instead of the
    // real user's config, so a unit test never touches real persisted
    // state. Left empty, production code gets the normal QSettings()
    // default (organizationName/applicationName, set in main.cpp).
    explicit Backend(QObject *parent = nullptr, const QString &settingsPath = {});

    // The directory QML should default export/save/open dialogs to.
    static QString homeDirectory();

    QString lastDocumentPath() const { return m_lastDocumentPath; }
    void setLastDocumentPath(const QString &path);

    // Writes `json` — the frontend's full-fidelity save-format document,
    // from collectDocumentForSave(), NOT the lossy {"type","content"} shape
    // parseDocument() reads — verbatim to `path`. No Block/LaTeX
    // transformation at all: the frontend has already built the whole
    // structure, this is just a raw text write. Returns an empty string on
    // success, or a human-readable failure message (incorporating the real
    // OS-level reason via QFile::errorString() — e.g. "Permission denied" /
    // "No such file or directory" — not just a generic "it failed") if the
    // file couldn't be opened for writing. A QString return (rather than
    // bool) is deliberate: the caller needs the real reason, not just
    // success/failure, and this is a synchronous call result Main.qml
    // already consumes inline, so a signal (like exportFinished() below)
    // would be a worse fit here than just returning it directly.
    Q_INVOKABLE QString saveDocument(const QString &json, const QString &path) const;

    // Reads `path` back as raw text for notebook.html's own
    // loadDocumentFromJson() to parse and rebuild — no JSON parsing
    // happens on this side. Returns an empty string if the file doesn't
    // exist or can't be opened; callers should treat that as "nothing to
    // load", not "an empty document".
    Q_INVOKABLE QString loadDocument(const QString &path) const;

    // Writes the document as a standalone .tex file. Returns false (and
    // emits exportFinished(false, ...)) only if the file couldn't be opened
    // for writing.
    Q_INVOKABLE bool exportLatex(const QString &documentJson, const QString &path);

    // Writes the .tex file next to `path` (same base name) and compiles it
    // with pdflatex. Returns false if the .tex couldn't be written or
    // pdflatex failed to produce the PDF.
    Q_INVOKABLE bool exportPdf(const QString &documentJson, const QString &path);

    // Puts `text` on the real OS clipboard via Qt's own QClipboard, not the
    // page's own navigator.clipboard.writeText(). That call resolves its
    // Promise successfully inside this app's embedded QtWebEngine view (the
    // Main.qml onPermissionRequested grant takes care of that), but under
    // this app's native-Wayland window + embedded-Chromium combination the
    // write never actually reaches the compositor's real clipboard — a
    // resolved Promise is not evidence it landed. Confirmed two ways: (1)
    // wl-paste showed nothing immediately after a successful-looking
    // writeText() call, triggered both by a synthetic CDP keydown and by a
    // genuine physical keypress (wtype) with the window verifiably
    // OS-focused the whole time (hyprctl activewindow + a grim screenshot
    // of the real rendered content); (2) the exact same OS/Wayland session
    // correctly round-tripped a real desktop Chromium window's own Ctrl+C
    // through wl-paste right after, so this isn't a blanket Wayland
    // limitation here — it's specific to QtWebEngine's web Clipboard API
    // under this embedding. Routed here through the same
    // window.location.href "livesheet:..." trick exportLatex/exportPdf
    // already use (see Main.qml's onNavigationRequested) since this is a
    // Qt-level clipboard, not a web one.
    Q_INVOKABLE void setClipboardText(const QString &text);

    // Turns the JSON array QML sent (one {"type", "content"} object per
    // notebook line, an "image" line additionally carrying a "mime"
    // field) into Blocks. Any line whose type isn't recognized becomes
    // plain Text.
    static QVector<Block> parseDocument(const QString &json);

    // Renders the parsed blocks as the body of a LaTeX document: headings
    // become sectioning commands, Math blocks become centered display
    // equations, an Image block is base64-decoded and written out as a
    // sibling file (see below), and empty non-Math/non-Image lines are
    // skipped entirely.
    //
    // `outputDir`/`baseName` only matter when `blocks` contains at least
    // one Image block — every other call site (including every existing
    // test) can leave them defaulted. When an image IS present, each one
    // is decoded from its base64 `content` (via QByteArray::fromBase64)
    // and written to "<outputDir>/<baseName>-image-<N>.<ext>", N
    // incrementing per image actually written in this call (1, 2, 3,
    // ...) and <ext> chosen from the block's `mime` (png/jpg/gif) — then
    // referenced in the returned LaTeX by that bare relative filename
    // (never an absolute path), so the .tex and its image siblings stay
    // a portable pair if moved together. The actual file write happens
    // here, not in the caller, so a write failure needs to be reported
    // back up: if `errorMessage` is non-null and an image write fails,
    // it's set to a human-readable reason (left untouched on success,
    // mirroring this file's other QFile::errorString()-based messages)
    // and this function stops processing further blocks.
    static QString blocksToLatex(const QVector<Block> &blocks, const QString &outputDir = {},
                                  const QString &baseName = {}, QString *errorMessage = nullptr);

signals:
    void exportFinished(bool success, QString message);
    void lastDocumentPathChanged();

private:
    // Returns a QSettings bound to m_settingsPath (test mode) or the
    // normal application-wide default (production).
    QSettings settings() const;

    QString m_settingsPath;
    QString m_lastDocumentPath;
};
