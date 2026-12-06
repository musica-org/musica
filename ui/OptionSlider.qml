import QtQuick
import QtQuick.Controls.Basic

// Material 3 "standard slider" as used in the Figma audio options (Desktop - 13):
// 16px track split by a 4x44 handle with 6px gaps, outer corners 16px, inner
// corners 2px; optional stop dot at the end of the inactive track.
Slider {
    id: root

    property bool showStop: false
    readonly property color activeColor: Theme.sliderActive
    readonly property color inactiveColor: Theme.sliderInactive

    implicitWidth: Theme.get("OptionSlider.implicitWidth", 344)
    implicitHeight: Theme.get("OptionSlider.implicitHeight", 44)
    padding: 0

    readonly property real handleX: visualPosition * (availableWidth - handle.width)

    background: Item {
        x: root.leftPadding
        y: root.topPadding + root.availableHeight / 2 - height / 2
        width: root.availableWidth
        height: Theme.get("OptionSlider.Item.height", 16)

        Rectangle { // active track
            width: Math.max(0, root.handleX - Theme.get("OptionSlider.activeTrack.width", 6))
            height: parent.height
            visible: width > 0
            color: root.activeColor
            topLeftRadius: Theme.get("OptionSlider.activeTrack.topLeftRadius", 16); bottomLeftRadius: Theme.get("OptionSlider.activeTrack.bottomLeftRadius", 16)
            topRightRadius: Theme.get("OptionSlider.activeTrack.topRightRadius", 2); bottomRightRadius: Theme.get("OptionSlider.activeTrack.bottomRightRadius", 2)
        }
        Rectangle { // inactive track
            x: root.handleX + root.handle.width + Theme.get("OptionSlider.inactiveTrack.x", 6)
            width: Math.max(0, parent.width - x)
            height: parent.height
            visible: width > 0
            color: root.inactiveColor
            topLeftRadius: Theme.get("OptionSlider.inactiveTrack.topLeftRadius", 2); bottomLeftRadius: Theme.get("OptionSlider.inactiveTrack.bottomLeftRadius", 2)
            topRightRadius: Theme.get("OptionSlider.inactiveTrack.topRightRadius", 16); bottomRightRadius: Theme.get("OptionSlider.inactiveTrack.bottomRightRadius", 16)

            Rectangle { // stop indicator
                visible: root.showStop && parent.width > 12
                anchors.right: parent.right
                anchors.rightMargin: Theme.get("OptionSlider.stopIndicator.rightMargin", 4)
                anchors.verticalCenter: parent.verticalCenter
                width: Theme.get("OptionSlider.stopIndicator.width", 4); height: Theme.get("OptionSlider.stopIndicator.height", 4); radius: Theme.get("OptionSlider.stopIndicator.radius", 2)
                color: root.activeColor
            }
        }
    }

    handle: Rectangle {
        x: root.leftPadding + root.handleX + (Theme.get("OptionSlider.Rectangle.x", 4) - width) / 2
        y: root.topPadding + root.availableHeight / 2 - height / 2
        width: root.pressed ? Theme.get("OptionSlider.Rectangle.width", 2) : Theme.get("OptionSlider.Rectangle.width2", 4)
        height: Theme.get("OptionSlider.Rectangle.height", 44)
        radius: Theme.get("OptionSlider.Rectangle.radius", 2)
        color: root.activeColor
    }

    HoverHandler { cursorShape: Qt.PointingHandCursor }
}
