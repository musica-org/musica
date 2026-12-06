import QtQuick

// Material 3 checkbox from the Figma audio options (Desktop - 13): 18px box,
// 2px corners, #6b548d when checked with a white check; 48px hit area.
Item {
    id: root

    property bool checked: false
    signal toggled(bool checked)

    width: Theme.get("OptionCheckBox.width", 48)
    height: Theme.get("OptionCheckBox.height", 48)

    Rectangle {
        anchors.centerIn: parent
        width: Theme.get("OptionCheckBox.Rectangle.width", 18)
        height: Theme.get("OptionCheckBox.Rectangle.height", 18)
        radius: Theme.checkboxRadius
        color: root.checked ? Theme.checkbox : "transparent"
        border.width: root.checked ? 0 : Theme.get("OptionCheckBox.Rectangle.borderWidth", 2)
        border.color: Theme.textSecondary

        Image {
            anchors.centerIn: parent
            width: Theme.get("OptionCheckBox.Image.width", 24); height: width
            visible: root.checked
            source: Theme.iconSource("check_small")
            sourceSize: Qt.size(width, height)
        }
    }
    Rectangle { // hover state layer
        anchors.centerIn: parent
        width: Theme.get("OptionCheckBox.hoverStateLayer.width", 40); height: Theme.get("OptionCheckBox.hoverStateLayer.height", 40); radius: Theme.get("OptionCheckBox.hoverStateLayer.radius", 20)
        color: Theme.hover
        opacity: mouse.containsMouse ? Theme.iconHoverOpacity : 0
    }
    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.toggled(!root.checked)
    }
}
