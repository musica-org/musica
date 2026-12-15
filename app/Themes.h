#pragma once

#include <QColor>
#include <QFileSystemWatcher>
#include <QHash>
#include <QMutex>
#include <QObject>
#include <QQuickImageProvider>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>

/// The UI's look, loaded from JSON theme files (format: `docs/themes.md`).
///
/// Built-in themes are bundled under `ui/themes/`; people add their own as
/// `<data dir>/themes/<name>.json`, or `<data dir>/themes/<name>/theme.json`
/// with an `icons/` folder and font files next to it. A zip put in that
/// folder is unpacked there (Catalog::unpackFile()) and moved to the trash. Every value a theme
/// leaves out, or gets wrong, comes from the theme it `extends`, and in the
/// end from the built-in dark theme, which defines them all. `ui/Theme.qml`
/// exposes the values to QML under the names the UI uses.
class Themes : public QObject
{
    Q_OBJECT
    /// Every theme found: `{ id, name, author, description, builtIn, file,
    /// folder, preview }` (`folder`: "" for a single-file theme),
    /// built-ins first; `preview` holds the theme's main colours (background,
    /// surface, surfaceHigh, accent, textPrimary, textSecondary, textOnAccent)
    /// and windowRadius, to draw a thumbnail.
    Q_PROPERTY(QVariantList themes READ themes NOTIFY themesChanged)
    /// The chosen theme's id (built-ins: the file name, e.g. "dark"; the
    /// user's: "user/" + the file or folder name). Saved as `appearance/theme`.
    Q_PROPERTY(QString current READ current WRITE setCurrent NOTIFY currentChanged)
    /// The chosen theme's values, flat: key → colour, number or string.
    Q_PROPERTY(QVariantMap values READ values NOTIFY valuesChanged)
    /// Goes up whenever the values change; part of the icon URLs, so Qt asks
    /// for freshly coloured icons instead of using its cached ones.
    Q_PROPERTY(int revision READ revision NOTIFY valuesChanged)
    /// Where the user's themes go.
    Q_PROPERTY(QString folder READ folder CONSTANT)

public:
    explicit Themes(QObject *parent = nullptr);

    QVariantList themes() const { return m_themes; }
    QString current() const { return m_current; }
    void setCurrent(const QString &id);
    QVariantMap values() const { return m_values; }
    int revision() const { return m_revision; }
    QString folder() const;

    /// Looks for theme files again (and reapplies the current theme, in case
    /// its file changed).
    Q_INVOKABLE void reload();
    /// Opens the user's themes folder in the file manager (creating it).
    Q_INVOKABLE void openFolder();
    /// Theme `id`'s values with everything it extends and the defaults filled
    /// in, as `values` would be with it chosen. Empty if there's no such theme.
    Q_INVOKABLE QVariantMap valuesOf(const QString &id) const;
    /// The folders `id`'s own icons come from (its own first, then those of
    /// the themes it extends); empty for built-in themes.
    QStringList iconDirsOf(const QString &id) const;

    /// Shows `values` (keys as in `values`; missing ones from the defaults)
    /// and icons from `iconDirs` instead of the chosen theme, without
    /// changing or saving the choice; reloads keep showing them. For the
    /// theme creator: its preview, and its own look. showCurrent() ends it.
    void show(const QVariantMap &values, const QStringList &iconDirs = {});
    void showCurrent();

    /// For the icon provider: the SVG for icon `name` in the current theme,
    /// recoloured; all in colour `colorKey` when that is given (e.g. "textOnAccent"
    /// for an icon on an accent button). Empty if there is no such icon.
    /// Thread-safe.
    QByteArray iconSvg(const QString &name, const QString &colorKey = {}) const;

signals:
    void themesChanged();
    void currentChanged();
    void valuesChanged();

private:
    struct Entry
    {
        QString id;
        QString file;   ///< the JSON file
        QString dir;    ///< folder holding its icons/ and fonts ("" for single-file themes)
        bool builtIn = false;
    };
    void scan();
    /// Unpacks the zips put in the user's themes folder, replacing older
    /// copies of their themes, then moves them to the trash.
    void unpackZips();
    void apply();
    /// Watches the user's themes folder and every theme file and folder in it.
    void watch();
    /// Merges theme `id` and the themes it extends into `out` (base first).
    bool merge(const QString &id, QVariantMap &out, QStringList &iconDirs, int depth) const;
    const Entry *find(const QString &id) const;

    QList<Entry> m_entries;
    QVariantList m_themes;
    QString m_current;
    QVariantMap m_defaults; ///< the dark theme: every key, with its type
    QVariantMap m_values;
    int m_revision = 0;
    bool m_showing = false;       ///< show(): m_shown instead of m_current
    QVariantMap m_shown;
    QStringList m_shownIconDirs;
    QHash<QString, QString> m_fontFamilies; ///< font file → family, loaded once

    /// The user's themes: a change (a theme saved, added or removed, by hand
    /// or by the theme creator) reloads them, after a short delay.
    QFileSystemWatcher m_watcher;
    QTimer m_reload;
    QStringList m_badZips; ///< zips in the folder that couldn't be unpacked, with their size and time

    mutable QMutex m_iconMutex;
    QStringList m_iconDirs;           ///< theme icon folders, most specific first
    QHash<QString, QColor> m_colors;  ///< every colour value, for the icon provider
};

/// `image://icon/<name>?<revision>[&<colour key>]`: Musica's icons in the
/// theme's colours, or the theme's own `icons/<name>.svg`.
class IconProvider : public QQuickImageProvider
{
public:
    explicit IconProvider(const Themes *themes)
        : QQuickImageProvider(QQuickImageProvider::Image), m_themes(themes) {}
    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;

private:
    const Themes *m_themes;
};
