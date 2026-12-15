#include "app/Catalog.h"

#include "app/Paths.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QVersionNumber>

#include <miniz.h>

#include <algorithm>

namespace {

// The same limits as the catalogs' tools/check.py.
qint64 maxDownload(const QString &kind)
{
    return (kind == QLatin1String("plugins") ? 5 : 20) * 1024 * 1024;
}
constexpr qint64 kMaxIndex = 5 * 1024 * 1024;
constexpr int kMaxFiles = 2000;
constexpr int kTimeout = 60 * 1000;
constexpr int kRefreshEvery = 30 * 60 * 1000; // autoRefresh

const QRegularExpression kId(QStringLiteral("^[A-Za-z0-9._-]{1,64}$"));

QNetworkRequest request(const QUrl &url)
{
    QNetworkRequest r(url);
    r.setTransferTimeout(kTimeout);
    r.setHeader(QNetworkRequest::UserAgentHeader,
                QStringLiteral("Musica/%1").arg(QCoreApplication::applicationVersion()));
    return r;
}

// A name from the zip that stays inside the folder it's unpacked in.
bool safeName(const QString &name)
{
    if (name.isEmpty() || name.startsWith(QLatin1Char('/')) || name.contains(QLatin1Char(':')))
        return false;
    const QStringList parts = name.split(QLatin1Char('/'));
    return !parts.contains(QStringLiteral("..")) && !parts.contains(QStringLiteral("."));
}

} // namespace

Catalog::Catalog(const QString &kind, const QString &folder, QObject *parent)
    : QObject(parent), m_kind(kind), m_folder(folder),
      m_indexUrl(QStringLiteral("https://musica-org.github.io/%1/index.json").arg(kind))
{
    m_timer.setInterval(kRefreshEvery);
    connect(&m_timer, &QTimer::timeout, this, &Catalog::refresh);
}

void Catalog::setAutoRefresh(bool on)
{
    if (on == m_timer.isActive())
        return;
    if (on) {
        m_timer.start();
        refresh();
    } else {
        m_timer.stop();
    }
    emit autoRefreshChanged();
}

QNetworkAccessManager *Catalog::network()
{
    if (!m_network)
        m_network = new QNetworkAccessManager(this);
    return m_network;
}

void Catalog::setStatus(const QString &status, const QString &error)
{
    m_status = status;
    m_error = error;
    emit statusChanged();
}

void Catalog::refresh()
{
    if (m_index)
        return;
    if (m_timer.isActive())
        m_timer.start(); // the next one is 30 minutes from this one
    if (m_indexData.isEmpty())
        setStatus(QStringLiteral("loading"));
    m_index = network()->get(request(QUrl(m_indexUrl)));
    connect(m_index, &QNetworkReply::downloadProgress, m_index, [reply = m_index](qint64 received, qint64) {
        if (received > kMaxIndex)
            reply->abort();
    });
    connect(m_index, &QNetworkReply::finished, this, [this, reply = m_index] {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            qWarning().noquote() << "Catalog" << m_indexUrl << "couldn't be fetched:" << reply->errorString();
            if (m_indexData.isEmpty())
                setStatus(QStringLiteral("failed"), reply->errorString());
            return;
        }
        readIndex(reply->readAll());
    });
}

void Catalog::readIndex(const QByteArray &data)
{
    if (data == m_indexData)
        return; // nothing new: leave the list on screen alone
    const QJsonObject index = QJsonDocument::fromJson(data).object();
    if (index.value(QStringLiteral("format")).toInt() != 1
        || index.value(QStringLiteral("kind")).toString() != m_kind) {
        if (m_indexData.isEmpty())
            setStatus(QStringLiteral("failed"), tr("the catalog isn't in a format this version of Musica can read."));
        return;
    }
    m_indexData = data;
    m_entries.clear();
    for (const QJsonValue &value : index.value(QStringLiteral("entries")).toArray()) {
        const QVariantMap entry = value.toObject().toVariantMap();
        // The catalog's CI checks the entries; these are the ones Musica
        // relies on to install them safely.
        if (!kId.match(entry.value(QStringLiteral("id")).toString()).hasMatch()
            || !entry.value(QStringLiteral("download")).toString().startsWith(QLatin1String("https://"))
            || entry.value(QStringLiteral("sha256")).toString().size() != 64)
            continue;
        m_entries.append(entry);
    }
    std::sort(m_entries.begin(), m_entries.end(), [](const QVariant &a, const QVariant &b) {
        return a.toMap().value(QStringLiteral("name")).toString().compare(
                   b.toMap().value(QStringLiteral("name")).toString(), Qt::CaseInsensitive) < 0;
    });
    updateInstalled();
    setStatus(QStringLiteral("ready"));
    tellUpdates();
}

