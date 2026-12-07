// Media keys on Windows: the System Media Transport Controls (SMTC), tied to
// the main window. They get the keyboard's media keys and fill the media
// panel in the volume flyout and on the lock screen.
//
// The WinRT headers come first: Qt's `signals` / `slots` / `emit` keywords
// would clash with them.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Media.h>
#include <winrt/Windows.Storage.h>
#include <winrt/Windows.Storage.Streams.h>
#include <systemmediatransportcontrolsinterop.h>

#include "platform/MediaKeys.h"

#include "audio/Player.h"
#include "library/Database.h"

#include <QDir>
#include <QPointer>
#include <QSqlQuery>
#include <QWindow>

#include <atomic>

using namespace winrt::Windows::Media;
using winrt::Windows::Foundation::AsyncStatus;
using winrt::Windows::Foundation::IAsyncOperation;
using winrt::Windows::Storage::StorageFile;
using winrt::Windows::Storage::Streams::RandomAccessStreamReference;

namespace {

QString coverFor(const QString &path)
{
    QSqlQuery q(Database::open(QStringLiteral("main")));
    q.prepare(QStringLiteral("SELECT cover_path FROM tracks WHERE path = ?"));
    q.addBindValue(path);
    if (q.exec() && q.next())
        return q.value(0).toString();
    return {};
}

winrt::hstring toHString(const QString &s)
{
    return winrt::hstring(reinterpret_cast<const wchar_t *>(s.utf16()), uint32_t(s.size()));
}

} // namespace

struct MediaKeys::Private
{
    Player *player = nullptr;
    SystemMediaTransportControls smtc{nullptr};
    winrt::event_token buttonToken{};
    /// Bumped on every song change, so a cover that loads late for an
    /// earlier song is dropped. Shared with the loading callback, which runs
    /// on a WinRT thread and may outlive this object.
    std::shared_ptr<std::atomic<int>> generation = std::make_shared<std::atomic<int>>(0);

    void updateStatus()
    {
        smtc.PlaybackStatus(!player->hasTrack() ? MediaPlaybackStatus::Closed
                            : player->isPlaying() ? MediaPlaybackStatus::Playing
                                                  : MediaPlaybackStatus::Paused);
    }

    void updateSong()
    {
        const bool has = player->hasTrack();
        smtc.IsPlayEnabled(has);
        smtc.IsPauseEnabled(has);
        smtc.IsNextEnabled(has);
        smtc.IsPreviousEnabled(has);

        SystemMediaTransportControlsDisplayUpdater updater = smtc.DisplayUpdater();
        updater.ClearAll();
        const int gen = ++*generation;
        if (has) {
            updater.Type(MediaPlaybackType::Music);
            MusicDisplayProperties music = updater.MusicProperties();
            music.Title(toHString(player->title()));
            music.Artist(toHString(player->artist()));
            music.AlbumTitle(toHString(player->album()));
            loadCover(coverFor(player->currentPath()), gen);
        }
        updater.Update();
    }

    // StorageFile only opens asynchronously; the thumbnail is added when it
    // has, if the song is still the same.
    void loadCover(const QString &path, int gen)
    {
        if (path.isEmpty())
            return;
        try {
            IAsyncOperation<StorageFile> op = StorageFile::GetFileFromPathAsync(
                toHString(QDir::toNativeSeparators(path)));
            SystemMediaTransportControlsDisplayUpdater updater = smtc.DisplayUpdater();
            op.Completed([updater, gen, current = generation](const IAsyncOperation<StorageFile> &done, AsyncStatus status) {
                if (status != AsyncStatus::Completed || *current != gen)
                    return;
                try {
                    updater.Thumbnail(RandomAccessStreamReference::CreateFromFile(done.GetResults()));
                    updater.Update();
                } catch (const winrt::hresult_error &) {
                }
            });
        } catch (const winrt::hresult_error &) {
            // No cover then.
        }
    }
};

MediaKeys::MediaKeys(Player *player, QWindow *window, QObject *parent)
    : QObject(parent), d(std::make_unique<Private>())
{
    d->player = player;
    if (!window)
        return;
    try {
        auto interop = winrt::get_activation_factory<SystemMediaTransportControls,
                                                     ISystemMediaTransportControlsInterop>();
        winrt::check_hresult(interop->GetForWindow(
            reinterpret_cast<HWND>(window->winId()),
            winrt::guid_of<SystemMediaTransportControls>(), winrt::put_abi(d->smtc)));
    } catch (const winrt::hresult_error &) {
        d->smtc = nullptr; // no SMTC (e.g. Windows N without the media pack)
        return;
    }

    d->smtc.IsEnabled(true);
    // Buttons arrive on a WinRT thread: hand them to the Player's thread.
    QPointer<Player> target(player);
    d->buttonToken = d->smtc.ButtonPressed(
        [target](const SystemMediaTransportControls &,
                 const SystemMediaTransportControlsButtonPressedEventArgs &args) {
            const SystemMediaTransportControlsButton button = args.Button();
            QMetaObject::invokeMethod(target.data(), [target, button] {
                if (!target)
                    return;
                switch (button) {
                case SystemMediaTransportControlsButton::Play:
                    if (!target->isPlaying())
                        target->toggle();
                    break;
                case SystemMediaTransportControlsButton::Pause:
                case SystemMediaTransportControlsButton::Stop:
                    if (target->isPlaying())
                        target->toggle();
                    break;
                case SystemMediaTransportControlsButton::Next:
                    target->next();
                    break;
                case SystemMediaTransportControlsButton::Previous:
                    target->previous();
                    break;
                default:
                    break;
                }
            }, Qt::QueuedConnection);
        });

    connect(player, &Player::playingChanged, this, [this] { d->updateStatus(); });
    connect(player, &Player::currentChanged, this, [this] {
        d->updateSong();
        d->updateStatus();
    });
    d->updateSong();
    d->updateStatus();
}

MediaKeys::~MediaKeys()
{
    ++*d->generation; // drop a cover still loading
    if (d->smtc) {
        d->smtc.ButtonPressed(d->buttonToken);
        d->smtc.IsEnabled(false);
    }
}
