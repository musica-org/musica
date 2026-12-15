import QtQuick
import Musica.Core

// Album cover grid (Figma: Rectangle 4–18). 177px covers, 55px column gap,
// centered horizontally; the column count follows the window width.
// Under each cover: the album's name (a single's song name), then the artist.
Item {
    id: root

    signal albumActivated(string albumKey)

    readonly property int cellW: Theme.coverSize + Theme.coverGapX
    readonly property int cellH: Theme.coverSize + Theme.captionHeight + Theme.coverGapY
    readonly property int columns: Math.max(1, Math.floor((width + Theme.coverGapX) / cellW))

    // Right-click: play / queue / add to playlist. No "show metadata": an
    // album with one song is still an album.
    TrackMenu {
        id: menu
        metadataEntry: false
    }

    GridView {
        id: grid
        width: root.columns * root.cellW
        height: parent.height
        anchors.horizontalCenter: parent.horizontalCenter
        // GridView pads each cell on the right; shift so the visual block is centered.
        anchors.horizontalCenterOffset: Theme.coverGapX / 2
        cellWidth: root.cellW
        cellHeight: root.cellH
        clip: true
        topMargin: Theme.get("Grid.topMargin", 8) // hovered tiles grow a little; don't cut them off
        boundsBehavior: Flickable.StopAtBounds
        model: Library.albums

        delegate: Item {
            id: cell
            required property string albumKey
            required property string title
            required property string artist
            required property url cover

            width: grid.cellWidth
            height: grid.cellHeight

            CoverArt {
                id: art
                width: Theme.coverSize
                height: Theme.coverSize
                source: cell.cover
                scale: hover.containsMouse ? Theme.get("Grid.hoverScale", 1.03) : 1.0
                Behavior on scale { NumberAnimation { duration: Theme.duration("Grid.hoverDuration", 120) } }
            }

            Column {
                anchors.top: art.bottom
                anchors.topMargin: Theme.get("Grid.captionGap", 8)
                width: Theme.coverSize
                spacing: Theme.get("AlbumGrid.cell.Column.spacing", 1)

                Text {
                    width: parent.width
                    text: cell.title
                    color: Theme.textPrimary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontBody
                    elide: Text.ElideRight
                }
                Text {
                    width: parent.width
                    text: cell.artist
                    color: Theme.textSecondary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.get("AlbumGrid.cell.Text.fontSize", 14)
                    elide: Text.ElideRight
                }
            }

            MouseArea {
                id: hover
                width: Theme.coverSize
                height: Theme.coverSize + Theme.captionHeight
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                acceptedButtons: Qt.LeftButton | Qt.RightButton
                onClicked: (mouse) => {
                    if (mouse.button === Qt.RightButton) {
                        const tracks = Library.albumDetails(cell.albumKey).tracks || []
                        menu.openFor(tracks, 0, tracks, qsTr("play"))
                    } else {
                        root.albumActivated(cell.albumKey)
                    }
                }
            }
        }
    }
}