void Catalog::tellUpdates()
{
    Settings settings;
    int count = 0;
    for (const QVariant &value : std::as_const(m_entries)) {
        const QVariantMap entry = value.toMap();
        if (!entry.value(QStringLiteral("update")).toBool() || !entry.value(QStringLiteral("compatible")).toBool())
            continue;
        const QString key = QStringLiteral("catalog/told-%1/%2").arg(m_kind, entry.value(QStringLiteral("id")).toString());
        const QString version = entry.value(QStringLiteral("version")).toString();
        if (settings.value(key).toString() == version)
            continue;
        settings.setValue(key, version);
        ++count;
    }
    if (count > 0)
        emit updatesFound(count);
}

void Catalog::updateInstalled()
{
    const Settings settings;
    const QVersionNumber app = QVersionNumber::fromString(QCoreApplication::applicationVersion());
    m_updates = 0;
    for (QVariant &value : m_entries) {
        QVariantMap entry = value.toMap();
        const QString id = entry.value(QStringLiteral("id")).toString();
        const bool installed = QFileInfo::exists(m_folder + QLatin1Char('/') + id)
                               || (m_kind == QLatin1String("themes")
                                   && QFileInfo::exists(m_folder + QLatin1Char('/') + id + QStringLiteral(".json")));
        const QString key = QStringLiteral("catalog/%1/%2").arg(m_kind, id);
        const bool fromCatalog = installed && settings.contains(key);
        const QString installedVersion = fromCatalog ? settings.value(key).toString() : QString();
        entry.insert(QStringLiteral("installed"), installed);
        entry.insert(QStringLiteral("fromCatalog"), fromCatalog);
        entry.insert(QStringLiteral("installedVersion"), installedVersion);
        entry.insert(QStringLiteral("update"),
                     fromCatalog && QVersionNumber::fromString(entry.value(QStringLiteral("version")).toString())
                                        > QVersionNumber::fromString(installedVersion));
        entry.insert(QStringLiteral("compatible"),
                     QVersionNumber::fromString(entry.value(QStringLiteral("musica")).toString()) <= app);
        if (entry.value(QStringLiteral("update")).toBool() && entry.value(QStringLiteral("compatible")).toBool())
            ++m_updates;
        value = entry;
    }
    emit entriesChanged();
}

bool Catalog::remove(const QString &id)
{
    const QVariantMap e = entry(id);
    if (!e.value(QStringLiteral("fromCatalog")).toBool() || m_queue.contains(id))
        return false;
    const QString file = m_folder + QLatin1Char('/') + id + QStringLiteral(".json");
    const QString dir = m_folder + QLatin1Char('/') + id;
    const bool ok = (!QFileInfo(dir).isDir() || QDir(dir).removeRecursively())
                    && (!QFileInfo(file).isFile() || QFile::remove(file));
    if (!ok) {
        qWarning().noquote() << "Catalog: couldn't remove" << m_kind << id;
        return false;
    }
    Settings().remove(QStringLiteral("catalog/%1/%2").arg(m_kind, id));
    updateInstalled();
    emit removed(id);
    return true;
}

QVariantMap Catalog::entry(const QString &id) const
{
    for (const QVariant &value : m_entries)
        if (value.toMap().value(QStringLiteral("id")).toString() == id)
            return value.toMap();
    return {};
}

void Catalog::install(const QString &id)
{
    const QVariantMap e = entry(id);
    if (e.isEmpty() || m_queue.contains(id))
        return;
    if (!e.value(QStringLiteral("compatible")).toBool()) {
        emit installFailed(id, tr("it needs Musica %1 or newer.").arg(e.value(QStringLiteral("musica")).toString()));
        return;
    }
    m_queue.append(id);
    emit installingChanged();
    if (m_queue.size() == 1)
        next();
}

void Catalog::next()
{
    if (m_queue.isEmpty())
        return;
    const QVariantMap e = entry(m_queue.first());
    const qint64 max = maxDownload(m_kind);
    m_download = network()->get(request(QUrl(e.value(QStringLiteral("download")).toString())));
    connect(m_download, &QNetworkReply::downloadProgress, m_download,
            [reply = m_download, max](qint64 received, qint64 total) {
                if (received > max || total > max) {
                    reply->setProperty("tooBig", true);
                    reply->abort();
                }
            });
    connect(m_download, &QNetworkReply::finished, this, [this, e, max, reply = m_download] {
        reply->deleteLater();
        const QByteArray zip = reply->readAll();
        if (reply->error() != QNetworkReply::NoError || zip.size() > max) {
            const QString why = reply->property("tooBig").toBool() || zip.size() > max
                                    ? tr("the download is over %1 MB.").arg(max / (1024 * 1024))
                                    : reply->errorString();
            emit installFailed(e.value(QStringLiteral("id")).toString(), why);
        } else {
            finishInstall(e, zip);
        }
        m_queue.removeFirst();
        emit installingChanged();
        next();
    });
}

