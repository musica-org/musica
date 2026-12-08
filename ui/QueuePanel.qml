import QtQuick
import Musica.Core

// Queue side panel (Figma: Desktop - 5, "Group 2"): 303px wide, #272727,
// 36px top corners, attached to the right edge and running down behind the
// player bar. Songs already played are dimmed; the current one is in accent.
Rectangle {
    id: root

    property bool open: false
    property real bottomInset: Theme.playerBarHeight // covered by the player bar

    /// "save" was clicked: ask for a name and save the queue as a playlist.
    signal saveRequested()

    width: Theme.get("QueuePanel.width", 303)
    color: Theme.surface
    topLeftRadius: Theme.queueRadius
    topRightRadius: Theme.queueRadius

    // Slide in from the right edge.
    x: parent ? (open ? parent.width - width : parent.width) : 0
    visible: x < (parent ? parent.width : 0)
    Behavior on x { NumberAnimation { duration: Theme.duration("QueuePanel.duration", 200); easing.type: Easing.OutCubic } }

    // Swallow clicks so they don't reach the content underneath.
    MouseArea { anchors.fill: parent; acceptedButtons: Qt.AllButtons }

    Text {
        id: heading
        x: Theme.get("QueuePanel.heading.x", 24)
        y: Theme.get("QueuePanel.heading.y", 20)
        text: qsTr("queue")
        color: Theme.textPrimary
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontNowPlaying
    }

    // Text links at the right of the heading: "save" (the whole queue as a
    // playlist) and "clear" (the songs after the current one).
    component HeadingLink: Text {
        id: link
        signal clicked()
        color: linkMouse.containsMouse ? Theme.textPrimary : Theme.textSecondary
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontBody
        MouseArea {
            id: linkMouse
            anchors.fill: parent
            anchors.margins: Theme.get("QueuePanel.linkMouse.margins", -6)
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: link.clicked()
        }
    }

    Row {
        anchors.right: parent.right
        anchors.rightMargin: Theme.get("QueuePanel.Row.rightMargin", 24)
        anchors.verticalCenter: heading.verticalCenter
        spacing: Theme.get("QueuePanel.Row.spacing", 18)

        HeadingLink {
            visible: Player.queue.length > 0
            text: qsTr("save")
            onClicked: root.saveRequested()
        }
        HeadingLink {
            visible: Player.currentIndex >= 0 && Player.currentIndex + 1 < Player.queue.length
            text: qsTr("clear")
            onClicked: Player.clearUpcoming()
        }
    }

    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        y: Theme.get("QueuePanel.Text.y", 120)
        width: parent.width - Theme.get("QueuePanel.Text.width", 48)
        visible: Player.queue.length === 0
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        text: qsTr("nothing queued.\nright-click a song, or use its buttons, to add it here.")
        color: Theme.textSecondary
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontBody
    }

    ListView {
        id: list
        anchors.top: heading.bottom
        anchors.topMargin: Theme.get("QueuePanel.list.topMargin", 12)
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.bottomMargin: root.bottomInset + Theme.get("QueuePanel.list.bottomMargin", 8)
        anchors.leftMargin: Theme.get("QueuePanel.list.leftMargin", 10)
        anchors.rightMargin: Theme.get("QueuePanel.list.rightMargin", 10)
        clip: true
        spacing: Theme.get("QueuePanel.list.spacing", 2)
        boundsBehavior: Flickable.StopAtBounds
        model: Player.queue

        // Keep the current song in view when it changes or the panel opens.
        function showCurrent() {
            if (Player.currentIndex >= 0)
                positionViewAtIndex(Player.currentIndex, ListView.Beginning)
        }
        Connections {
            target: Player
            function onCurrentChanged() { list.showCurrent() }
        }
        Connections {
            target: root
            function onOpenChanged() { if (root.open) list.showCurrent() }
        }

        delegate: Item {
            id: row
            required property var modelData
            required property int index
            readonly property bool current: index === Player.currentIndex
            readonly property bool played: index < Player.currentIndex

            width: ListView.view.width
            height: Theme.get("QueuePanel.row.height", 60)
            opacity: played ? Theme.dimOpacity : 1.0

            Rectangle {
                anchors.fill: parent
                radius: Theme.highlightRadius
                color: Theme.hover
                opacity: rowMouse.containsMouse ? Theme.hoverOpacity : 0
            }

            CoverArt {
                id: art
                x: Theme.get("QueuePanel.art.x", 8)
                anchors.verticalCenter: parent.verticalCenter
                width: Theme.get("QueuePanel.art.width", 44)
                height: Theme.get("QueuePanel.art.height", 44)
                source: row.modelData.cover || ""
            }

            Column {
                anchors.left: art.right
                anchors.leftMargin: Theme.get("QueuePanel.row.Column.leftMargin", 12)
                anchors.right: remove.left
                anchors.rightMargin: Theme.get("QueuePanel.row.Column.rightMargin", 6)
                anchors.verticalCenter: parent.verticalCenter
                Text {
                    width: parent.width
                    text: row.modelData.title
                    color: row.current ? Theme.accent : Theme.textPrimary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontBody
                    elide: Text.ElideRight
                }
                Text {
                    width: parent.width
                    text: row.modelData.artist
                    color: Theme.textSecondary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.get("QueuePanel.row.Text.fontSize", 13)
                    elide: Text.ElideRight
                }
            }

            MouseArea {
                id: rowMouse
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: Player.jumpTo(row.index)
            }

            IconButton {
                id: remove
                anchors.right: parent.right
                anchors.rightMargin: Theme.get("QueuePanel.remove.rightMargin", 8)
                anchors.verticalCenter: parent.verticalCenter
                size: Theme.get("QueuePanel.remove.size", 20)
                toolTip: qsTr("remove from queue")
                source: Theme.iconSource("close")
                opacity: rowMouse.containsMouse || hovered ? 1 : 0
                onClicked: Player.removeAt(row.index)
            }
        }
    }
}
