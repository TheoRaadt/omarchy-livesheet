#include "backend.h"

#include <QClipboard>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QTextStream>

// Reads whatever lastDocumentPath QSettings already has (empty on a brand
// first-ever run, by design — see loadDocument()'s own comment on why
// that's left to mean "start blank" rather than being special-cased here).
Backend::Backend(QObject *parent, const QString &settingsPath)
    : QObject(parent), m_settingsPath(settingsPath) {
    m_lastDocumentPath = settings().value("lastDocumentPath").toString();
}

QSettings Backend::settings() const {
    return m_settingsPath.isEmpty() ? QSettings() : QSettings(m_settingsPath, QSettings::IniFormat);
}

// Used by Main.qml to pre-fill the export/save-as/open dialogs' path fields.
QString Backend::homeDirectory() { return QDir::homePath(); }

void Backend::setLastDocumentPath(const QString &path) {
    if (path == m_lastDocumentPath)
        return;
    m_lastDocumentPath = path;
    settings().setValue("lastDocumentPath", path);
    emit lastDocumentPathChanged();
}

// Plain file write, no transformation — see backend.h's own comment on why
// this deliberately doesn't go through parseDocument()/blocksToLatex() the
// way exportLatex()/exportPdf() below do.
QString Backend::saveDocument(const QString &json, const QString &path) const {
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        return tr("Could not write to %1: %2").arg(path, file.errorString());
    QTextStream out(&file);
    out << json;
    return QString();
}

// Plain file read, no parsing — notebook.html's loadDocumentFromJson()
// parses the text this returns. A missing/unreadable file returns an empty
// string rather than, say, "[]", so the caller can tell "nothing to load"
// apart from "a document that happens to be empty".
QString Backend::loadDocument(const QString &path) const {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return QString();
    QTextStream in(&file);
    return in.readAll();
}

// See backend.h's own comment on why this goes through QClipboard rather
// than the page calling navigator.clipboard.writeText() itself.
void Backend::setClipboardText(const QString &text) {
    QGuiApplication::clipboard()->setText(text);
}

// Reads the JSON array notebook.html's collectDocument() produced and
// turns each {"type", "content"} object into a Block. Walks the lines in
// document order, which is also the order they'll appear in the exported
// .tex file. An "image" line additionally carries a "mime" field
// ("image/png" | "image/jpeg" | "image/gif", per the frontend/backend
// data contract) — every other type leaves Block::mime empty.
QVector<Backend::Block> Backend::parseDocument(const QString &json) {
    QVector<Block> blocks;
    const auto array = QJsonDocument::fromJson(json.toUtf8()).array();
    for (const auto &value : array) {
        const auto object = value.toObject();
        const QString type = object.value("type").toString();
        const QString content = object.value("content").toString();
        // Unrecognized or missing "type" values fall back to plain Text,
        // so a malformed entry degrades gracefully instead of being lost.
        Block::Type blockType = Block::Text;
        if (type == "title") blockType = Block::Title;
        else if (type == "paragraph") blockType = Block::Paragraph;
        else if (type == "subparagraph") blockType = Block::Subparagraph;
        else if (type == "math") blockType = Block::Math;
        else if (type == "image") blockType = Block::Image;
        const QString mime = blockType == Block::Image ? object.value("mime").toString() : QString();
        blocks.append({blockType, content, mime});
    }
    return blocks;
}

