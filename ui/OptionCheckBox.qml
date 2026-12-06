import QtQuick

// Material 3 checkbox from the Figma audio options (Desktop - 13): 18px box,
// 2px corners, #6b548d when checked with a white check; 48px hit area.
Item {
    id: root

    property bool checked: false
    signal toggled(bool checked)

    width: 48
    height: 48

    Rectangle {
        anchors.centerIn: parent
        width: 18
        height: 18
        radius: 2
        color: root.checked ? Theme.checkbox : "transparent"
        border.width: root.checked ? 0 : 2
        border.color: Theme.textSecondary

        Image {
            anchors.centerIn: parent
            width: 24; height: 24
            visible: root.checked
            source: Theme.iconSource("check_small")
            sourceSize: Qt.size(24, 24)
        }
    }
    Rectangle { // hover state layer
        anchors.centerIn: parent
        width: 40; height: 40; radius: 20
        color: Theme.hover
        opacity: mouse.containsMouse ? 0.08 : 0
    }
    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.toggled(!root.checked)
    }
}
