#pragma once

#include <QObject>
#include <QString>
#include <QVector>

// The notebook page (notebook.html) owns the document: an ordered list of
// lines, each a Title, Paragraph or Subparagraph heading, plain Text, or a
// Math line (already given to us as LaTeX via MathQuill's .latex()). Export
// receives that list as JSON — {"type": "...", "content": "..."} per line —
// gathered in JS and handed here only when the user asks to export.
class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString homeDirectory READ homeDirectory CONSTANT)

public:
    struct Block {
        enum Type { Title, Paragraph, Subparagraph, Text, Math };
        Type type;
        QString content;
    };

    explicit Backend(QObject *parent = nullptr) : QObject(parent) {}

    // The directory QML should default export dialogs to.
    static QString homeDirectory();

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
    // notebook line) into Blocks. Any line whose type isn't recognized
    // becomes plain Text.
    static QVector<Block> parseDocument(const QString &json);

    // Renders the parsed blocks as the body of a LaTeX document: headings
    // become sectioning commands, Math blocks become centered display
    // equations, and empty non-Math lines are skipped entirely.
    static QString blocksToLatex(const QVector<Block> &blocks);

signals:
    void exportFinished(bool success, QString message);
};