// Converts each block to the LaTeX command for its line type: headings
// become \paragraph{}/\subparagraph{}/a centered bold line, plain text
// passes through unchanged, math (including a matrix's bmatrix
// environment) becomes a centered display equation, and an image is
// decoded and written to its own sibling file (see backend.h's comment
// on this function for the exact naming/numbering scheme) and referenced
// via \includegraphics. Empty lines are dropped so they don't leave
// stray blank paragraphs in the output, except an empty Math line, which
// can't happen in practice (an empty MathQuill field never makes it into
// the exported document) but is kept explicit here rather than relying
// on that; an Image block is likewise never expected to have empty
// content (there's no such thing as a "pasted nothing"), but is kept
// explicit for the same reason.
QString Backend::blocksToLatex(const QVector<Block> &blocks, const QString &outputDir,
                                const QString &baseName, QString *errorMessage) {
    QString tex;
    int imageIndex = 0;
    for (const auto &block : blocks) {
        if (block.content.trimmed().isEmpty() && block.type != Block::Math && block.type != Block::Image)
            continue;
        switch (block.type) {
        case Block::Title:
            tex += "{\\centering\\Large\\bfseries " + block.content + "\\par}\n\n";
            break;
        case Block::Paragraph:
            tex += "\\paragraph{" + block.content + "}\n\n";
            break;
        case Block::Subparagraph:
            tex += "\\subparagraph{" + block.content + "}\n\n";
            break;
        case Block::Text:
            tex += block.content + "\n\n";
            break;
        case Block::Math:
            if (!block.content.trimmed().isEmpty())
                tex += "\\[" + block.content + "\\]\n\n";
            break;
        case Block::Image: {
            if (block.content.trimmed().isEmpty())
                break;
            QString ext = "png";
            if (block.mime == "image/jpeg") ext = "jpg";
            else if (block.mime == "image/gif") ext = "gif";
            // image/png is also the fallback for an unrecognized/missing
            // mime, same "degrade gracefully" spirit as parseDocument()'s
            // own unrecognized-type handling.
            const QString filename = QString("%1-image-%2.%3").arg(baseName).arg(++imageIndex).arg(ext);
            QFile imageFile(outputDir + "/" + filename);
            const QByteArray bytes = QByteArray::fromBase64(block.content.toUtf8());
            if (!imageFile.open(QIODevice::WriteOnly) || imageFile.write(bytes) != bytes.size()) {
                if (errorMessage) {
                    *errorMessage = tr("Could not write image file %1: %2")
                                        .arg(imageFile.fileName(), imageFile.errorString());
                }
                return tex;
            }
            // Bare relative filename, not outputDir + filename: the .tex
            // and this image file are written to the same directory, and
            // a relative \includegraphics{} keeps that pairing portable
            // if both are moved elsewhere together.
            tex += "\\includegraphics[width=\\linewidth]{" + filename + "}\\par\\medskip\n\n";
            break;
        }
        }
    }
    return tex;
}

// Wraps the document's blocks in a minimal article preamble and writes it
// straight to `path`. This is the plain "save as .tex" action; exportPdf()
// below does the same write and then compiles it.
bool Backend::exportLatex(const QString &documentJson, const QString &path) {
    const QFileInfo info(path);
    // blocksToLatex() runs (and writes any sibling image files) before
    // the .tex file itself is opened, so a failed image write is
    // reported without ever leaving a stray empty/partial .tex behind.
    QString errorMessage;
    const QString body = blocksToLatex(parseDocument(documentJson), info.absolutePath(),
                                        info.completeBaseName(), &errorMessage);
    if (!errorMessage.isEmpty()) {
        emit exportFinished(false, errorMessage);
        return false;
    }

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        emit exportFinished(false, tr("Could not write to %1: %2").arg(path, file.errorString()));
        return false;
    }
    QTextStream out(&file);
    out << "\\documentclass{article}\n"
        << "\\usepackage{amsmath}\n"
        << "\\usepackage{graphicx}\n"
        << "\\begin{document}\n\n"
        << body
        << "\\end{document}\n";
    emit exportFinished(true, path);
    return true;
}

// Writes the same .tex source as exportLatex() (to a file with the same
// base name as the requested PDF, in the same directory) and then shells
// out to pdflatex to compile it. Blocks the calling thread for up to 15
// seconds waiting for pdflatex; that's acceptable here since the UI only
// calls this from a one-off "Export" button click, not during typing.
bool Backend::exportPdf(const QString &documentJson, const QString &path) {
    const QFileInfo info(path);
    const QString texPath = info.absolutePath() + "/" + info.completeBaseName() + ".tex";

    // Same ordering as exportLatex(): images are decoded/written (as
    // siblings of the PDF/tex, not an absolute path) before the .tex
    // file is opened, so a failed image write is reported cleanly
    // instead of leaving a partial .tex around for pdflatex to choke on.
    QString errorMessage;
    const QString body = blocksToLatex(parseDocument(documentJson), info.absolutePath(),
                                        info.completeBaseName(), &errorMessage);
    if (!errorMessage.isEmpty()) {
        emit exportFinished(false, errorMessage);
        return false;
    }

    QFile file(texPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        emit exportFinished(false, tr("Could not write to %1: %2").arg(texPath, file.errorString()));
        return false;
    }
    QTextStream out(&file);
    out << "\\documentclass{article}\n"
        << "\\usepackage{amsmath}\n"
        << "\\usepackage{graphicx}\n"
        << "\\begin{document}\n\n"
        << body
        << "\\end{document}\n";
    file.close();

    QProcess process;
    process.start("pdflatex", {"-interaction=nonstopmode", "-output-directory", info.absolutePath(), texPath});
    if (!process.waitForFinished(15000) || process.exitCode() != 0) {
        emit exportFinished(false, "pdflatex failed; is it installed?");
        return false;
    }

    // pdflatex can exit 0 even when it skipped writing the PDF (e.g. a
    // LaTeX error it chose to warn about rather than fail on under
    // -interaction=nonstopmode), so the real success check is simply
    // whether the file is there afterward.
    const bool ok = QFileInfo::exists(path);
    emit exportFinished(ok, ok ? path : "pdflatex did not produce " + path);
    return ok;
}
