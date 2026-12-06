import QtQuick
import QtQuick.Controls.Basic

// A styled entry for Musica's menus: 24px icon, 16px label, accent highlight.
// Submenu entries get a "›" on the right. Hidden entries take no space.
MenuItem {
    id: item

    property url iconSource

    height: visible ? implicitHeight : 0
    implicitHeight: Theme.get("MenuEntry.item.implicitHeight", 44)
    leftPadding: Theme.get("MenuEntry.item.leftPadding", 16)
    rightPadding: Theme.get("MenuEntry.item.rightPadding", 16)
    arrow: null
    indicator: null

    contentItem: Item {
        implicitWidth: row.implicitWidth + (item.subMenu ? Theme.get("MenuEntry.item.Item.implicitWidth", 28) : 0)
        implicitHeight: Theme.get("MenuEntry.item.Item.implicitHeight", 44)
        Row {
            id: row
            anchors.verticalCenter: parent.verticalCenter
            spacing: Theme.get("MenuEntry.row.spacing", 12)
            Image {
                id: menuIcon
                anchors.verticalCenter: parent.verticalCenter
                width: Theme.get("MenuEntry.iconSize", 24); height: width
                // On the accent highlight, in the colour for things on accent.
                source: item.highlighted && item.iconSource.toString().startsWith("image://icon/")
                        ? item.iconSource + "&textOnAccent" : item.iconSource
                sourceSize: Qt.size(width, height)
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                // Long names (playlists) are cut short instead of overflowing.
                width: Math.min(implicitWidth, item.availableWidth - menuIcon.width - row.spacing
                                   - (item.subMenu ? Theme.get("MenuEntry.subMenuArrowRoom", 28) : 0))
                elide: Text.ElideRight
                text: item.text
                color: item.highlighted ? Theme.textOnAccent : Theme.textPrimary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontBody
            }
        }
        Text {
            visible: item.subMenu !== null
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            text: "›"
            color: item.highlighted ? Theme.textOnAccent : Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontField
        }
    }
    background: Rectangle {
        anchors.fill: parent
        anchors.leftMargin: Theme.get("MenuEntry.item.Rectangle.leftMargin", 6)
        anchors.rightMargin: Theme.get("MenuEntry.item.Rectangle.rightMargin", 6)
        radius: Theme.highlightRadius
        color: item.highlighted ? Theme.accent : "transparent"
    }
}
