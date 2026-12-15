#include "app/Themes.h"

#include "app/Catalog.h"
#include "app/Paths.h"

#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFontDatabase>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPainter>
#include <QSvgRenderer>
#include <QTemporaryDir>
#include <QUrl>

namespace {

const QString kBuiltInDir = QStringLiteral(":/qt/qml/Musica/ui/themes");
const QString kIconDir = QStringLiteral(":/qt/qml/Musica/ui/assets/icons");
const QString kDefault = QStringLiteral("dark");
const QString kUserPrefix = QStringLiteral("user/");
const QStringList kMeta = {QStringLiteral("name"), QStringLiteral("author"),
                           QStringLiteral("description"), QStringLiteral("extends")};

// The colours the bundled icons are drawn in (as exported from Figma), and
// the theme key that replaces each.
const QList<std::pair<QString, QString>> kIconColors = {
    {QStringLiteral("\"#E7E0E8\""), QStringLiteral("icon")},
    {QStringLiteral("\"#FEF7FF\""), QStringLiteral("iconWindow")},
    {QStringLiteral("\"#C054FF\""), QStringLiteral("iconActive")},
    {QStringLiteral("\"#1D1B20\""), QStringLiteral("fieldIcon")},
    {QStringLiteral("\"white\""), QStringLiteral("checkmark")},
};

QJsonObject readJson(const QString &file, QString *error = nullptr)
{
    QFile f(file);
    if (!f.open(QIODevice::ReadOnly)) {
        if (error)
            *error = f.errorString();
        return {};
    }
    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &err);
    if (!doc.isObject()) {
        if (error)
            *error = err.error != QJsonParseError::NoError ? err.errorString() : QStringLiteral("not a JSON object");
        return {};
    }
    return doc.object();
}

// Section objects ("colors", "fonts", "shapes", "layout", …) flattened into
// key → value; the sections only group keys for people reading the file.
QHash<QString, QJsonValue> flatten(const QJsonObject &theme)
{
    QHash<QString, QJsonValue> out;
    for (auto it = theme.begin(); it != theme.end(); ++it) {
        if (it->isObject()) {
            const QJsonObject section = it->toObject();
            for (auto s = section.begin(); s != section.end(); ++s)
                out.insert(s.key(), s.value());
        }
    }
    return out;
}

} // namespace

Themes::Themes(QObject *parent) : QObject(parent)
{
    // The dark theme defines every key; its types are what other themes are
    // checked against.
    const QHash<QString, QJsonValue> dark = flatten(readJson(kBuiltInDir + QStringLiteral("/dark.json")));
    const QJsonObject colorSection = readJson(kBuiltInDir + QStringLiteral("/dark.json"))
                                         .value(QStringLiteral("colors")).toObject();
    for (auto it = dark.begin(); it != dark.end(); ++it) {
        if (colorSection.contains(it.key()))
            m_defaults.insert(it.key(), QColor::fromString(it->toString()));
        else
            m_defaults.insert(it.key(), it->toVariant());
    }
    scan();
    m_current = Settings().value(QStringLiteral("appearance/theme"), kDefault).toString();
    if (!find(m_current))
        m_current = kDefault;
    apply();

    // Saving often comes as several writes (or a write to a new file and a
    // rename): reload once they're done.
    m_reload.setSingleShot(true);
    m_reload.setInterval(250);
    connect(&m_reload, &QTimer::timeout, this, &Themes::reload);
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, &m_reload, qOverload<>(&QTimer::start));
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, &m_reload, qOverload<>(&QTimer::start));
    watch();
}

void Themes::watch()
{
    QDir().mkpath(folder());
    if (!m_watcher.files().isEmpty())
        m_watcher.removePaths(m_watcher.files());
    if (!m_watcher.directories().isEmpty())
        m_watcher.removePaths(m_watcher.directories());
    // A file replaced by a rename stops being watched: everything is added
    // again after each reload.
    QStringList paths{folder()};
    for (const Entry &e : std::as_const(m_entries)) {
        if (e.builtIn)
            continue;
        paths.append(e.file);
        if (!e.dir.isEmpty()) {
            paths.append(e.dir);
            if (QFileInfo::exists(e.dir + QStringLiteral("/icons")))
                paths.append(e.dir + QStringLiteral("/icons"));
        }
    }
    m_watcher.addPaths(paths);
}

void Themes::show(const QVariantMap &values, const QStringList &iconDirs)
{
    m_showing = true;
    m_shown = values;
    m_shownIconDirs = iconDirs;
    apply();
}

