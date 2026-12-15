import QtCore
import QtQuick
import Qt.labs.platform as Platform
import Musica.Core

// Main window. Pages: "library" (Figma Desktop - 1/3/24) and "options" (Desktop - 12…19).
Window {
    id: window

    width: Math.min(Theme.get("Main.window.width", 1440), Screen.desktopAvailableWidth * 0.9)
    height: Math.min(Theme.get("Main.window.height", 1024), Screen.desktopAvailableHeight * 0.9)
    minimumWidth: Theme.get("Main.window.minimumWidth", 900)
    minimumHeight: Theme.get("Main.window.minimumHeight", 600)
    visible: true
    title: "Musica"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint

    // Win+Up on the frameless window makes Windows maximize it, but Qt reports
    // that as FullScreen (only showMaximized() gives Maximized): count both.
    readonly property bool maximized: visibility === Window.Maximized
                                      || visibility === Window.FullScreen
    // "setup" (first run) | "library" | "album" | "playlist" | "options"
    property string page: appSettings.setupDone ? "library" : "setup"
    property bool queueOpen: false
    // The open plugin panel ("plugin/id", see Plugins.panels), or "". It and
    // the queue share the right edge: opening one closes the other.
    property string pluginPanel: ""
    readonly property var currentPluginPanel: Plugins.panels.find(p => p.key === pluginPanel) || null
    onQueueOpenChanged: if (queueOpen) pluginPanel = ""
    onPluginPanelChanged: if (pluginPanel !== "") queueOpen = false
    // Something on the right edge, which the album and playlist pages leave room for.
    readonly property var sidePanel: queuePanel.open ? queuePanel : pluginPanelView.open ? pluginPanelView : null

    function openAlbum(key) {
        albumPage.albumKey = key
        window.page = "album"
    }

    function openPlaylist(path) {
        playlistPage.playlistPath = path
        window.page = "playlist"
    }

    // Asks for a name, creates the playlist and opens it.
    function newPlaylist() {
        newPlaylistPopup.ask("")
    }

    function openOptions(tab) {
        optionsPage.currentTab = tab
        window.page = "options"
    }

    // A catalog's page: everything in it, or only what has an update.
    function openCatalog(catalogPage, updates) {
        catalogPage.filter = updates ? 2 : 0
        window.page = "catalog/" + catalogPage.kind
    }

    Settings {
        id: appSettings
        location: musicaSettingsFile   // app/Paths.h, set in main.cpp
        category: "ui"
        // New keys go last: while loading, a key missing from the file makes
        // Settings save every property's current value, and the ones declared
        // after it haven't been read yet, so their defaults would overwrite them.
        property int startupTab: 0     // 0 = albums, 1 = playlists
        property int libraryView: 0    // 0 = grid, 1 = list
        property int playlistView: 0   // 0 = grid, 1 = list
        property bool closeToTray: false // the close button hides the window instead of quitting
        property bool setupDone: false   // first-run setup finished or declined (main.cpp sets it for older installs)
        property string language: ""     // UI language code (musica_<code>.ts); empty follows the system (main.cpp reads it at startup)
        onLanguageChanged: Qt.uiLanguage = language
        property bool checkUpdates: true // look for theme and plugin updates in the background
    }

    property bool settingsRead: false // appSettings has the file's values, not the defaults
    Component.onCompleted: {
        titleBar.currentTab = appSettings.startupTab
        settingsRead = true
    }

    // The catalogs, looked at in the background for updates (options › updates).
    readonly property bool checkUpdates: settingsRead && appSettings.setupDone && appSettings.checkUpdates
    Binding { target: ThemeCatalog; property: "autoRefresh"; value: window.checkUpdates }
    Binding { target: PluginCatalog; property: "autoRefresh"; value: window.checkUpdates }

    // Close to tray (options › general): music keeps playing with the window
    // hidden, and the tray icon brings it back. Without a tray (some Linux
    // desktops have none) the window closes as usual.
    onClosing: (close) => {
        if (appSettings.closeToTray && tray.available && !window.quitting) {
            close.accepted = false
            window.hide()
        }
    }

    // Quitting (the tray's "quit"): Qt asks the window to close first, and a
    // window that stays open cancels the quit, so close to tray lets it go.
    property bool quitting: false
    function quit() {
        quitting = true
        Qt.quit()
    }

    // New songs in the library's folders show up while the window is around
    // (minimized too); hidden in the tray, they wait for it to come back.
    Binding {
        target: Library
        property: "watching"
        value: window.visible
    }

    function toggleShown() {
        if (window.visible && window.visibility !== Window.Minimized) {
            window.hide()
        } else {
            window.show()
            window.raise()
            window.requestActivate()
        }
    }

    // System tray icon: left click shows or hides the window, right click opens
    // the menu. The menu is the system's own, so it follows the system's look
    // rather than the theme.
    Platform.SystemTrayIcon {
        id: tray
        visible: true
        icon.source: "qrc:/qt/qml/Musica/ui/assets/images/musica-tray.svg"
        tooltip: Player.hasTrack ? (Player.artist ? Player.artist + " — " : "") + Player.title
                                 : "Musica"
        onActivated: (reason) => {
            if (reason === Platform.SystemTrayIcon.Trigger)
                window.toggleShown()
        }

        menu: Platform.Menu {
            Platform.MenuItem {
                visible: Player.hasTrack
                enabled: false
                text: tray.tooltip
            }
            Platform.MenuSeparator { visible: Player.hasTrack }
            Platform.MenuItem {
                text: qsTr("previous")
                enabled: Player.hasTrack
                onTriggered: Player.previous()
            }
            Platform.MenuItem {
                text: Player.playing ? qsTr("pause") : qsTr("play")
                enabled: Player.hasTrack
                onTriggered: Player.toggle()
            }
            Platform.MenuItem {
                text: qsTr("next")
                enabled: Player.hasTrack
                onTriggered: Player.next()
            }
            Platform.MenuSeparator {}
            Platform.MenuItem {
                text: window.visible ? qsTr("hide Musica") : qsTr("show Musica")
                onTriggered: window.toggleShown()
            }
            Platform.MenuItem {
                text: qsTr("quit")
                onTriggered: window.quit()
            }
        }
    }

    Rectangle {
        id: body
        anchors.fill: parent
        color: Theme.background
        radius: window.maximized ? 0 : Theme.windowRadius

        TitleBar {
            id: titleBar
            window: window
            showTabs: window.page !== "options" && !window.page.startsWith("catalog") && window.page !== "setup"
            showLogo: window.page !== "setup"
            stepLabel: window.page === "setup" ? setupPage.stepLabel : ""
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
        }

        Rectangle { // M3 Horizontal/Full-width divider
            id: divider
            visible: window.page !== "setup"
            anchors.top: titleBar.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            height: Theme.get("Main.divider.height", 1)
            color: Theme.divider
        }

        // ---- Library page ----
        Item {
            id: libraryPage
            visible: window.page === "library"
            anchors.top: divider.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: playerBar.top

            readonly property bool albumsTab: titleBar.currentTab === 0
            readonly property bool hasAlbums: Library.albums.count > 0
            readonly property bool hasPlaylists: Playlists.list.length > 0
            readonly property bool empty: albumsTab ? !hasAlbums : !hasPlaylists
            readonly property bool listView: albumsTab ? appSettings.libraryView === 1
                                                       : appSettings.playlistView === 1

            Text {
                id: heading
                anchors.horizontalCenter: parent.horizontalCenter
                height: Theme.get("Header.headingHeight", 102)
                verticalAlignment: Text.AlignVCenter
                text: libraryPage.albumsTab ? qsTr("your library") : qsTr("your playlists")
                color: Theme.textPrimary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontHeading
            }

            // Grid/list toggle; the icon shows the current view.
            IconButton {
                id: viewToggle
                size: Theme.get("Main.viewToggle.size", 39)
                y: Theme.get("Main.viewToggle.y", 30)
                anchors.right: parent.right
                anchors.rightMargin: Theme.get("Main.viewToggle.rightMargin", 48)
                source: libraryPage.listView ? Theme.iconSource("list") : Theme.iconSource("view_grid")
                mirror: libraryPage.listView // Figma flips the list icon horizontally
                toolTip: libraryPage.listView ? qsTr("show as grid") : qsTr("show as list")
                onClicked: {
                    if (libraryPage.albumsTab)
                        appSettings.libraryView = libraryPage.listView ? 0 : 1
                    else
                        appSettings.playlistView = libraryPage.listView ? 0 : 1
                }
            }

            // New playlist, next to the view toggle on the playlists tab.
            IconButton {
                size: Theme.get("Main.newPlaylist.size", 39)
                y: Theme.get("Main.newPlaylist.y", 30)
                anchors.right: viewToggle.left
                anchors.rightMargin: Theme.get("Main.newPlaylist.rightMargin", 24)
                visible: !libraryPage.albumsTab
                source: Theme.iconSource("add")
                toolTip: qsTr("new playlist")
                onClicked: window.newPlaylist()
            }

            Text {
                anchors.right: parent.right
                anchors.rightMargin: Theme.get("Main.libraryPage.Text.rightMargin", 48)
                y: Theme.get("Main.libraryPage.Text.y", 80)
                visible: Library.scanning && libraryPage.hasAlbums
                text: qsTr("scanning...")
                color: Theme.textSecondary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.get("Main.libraryPage.Text.fontSize", 13)
            }

            AlbumGrid {
                visible: libraryPage.albumsTab && libraryPage.hasAlbums && !libraryPage.listView
                anchors.top: heading.bottom
                anchors.topMargin: Theme.get("Library.gridTopMargin", 41)
                anchors.bottom: parent.bottom
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.leftMargin: Theme.get("Library.gridSideMargin", 120)
                anchors.rightMargin: Theme.get("Library.gridSideMargin", 120)
                onAlbumActivated: (key) => window.openAlbum(key)
            }

            PlaylistGrid {
                visible: !libraryPage.albumsTab && libraryPage.hasPlaylists && !libraryPage.listView
                anchors.top: heading.bottom
                anchors.topMargin: Theme.get("Library.gridTopMargin", 41)
                anchors.bottom: parent.bottom
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.leftMargin: Theme.get("Library.gridSideMargin", 120)
                anchors.rightMargin: Theme.get("Library.gridSideMargin", 120)
                onPlaylistActivated: (path) => window.openPlaylist(path)
                onNewPlaylist: window.newPlaylist()
            }

            PlaylistList {
                visible: !libraryPage.albumsTab && libraryPage.hasPlaylists && libraryPage.listView
                anchors.top: heading.bottom
                anchors.topMargin: Theme.get("Library.listTopMargin", 62)
                anchors.bottom: parent.bottom
                anchors.left: parent.left
                anchors.right: parent.right
                onPlaylistActivated: (path) => window.openPlaylist(path)
                onNewPlaylist: window.newPlaylist()
            }

            AlbumList {
                visible: libraryPage.albumsTab && libraryPage.hasAlbums && libraryPage.listView
                anchors.top: heading.bottom
                anchors.topMargin: Theme.get("Library.listTopMargin", 62)
                anchors.bottom: parent.bottom
                anchors.left: parent.left
                anchors.right: parent.right
                onAlbumActivated: (key) => window.openAlbum(key)
            }

            // Empty state (Figma: Desktop - 24).
            Column {
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.verticalCenter: parent.verticalCenter
                anchors.verticalCenterOffset: Theme.get("Main.emptyState.verticalCenterOffset", 30)
                visible: libraryPage.empty
                spacing: Theme.get("Main.emptyState.spacing", 6)

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: libraryPage.albumsTab && Library.scanning ? qsTr("scanning your music...")
                          : qsTr("you’re out of music!")
                    color: Theme.textPrimary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontEmptyTitle
                }
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    visible: !Library.scanning || !libraryPage.albumsTab
                    text: qsTr("add albums or playlists in the <u>settings</u>.")
                    textFormat: Text.StyledText
                    color: Theme.textSecondary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontNowPlaying

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: window.openOptions(1) // files tab (shows both folders)
                    }
                }
            }
        }

        // ---- Album page ----
        AlbumPage {
            id: albumPage
            rightInset: window.sidePanel ? window.sidePanel.width - Theme.get("Main.albumPage.rightInset", 12) : 0
            visible: window.page === "album"
            anchors.top: divider.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: playerBar.top
            onBack: window.page = "library"
        }

        // ---- Playlist page ----
        PlaylistPage {
            id: playlistPage
            rightInset: window.sidePanel ? window.sidePanel.width - Theme.get("Main.playlistPage.rightInset", 12) : 0
            visible: window.page === "playlist"
            anchors.top: divider.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: playerBar.top
            onBack: window.page = "library"
        }

        NamePopup {
            id: newPlaylistPopup
            title: qsTr("new playlist")
            confirmLabel: qsTr("create")
            validate: (name) => name.trim() ? Playlists.checkName(name) : ""
            onAccepted: (name) => {
                if (!Playlists.create(name)) // errors show in the pill (Playlists.failed)
                    window.openPlaylist(Playlists.pathForName(name))
            }
        }

        // ---- Options page ----
        OptionsPage {
            id: optionsPage
            visible: window.page === "options"
            settings: appSettings
            anchors.top: divider.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            onBack: window.page = "library"
            onBrowseThemes: (updates) => window.openCatalog(themeCatalogPage, updates)
            onBrowsePlugins: (updates) => window.openCatalog(pluginCatalogPage, updates)
        }

        // ---- Get new themes and plugins (the catalogs) ----
        CatalogPage {
            id: themeCatalogPage
            kind: "themes"
            visible: window.page === "catalog/themes"
            anchors.top: divider.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            onBack: window.openOptions(4)
        }
        CatalogPage {
            id: pluginCatalogPage
            kind: "plugins"
            visible: window.page === "catalog/plugins"
            anchors.top: divider.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            onBack: window.openOptions(5)
        }

        // ---- First-run setup (Figma: First boot) ----
        // Over the whole window below the title bar, on the title bar's colour.
        SetupPage {
            id: setupPage
            visible: window.page === "setup"
            settings: appSettings
            trayAvailable: tray.available
            anchors.top: titleBar.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            bottomLeftRadius: window.maximized ? 0 : Theme.windowRadius
            bottomRightRadius: bottomLeftRadius
            onFinished: (openHotkeys) => {
                appSettings.setupDone = true
                titleBar.currentTab = appSettings.startupTab
                if (openHotkeys)
                    window.openOptions(3)
                else
                    window.page = "library"
            }
        }

        // Queue side panel (Figma: Desktop - 5). Starts below the page heading and
        // runs down behind the player bar, which is declared after it.
        QueuePanel {
            id: queuePanel
            open: window.queueOpen && window.page !== "options" && !window.page.startsWith("catalog") && window.page !== "setup"
            y: divider.y + divider.height + Theme.get("Main.queuePanel.y", 101)
            height: parent.height - y
            onSaveRequested: saveQueuePopup.ask("")
        }

        // A plugin's side panel, in the queue panel's place.
        PluginPanel {
            id: pluginPanelView
            panel: window.currentPluginPanel
            open: panel !== null && window.page !== "options" && !window.page.startsWith("catalog") && window.page !== "setup"
            y: queuePanel.y
            height: parent.height - y
        }

        // Saves the whole queue (played songs too) as a new playlist.
        NamePopup {
            id: saveQueuePopup
            title: qsTr("save queue as playlist")
            confirmLabel: qsTr("save")
            validate: (name) => name.trim() ? Playlists.checkName(name) : ""
            onAccepted: (name) => {
                // create() has already shown "added N songs to …" or the error;
                // replace the former with wording that fits a save.
                if (!Playlists.create(name, Player.queue))
                    toast.show(qsTr("saved queue as “%1”").arg(name))
            }
        }

        // A plugin stopped by an error (Figma: Frame 12, "oops!"). The details
        // are in the log and under the plugin in Options › plugins.
        ConfirmPopup {
            id: pluginCrashPopup
            alert: true
            title: qsTr("oops!")
            buttons: [qsTr("ok")]
            Connections {
                target: Plugins
                function onCrashed(name, message) {
                    pluginCrashPopup.message = qsTr("%1 encountered an error and crashed!").arg(name)
                    pluginCrashPopup.open()
                }
            }
        }

        // "added to queue" pill (style of the Figma notification pills, Frame 13).
        Rectangle {
            id: toast
            property string message
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: playerBar.top
            anchors.bottomMargin: Theme.get("Main.toast.bottomMargin", 16)
            width: toastText.implicitWidth + Theme.get("Main.toast.width", 48)
            height: Theme.get("Main.toast.height", 40)
            radius: height / 2
            color: Theme.accent
            opacity: 0
            visible: opacity > 0
            Text {
                id: toastText
                anchors.centerIn: parent
                text: toast.message
                color: Theme.textOnAccent
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontBody
            }
            Behavior on opacity { NumberAnimation { duration: Theme.duration("Main.toast.duration", 180) } }
            Timer { id: toastTimer; interval: 1800; onTriggered: toast.opacity = 0 }
            function show(text) { message = text; opacity = 1; toastTimer.restart() }
            Connections {
                target: Playlists
                function onAdded(name, count) {
                    toast.show(count === 1 ? qsTr("added 1 song to “%1”").arg(name)
                                          : qsTr("added %1 songs to “%2”").arg(count).arg(name))
                }
                function onFailed(message) { toast.show(message) }
            }
            Connections {
                target: Plugins
                function onInstalled(name) { toast.show(qsTr("installed “%1”: turn it on below").arg(name)) }
                function onFailed(message) { toast.show(message) }
                function onToast(message) { toast.show(message) }
            }
            Connections {
                target: ThemeCatalog
                enabled: !themeCatalogPage.visible
                function onUpdatesFound(count) {
                    toast.show(count === 1 ? qsTr("1 theme has an update: see options › themes")
                                           : qsTr("%1 themes have updates: see options › themes").arg(count))
                }
            }
            Connections {
                target: PluginCatalog
                enabled: !pluginCatalogPage.visible
                function onUpdatesFound(count) {
                    toast.show(count === 1 ? qsTr("1 plugin has an update: see options › plugins")
                                           : qsTr("%1 plugins have updates: see options › plugins").arg(count))
                }
            }
            Connections {
                target: Player
                function onQueued(count, next) {
                    if (count === 1)
                        toast.show(next ? qsTr("playing 1 song next") : qsTr("added 1 song to queue"))
                    else
                        toast.show(next ? qsTr("playing %1 songs next").arg(count)
                                        : qsTr("added %1 songs to queue").arg(count))
                }
            }
        }

        PlayerBar {
            id: playerBar
            queueOpen: queuePanel.open
            onMenuClicked: window.queueOpen = !window.queueOpen
            openPanel: pluginPanelView.open ? window.pluginPanel : ""
            onPanelClicked: (key) => window.pluginPanel = window.pluginPanel === key ? "" : key
            visible: window.page !== "options" && !window.page.startsWith("catalog") && window.page !== "setup"
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            radius: window.maximized ? 0 : Theme.barRadius
            onSettingsClicked: window.openOptions(0)
        }
    }

    // Keyboard shortcuts (options › hotkeys). Paused while that tab is
    // recording a new key.
    component Hotkey: Shortcut {
        required property string action
        sequence: Hotkeys.bindings[action] || ""
        enabled: !Hotkeys.recording && sequence !== ""
        context: Qt.WindowShortcut
    }
    Hotkey { action: "playPause"; onActivated: Player.toggle() }
    Hotkey { action: "next"; onActivated: Player.next() }
    Hotkey { action: "previous"; onActivated: Player.previous() }
    Hotkey { action: "forward"; onActivated: Player.seekBy(5000) }
    Hotkey { action: "back"; onActivated: Player.seekBy(-5000) }
    Hotkey { action: "volumeUp"; onActivated: Player.volume += 0.05 }
    Hotkey { action: "volumeDown"; onActivated: Player.volume -= 0.05 }
    Hotkey { action: "mute"; onActivated: Player.toggleMute() }
    Hotkey { action: "shuffle"; onActivated: Player.shuffle = !Player.shuffle }
    Hotkey { action: "repeat"; onActivated: Player.cycleRepeat() }
    Hotkey {
        action: "queue"
        enabled: !Hotkeys.recording && sequence !== "" && window.page !== "options"
                 && !window.page.startsWith("catalog") && window.page !== "setup"
        onActivated: window.queueOpen = !window.queueOpen
    }
    Hotkey {
        action: "options"
        enabled: !Hotkeys.recording && sequence !== "" && window.page !== "setup"
        onActivated: window.openOptions(0)
    }
    Hotkey {
        action: "refresh"
        onActivated: {
            Library.rescan()
            toast.show(qsTr("refreshing the library"))
        }
    }
    Hotkey {
        action: "goBack"
        enabled: !Hotkeys.recording && sequence !== "" && window.page !== "library"
                 && window.page !== "setup"
        onActivated: window.page = "library"
    }

    // Edge/corner resize handles for the frameless window.
    component ResizeHandle: MouseArea {
        required property int edges
        hoverEnabled: true
        enabled: !window.maximized
        onPressed: window.startSystemResize(edges)
    }
    readonly property int grip: Theme.get("Main.window.grip", 6)
    ResizeHandle { edges: Qt.LeftEdge;   cursorShape: Qt.SizeHorCursor; x: 0; y: grip; width: grip; height: parent.height - 2 * grip }
    ResizeHandle { edges: Qt.RightEdge;  cursorShape: Qt.SizeHorCursor; x: parent.width - grip; y: grip; width: grip; height: parent.height - 2 * grip }
    ResizeHandle { edges: Qt.TopEdge;    cursorShape: Qt.SizeVerCursor; x: grip; y: 0; width: parent.width - 2 * grip; height: grip }
    ResizeHandle { edges: Qt.BottomEdge; cursorShape: Qt.SizeVerCursor; x: grip; y: parent.height - grip; width: parent.width - 2 * grip; height: grip }
    ResizeHandle { edges: Qt.TopEdge | Qt.LeftEdge;     cursorShape: Qt.SizeFDiagCursor; x: 0; y: 0; width: grip * 2; height: grip * 2 }
    ResizeHandle { edges: Qt.BottomEdge | Qt.RightEdge; cursorShape: Qt.SizeFDiagCursor; x: parent.width - grip * 2; y: parent.height - grip * 2; width: grip * 2; height: grip * 2 }
    ResizeHandle { edges: Qt.TopEdge | Qt.RightEdge;    cursorShape: Qt.SizeBDiagCursor; x: parent.width - grip * 2; y: 0; width: grip * 2; height: grip * 2 }
    ResizeHandle { edges: Qt.BottomEdge | Qt.LeftEdge;  cursorShape: Qt.SizeBDiagCursor; x: 0; y: parent.height - grip * 2; width: grip * 2; height: grip * 2 }
}
