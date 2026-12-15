#pragma once

#include "audio/AudioEngine.h"

#include <QDateTime>
#include <QFileSystemWatcher>
#include <QHash>
#include <QJsonValue>
#include <QObject>
#include <QStringList>
#include <QTimer>
#include <QUrl>
#include <QVariantList>

#include <chrono>
#include <memory>
#include <vector>

struct lua_State;
class Library;
class Playlists;
namespace PluginsApi {
struct Effect;
}
class Player;
class QNetworkAccessManager;

/// Lua plugins (docs/steps/13-plugins.md, docs/plugins.md): each is a folder
/// in `<data dir>/plugins/` with a `plugin.json` manifest and a `main.lua`.
/// Built-in plugins come from `plugins/` in the repo, compiled into the app.
///
/// New plugins start off; the ones turned on are remembered
/// (`plugins/enabled`) and started with Musica. Each runs in its own
/// sandboxed Lua state on the main thread (set up in PluginsApi.cpp). A
/// plugin that errors, runs too long or uses too much memory is stopped and
/// turned off, and `crashed()` tells the UI. The folder is watched: plugins
/// added, changed or removed show up at once, and a changed plugin that is
/// on is restarted.
///
/// Plugins see the Player (events, control) and the Library (rescans), may
/// use the internet through one QNetworkAccessManager when they have the
/// `network` permission, and can show toasts.
class Plugins : public QObject
{
    Q_OBJECT
    /// Every plugin found, by name: `{ id, name, version, author,
    /// description, permissions, icon, builtIn, enabled, error }`. `error` is why it
    /// can't run (a bad manifest, a newer API) or the message it crashed
    /// with; `enabled` is whether it is on.
    Q_PROPERTY(QVariantList plugins READ plugins NOTIFY pluginsChanged)
    /// Where plugins go.
    Q_PROPERTY(QString folder READ folder CONSTANT)
    /// The running plugins' UI (musica.ui), by plugin id: `{ settings, panels }`.
    /// `settings` is a widget tree (or null), `panels` a list of `{ id, title,
    /// content }`. A widget is a map with its `type`, a `key` naming it in
    /// uiState, its properties, `children` (row, column), and callback ids
    /// (onClick, onChange) to pass to invoke(). Drawn by ui/PluginUi.qml.
    Q_PROPERTY(QVariantMap ui READ ui NOTIFY uiChanged)
    /// What musica.ui.update() and the user changed since, by plugin id, then
    /// widget key: properties that override the tree's.
    Q_PROPERTY(QVariantMap uiState READ uiState NOTIFY uiStateChanged)
    /// Every plugin panel, for the player bar's button: `{ key, plugin, name,
    /// id, title, content }` (`key` is "plugin/id", `name` the plugin's name).
    Q_PROPERTY(QVariantList panels READ panels NOTIFY uiChanged)

public:
    /// The plugin API version this Musica offers (`api` in plugin.json).
    static constexpr int kApiVersion = 1;

    Plugins(Player *player, Library *library, Playlists *playlists, QObject *parent = nullptr);
    ~Plugins() override;

    /// Starts the plugins that are on. Call once the UI is up, so a plugin
    /// that crashes at once still gets its popup.
    void start();

    QVariantList plugins() const;
    QString folder() const;
    QVariantMap ui() const;
    QVariantMap uiState() const;
    QVariantList panels() const;

    /// A widget's callback was triggered in the UI: `value` is the new value
    /// (toggle, slider, field, dropdown), the item's number (list) or nothing
    /// (button). Widgets tied to a setting save it first.
    Q_INVOKABLE void invoke(const QString &pluginId, int callback, const QVariant &value = {});

    /// Turns a plugin on (starting it) or off (stopping it).
    Q_INVOKABLE void setEnabled(const QString &id, bool enabled);
    /// Stops a plugin and moves its folder to the trash.
    Q_INVOKABLE void remove(const QString &id);
    /// Copies plugin folders into the plugins folder (dropped on
    /// Options › plugins). Each URL is a plugin folder (with a plugin.json),
    /// its plugin.json, a folder of plugin folders, or a zip of any of these
    /// (unpacked as Catalog::unpackFile() says). A plugin already there
    /// is replaced. Reports through installed() and failed().
    Q_INVOKABLE void install(const QList<QUrl> &urls);
    /// Looks at the folder again (it is watched, so rarely needed).
    Q_INVOKABLE void reload();
    /// Opens the plugins folder in the file manager.
    Q_INVOKABLE void openFolder();

    Player *player() const { return m_player; }
    Library *library() const { return m_library; }
    Playlists *playlists() const { return m_playlists; }
    QNetworkAccessManager *network();
    /// The current song as plugins see it: `{ path, title, artist, album,
    /// duration, cover }` (duration in ms, 0 when unknown); invalid when
    /// nothing is loaded.
    QVariant currentTrack() const;
    /// "playing", "paused" or "stopped" (nothing loaded).
    QString playbackState() const;
    /// One plugin. Public for PluginsApi.cpp, which runs its Lua state.
    struct Plugin
    {
        Plugins *host = nullptr;
        QString id;          ///< from plugin.json, or the folder name
        QString dir;         ///< its folder (":/…" for built-in plugins)
        /// Its effect.lua while it runs (PluginEffects.cpp); shared with the
        /// audio engine's decoder thread.
        std::shared_ptr<PluginsApi::Effect> effect;
        bool builtIn = false; ///< bundled with Musica (plugins/ in the repo): can't be removed
        QString name, version, author, description;
        QStringList permissions;
        QString icon;        ///< file URL of icon.png, or empty
        QString problem;     ///< why it can't run at all (manifest, API)
        QString crash;       ///< why it was stopped, until turned on again
        QString fingerprint; ///< its files' names, sizes and times

