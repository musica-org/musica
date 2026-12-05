#pragma once

/// Settings from before settings.ini: Qt's OS-native store under organization
/// and application "Musica" (the registry key `HKCU\Software\Musica` on
/// Windows, `~/.config/Musica/Musica.conf` on Linux, a plist on macOS).
/// Used once by Paths::init() to move them into settings.ini.
namespace LegacySettings {

/// Whether they exist. Unlike opening them with QSettings, this creates nothing
/// (on Windows, opening the registry key would create it).
bool exist();

/// Deletes them: the file, or on Windows the whole `Software\Musica` key.
void remove();

} // namespace LegacySettings
