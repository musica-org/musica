import QtQuick
import Musica.Core

// Album list view (Figma: Desktop - 3). 142px cover at x=42, album title (40px)
// and artist (24px) 22px to the right of the cover; 167px row pitch.
ListView {
    id: root

    signal albumActivated(string albumKey)

    clip: true
    boundsBehavior: Flickable.StopAtBounds
    model: Library.albums

    // Right-click: play / queue / add to playlist. No "show metadata": an
    // album with one song is still an album.
    TrackMenu {
        id: menu
        metadataEntry: false
    }

    delegate: Item {
        id: row
        required property string albumKey
        required property string title
        required property string artist
        required property url cover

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

        CoverArt {
            id: art
            x: Theme.get("List.coverX", 42)
            width: Theme.listCoverSize
            height: Theme.listCoverSize
            source: row.cover
        }

        Text {
            id: titleText
            anchors.left: art.right
            anchors.leftMargin: Theme.get("List.textGap", 22)
            anchors.right: parent.right
            anchors.rightMargin: Theme.get("List.coverX", 42)
            y: Theme.get("List.titleY", 50.5) - height / 2
            text: row.title
            color: Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontListTitle
            elide: Text.ElideRight
        }
        Text {
            anchors.left: titleText.left
            anchors.right: titleText.right
            y: Theme.get("List.subtitleY", 95.5) - height / 2
            text: row.artist
            color: Theme.textPrimary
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
                if (mouse.button === Qt.RightButton) {
                    const tracks = Library.albumDetails(row.albumKey).tracks || []
                    menu.openFor(tracks, 0, tracks, qsTr("play"))
                } else {
                    root.albumActivated(row.albumKey)
                }
            }
        }
    }
}
