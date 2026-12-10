// livesheet — a keyboard-only math notebook. The actual notebook (typing,
// live math rendering, matrices) all lives in src/notebook.html, run
// inside Main.qml's WebEngineView; this file just boots the window and
// hands it the two small C++ helpers (Theme, Backend) it needs.

#include <QDir>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QUrl>
#include <QtWebEngineQuick>

#include "backend.h"
#include "theme.h"

int main(int argc, char *argv[]) {
    // Spell-check dictionaries (bug fix, 2026-12-09 — see bin/build's own
    // comment for the full story of why these .bdic files exist at all).
    // Chromium's own default dictionary search path is relative to the
    // running executable's own directory (<app-dir>/qtwebengine_dictionaries)
    // — exactly right for a dev build-and-run from build/ (bin/build
    // already populates that directory), but wrong for a real installed
    // package, where the binary lives at /usr/bin/livesheet and that
    // default would resolve to the non-FHS /usr/bin/qtwebengine_dictionaries
    // (pkgbuild/PKGBUILD instead installs them to
    // /usr/share/livesheet/dictionaries). QTWEBENGINE_DICTIONARIES_PATH
    // REPLACES the default search path rather than adding to it, so this
    // only sets it when the installed location actually exists — leaving
    // Chromium's own (already-correct) default alone for the dev case.
    // Must be set before QtWebEngineQuick::initialize() below, the same
    // "before QGuiApplication exists" ordering requirement that call
    // already has.
    {
        const QString installedDictionaries = QStringLiteral("/usr/share/livesheet/dictionaries");
        if (QDir(installedDictionaries).exists())
            qputenv("QTWEBENGINE_DICTIONARIES_PATH", installedDictionaries.toLocal8Bit());
    }

    // Required by Qt WebEngine: must run before QGuiApplication exists.
    QtWebEngineQuick::initialize();
    QGuiApplication app(argc, argv);
    app.setApplicationName("livesheet");
    app.setApplicationVersion("0.1.0");
    // Needed for QSettings' default constructor (Backend::settings()) to
    // resolve to a deterministic path — this is the first persistent
    // setting this app has ever had, so there was nothing to set this for
    // before now.
    app.setOrganizationName("livesheet");

    // Matches the window to livesheet.desktop, so the Wayland compositor
    // and the app launcher use the installed icon instead of a generic one.
    app.setDesktopFileName("livesheet");
    app.setWindowIcon(QIcon::fromTheme("livesheet"));

    QQuickStyle::setStyle("Material");

    Theme theme;
    Backend backend;

    // Exposes `theme` and `backend` as globals inside every QML file, so
    // Main.qml can read theme.accent and call backend.exportPdf(...)
    // without any extra wiring.
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("theme", &theme);
    engine.rootContext()->setContextProperty("backend", &backend);
    engine.load(QUrl("qrc:/Main.qml"));
    if (engine.rootObjects().isEmpty())
        return 1;

    return app.exec();
}
