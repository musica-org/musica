// Media keys on systems without an implementation yet (macOS): nothing.
// macOS will use MPNowPlayingInfoCenter and MPRemoteCommandCenter.
#include "platform/MediaKeys.h"

struct MediaKeys::Private
{
};

MediaKeys::MediaKeys(Player *, QWindow *, QObject *parent) : QObject(parent) {}

MediaKeys::~MediaKeys() = default;
