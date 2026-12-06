import QtQuick
import QtQuick.Controls.Basic

// Clickable Material icon; pass Theme.iconSource("name") as the source.
Item {
    id: root

    property url source
    property int size: Theme.get("IconButton.size", 32)
    property bool mirror: false
    property string toolTip: ""
    readonly property alias hovered: mouse.containsMouse

    ToolTip.visible: toolTip.length > 0 && mouse.containsMouse
    ToolTip.delay: Theme.get("IconButton.toolTipdelay", 500)
    ToolTip.text: toolTip
    signal clicked()

    implicitWidth: size
    implicitHeight: size
    opacity: enabled ? (mouse.pressed ? Theme.pressedOpacity : 1.0) : Theme.disabledOpacity

    Image {
        anchors.fill: parent
        source: root.source
        sourceSize: Qt.size(root.size, root.size)
        fillMode: Image.PreserveAspectFit
        mirror: root.mirror
    }

    Rectangle { // hover highlight
        anchors.centerIn: parent
        width: root.size + Theme.get("IconButton.hoverHighlight.width", 12)
        height: width
        radius: width / 2
        color: Theme.hover
        opacity: mouse.containsMouse ? Theme.iconHoverOpacity : 0
        Behavior on opacity { NumberAnimation { duration: Theme.duration("IconButton.hoverHighlight.duration", 120) } }
    }

    MouseArea {
        id: mouse
        anchors.fill: parent
        anchors.margins: Theme.get("IconButton.mouse.margins", -6)
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }
}
