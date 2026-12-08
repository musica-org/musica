import QtQuick
import Musica.Core

// Album page: opened by clicking an album or single in the library.
// No Figma frame exists yet; built from the existing language: back chevron
// (options), big lowercase type, #272727 rounded panel (bars), accent pill (tabs).
Item {
    id: root

    property string albumKey
    // Width covered on the right (the open queue panel), so the track list and
    // its buttons stay reachable instead of sitting under the panel.
    property real rightInset: 0
    property var album: ({})
    signal back()

    function reload() {
        root.album = root.albumKey ? Library.albumDetails(root.albumKey) : ({})
        if (root.albumKey && !root.album.key)
            root.back() // album no longer exists (folder removed, file deleted)
    }
    onAlbumKeyChanged: reload()
    Connections {
        target: Library
        function onScanningChanged() { if (!Library.scanning) root.reload() }
    }

    function formatTime(ms) {
        const s = Math.round(ms / 1000)
        const m = Math.floor(s / 60)
        return m + ":" + String(s % 60).padStart(2, "0")
    }
    function formatTotal(ms) {
        if (ms < 60000)
            return qsTr("%1 sec").arg(Math.round(ms / 1000))
        const min = Math.round(ms / 60000)
        return min >= 60 ? qsTr("%1 h %2 min").arg(Math.floor(min / 60)).arg(min % 60)
                         : qsTr("%1 min").arg(min)
    }

    readonly property var tracks: album.tracks || []

    IconButton {
        id: backButton
        x: Theme.pageMargin
        y: Theme.get("Header.backButtonY", 14)
        size: Theme.get("Header.backButtonSize", 75)
        source: Theme.iconSource("chevron_backward")
        onClicked: root.back()
    }

    // ---- Header: cover, kind, title, artist, meta, play ----
    CoverArt {
        id: cover
        x: Theme.get("TrackPage.cover.x", 135)
        y: Theme.get("TrackPage.cover.y", 30)
        width: Theme.get("TrackPage.cover.width", 220)
        height: Theme.get("TrackPage.cover.height", 220)
        source: root.album.cover || ""
    }

    Column {
        anchors.left: cover.right
        anchors.leftMargin: Theme.get("TrackPage.info.leftMargin", 40)
        anchors.right: parent.right
        anchors.rightMargin: Theme.get("TrackPage.info.rightMargin", 48)
        anchors.verticalCenter: cover.verticalCenter
        spacing: Theme.get("TrackPage.info.spacing", 6)

        Text {
            text: root.album.isSingle ? qsTr("single") : qsTr("album")
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontBody
        }
        Text {
            width: parent.width
            height: Theme.get("TrackPage.title.height", 72)
            verticalAlignment: Text.AlignVCenter
            text: root.album.title || ""
            color: Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontHeading
            fontSizeMode: Text.HorizontalFit
            minimumPixelSize: Theme.get("TrackPage.title.minimumPixelSize", 36)
            elide: Text.ElideRight
        }
        Text {
            width: parent.width
            text: root.album.artist || ""
            color: Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontNowPlaying
            elide: Text.ElideRight
        }
        Text {
            text: root.tracks.length === 1 ? qsTr("1 song") : qsTr("%1 songs").arg(root.tracks.length)
                  + " · " + root.formatTotal(root.album.totalMs || 0)
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontBody
        }
        Item { width: 1; height: Theme.get("TrackPage.info.buttonsGap", 8) }
        Row {
            spacing: Theme.get("TrackPage.buttons.spacing", 20)

            Rectangle { // play pill
                width: Theme.get("TrackPage.playPill.width", 160)
                height: Theme.get("TrackPage.playPill.height", 52)
                radius: Theme.tabRadius
                color: playMouse.containsMouse ? Theme.accentHover : Theme.accent
                Row {
                    anchors.centerIn: parent
                    spacing: Theme.get("TrackPage.playPill.spacing", 8)
                    Image {
                        anchors.verticalCenter: parent.verticalCenter
                        width: Theme.get("TrackPage.playPill.iconSize", 28); height: width
                        source: Theme.iconSource("play_arrow_filled", "textOnAccent")
                        sourceSize: Qt.size(width, height)
                    }
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: qsTr("play")
                        color: Theme.textOnAccent
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontField
                    }
                }
                MouseArea {
                    id: playMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: Player.playTracks(root.tracks)
                }
            }
            IconButton {
                anchors.verticalCenter: parent.verticalCenter
                source: Theme.iconSource("playlist_play")
                toolTip: root.album.isSingle ? qsTr("play next") : qsTr("play album next")
                onClicked: Player.playNext(root.tracks)
            }
            IconButton {
                anchors.verticalCenter: parent.verticalCenter
                source: Theme.iconSource("playlist_add")
                toolTip: root.album.isSingle ? qsTr("add to queue") : qsTr("add album to queue")
                onClicked: Player.addToQueue(root.tracks)
            }
            IconButton {
                anchors.verticalCenter: parent.verticalCenter
                source: Theme.iconSource("library_add")
                toolTip: root.album.isSingle ? qsTr("add to playlist") : qsTr("add album to playlist")
                onClicked: playlistMenu.openFor(root.tracks)
            }
        }
    }

    TrackMenu { id: menu }
    PlaylistMenu { id: playlistMenu }

    // ---- Track list panel ----
    // A single click only selects a song, so a stray trackpad tap can't replace
    // the queue. Double-click, right-click or the row's buttons act on it.
    Rectangle {
        id: panel
        anchors.top: cover.bottom
        anchors.topMargin: Theme.get("TrackPage.list.topMargin", 30)
        anchors.left: parent.left
        anchors.leftMargin: Theme.pageMargin
        anchors.right: parent.right
        anchors.rightMargin: Theme.pageMargin + root.rightInset
        anchors.bottom: parent.bottom
        anchors.bottomMargin: Theme.get("TrackPage.list.bottomMargin", 24)
        radius: Theme.barRadius
        Behavior on anchors.rightMargin { NumberAnimation { duration: Theme.duration("TrackPage.list.duration", 200); easing.type: Easing.OutCubic } }
        color: Theme.surface

        ListView {
            id: list
            anchors.fill: parent
            anchors.margins: Theme.get("TrackPage.list.margins", 16)
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            model: root.tracks
            currentIndex: -1
            // ListView selects row 0 whenever the model loads; start with no selection.
            onCountChanged: currentIndex = -1

            delegate: Item {
                id: row
                required property var modelData
                required property int index
                readonly property bool current: Player.currentPath === modelData.path
                readonly property bool selected: ListView.isCurrentItem
                readonly property bool showArtist: modelData.artist !== root.album.artist
                readonly property bool hovered: rowMouse.containsMouse || buttons.anyHovered

                width: ListView.view.width
                height: Theme.get("TrackPage.rowHeight", 64)

                Rectangle {
                    anchors.fill: parent
                    radius: Theme.tabRadius
                    color: Theme.hover
                    opacity: row.selected ? Theme.selectedOpacity : row.hovered ? Theme.hoverOpacity : 0
                }

                MouseArea {
                    id: rowMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                    onClicked: (mouse) => {
                        list.currentIndex = row.index
                        if (mouse.button === Qt.RightButton)
                            menu.openFor(root.tracks, row.index, [row.modelData], qsTr("play from here"))
                    }
                    onDoubleClicked: (mouse) => {
                        if (mouse.button === Qt.LeftButton)
                            Player.playTracks(root.tracks, row.index)
                    }
                }

                Text { // track number, or a note on the playing track
                    x: Theme.get("TrackPage.numberColumn.x", 16)
                    width: Theme.get("TrackPage.numberColumn.width", 48)
                    anchors.verticalCenter: parent.verticalCenter
                    horizontalAlignment: Text.AlignHCenter
                    text: row.current ? "♪" : (row.modelData.trackNo > 0 ? row.modelData.trackNo : row.index + 1)
                    color: row.current ? Theme.accent : Theme.textSecondary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontField
                }

                Column {
                    anchors.left: parent.left
                    anchors.leftMargin: Theme.get("AlbumPage.row.textLeftMargin", 80)
                    anchors.right: buttons.left
                    anchors.rightMargin: Theme.get("TrackPage.row.textRightMargin", 24)
                    anchors.verticalCenter: parent.verticalCenter
                    Text {
                        width: parent.width
                        text: row.modelData.title
                        color: row.current ? Theme.accent : Theme.textPrimary
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontNowPlaying
                        elide: Text.ElideRight
                    }
                    Text {
                        width: parent.width
                        visible: row.showArtist
                        text: row.modelData.artist
                        color: Theme.textSecondary
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontBody
                        elide: Text.ElideRight
                    }
                }

                TrackButtons {
                    id: buttons
                    anchors.right: duration.left
                    anchors.rightMargin: Theme.get("AlbumPage.buttons.rightMargin", 32)
                    anchors.verticalCenter: parent.verticalCenter
                    playLabel: qsTr("play from here")
                    // Always visible (dimmed) so they're discoverable without hovering.
                    opacity: row.hovered || row.selected ? 1.0 : Theme.dimOpacity
                    onPlay: Player.playTracks(root.tracks, row.index)
                    onPlayNext: Player.playNext([row.modelData])
                    onAddToQueue: Player.addToQueue([row.modelData])
                    onAddToPlaylist: playlistMenu.openFor([row.modelData])
                }

                Text {
                    id: duration
                    anchors.right: parent.right
                    anchors.rightMargin: Theme.get("TrackPage.duration.rightMargin", 24)
                    anchors.verticalCenter: parent.verticalCenter
                    width: Theme.get("TrackPage.duration.width", 56)
                    horizontalAlignment: Text.AlignRight
                    text: row.modelData.durationMs > 0 ? root.formatTime(row.modelData.durationMs) : ""
                    color: Theme.textSecondary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontField
                }
            }
        }
    }
}
