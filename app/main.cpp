#include "audio/Decoder.h"
#include "audio/Loudness.h"
#include "audio/Player.h"
#include "library/Database.h"
#include "library/Library.h"
#include "library/Playlists.h"
#include "app/Catalog.h"
#include "app/Hotkeys.h"
#include "app/Paths.h"
#include "app/Plugins.h"
#include "app/Themes.h"
#include "platform/MediaKeys.h"
#include "platform/WindowSnap.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFont>
#include <QFontDatabase>
#include <QApplication>
#include <QIcon>
#include <QLocale>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QTranslator>
#include <QUrl>
#include <QWindow>
#include <QQmlEngine>

#include <clocale>
#include <memory>

extern "C" {
#include <libavutil/log.h>
}

namespace {

// Test language for layouts (docs/translations.md): with MUSICA_PSEUDO_LANGUAGE=1
// every UI string comes out about 40% longer, accented and in brackets, so text
// that would overflow or be clipped in a longer language shows in any build.
class PseudoTranslator : public QTranslator
{
public:
    QString translate(const char *context, const char *sourceText,
                      const char *disambiguation, int n) const override
    {
        Q_UNUSED(context) Q_UNUSED(disambiguation) Q_UNUSED(n)
        if (!sourceText || !*sourceText)
            return {};
        static const QString plain = QStringLiteral("aceinosuyzACEINOSUYZ");
        static const QString accented = QStringLiteral("àçéîñöšûýžÀÇÉÎÑÖŠÛÝŽ");
        const QString source = QString::fromUtf8(sourceText);
        QString out;
        int letters = 0;
        for (qsizetype i = 0; i < source.size(); ++i) {
            const QChar c = source.at(i);
            if (c == QLatin1Char('%') && i + 1 < source.size()) { // %1, %%: kept
                out += c;
                out += source.at(++i);
                continue;
            }
            const qsizetype k = plain.indexOf(c);
            out += k < 0 ? c : accented.at(k);
            if (c.isLetter())
                ++letters;
        }
        return QLatin1Char('[') + out + QString(qMax(1, letters * 2 / 5), QLatin1Char('~')) + QLatin1Char(']');
    }
    bool isEmpty() const override { return false; }
};

} // namespace