void Catalog::finishInstall(const QVariantMap &entry, const QByteArray &zip)
{
    const QString id = entry.value(QStringLiteral("id")).toString();
    const auto fail = [&](const QString &why) {
        qWarning().noquote() << "Catalog: couldn't install" << m_kind << id << "-" << why;
        emit installFailed(id, why);
    };

    // The checksum pins the zip the catalog reviewed.
    if (QCryptographicHash::hash(zip, QCryptographicHash::Sha256).toHex()
        != entry.value(QStringLiteral("sha256")).toString().toLatin1()) {
        fail(tr("the download isn't the one the catalog lists: it may have changed since it was checked."));
        return;
    }

    // Unpacked next to the folder (same disk, so moving it in is a rename),
    // then moved in place of any older copy.
    QDir staging(Paths::dataDir() + QStringLiteral("/catalog-download"));
    staging.removeRecursively();
    if (!QDir().mkpath(staging.path())) {
        fail(tr("couldn't make the folder %1.").arg(QDir::toNativeSeparators(staging.path())));
        return;
    }
    if (const QString why = unpack(entry, zip, staging.path()); !why.isEmpty()) {
        staging.removeRecursively();
        fail(why);
        return;
    }
    const bool single = QFileInfo::exists(staging.filePath(id + QStringLiteral(".json")));
    const QString name = single ? id + QStringLiteral(".json") : id;
    QDir().mkpath(m_folder);
    const QString target = m_folder + QLatin1Char('/') + name;
    // The older copy, as a file or a folder (a theme can change from one to the other).
    for (const QString &old : {m_folder + QLatin1Char('/') + id, m_folder + QLatin1Char('/') + id + QStringLiteral(".json")}) {
        const QFileInfo info(old);
        if ((info.isDir() && !QDir(old).removeRecursively()) || (info.isFile() && !QFile::remove(old))) {
            staging.removeRecursively();
            fail(tr("couldn't replace the copy already in %1: is it open somewhere?").arg(QDir::toNativeSeparators(m_folder)));
            return;
        }
    }
    if (!QDir().rename(staging.filePath(name), target)) {
        staging.removeRecursively();
        fail(tr("couldn't move it into %1.").arg(QDir::toNativeSeparators(m_folder)));
        return;
    }
    staging.removeRecursively();
    Settings().setValue(QStringLiteral("catalog/%1/%2").arg(m_kind, id), entry.value(QStringLiteral("version")));

    // A theme extending another catalog theme: install that too.
    if (m_kind == QLatin1String("themes")) {
        QFile file(single ? target : target + QStringLiteral("/theme.json"));
        if (file.open(QIODevice::ReadOnly)) {
            const QString base = QJsonDocument::fromJson(file.readAll()).object().value(QStringLiteral("extends")).toString();
            if (!base.isEmpty() && !this->entry(base).isEmpty()
                && !QFileInfo::exists(m_folder + QLatin1Char('/') + base)
                && !QFileInfo::exists(m_folder + QLatin1Char('/') + base + QStringLiteral(".json")))
                install(base);
        }
    }
    updateInstalled();
    emit installed(id);
}

QString Catalog::readZip(const QString &kind, const QByteArray &zip, Files &files)
{
    const QString bad = tr("the download isn't a zip Musica can install.");
    mz_zip_archive archive{};
    if (!mz_zip_reader_init_mem(&archive, zip.constData(), static_cast<size_t>(zip.size()), 0))
        return bad;

    // Every file's name and data, checked before anything is written.
    qint64 total = 0;
    const qint64 maxTotal = 4 * maxDownload(kind);
    QString why;
    const mz_uint count = mz_zip_reader_get_num_files(&archive);
    if (count > kMaxFiles)
        why = tr("the download holds over %1 files.").arg(kMaxFiles);
    for (mz_uint i = 0; why.isEmpty() && i < count; ++i) {
        mz_zip_archive_file_stat stat;
        if (!mz_zip_reader_file_stat(&archive, i, &stat)) {
            why = bad;
            break;
        }
        const QString name = QString::fromUtf8(stat.m_filename).replace(QLatin1Char('\\'), QLatin1Char('/'));
        if (!safeName(name.endsWith(QLatin1Char('/')) ? name.chopped(1) : name)) {
            why = tr("the download has a file that would land outside its folder: %1").arg(name);
            break;
        }
        if (((stat.m_external_attr >> 16) & 0170000) == 0120000) {
            why = tr("the download has a link in it: %1").arg(name);
            break;
        }
        if (stat.m_is_encrypted || !stat.m_is_supported) {
            why = bad;
            break;
        }
        if (stat.m_is_directory)
            continue;
        total += static_cast<qint64>(stat.m_uncomp_size);
        if (total > maxTotal) {
            why = tr("the download unpacks to over %1 MB.").arg(maxTotal / (1024 * 1024));
            break;
        }
        size_t size = 0;
        void *data = mz_zip_reader_extract_to_heap(&archive, i, &size, 0);
        if (!data) {
            why = bad;
            break;
        }
        files.append({name, QByteArray(static_cast<const char *>(data), static_cast<qsizetype>(size))});
        mz_free(data);
    }
    mz_zip_reader_end(&archive);
    return why;
}

