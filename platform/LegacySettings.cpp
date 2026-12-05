#include "platform/LegacySettings.h"

#include <QSettings>

#ifndef Q_OS_WIN
#include <QFile>
#include <QFileInfo>
#endif

namespace {

const QString kName = QStringLiteral("Musica");

#ifdef Q_OS_WIN
// Only Software itself is opened, which always exists.
const QString kSoftware = QStringLiteral("HKEY_CURRENT_USER\\Software");
#else
QString file()
{
    return QSettings(QSettings::NativeFormat, QSettings::UserScope, kName, kName).fileName();
}
#endif

} // namespace

namespace LegacySettings {

bool exist()
{
#ifdef Q_OS_WIN
    return QSettings(kSoftware, QSettings::NativeFormat).childGroups().contains(kName);
#else
    return QFileInfo::exists(file());
#endif
}

void remove()
{
#ifdef Q_OS_WIN
    QSettings(kSoftware, QSettings::NativeFormat).remove(kName);
#else
    QFile::remove(file());
#endif
}

} // namespace LegacySettings
