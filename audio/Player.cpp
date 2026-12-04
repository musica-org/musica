#include "audio/Player.h"

#include "audio/AudioEngine.h"

#include <QAudioDevice>
#include <QDebug>
#include <QMediaDevices>
#include <QRandomGenerator>
#include <QSettings>
#include <QtMultimedia/qaudio.h> // QAudio (Qt 6.5+; an alias of QtAudio from 6.7)

#include <algorithm>
#include <numeric>

namespace {
QString key(const char *name) { return QStringLiteral("audio/") + QLatin1String(name); }
QString playbackKey(const char *name) { return QStringLiteral("playback/") + QLatin1String(name); }
}

Player::Player(QObject *parent) : QObject(parent), m_engine(new AudioEngine(this))
{
    m_positionTimer.setInterval(200);
    connect(&m_positionTimer, &QTimer::timeout, this, &Player::positionChanged);

    QSettings settings;
    if (settings.contains(key("volumeMax"))) {
        // Earlier versions saved a slider maximum and an absolute volume under it.
        const qreal max = qBound(0.1, settings.value(key("volumeMax")).toReal(), 1.0);
        settings.setValue(key("globalVolume"), max);
        settings.setValue(key("volume"), settings.value(key("volume"), max).toReal() / max);
        settings.remove(key("volumeMax"));
    }
    m_globalVolume = qBound(0.1, settings.value(key("globalVolume"), 1.0).toReal(), 1.0);
    m_volume = qBound(0.0, settings.value(key("volume"), 1.0).toReal(), 1.0);
    m_crossfade = settings.value(key("crossfade"), false).toBool();
    m_crossfadeSeconds = qBound(0.0, settings.value(key("crossfadeSeconds"), 2.0).toReal(), 5.0);
    m_outputDevice = settings.value(key("outputDevice")).toString();
    m_shuffle = settings.value(playbackKey("shuffle"), false).toBool();
    m_repeat = RepeatMode(qBound(int(RepeatOff), settings.value(playbackKey("repeat"), 0).toInt(), int(RepeatOne)));
    applyVolume();
    applyCrossfade();
    m_engine->setPreferredDevice(m_outputDevice.toUtf8());

    auto *devices = new QMediaDevices(this);
    connect(devices, &QMediaDevices::audioOutputsChanged, this, &Player::outputDevicesChanged);

    // The preloaded next song took over (gapless or crossfade).
    connect(m_engine, &AudioEngine::advanced, this, [this] {
        // Same rule updateNext() used to pick the song that just took over.
        if (m_repeat != RepeatOne)
            m_index = qMax(0, nextIndex());
        emit currentChanged();
        emit positionChanged();
        updateNext();
    });
    connect(this, &Player::queueChanged, this, &Player::updateNext);

    // Only reached when the next song couldn't be preloaded, or there is none.
    connect(m_engine, &AudioEngine::finished, this, [this] {
        const int next = m_repeat == RepeatOne ? m_index : nextIndex();
        if (next >= 0)
            playIndex(next);
        else
            stopAll();
    });
    connect(m_engine, &AudioEngine::errorOccurred, this,
            [](const QString &msg) { qWarning().noquote() << msg; });
}

bool Player::isPlaying() const
{
    return m_engine->isPlaying();
}

QString Player::title() const
{
    return hasTrack() ? m_queue.at(m_index).toMap().value(QStringLiteral("title")).toString() : QString();
}

QString Player::artist() const
{
    return hasTrack() ? m_queue.at(m_index).toMap().value(QStringLiteral("artist")).toString() : QString();
}

QString Player::album() const
{
    return hasTrack() ? m_queue.at(m_index).toMap().value(QStringLiteral("album")).toString() : QString();
}

QString Player::currentPath() const
{
    return hasTrack() ? m_queue.at(m_index).toMap().value(QStringLiteral("path")).toString() : QString();
}

qint64 Player::position() const
{
    return m_engine->positionMs();
}

qint64 Player::duration() const
{
    return m_engine->durationMs();
}

void Player::setVolume(qreal v)
{
    v = qBound(0.0, v, 1.0);
    if (qFuzzyCompare(v + 1, m_volume + 1))
        return;
    m_volume = v;
    QSettings().setValue(key("volume"), v);
    applyVolume();
    emit volumeChanged();
}

void Player::setGlobalVolume(qreal v)
{
    v = qBound(0.1, v, 1.0);
    if (qFuzzyCompare(v, m_globalVolume))
        return;
    m_globalVolume = v;
    QSettings().setValue(key("globalVolume"), v);
    applyVolume();
    emit volumeChanged();
}

void Player::applyVolume()
{
    // Sliders feel even on a logarithmic (perceptual) scale.
    m_engine->setVolume(QAudio::convertVolume(m_globalVolume * m_volume, QAudio::LogarithmicVolumeScale,
                                              QAudio::LinearVolumeScale));
}

void Player::setCrossfade(bool on)
{
    if (on == m_crossfade)
        return;
    m_crossfade = on;
    QSettings().setValue(key("crossfade"), on);
    applyCrossfade();
    emit crossfadeChanged();
}