QString Catalog::writeFiles(const Files &files, const QString &dir)
{
    const QDir root(dir);
    for (const auto &[name, data] : files) {
        const QString path = root.filePath(name);
        QDir().mkpath(QFileInfo(path).path());
        QFile out(path);
        if (!out.open(QIODevice::WriteOnly) || out.write(data) != data.size())
            return tr("couldn't write %1: %2").arg(QDir::toNativeSeparators(path), out.errorString());
    }
    return {};
}

QString Catalog::unpack(const QVariantMap &entry, const QByteArray &zip, const QString &staging) const
{
    const QString id = entry.value(QStringLiteral("id")).toString();
    Files files;
    if (const QString why = readZip(m_kind, zip, files); !why.isEmpty())
        return why;

    // Laid out as it's installed: a theme's file alone, or one folder named
    // after the id (a theme's with theme.json, a plugin's with plugin.json
    // and main.lua).
    QStringList names;
    for (const auto &[name, data] : files)
        names.append(name);
    const QString folder = id + QLatin1Char('/');
    const bool inFolder = !names.isEmpty()
                          && std::all_of(names.cbegin(), names.cend(), [&](const QString &n) { return n.startsWith(folder); });
    bool laidOut = false;
    if (m_kind == QLatin1String("themes"))
        laidOut = names == QStringList{id + QStringLiteral(".json")}
                  || (inFolder && names.contains(folder + QStringLiteral("theme.json")));
    else
        laidOut = inFolder && names.contains(folder + QStringLiteral("plugin.json"))
                  && names.contains(folder + QStringLiteral("main.lua"));
    if (!laidOut)
        return tr("the download isn't a zip Musica can install.");
    return writeFiles(files, staging);
}

QString Catalog::unpackFile(const QString &kind, const QString &zipFile, const QString &dir)
{
    QFile file(zipFile);
    if (file.size() > maxDownload(kind))
        return tr("the zip is over %1 MB.").arg(maxDownload(kind) / (1024 * 1024));
    if (!file.open(QIODevice::ReadOnly))
        return tr("couldn't read %1: %2").arg(QDir::toNativeSeparators(zipFile), file.errorString());
    Files files;
    if (const QString why = readZip(kind, file.readAll(), files); !why.isEmpty())
        return why;
    if (files.isEmpty())
        return tr("the zip is empty.");

    // What marks one theme's or plugin's folder.
    const QString manifest = kind == QLatin1String("themes") ? QStringLiteral("theme.json") : QStringLiteral("plugin.json");
    const auto top = [](const QString &name) { return name.section(QLatin1Char('/'), 0, 0); };
    const auto atTop = [&](const QString &n) {
        return std::any_of(files.cbegin(), files.cend(), [&](const auto &f) { return f.first == n; });
    };
    // One folder around everything, that isn't itself a theme or plugin
    // (official-plugins-master/sleep-timer/…): left out.
    const QString first = top(files.first().first);
    const bool wrapped = std::all_of(files.cbegin(), files.cend(), [&](const auto &f) {
        return f.first.contains(QLatin1Char('/')) && top(f.first) == first;
    });
    if (wrapped && !atTop(first + QLatin1Char('/') + manifest)) {
        for (auto &f : files)
            f.first = f.first.section(QLatin1Char('/'), 1);
    }
    // One theme's or plugin's own files: their folder is named after the zip.
    if (atTop(manifest)) {
        const QString name = QFileInfo(zipFile).completeBaseName();
        if (!safeName(name))
            return tr("the zip's name can't be a folder's name.");
        for (auto &f : files)
            f.first = name + QLatin1Char('/') + f.first;
    }
    return writeFiles(files, dir);
}