void Themes::showCurrent()
{
    if (!m_showing)
        return;
    m_showing = false;
    m_shown.clear();
    m_shownIconDirs.clear();
    apply();
}

QStringList Themes::iconDirsOf(const QString &id) const
{
    QVariantMap values;
    QStringList iconDirs;
    merge(id, values, iconDirs, 0);
    return iconDirs;
}

QVariantMap Themes::valuesOf(const QString &id) const
{
    QVariantMap values = m_defaults;
    QStringList iconDirs;
    if (!merge(id, values, iconDirs, 0))
        return {};
    return values;
}

QString Themes::folder() const
{
    return Paths::dataDir() + QStringLiteral("/themes");
}

void Themes::setCurrent(const QString &id)
{
    if (id == m_current || !find(id))
        return;
    m_current = id;
    Settings().setValue(QStringLiteral("appearance/theme"), id);
    emit currentChanged();
    apply();
}

void Themes::reload()
{
    scan();
    if (!find(m_current)) {
        m_current = kDefault;
        emit currentChanged();
    }
    apply();
    watch();
}

void Themes::openFolder()
{
    QDir().mkpath(folder());
    QDesktopServices::openUrl(QUrl::fromLocalFile(folder()));
}

void Themes::unpackZips()
{
    const QFileInfoList zips = QDir(folder()).entryInfoList({QStringLiteral("*.zip")}, QDir::Files);
    if (zips.isEmpty())
        return;
    QTemporaryDir unpacked(Paths::dataDir() + QStringLiteral("/unpack-XXXXXX"));
    for (const QFileInfo &zip : zips) {
        // Warned about once per zip as it is: one still being copied in is
        // tried again when it changes.
        const QString seen = QStringLiteral("%1|%2|%3").arg(zip.absoluteFilePath()).arg(zip.size())
                                 .arg(zip.lastModified().toMSecsSinceEpoch());
        if (m_badZips.contains(seen))
            continue;
        const QString dir = unpacked.filePath(zip.completeBaseName());
        QString why = Catalog::unpackFile(QStringLiteral("themes"), zip.filePath(), dir);
        // Its themes: JSON files, and folders with a theme.json.
        QFileInfoList themes;
        for (const QFileInfo &info : QDir(dir).entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot))
            if (info.isDir() ? QFileInfo::exists(info.filePath() + QStringLiteral("/theme.json"))
                             : info.suffix().compare(QLatin1String("json"), Qt::CaseInsensitive) == 0)
                themes.append(info);
        if (why.isEmpty() && themes.isEmpty())
            why = QStringLiteral("no theme in it");
        if (!why.isEmpty()) {
            m_badZips.append(seen);
            qWarning().noquote() << "Theme zip" << zip.filePath() << "not unpacked:" << why;
            continue;
        }
        for (const QFileInfo &theme : std::as_const(themes)) {
            const QString target = folder() + QLatin1Char('/') + theme.fileName();
            const QFileInfo old(target);
            if (old.exists() && !QFile::moveToTrash(target)
                && !(old.isDir() ? QDir(target).removeRecursively() : QFile::remove(target))) {
                qWarning().noquote() << "Theme zip" << zip.filePath() << "- couldn't replace" << target;
                continue;
            }
            if (!QDir().rename(theme.filePath(), target))
                qWarning().noquote() << "Theme zip" << zip.filePath() << "- couldn't move" << theme.fileName() << "in";
        }
        if (!QFile::moveToTrash(zip.filePath()))
            QFile::remove(zip.filePath());
    }
}