        lua_State *L = nullptr;
        bool failing = false;          ///< an error is being handled: call nothing
        bool timedOut = false;         ///< the call running now went past its deadline
        std::size_t memory = 0;        ///< bytes its Lua state uses
        std::chrono::steady_clock::time_point deadline; ///< for the call running now
        int depth = 0;                 ///< nested calls into it
        std::unique_ptr<QObject> context; ///< parent of its timers
        QHash<int, QTimer *> timers;   ///< by the id its Lua handles hold
        QHash<int, int> timerRefs;     ///< timer id → callback, in the registry
        int nextTimer = 1;
        int requests = 0;              ///< HTTP requests in flight

        // musica.ui
        struct Callback
        {
            int ref = -2;          ///< the Lua function in the registry (LUA_NOREF: none)
            bool change = false;   ///< an onChange: its value is kept in uiState
            QString key;           ///< the widget it belongs to
            QString owner;         ///< "settings" or "panel:<id>": what replacing frees it
            QString setting;       ///< a musica.settings key the widget is tied to
        };
        QVariant settingsUi;               ///< widget tree, or invalid
        QList<QVariantMap> panelsUi;       ///< { id, title, content }, in order
        QVariantMap uiState;               ///< widget key → overriding properties
        QHash<QString, QString> widgetIds; ///< a plugin-given id → its owner
        QHash<int, Callback> callbacks;
        int nextCallback = 1;
        int nextWidget = 1;
    };

    /// Shows `message` from `plugin` in the app's toast.
    void showToast(const Plugin &plugin, const QString &message);
    /// For PluginsApi.cpp, after it changed a plugin's UI or its state.
    void notifyUi(bool structure);

    /// Called by PluginsApi.cpp when `plugin` errors: it is stopped right
    /// after the current call returns, turned off, and crashed() is emitted.
    void fail(Plugin &plugin, const QString &message);
    /// Gives the audio engine the running plugins' effects, in plugin order.
    void updateEffects();
    /// From the decoder thread (queued): `effect` of plugin `id` errored or
    /// couldn't keep up. Fails the plugin if that effect is still its own.
    void effectFailed(const QString &id, const PluginsApi::Effect *effect, const QString &message);

signals:
    void pluginsChanged();
    /// A plugin was stopped by an error (Figma: the "oops!" popup).
    void crashed(const QString &name, const QString &message);
    void installed(const QString &name);
    void failed(const QString &message);
    /// A plugin's message for the toast (musica.ui.toast), with its name.
    void toast(const QString &message);
    void uiChanged();
    void uiStateChanged();

private:
    void scan();
    /// Copies the plugin folders `sources` into the plugins folder, replacing
    /// older copies; reports through installed() and failed().
    void add(const QStringList &sources);
    /// Unpacks the zips put in the plugins folder, then moves them to the
    /// trash; one that can't be unpacked is told of once.
    void unpackZips();
    void startPlugin(Plugin &p);
    void stopPlugin(Plugin &p);
    Plugin *find(const QString &id);
    void saveEnabled();
    void watch();
    /// Sends `event` with `args` to every running plugin.
    void emitAll(const char *event, const QVariantList &args = {});
    void onCurrentChanged();
    void onPlayingChanged();

    std::vector<std::unique_ptr<Plugin>> m_plugins;
    QStringList m_enabled;
    bool m_started = false;
    QFileSystemWatcher m_watcher;
    QTimer m_rescan; ///< waits for changes to settle
    QStringList m_badZips; ///< zips in the folder that couldn't be unpacked, with their size and time

    Player *m_player;
    Library *m_library;
    Playlists *m_playlists;
    QNetworkAccessManager *m_network = nullptr; ///< made on first use
    QTimer m_position;     ///< the "position" event, once a second while playing
    QString m_lastTrack;   ///< what the last "track" event was about
    QString m_lastState;   ///< the last "state" event
};

/// The Lua side of Plugins, in PluginsApi.cpp.
namespace PluginsApi {

/// Creates the plugin's sandboxed Lua state with the `musica` API and runs
/// its main.lua. On an error, Plugins::fail() has been called and false is
/// returned.
bool start(Plugins::Plugin &p);
/// Runs its `shutdown` handlers (when `graceful`), then closes its state,
/// timers and HTTP requests.
void stop(Plugins::Plugin &p, bool graceful);
/// Calls the plugin's handlers for `event` (see musica.on) with `args`.
void emitEvent(Plugins::Plugin &p, const char *event, const QVariantList &args);
/// URL for a file in a plugin's folder: file:// for the user's, qrc: for
/// built-in ones.
QString fileUrl(const QString &path);
/// Starts the plugin's effect.lua in a Lua state of its own (it will run on
/// the decoder thread). Null and `error` set when it fails.
std::shared_ptr<Effect> startEffect(const Plugins::Plugin &p, QString *error);
/// Sets a parameter the effect sees in `params` (musica.audio.set); an
/// invalid value removes it. Any thread.
void setEffectParam(Effect &effect, const QString &key, const QVariant &value);
QVariant effectParam(Effect &effect, const QString &key);
/// The effect as the audio engine runs it.
AudioEngine::Effect effectFunction(const std::shared_ptr<Effect> &effect);
/// Calls the Lua function kept as registry `ref`, with `value` unless invalid.
void callback(Plugins::Plugin &p, int ref, const QVariant &value);
/// A plugin's saved setting (musica.settings), undefined when unset.
QJsonValue loadSetting(const QString &pluginId, const QString &key);
/// Saves a setting; an undefined or null value deletes it.
void saveSetting(const QString &pluginId, const QString &key, const QJsonValue &value);

} // namespace PluginsApi
