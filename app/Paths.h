#pragma once

#include <QSettings>
#include <QString>

/// Where Musica keeps its own files: per user, chosen by the OS, the same for
/// dev and installed builds.
///
/// | | Windows | Linux | macOS |
/// |---|---|---|---|
/// | data (library.db) | `%LOCALAPPDATA%\Musica` | `~/.local/share/Musica` | `~/Library/Application Support/Musica` |
/// | cache (covers) | `%LOCALAPPDATA%\Musica\cache` | `~/.cache/Musica` | `~/Library/Caches/Musica` |
/// | settings.ini | `%LOCALAPPDATA%\Musica` | `~/.config/Musica` | `~/Library/Preferences/Musica` |
///
/// (Linux honours `$XDG_DATA_HOME`, `$XDG_CACHE_HOME` and `$XDG_CONFIG_HOME`.)
///
/// A **portable** copy keeps everything in its own folder instead: when a
/// `portable.txt` file sits in the folder above the executable's (next to
/// `bin`, as in the Windows portable zip), data and settings.ini go in
/// `data` there, and the cache in `data/cache`.
/// The music itself (albums and playlists folders) is chosen in the app and
/// defaults to the OS Music folder; see Library.
namespace Paths {

/// Sets up the locations above and moves files from where earlier versions
/// kept them (`Musica/Musica` folders, the database in Windows' Roaming
/// profile, settings in the registry, `Musica.conf` or a plist). Call once,
/// right after the QGuiApplication is created and its application name set,
/// before anything reads settings or opens the database. A portable copy
/// moves nothing: those files belong to an installed Musica.
void init();

/// Whether this copy is portable (see above).
bool portable();

/// Folder for the library database. Created if missing.
QString dataDir();
/// Folder for caches that can be rebuilt (cover thumbnails). Created if missing.
QString cacheDir();
/// The settings file (INI format on every OS).
QString settingsFile();

} // namespace Paths

/// QSettings on Musica's settings file. Use it instead of a default-constructed
/// QSettings, which would look in the OS-native place under an unknown
/// organization (Musica sets none, so its folders aren't `Musica/Musica`).
class Settings : public QSettings
{
public:
    Settings() : QSettings(Paths::settingsFile(), QSettings::IniFormat) {}
};