int main(int argc, char *argv[])
{
#ifdef Q_OS_WIN
    // The tray menu (Main.qml) has to be Windows' own: Qt.labs.platform never
    // opens a widgets one there, and Qt picks widgets when it sees a QApplication.
    QGuiApplication app(argc, argv);
#else
    // QApplication, not QGuiApplication: the tray menu needs widgets where
    // there is no native one (Linux without a StatusNotifier host).
    QApplication app(argc, argv);
#endif
    // Qt sets the C locale from the system; keep numbers in the C format
    // ("2.5", not "2,5"), which Lua plugins print, parse and send as JSON.
    // The UI formats numbers through QLocale, so it is unaffected.
    std::setlocale(LC_NUMERIC, "C");
    QGuiApplication::setApplicationName(QStringLiteral("Musica"));
    QGuiApplication::setApplicationVersion(QStringLiteral("0.4.1"));
    // Data, cache and settings locations; moves files from older versions.
    Paths::init();
    // The first-run setup (ui/SetupPage.qml) is for new installs: a settings
    // file from a version before it means Musica is already set up.
    {
        Settings settings;
        if (QFile::exists(Paths::settingsFile()) && !settings.contains(QStringLiteral("ui/setupDone")))
            settings.setValue(QStringLiteral("ui/setupDone"), true);
    }
    // Wayland matches the window to platform/linux/musica.desktop by this name
    // to pick the icon; X11, Windows and some Wayland desktops use the window
    // icon directly. In a Flatpak the entry is named after the app's ID.
    QGuiApplication::setDesktopFileName(qEnvironmentVariable("FLATPAK_ID", QStringLiteral("musica")));
    QGuiApplication::setWindowIcon(QIcon(QStringLiteral(":/qt/qml/Musica/ui/assets/images/musica.svg")));

    av_log_set_level(AV_LOG_ERROR);

    // Bundled UI font (ui/assets/fonts, SIL OFL 1.1), so the app looks the same
    // whether or not Neutral Sans is installed. Also the default for Qt Quick
    // Controls (menus, tooltips, dropdowns).
    QDirIterator fonts(QStringLiteral(":/qt/qml/Musica/ui/assets/fonts"), {QStringLiteral("*.ttf")});
    while (fonts.hasNext())
        QFontDatabase::addApplicationFont(fonts.next());
    QGuiApplication::setFont(QFont(QStringLiteral("Neutral Sans")));

    // The look (ui/themes, plus the user's themes folder). Its font is also
    // the default for Qt Quick Controls.
    Themes themes;
    const auto applyFont = [&themes] {
        QGuiApplication::setFont(QFont(themes.values().value(QStringLiteral("fontFamily")).toString()));
    };
    applyFont();
    QObject::connect(&themes, &Themes::valuesChanged, &app, applyFont);

    Library library;
    Player player;
    // Songs without ReplayGain tags play at the loudness the library measured.
    player.setReplayGainLookup([](const QString &path) {
        const Database::StoredLoudness l = Database::loudness(path);
        ReplayGainTags rg;
        rg.trackGain = Loudness::kReferenceLufs - l.trackLufs; // NaN stays NaN
        rg.trackPeak = l.trackPeak;
        rg.albumGain = Loudness::kReferenceLufs - l.albumLufs;
        rg.albumPeak = l.albumPeak;
        return rg;
    });
    qmlRegisterSingletonInstance("Musica.Core", 1, 0, "Library", &library);
    qmlRegisterSingletonInstance("Musica.Core", 1, 0, "Player", &player);
    Playlists playlists(&library);
    qmlRegisterSingletonInstance("Musica.Core", 1, 0, "Playlists", &playlists);
    Hotkeys hotkeys;
    qmlRegisterSingletonInstance("Musica.Core", 1, 0, "Hotkeys", &hotkeys);

    qmlRegisterSingletonInstance("Musica.Core", 1, 0, "Themes", &themes);
    // Themes to download (musica-org/themes).
    Catalog themeCatalog(QStringLiteral("themes"), themes.folder());
    QObject::connect(&themes, &Themes::themesChanged, &themeCatalog, &Catalog::updateInstalled);
    QObject::connect(&themeCatalog, &Catalog::installed, &themes, &Themes::reload);
    QObject::connect(&themeCatalog, &Catalog::removed, &themes, &Themes::reload);
    qmlRegisterSingletonInstance("Musica.Core", 1, 0, "ThemeCatalog", &themeCatalog);
    // Lua plugins (docs/plugins.md); started once the UI is up.
    Plugins plugins(&player, &library, &playlists);
    qmlRegisterSingletonInstance("Musica.Core", 1, 0, "Plugins", &plugins);
    // Plugins to download (musica-org/plugins).
    Catalog pluginCatalog(QStringLiteral("plugins"), plugins.folder());
    QObject::connect(&plugins, &Plugins::pluginsChanged, &pluginCatalog, &Catalog::updateInstalled);
    QObject::connect(&pluginCatalog, &Catalog::installed, &plugins, &Plugins::reload);
    qmlRegisterSingletonInstance("Musica.Core", 1, 0, "PluginCatalog", &pluginCatalog);

    QQmlApplicationEngine engine;

    // Translations (docs/translations.md): i18n/musica_<code>.ts, compiled into
    // :/i18n. The UI's language is the engine's uiLanguage: the code chosen in
    // Options › general (ui/language), or empty to follow the system. Setting
    // Qt.uiLanguage from QML swaps the translation and retranslates every qsTr.
    QStringList languages{QStringLiteral("en")}; // the source language: no file
    for (const QString &qm : QDir(QStringLiteral(":/i18n")).entryList({QStringLiteral("musica_*.qm")}))
        languages.append(qm.mid(7, qm.size() - 10)); // musica_<code>.qm
    engine.rootContext()->setContextProperty(QStringLiteral("musicaLanguages"), languages);
    QTranslator translator;
    std::unique_ptr<PseudoTranslator> pseudo;
    if (qEnvironmentVariableIntValue("MUSICA_PSEUDO_LANGUAGE") == 1)
        pseudo = std::make_unique<PseudoTranslator>();
    const auto applyLanguage = [&] {
        QCoreApplication::removeTranslator(&translator);
        const QString code = engine.uiLanguage();
        const QLocale locale = code.isEmpty() ? QLocale::system() : QLocale(code);
        // Finds musica_<code>.qm for the locale's languages, e.g. pt_BR then pt.
        if (translator.load(locale, QStringLiteral("musica"), QStringLiteral("_"), QStringLiteral(":/i18n")))
            QCoreApplication::installTranslator(&translator);
        if (pseudo) { // installed last, so asked first: it overrides the language
            QCoreApplication::removeTranslator(pseudo.get());
            QCoreApplication::installTranslator(pseudo.get());
        }
        engine.retranslate();
    };
    engine.setUiLanguage(Settings().value(QStringLiteral("ui/language")).toString());
    applyLanguage();
    QObject::connect(&engine, &QJSEngine::uiLanguageChanged, &app, applyLanguage);
    engine.addImageProvider(QStringLiteral("icon"), new IconProvider(&themes)); // engine owns it
    // For the Settings element in Main.qml: without a location it would use the
    // OS-native store under an unknown organization.
    engine.rootContext()->setContextProperty(QStringLiteral("musicaSettingsFile"),
                                             QUrl::fromLocalFile(Paths::settingsFile()));
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.loadFromModule("Musica", "Main");

    // System-wide media keys and the desktop's now-playing controls.
    auto *window = qobject_cast<QWindow *>(engine.rootObjects().value(0));
    MediaKeys mediaKeys(&player, window);
    // Snapping the frameless window (Win+Left/Right on Windows).
    WindowSnap::enable(window);
    plugins.start();

    return app.exec();
}
