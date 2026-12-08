#pragma once

#include <QByteArray>
#include <QHash>
#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QVariantList>

class QNetworkAccessManager;
class QNetworkReply;

/// A catalog of things to download: themes (`musica-org/themes`) or plugins
/// (`musica-org/plugins`), each published as an `index.json` on GitHub Pages.
///
/// The index is fetched only when asked (refresh(), when the browse page
/// opens), never in the background. install() downloads an entry's zip,
/// checks it against the entry's sha256, unpacks it safely (nothing outside
/// its folder, no links, size limits) and moves it into the themes or plugins
/// folder, replacing an older copy; the folder's own watcher then picks it up.
/// Installed versions are remembered in the settings
/// (`catalog/<kind>/<id>`), to tell when an update is out.
class Catalog : public QObject
{
    Q_OBJECT
    /// The entries, sorted by name, as in the index (`id`, `name`, `author`,
    /// `description`, `version`, `license`, `homepage`, `screenshot`, …),
    /// plus: `installed` (something of that id is in the folder),
    /// `fromCatalog` (and it came from here), `installedVersion`, `update`
    /// (a newer version is listed), `compatible` (this Musica is new enough).
    Q_PROPERTY(QVariantList entries READ entries NOTIFY entriesChanged)
    /// "": not fetched yet; "loading"; "ready"; "failed" (see error).
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    /// Why the index couldn't be fetched, for the UI.
    Q_PROPERTY(QString error READ error NOTIFY statusChanged)
    /// The ids being installed, the one downloading first.
    Q_PROPERTY(QStringList installing READ installing NOTIFY installingChanged)

public:
    /// `kind`: "themes" or "plugins", the catalog's name and what its zips
    /// hold; `folder`: where they are installed.
    Catalog(const QString &kind, const QString &folder, QObject *parent = nullptr);

    QVariantList entries() const { return m_entries; }
    QString status() const { return m_status; }
    QString error() const { return m_error; }
    QStringList installing() const { return m_queue; }

    /// Fetches the index again.
    Q_INVOKABLE void refresh();
    /// Downloads and installs entry `id` (and, for a theme, the catalog theme
    /// it extends when that isn't installed). One at a time: others wait.
    Q_INVOKABLE void install(const QString &id);
    /// Deletes entry `id`'s copy from the folder (only one installed from
    /// here); false if it couldn't be.
    Q_INVOKABLE bool remove(const QString &id);
    /// Looks at the folder again for what is installed (call when it changes).
    Q_INVOKABLE void updateInstalled();

signals:
    void entriesChanged();
    void statusChanged();
    void installingChanged();
    /// `id` is in the folder now.
    void installed(const QString &id);
    /// `id` was removed from the folder.
    void removed(const QString &id);
    /// `id` couldn't be installed; `error` says why, for the UI.
    void installFailed(const QString &id, const QString &error);

private:
    void setStatus(const QString &status, const QString &error = {});
    void readIndex(const QByteArray &data);
    void next();
    void finishInstall(const QVariantMap &entry, const QByteArray &zip);
    /// Unpacks `zip` into `staging` after checking it; "" or why it can't be.
    QString unpack(const QVariantMap &entry, const QByteArray &zip, const QString &staging) const;
    QVariantMap entry(const QString &id) const;
    QNetworkAccessManager *network();

    QString m_kind;
    QString m_folder;
    QString m_indexUrl;
    QVariantList m_entries;
    QString m_status;
    QString m_error;
    QStringList m_queue;
    QPointer<QNetworkReply> m_index;    ///< fetching the index
    QPointer<QNetworkReply> m_download; ///< downloading m_queue's first zip
    QNetworkAccessManager *m_network = nullptr;
};
