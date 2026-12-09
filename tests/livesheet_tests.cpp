#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include "backend.h"
#include "theme.h"

namespace {
// A real, minimal 1x1 transparent PNG, base64-encoded with no "data:" URL
// prefix — exactly the shape notebook.html's image contract hands to
// Backend::parseDocument()/blocksToLatex() (see backend.h's own comment
// on the {"type":"image","content":...,"mime":...} shape). Small enough
// to inline here as a fixture rather than needing a real image file on
// disk.
const char *kTinyPngBase64 =
    "iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAQAAAC1HAwCAAAAC0lEQVR42mNk+A8AAQUBAScY42YAAAAASUVORK5CYII=";
}

class LivesheetTests : public QObject {
    Q_OBJECT

private slots:
    // Backend::parseDocument() should map every JSON "type" string to the
    // matching Block::Type, in the same order the lines were given, and
    // carry each block's "content" through unchanged. An "image" line's
    // "mime" field must come through on the Block, and every non-image
    // block must leave Block::mime empty.
    void parsesEachLineTypeFromJson()
    {
        const auto blocks = Backend::parseDocument(
            R"([{"type":"title","content":"My Title"},)"
            R"({"type":"paragraph","content":"A Paragraph"},)"
            R"({"type":"subparagraph","content":"A Subparagraph"},)"
            R"({"type":"text","content":"Some body text."},)"
            R"({"type":"math","content":"a:=2"},)"
            R"({"type":"image","content":"abc123","mime":"image/jpeg"}])");
        QCOMPARE(blocks.size(), 6);
        QCOMPARE(blocks[0].type, Backend::Block::Title);
        QCOMPARE(blocks[0].content, QString("My Title"));
        QCOMPARE(blocks[1].type, Backend::Block::Paragraph);
        QCOMPARE(blocks[2].type, Backend::Block::Subparagraph);
        QCOMPARE(blocks[3].type, Backend::Block::Text);
        QCOMPARE(blocks[4].type, Backend::Block::Math);
        QCOMPARE(blocks[4].content, QString("a:=2"));
        QCOMPARE(blocks[5].type, Backend::Block::Image);
        QCOMPARE(blocks[5].content, QString("abc123"));
        QCOMPARE(blocks[5].mime, QString("image/jpeg"));
        QVERIFY(blocks[0].mime.isEmpty());
    }

    // Headings must become LaTeX's \paragraph{} and \subparagraph{}
    // sectioning commands, not plain text.
    void latexExportUsesParagraphAndSubparagraphCommands()
    {
        QVector<Backend::Block> blocks{
            {Backend::Block::Paragraph, "P", ""}, {Backend::Block::Subparagraph, "S", ""}};
        const QString tex = Backend::blocksToLatex(blocks);
        QVERIFY(tex.contains("\\paragraph{P}"));
        QVERIFY(tex.contains("\\subparagraph{S}"));
    }

    // A Math block's content (already LaTeX from MathQuill) must be
    // wrapped in \[ \] so it renders as a centered display equation.
    void latexExportWrapsMathLinesAsDisplayEquations()
    {
        QVector<Backend::Block> blocks{{Backend::Block::Math, "a:=2", ""}};
        const QString tex = Backend::blocksToLatex(blocks);
        QVERIFY(tex.contains("\\[a:=2\\]"));
    }

    // An empty Text block should be dropped entirely rather than leaving
    // a blank paragraph (an extra "\n\n\n" run) in the exported .tex.
    void latexExportSkipsEmptyNonMathLines()
    {
        QVector<Backend::Block> blocks{{Backend::Block::Text, "", ""}, {Backend::Block::Text, "Kept", ""}};
        const QString tex = Backend::blocksToLatex(blocks);
        QVERIFY(!tex.contains("\n\n\n"));
        QVERIFY(tex.contains("Kept"));
    }

    // An Image block must be base64-decoded and written to its own
    // sibling file named "<baseName>-image-<N>.<ext>" in `outputDir`
    // (N starting at 1, <ext> chosen from `mime`), with the written
    // bytes matching the decoded source exactly, and the returned LaTeX
    // referencing that file by its bare relative filename (not an
    // absolute path) via \includegraphics.
    void latexExportWritesImageFileAndReferencesIt()
    {
        QTemporaryDir dir;
        QVector<Backend::Block> blocks{{Backend::Block::Image, QString(kTinyPngBase64), "image/png"}};
        const QString tex = Backend::blocksToLatex(blocks, dir.path(), "doc");

        const QString expectedFile = dir.path() + "/doc-image-1.png";
        QVERIFY(QFile::exists(expectedFile));
        QFile written(expectedFile);
        QVERIFY(written.open(QIODevice::ReadOnly));
        QCOMPARE(written.readAll(), QByteArray::fromBase64(QByteArray(kTinyPngBase64)));

        QVERIFY(tex.contains("\\includegraphics[width=\\linewidth]{doc-image-1.png}"));
        QVERIFY(!tex.contains(dir.path())); // bare filename only, no absolute path
    }