void Player::setCrossfadeSeconds(qreal sec)
{
    sec = qBound(0.0, sec, 5.0);
    if (qFuzzyCompare(sec + 1, m_crossfadeSeconds + 1))
        return;
    m_crossfadeSeconds = sec;
    QSettings().setValue(key("crossfadeSeconds"), sec);
    applyCrossfade();
    emit crossfadeChanged();
}

void Player::applyCrossfade()
{
    // Off still means gapless: the next song is preloaded either way.
    m_engine->setCrossfadeMs(m_crossfade ? int(m_crossfadeSeconds * 1000) : 0);
}

QVariantList Player::outputDevices() const
{
    QVariantList list{QVariantMap{{QStringLiteral("id"), QString()},
                                  {QStringLiteral("name"), QStringLiteral("system default")}}};
    const QList<QAudioDevice> outputs = QMediaDevices::audioOutputs();
    for (const QAudioDevice &d : outputs)
        list.append(QVariantMap{{QStringLiteral("id"), QString::fromUtf8(d.id())},
                                {QStringLiteral("name"), d.description()}});
    return list;
}

void Player::setOutputDevice(const QString &id)
{
    if (id == m_outputDevice)
        return;
    m_outputDevice = id;
    QSettings().setValue(key("outputDevice"), id);
    m_engine->setPreferredDevice(id.toUtf8());
    emit outputDevicesChanged();
}

void Player::setShuffle(bool on)
{
    if (on == m_shuffle)
        return;
    m_shuffle = on;
    QSettings().setValue(playbackKey("shuffle"), on);
    if (hasTrack()) {
        if (on)
            shuffleQueue();
        else
            unshuffleQueue();
    }
    emit shuffleChanged();
}

void Player::setRepeat(RepeatMode mode)
{
    if (mode == m_repeat)
        return;
    m_repeat = mode;
    QSettings().setValue(playbackKey("repeat"), int(mode));
    updateNext(); // the preloaded song may change (wrap around, or the same song again)
    emit repeatChanged();
}

void Player::cycleRepeat()
{
    setRepeat(m_repeat == RepeatOff ? RepeatAll : m_repeat == RepeatAll ? RepeatOne : RepeatOff);
}

int Player::nextIndex(bool manual) const
{
    if (!hasTrack())
        return -1;
    if (m_index + 1 < m_queue.size())
        return m_index + 1;
    const bool wraps = m_repeat == RepeatAll || (manual && m_repeat == RepeatOne);
    return wraps ? 0 : -1;
}

void Player::updateNext()
{
    // m_index can briefly point past a queue that just shrank or was replaced.
    const int next = m_index >= m_queue.size() ? -1 : m_repeat == RepeatOne ? m_index : nextIndex();
    m_engine->setNext(next >= 0 ? m_queue.at(next).toMap().value(QStringLiteral("path")).toString()
                                : QString());
}

void Player::reorder(const QList<int> &perm, int newIndex)
{
    QVariantList queue;
    QList<int> order;
    queue.reserve(perm.size());
    order.reserve(perm.size());
    for (int i : perm) {
        queue.append(m_queue.at(i));
        order.append(m_order.at(i));
    }
    m_queue = queue;
    m_order = order;
    m_index = newIndex;
    emit queueChanged();
    emit currentChanged();
}

void Player::shuffleQueue()
{
    // The current song goes first, everything else (played or not) after it
    // in random order.
    QList<int> rest;
    for (int i = 0; i < m_queue.size(); ++i)
        if (i != m_index)
            rest.append(i);
    std::shuffle(rest.begin(), rest.end(), *QRandomGenerator::global());
    rest.prepend(m_index);
    reorder(rest, 0);
}

void Player::unshuffleQueue()
{
    QList<int> perm(m_queue.size());
    std::iota(perm.begin(), perm.end(), 0);
    std::stable_sort(perm.begin(), perm.end(), [this](int a, int b) { return m_order.at(a) < m_order.at(b); });
    reorder(perm, int(perm.indexOf(m_index)));
}

void Player::setQueue(const QVariantList &tracks, int start, bool autoplay)
{
    m_queue = tracks;
    m_order.resize(tracks.size());
    std::iota(m_order.begin(), m_order.end(), 0);
    const int size = int(tracks.size());
    if (m_shuffle) {
        m_index = start >= 0 ? qMin(start, size - 1) : QRandomGenerator::global()->bounded(size);
        shuffleQueue(); // emits queueChanged
    } else {
        m_index = -1; // the old index means nothing in the new queue
        emit queueChanged();
    }
    playIndex(m_shuffle ? 0 : qBound(0, start, size - 1), autoplay);
}

void Player::playTracks(const QVariantList &tracks, int startIndex)
{
    if (tracks.isEmpty())
        return;
    setQueue(tracks, startIndex, true);
}

