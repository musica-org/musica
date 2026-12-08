import QtQuick

// The TrackMenu actions as buttons (play, play next, add to queue, add to
// playlist), for people who can't or don't want to right-click (e.g.
// unreliable trackpads). "show metadata" stays right-click only.
Row {
    id: root

    property string playLabel: qsTr("play")
    property int size: Theme.get("TrackButtons.size", 28)
    readonly property bool anyHovered: playButton.hovered || nextButton.hovered
                                       || queueButton.hovered || playlistButton.hovered
    signal play()
    signal playNext()
    signal addToQueue()
    signal addToPlaylist()

    spacing: Theme.get("TrackButtons.spacing", 14)

    IconButton {
        id: playButton
        size: root.size
        source: Theme.iconSource("play_arrow_filled")
        toolTip: root.playLabel
        onClicked: root.play()
    }
    IconButton {
        id: nextButton
        size: root.size
        source: Theme.iconSource("playlist_play")
        toolTip: qsTr("play next")
        onClicked: root.playNext()
    }
    IconButton {
        id: queueButton
        size: root.size
        source: Theme.iconSource("playlist_add")
        toolTip: qsTr("add to queue")
        onClicked: root.addToQueue()
    }
    IconButton {
        id: playlistButton
        size: root.size
        source: Theme.iconSource("library_add")
        toolTip: qsTr("add to playlist")
        onClicked: root.addToPlaylist()
    }
}
