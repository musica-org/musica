import QtQuick
import Musica.Core

// Playlists as a list, matching the album list view (Figma: Desktop - 3):
// 142px picture at x=42, name (40px) and song count / length (24px) to the
// right; 167px row pitch. Ends with a "+ new playlist" row.
ListView {
    id: root

    signal playlistActivated(string path)
    signal newPlaylist()

    clip: true
    boundsBehavior: Flickable.StopAtBounds
    model: Playlists.list.concat([{ isNew: true }])

    // Right-click: play / queue / add to playlist, then delete.
    TrackMenu {
        id: menu
        property string path
        deleteLabel: qsTr("delete playlist")
        metadataEntry: false
        onDeleteRequested: deletePopup.ask(path)
    }
    DeletePlaylistPopup { id: deletePopup }

    function formatTotal(ms) {
        if (ms < 60000)
            return qsTr("%1 sec").arg(Math.round(ms / 1000))
        const min = Math.round(ms / 60000)
        return min >= 60 ? qsTr("%1 h %2 min").arg(Math.floor(min / 60)).arg(min % 60)
                         : qsTr("%1 min").arg(min)
    }

    delegate: Item {
        id: row
        required property var modelData
        readonly property bool isNew: modelData.isNew === true

        width: ListView.view.width
        height: Theme.listRowPitch

        Rectangle { // hover highlight
            anchors.fill: parent
            anchors.leftMargin: Theme.get("List.highlight.leftMargin", 30)
            anchors.rightMargin: Theme.get("List.highlight.rightMargin", 30)
            anchors.bottomMargin: Theme.listRowPitch - Theme.listCoverSize - Theme.get("List.highlight.bottomMargin", 12)
            anchors.topMargin: Theme.get("List.highlight.topMargin", -6)
            radius: Theme.highlightRadius
            color: Theme.hover
            opacity: hover.containsMouse ? Theme.listHoverOpacity : 0
        }

        PlaylistCover {
            id: art
            x: Theme.get("List.coverX", 42)
            visible: !row.isNew
            width: Theme.listCoverSize
            height: Theme.listCoverSize
            picture: row.isNew ? "" : row.modelData.cover
            mosaic: row.isNew ? [] : row.modelData.mosaic
        }
        Rectangle { // "+ new playlist"
            x: Theme.get("List.coverX", 42)
            visible: row.isNew
            width: Theme.listCoverSize
            height: Theme.listCoverSize
            radius: Theme.tabRadius
            color: "transparent"
            border.width: Theme.get("PlaylistList.newPlaylist.borderWidth", 2)
            border.color: hover.containsMouse ? Theme.accent : Theme.surfaceHigh
            Image {
                anchors.centerIn: parent
                width: Theme.get("PlaylistList.newPlaylist.Image.width", 56); height: width
                source: Theme.iconSource("add")
                sourceSize: Qt.size(width, height)
            }
        }

        Text {
            id: nameText
            x: Theme.get("List.coverX", 42) + Theme.listCoverSize + Theme.get("List.textGap", 22)
            width: parent.width - x - Theme.get("List.coverX", 42)
            y: (row.isNew ? Theme.get("PlaylistList.nameText.y", 71) : Theme.get("List.titleY", 50.5)) - height / 2
            text: row.isNew ? qsTr("new playlist") : row.modelData.name
            color: row.isNew ? Theme.textSecondary : Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontListTitle
            elide: Text.ElideRight
        }
        Text {
            visible: !row.isNew
            anchors.left: nameText.left
            anchors.right: nameText.right
            y: Theme.get("List.subtitleY", 95.5) - height / 2
            text: {
                if (row.isNew)
                    return ""
                const n = row.modelData.count
                return (n === 1 ? qsTr("1 song") : qsTr("%1 songs").arg(n))
                       + (row.modelData.totalMs > 0 ? " · " + root.formatTotal(row.modelData.totalMs) : "")
            }
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontNowPlaying
            elide: Text.ElideRight
        }

        MouseArea {
            id: hover
            anchors.fill: parent
            anchors.bottomMargin: Theme.listRowPitch - Theme.listCoverSize
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            acceptedButtons: Qt.LeftButton | Qt.RightButton
            onClicked: (mouse) => {
                if (row.isNew) {
                    if (mouse.button === Qt.LeftButton)
                        root.newPlaylist()
                } else if (mouse.button === Qt.RightButton) {
                    const tracks = (Playlists.details(row.modelData.path).tracks || []).filter(t => !t.missing)
                    menu.path = row.modelData.path
                    menu.openFor(tracks, 0, tracks, qsTr("play"))
                } else {
                    root.playlistActivated(row.modelData.path)
                }
            }
        }
    }
}