void Player::playNext(const QVariantList &tracks)
{
    if (tracks.isEmpty())
        return;
    if (!hasTrack()) {
        startQueuePaused(tracks);
        return;
    }
    // Right after the current song, in play order and in the original order
    // (so they stay there when shuffle is turned off).
    const int n = int(tracks.size());
    const int cur = m_order.at(m_index);
    for (int &o : m_order)
        if (o > cur)
            o += n;
    for (int i = 0; i < n; ++i) {
        m_queue.insert(m_index + 1 + i, tracks.at(i));
        m_order.insert(m_index + 1 + i, cur + 1 + i);
    }
    emit queueChanged();
    emit queued(int(tracks.size()), true);
}

void Player::addToQueue(const QVariantList &tracks)
{
    if (tracks.isEmpty())
        return;
    if (!hasTrack()) {
        startQueuePaused(tracks);
        return;
    }
    // At the end, shuffled or not.
    const int last = *std::max_element(m_order.cbegin(), m_order.cend());
    for (int i = 0; i < tracks.size(); ++i)
        m_order.append(last + 1 + i);
    m_queue.append(tracks);
    emit queueChanged();
    emit queued(int(tracks.size()), false);
}

void Player::startQueuePaused(const QVariantList &tracks)
{
    // Nothing loaded: queue the tracks and load the first one, but don't start
    // playback by surprise. The play button starts it.
    setQueue(tracks, -1, false);
    emit queued(int(tracks.size()), false);
}

void Player::jumpTo(int index)
{
    if (index >= 0 && index < m_queue.size())
        playIndex(index);
}

void Player::removeAt(int index)
{
    if (index < 0 || index >= m_queue.size())
        return;
    m_queue.removeAt(index);
    m_order.removeAt(index);
    if (index < m_index) {
        --m_index;
        emit queueChanged();
        emit currentChanged();
    } else if (index == m_index) {
        // Removing the current song moves on to the one that took its place.
        const bool wasPlaying = m_engine->isPlaying();
        emit queueChanged();
        if (index < m_queue.size())
            playIndex(index, wasPlaying);
        else
            stopAll();
    } else {
        emit queueChanged();
    }
}

void Player::clearUpcoming()
{
    if (!hasTrack() || m_index + 1 >= m_queue.size())
        return;
    m_queue.erase(m_queue.begin() + m_index + 1, m_queue.end());
    m_order.erase(m_order.begin() + m_index + 1, m_order.end());
    emit queueChanged();
}

void Player::toggle()
{
    if (!hasTrack())
        return;
    if (m_engine->isPlaying()) {
        m_engine->pause();
        m_positionTimer.stop();
    } else {
        m_engine->play();
        m_positionTimer.start();
    }
    emit playingChanged();
}

void Player::next()
{
    const int next = nextIndex(true);
    if (next >= 0)
        playIndex(next, m_engine->isPlaying());
}

void Player::previous()
{
    if (!hasTrack())
        return;
    // Like most players: restart the track unless we're at its very beginning.
    // From the first song, repeat goes round to the last one.
    const bool wraps = m_repeat != RepeatOff && m_queue.size() > 1;
    if (m_engine->positionMs() > 3000 || (m_index == 0 && !wraps)) {
        m_engine->seek(0);
        emit positionChanged();
    } else {
        playIndex(m_index > 0 ? m_index - 1 : int(m_queue.size()) - 1, m_engine->isPlaying());
    }
}

void Player::seekFraction(qreal fraction)
{
    if (!hasTrack() || m_engine->durationMs() <= 0)
        return;
    m_engine->seek(qint64(qBound(0.0, fraction, 1.0) * m_engine->durationMs()));
    emit positionChanged();
}

void Player::seekBy(qint64 ms)
{
    if (!hasTrack())
        return;
    const qint64 target = m_engine->positionMs() + ms;
    if (m_engine->durationMs() > 0 && target >= m_engine->durationMs()) {
        next(); // skipping past the end moves on, like reaching it would
        return;
    }
    m_engine->seek(qMax<qint64>(0, target));
    emit positionChanged();
}

void Player::toggleMute()
{
    if (m_volume > 0) {
        m_unmutedVolume = m_volume;
        setVolume(0);
    } else {
        setVolume(m_unmutedVolume > 0 ? m_unmutedVolume : 0.5);
    }
}

void Player::playIndex(int index, bool autoplay)
{
    // Skip over files that fail to open.
    while (index < m_queue.size()) {
        const QString path = m_queue.at(index).toMap().value(QStringLiteral("path")).toString();
        if (m_engine->load(path)) {
            m_index = index;
            if (autoplay) {
                m_engine->play();
                m_positionTimer.start();
            } else {
                m_positionTimer.stop();
            }
            emit currentChanged();
            emit playingChanged();
            emit positionChanged();
            updateNext();
            return;
        }
        ++index;
    }
    stopAll();
}

void Player::stopAll()
{
    m_engine->stop();
    m_positionTimer.stop();
    m_index = -1;
    m_queue.clear();
    m_order.clear();
    emit queueChanged();
    emit currentChanged();
    emit playingChanged();
    emit positionChanged();
}
