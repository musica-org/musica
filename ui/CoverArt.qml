import QtQuick
import QtQuick.Effects

// Album artwork, or a grey placeholder with a note when there is none.
// Rounded by the theme's coverRadius (scaled to this cover's size); the mask
// only exists when the radius isn't 0, so square covers cost nothing extra.
Rectangle {
    id: root

    property url source
    property real cornerRadius: Theme.coverRadius * width / Theme.coverSize

    color: Theme.surfaceHigh
    radius: cornerRadius

    Image {
        id: img
        anchors.fill: parent
        source: root.source
        sourceSize: Qt.size(root.width * 2, root.height * 2)
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        layer.enabled: root.cornerRadius > 0
        layer.effect: MultiEffect {
            maskEnabled: true
            maskSource: mask
            maskThresholdMin: 0.5
            maskSpreadAtMin: 1.0
        }
    }

    Rectangle {
        id: mask
        anchors.fill: parent
        radius: root.cornerRadius
        visible: false
        layer.enabled: root.cornerRadius > 0
    }

    Text {
        anchors.centerIn: parent
        visible: img.status !== Image.Ready
        text: "♪"
        color: Theme.textSecondary
        font.pixelSize: root.height * Theme.get("CoverArt.noteSize", 0.35)
    }
}
