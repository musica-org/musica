import QtQuick
import Musica.Core

// A plugin's side panel (musica.ui.panel, docs/plugins.md). Not in the
// Figma: it is the queue panel's shape (Desktop - 5: 303px, surface colour,
// rounded top corners, down behind the player bar), with the panel's title
// and the plugin's name as its heading, and the plugin's widgets below.
Rectangle {
    id: root

    /// { key, plugin, name, id, title, content } from Plugins.panels, or null.
    property var panel: null
    property bool open: false
    property real bottomInset: Theme.playerBarHeight // covered by the player bar

    width: Theme.get("QueuePanel.width", 303)
    color: Theme.surface
    topLeftRadius: Theme.queueRadius
    topRightRadius: Theme.queueRadius

    x: parent ? (open ? parent.width - width : parent.width) : 0
    visible: x < (parent ? parent.width : 0)
    Behavior on x { NumberAnimation { duration: Theme.duration("QueuePanel.duration", 200); easing.type: Easing.OutCubic } }

    // Swallow clicks so they don't reach the content underneath.
    MouseArea { anchors.fill: parent; acceptedButtons: Qt.AllButtons }

    Column {
        id: heading
        x: Theme.get("QueuePanel.heading.x", 24)
        y: Theme.get("QueuePanel.heading.y", 20)
        width: root.width - 2 * x
        Text {
            width: parent.width
            text: root.panel ? root.panel.title : ""
            color: Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontNowPlaying
            elide: Text.ElideRight
        }
        Text { // which plugin it comes from
            width: parent.width
            visible: root.panel && root.panel.title !== root.panel.name
            text: root.panel ? root.panel.name : ""
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontBody
            elide: Text.ElideRight
        }
    }

    Flickable {
        id: flick
        anchors.top: heading.bottom
        anchors.topMargin: Theme.get("PluginPanel.contentTop", 16)
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.bottomMargin: root.bottomInset
        anchors.leftMargin: Theme.get("QueuePanel.heading.x", 24)
        anchors.rightMargin: Theme.get("QueuePanel.heading.x", 24)
        clip: true
        contentHeight: content.height + Theme.get("PluginPanel.bottomRoom", 16)
        boundsBehavior: Flickable.StopAtBounds

        PluginUi {
            id: content
            width: flick.width
            pluginId: root.panel ? root.panel.plugin : ""
            node: root.panel ? root.panel.content : ({})
        }
    }
}
