#pragma once

#include <QAbstractListModel>
#include <QList>

struct AlbumEntry
{
    QString key;
    QString title;
    QString artist;
    QString coverPath;
    int trackCount = 0;
    bool isSingle = false;
};

class AlbumModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
public:
    enum Role { KeyRole = Qt::UserRole + 1, TitleRole, ArtistRole, CoverRole, TrackCountRole, IsSingleRole };

    /// Whether a release is a single rather than an album, from what its tracks
    /// say, in this order:
    /// 1. no album tag: a single;
    /// 2. a release-type tag (MusicBrainz): "single" or not;
    /// 3. more than one track in the library, or a track total above one: an album;
    /// 4. one song titled like its album: a single (how stores tag singles);
    /// 5. otherwise an album you only have one song of.
    /// A lone title track ("Shed" from Shed) without tags 2 and 3 can't be told
    /// apart from a single; it shows the same either way, labelled "single".
    static bool isSingle(const QString &album, int trackCount, const QString &firstTrackTitle,
                         int trackTotal, const QString &releaseType);

    using QAbstractListModel::QAbstractListModel;

    const QList<AlbumEntry> &entries() const { return m_albums; }

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void reload(); ///< re-query from the main-thread DB connection

signals:
    void countChanged();

private:
    QList<AlbumEntry> m_albums;
};