void Themes::scan()
{
    unpackZips();
    m_entries.clear();
    m_themes.clear();
    const auto add = [this](Entry e) {
        QString error;
        const QJsonObject json = readJson(e.file, &error);
        if (json.isEmpty()) {
            qWarning().noquote() << "Theme" << e.file << "skipped:" << error;
            return;
        }
        QFileInfo info(e.file);
        const QString name = json.value(QStringLiteral("name")).toString(
            e.dir.isEmpty() ? info.completeBaseName() : QFileInfo(e.dir).fileName());
        m_themes.append(QVariantMap{{QStringLiteral("id"), e.id},
                                    {QStringLiteral("name"), name},
                                    {QStringLiteral("author"), json.value(QStringLiteral("author")).toString()},
                                    {QStringLiteral("description"), json.value(QStringLiteral("description")).toString()},
                                    {QStringLiteral("builtIn"), e.builtIn},
                                    {QStringLiteral("file"), e.file},
                                    {QStringLiteral("folder"), e.dir}});
        m_entries.append(std::move(e));
    };

    // Built-ins in a fixed order, then anything else bundled.
    QStringList builtIns = {QStringLiteral("dark"), QStringLiteral("light"),
                            QStringLiteral("oled"), QStringLiteral("expressive")};
    for (const QString &file : QDir(kBuiltInDir).entryList({QStringLiteral("*.json")}, QDir::Files, QDir::Name)) {
        const QString id = QFileInfo(file).completeBaseName();
        if (!builtIns.contains(id))
            builtIns.append(id);
    }
    for (const QString &id : std::as_const(builtIns)) {
        const QString file = kBuiltInDir + QLatin1Char('/') + id + QStringLiteral(".json");
        if (QFileInfo::exists(file))
            add({id, file, QString(), true});
    }

    const QDir user(folder());
    for (const QFileInfo &info : user.entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name)) {
        if (info.isDir()) {
            const QString file = info.filePath() + QStringLiteral("/theme.json");
            if (QFileInfo::exists(file))
                add({kUserPrefix + info.fileName(), file, info.filePath(), false});
        } else if (info.suffix().compare(QLatin1String("json"), Qt::CaseInsensitive) == 0) {
            add({kUserPrefix + info.completeBaseName(), info.filePath(), QString(), false});
        }
    }

    // Thumbnail colours, with each theme's base and the defaults filled in.
    static const QStringList previewKeys = {
        QStringLiteral("background"), QStringLiteral("surface"), QStringLiteral("surfaceHigh"),
        QStringLiteral("accent"), QStringLiteral("textPrimary"), QStringLiteral("textSecondary"),
        QStringLiteral("textOnAccent"), QStringLiteral("windowRadius")};
    for (int i = 0; i < m_entries.size(); ++i) {
        QVariantMap values = m_defaults;
        QStringList iconDirs;
        merge(m_entries[i].id, values, iconDirs, 0);
        QVariantMap preview;
        for (const QString &key : previewKeys)
            preview.insert(key, values.value(key));
        QVariantMap theme = m_themes[i].toMap();
        theme.insert(QStringLiteral("preview"), preview);
        m_themes[i] = theme;
    }
    emit themesChanged();
}

const Themes::Entry *Themes::find(const QString &id) const
{
    for (const Entry &e : m_entries)
        if (e.id == id)
            return &e;
    return nullptr;
}

bool Themes::merge(const QString &id, QVariantMap &out, QStringList &iconDirs, int depth) const
{
    const Entry *entry = find(id);
    if (!entry || depth > 8)
        return false;
    const QJsonObject json = readJson(entry->file);

    // The base first, so this theme's values win.
    const QString base = json.value(QStringLiteral("extends")).toString();
    if (!base.isEmpty() && !merge(base, out, iconDirs, depth + 1)
        && !merge(kUserPrefix + base, out, iconDirs, depth + 1))
        qWarning().noquote() << "Theme" << id << "extends" << base << "which wasn't found";

    if (!entry->dir.isEmpty())
        iconDirs.prepend(entry->dir + QStringLiteral("/icons"));

    const QHash<QString, QJsonValue> values = flatten(json);
    for (auto it = values.begin(); it != values.end(); ++it) {
        const QString &key = it.key();
        if (key == QLatin1String("fontFile")) {
            // Relative to the theme's folder; bundled themes use the bundled fonts.
            if (it->isString() && !entry->dir.isEmpty())
                out.insert(key, QDir(entry->dir).filePath(it->toString()));
            continue;
        }
        const auto def = m_defaults.constFind(key);
        if (def == m_defaults.cend()) {
            // "File.object.property": one number of the layout, overriding the
            // default written in the QML (Theme.get()). Not checked by name.
            if (key.contains(QLatin1Char('.')) && it->isDouble()) {
                out.insert(key, it->toDouble());
                continue;
            }
            qWarning().noquote() << "Theme" << id << "has an unknown key:" << key
                                 << (key.contains(QLatin1Char('.')) ? "(details must be numbers)" : "");
            continue;
        }
        bool ok = false;
        if (def->metaType().id() == QMetaType::QColor) {
            const QColor c = QColor::fromString(it->toString());
            if ((ok = it->isString() && c.isValid()))
                out.insert(key, c);
        } else if (def->metaType().id() == QMetaType::QString) {
            if ((ok = it->isString()))
                out.insert(key, it->toString());
        } else if (def->metaType().id() == QMetaType::Bool) {
            if ((ok = it->isBool()))
                out.insert(key, it->toBool());
        } else {
            if ((ok = it->isDouble()))
                out.insert(key, it->toDouble());
        }
        if (!ok)
            qWarning().noquote() << "Theme" << id << "has a bad value for" << key << "- using the default";
    }
    return true;
}

