import QtQuick
import QtQuick.Controls.Basic
import Musica.Core

// Right-click menu for songs, albums and playlists. TrackButtons offers the
// play / queue / playlist actions as visible buttons too, so they're reachable
// without right-click.
// "show metadata" is right-click only, and only for a single song.
Menu {
    id: root

    // What "play" plays (replacing the queue), and from which index.
    property var playTracks: []
    property int playIndex: 0
    // What "play next" / "add to queue" add.
    property var queueTracks: []
    property string playLabel: qsTr("play")
    /// When set (the playlist page), an entry with this label emits removeRequested().
    property string removeLabel: ""
    signal removeRequested()
    /// When set (the playlists grid and list), a last entry, after a divider,
    /// with this label emits deleteRequested().
    property string deleteLabel: ""
    signal deleteRequested()

    // An empty playlist has nothing to play or add: only its delete entry shows.
    readonly property bool hasTracks: queueTracks.length > 0

    /// Off where the menu is for a whole playlist: one song in it doesn't
    /// make the playlist a song.
    property bool metadataEntry: true
    readonly property bool singleSong: metadataEntry && queueTracks.length === 1

    // Opens at the mouse with the given tracks.
    function openFor(playTracks, playIndex, queueTracks, playLabel) {
        root.playTracks = playTracks
        root.playIndex = playIndex
        root.queueTracks = queueTracks
        root.playLabel = playLabel
        root.popup()
    }

    topPadding: Theme.get("Menu.padding", 8)
    bottomPadding: Theme.get("Menu.padding", 8)

    background: Rectangle {
        implicitWidth: Theme.get("Menu.width", 220)
        radius: Theme.tabRadius
        color: Theme.surfaceHigh
        border.color: Theme.menuBorder
    }

    // The "add to playlist" submenu's entry.
    delegate: MenuEntry {
        iconSource: subMenu ? Theme.iconSource("library_add") : ""
        visible: !subMenu || root.hasTracks
    }

    MenuEntry {
        visible: root.hasTracks
        text: root.playLabel
        iconSource: Theme.iconSource("play_arrow_filled")
        onTriggered: Player.playTracks(root.playTracks, root.playIndex)
    }
    MenuEntry {
        visible: root.hasTracks
        text: qsTr("play next")
        iconSource: Theme.iconSource("playlist_play")
        onTriggered: Player.playNext(root.queueTracks)
    }
    MenuEntry {
        visible: root.hasTracks
        text: qsTr("add to queue")
        iconSource: Theme.iconSource("playlist_add")
        onTriggered: Player.addToQueue(root.queueTracks)
    }
    PlaylistMenu {
        tracks: root.queueTracks
    }
    MenuEntry {
        visible: root.removeLabel !== ""
        text: root.removeLabel
        iconSource: Theme.iconSource("playlist_remove")
        onTriggered: root.removeRequested()
    }
    MenuSeparator {
        visible: root.singleSong
        height: visible ? implicitHeight : 0
        contentItem: Rectangle { implicitHeight: Theme.get("Menu.dividerHeight", 1); color: Theme.menuDivider }
    }
    MenuEntry {
        visible: root.singleSong
        text: qsTr("show metadata")
        iconSource: Theme.iconSource("info")
        onTriggered: metadata.show(root.queueTracks[0])
    }

    MenuSeparator {
        visible: root.deleteLabel !== "" && root.hasTracks
        height: visible ? implicitHeight : 0
        contentItem: Rectangle { implicitHeight: Theme.get("Menu.dividerHeight", 1); color: Theme.menuDivider }
    }
    MenuEntry {
        visible: root.deleteLabel !== ""
        text: root.deleteLabel
        iconSource: Theme.iconSource("delete")
        onTriggered: root.deleteRequested()
    }

    MetadataPopup { id: metadata }
}
