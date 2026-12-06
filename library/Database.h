#pragma once

#include <QSqlDatabase>
#include <QString>

#include <cmath>

/// SQLite library storage. Each thread must use its own named connection.
namespace Database {

QString path();

/// Opens (or returns the already open) connection `name` and makes sure the schema exists.
QSqlDatabase open(const QString &connectionName);

/// tracks.loudness for a song that couldn't be measured (silent, too short,
/// undecodable), so it isn't tried again on every start. NULL = not measured yet.
constexpr double kUnmeasurable = -1000.0;

/// A song's measured loudness, and its album's (NaN = not known).
struct StoredLoudness
{
    double trackLufs = NAN;
    double trackPeak = NAN;
    /// All the album's songs together; NaN until every one is measured.
    double albumLufs = NAN;
    double albumPeak = NAN;
};

/// Looks `path` up. Safe from any thread (uses a connection of its own).
StoredLoudness loudness(const QString &path);

} // namespace Database