    // Multiple images in one document must number sequentially (1, 2,
    // ...) and each pick the right extension for its own mime type —
    // not just the first image's.
    void latexExportNumbersMultipleImagesAndPicksExtensionFromMime()
    {
        QTemporaryDir dir;
        QVector<Backend::Block> blocks{
            {Backend::Block::Image, QString(kTinyPngBase64), "image/png"},
            {Backend::Block::Text, "Between the two images.", ""},
            {Backend::Block::Image, QString(kTinyPngBase64), "image/gif"}};
        const QString tex = Backend::blocksToLatex(blocks, dir.path(), "doc");

        QVERIFY(QFile::exists(dir.path() + "/doc-image-1.png"));
        QVERIFY(QFile::exists(dir.path() + "/doc-image-2.gif"));
        QVERIFY(tex.contains("{doc-image-1.png}"));
        QVERIFY(tex.contains("{doc-image-2.gif}"));
    }

    // If the sibling image file can't be written (here: a directory that
    // doesn't exist), that failure must come back via `errorMessage`
    // naming the real OS-level reason — the same "never silently skip or
    // crash" convention this file already follows for
    // saveDocumentReturnsOsReasonOnFailure() — not get swallowed.
    void latexExportReportsImageWriteFailure()
    {
        QTemporaryDir dir;
        const QString missingDir = dir.path() + "/does-not-exist";
        QVector<Backend::Block> blocks{{Backend::Block::Image, QString(kTinyPngBase64), "image/png"}};
        QString errorMessage;
        Backend::blocksToLatex(blocks, missingDir, "doc", &errorMessage);
        QVERIFY(!errorMessage.isEmpty());
        QVERIFY(errorMessage.contains("doc-image-1.png"));
    }

    // Without a colors.toml to read (a fresh temp directory), Theme
    // should settle on the documented fallback accent and a foreground
    // that's actually readable against it.
    void themeFallsBack()
    {
        QTemporaryDir dir;
        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#FFD60A"));
        QCOMPARE(theme.accentForeground(), QString("black"));
    }

    // Backend::saveDocument() must write its JSON argument completely
    // unchanged (no Block/LaTeX transformation at all, unlike
    // parseDocument()/blocksToLatex()), and Backend::loadDocument() must
    // read that exact text back — this is the native half of save/load's
    // full-fidelity round trip (the frontend half, collectDocumentForSave()/
    // loadDocumentFromJson(), lives in notebook.html and isn't covered by
    // this C++ test suite). saveDocument() returns an empty string on
    // success (see the next test for the failure case).
    void saveAndLoadDocumentRoundTripsRawJson()
    {
        QTemporaryDir dir;
        const QString path = dir.path() + "/notebook.json";
        Backend backend;
        const QString json = R"([{"type":"math","latex":"a:=2"},{"type":"heading","level":1,"text":"Title"}])";
        QVERIFY(backend.saveDocument(json, path).isEmpty());
        QCOMPARE(backend.loadDocument(path), json);
    }

    // A save to a path whose directory doesn't exist must come back with a
    // non-empty message naming the real OS-level reason (via
    // QFile::errorString()), not just a generic "it failed" — this is the
    // actual bug this test accompanies: a failed save used to surface no
    // reason at all (a bare bool), so a real permission/path problem looked
    // identical to any other failure in the UI.
    void saveDocumentReturnsOsReasonOnFailure()
    {
        QTemporaryDir dir;
        Backend backend;
        const QString path = dir.path() + "/does-not-exist/notebook.json";
        const QString error = backend.saveDocument("[]", path);
        QVERIFY(!error.isEmpty());
        QVERIFY(error.contains(path));
        QVERIFY(error.contains("No such file or directory"));
    }

    // A missing/unreadable path should come back as an empty string, not
    // garbage or a crash, so QML/JS can tell "nothing to load" apart from
    // "a document that happens to be empty".
    void loadDocumentReturnsEmptyStringForMissingFile()
    {
        QTemporaryDir dir;
        Backend backend;
        QCOMPARE(backend.loadDocument(dir.path() + "/does-not-exist.json"), QString());
    }

    // lastDocumentPath is the first QSettings-backed state this app has
    // ever had: a fresh Backend should see whatever a PREVIOUS Backend
    // instance (pointed at the same settings file) last wrote, the same
    // way a real restart is supposed to auto-load the last saved/opened
    // file. settingsPath keeps this test off the real user's config file,
    // the same way Theme's own constructor takes a test directory.
    void lastDocumentPathPersistsAcrossInstances()
    {
        QTemporaryDir dir;
        const QString settingsPath = dir.path() + "/settings.ini";

        Backend firstRun(nullptr, settingsPath);
        QCOMPARE(firstRun.lastDocumentPath(), QString());
        firstRun.setLastDocumentPath("/tmp/notebook.json");

        Backend secondRun(nullptr, settingsPath);
        QCOMPARE(secondRun.lastDocumentPath(), QString("/tmp/notebook.json"));
    }
};

QTEST_MAIN(LivesheetTests)
#include "livesheet_tests.moc"