void Themes::apply()
{
    QVariantMap values = m_defaults;
    QStringList iconDirs;
    bool ownFamily = false; // the theme names a family itself, besides its font file
    if (m_showing) {
        for (auto it = m_shown.cbegin(); it != m_shown.cend(); ++it)
            values.insert(it.key(), *it);
        iconDirs = m_shownIconDirs;
        ownFamily = m_shown.contains(QStringLiteral("fontFamily"));
    } else {
        merge(m_current, values, iconDirs, 0);
        if (const Entry *e = find(m_current))
            ownFamily = flatten(readJson(e->file)).contains(QStringLiteral("fontFamily"));
    }

    // A theme's own font: load it once; its family is the default family.
    const QString fontFile = values.value(QStringLiteral("fontFile")).toString();
    if (!fontFile.isEmpty()) {
        if (!m_fontFamilies.contains(fontFile)) {
            const int fontId = QFontDatabase::addApplicationFont(fontFile);
            const QStringList families = QFontDatabase::applicationFontFamilies(fontId);
            m_fontFamilies.insert(fontFile, families.value(0));
            if (families.isEmpty())
                qWarning().noquote() << "Theme" << m_current << "font couldn't be loaded:" << fontFile;
        }
        const QString family = m_fontFamilies.value(fontFile);
        if (!family.isEmpty() && !ownFamily)
            values.insert(QStringLiteral("fontFamily"), family);
    }

    {
        QMutexLocker lock(&m_iconMutex);
        m_iconDirs = iconDirs;
        m_colors.clear();
        for (auto it = values.cbegin(); it != values.cend(); ++it)
            if (it->metaType().id() == QMetaType::QColor)
                m_colors.insert(it.key(), it->value<QColor>());
    }
    m_values = values;
    ++m_revision;
    emit valuesChanged();
}

QByteArray Themes::iconSvg(const QString &name, const QString &colorKey) const
{
    if (name.contains(QLatin1Char('/')) || name.contains(QLatin1Char('\\')))
        return {};
    QMutexLocker lock(&m_iconMutex);
    for (const QString &dir : m_iconDirs) {
        QFile own(dir + QLatin1Char('/') + name + QStringLiteral(".svg"));
        if (own.open(QIODevice::ReadOnly))
            return own.readAll(); // the theme's own icon, as drawn
    }
    QFile bundled(kIconDir + QLatin1Char('/') + name + QStringLiteral(".svg"));
    if (!bundled.open(QIODevice::ReadOnly))
        return {};
    QString svg = QString::fromUtf8(bundled.readAll());
    for (const auto &[svgColor, key] : kIconColors) {
        const QColor c = m_colors.value(colorKey.isEmpty() || !m_colors.contains(colorKey) ? key : colorKey);
        QString replacement = QLatin1Char('"') + c.name(QColor::HexRgb) + QLatin1Char('"');
        if (c.alpha() < 255) // e.g. fill="#ffffff" → fill="#ffffff" fill-opacity="0.5"
            replacement += QStringLiteral(" fill-opacity=\"%1\" stroke-opacity=\"%1\"").arg(c.alphaF());
        svg.replace(svgColor, replacement, Qt::CaseInsensitive);
    }
    return svg.toUtf8();
}

QImage IconProvider::requestImage(const QString &id, QSize *size, const QSize &requestedSize)
{
    // "<name>?<revision>[&<colour key>]"; the revision only defeats Qt's cache.
    const QString name = id.section(QLatin1Char('?'), 0, 0);
    const QString colorKey = id.section(QLatin1Char('?'), 1).section(QLatin1Char('&'), 1, 1);
    QSvgRenderer renderer(m_themes->iconSvg(name, colorKey));
    if (!renderer.isValid()) {
        qWarning().noquote() << "No icon" << name;
        return {};
    }
    QSize s = renderer.defaultSize();
    if (requestedSize.width() > 0 && requestedSize.height() > 0)
        s = requestedSize;
    else if (requestedSize.width() > 0)
        s = QSize(requestedSize.width(), requestedSize.width() * s.height() / qMax(1, s.width()));
    else if (requestedSize.height() > 0)
        s = QSize(requestedSize.height() * s.width() / qMax(1, s.height()), requestedSize.height());
    QImage image(s, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    renderer.render(&painter);
    if (size)
        *size = s;
    return image;
}
