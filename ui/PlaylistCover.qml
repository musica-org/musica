import QtQuick
import QtQuick.Effects

// A playlist's picture: the same-name image beside the .m3u8 if there is one,
// otherwise a Spotify-like 2x2 mosaic of the first four different album
// covers; with fewer than four, the first cover; with none, the ♪ placeholder.
// Rounded as a whole by the theme's coverRadius, like CoverArt.
Item {
    id: root

    readonly property real cornerRadius: Theme.coverRadius * width / Theme.coverSize
    layer.enabled: cornerRadius > 0
    layer.effect: MultiEffect {
        maskEnabled: true
        maskSource: mask
        maskThresholdMin: 0.5
        maskSpreadAtMin: 1.0
    }

    Rectangle {
        id: mask
        anchors.fill: parent
        radius: root.cornerRadius
        visible: false
        layer.enabled: root.cornerRadius > 0
    }

    property url picture
    property var mosaic: []

    readonly property bool useMosaic: picture.toString() === "" && mosaic.length >= 4

    CoverArt {
        anchors.fill: parent
        cornerRadius: 0 // the whole picture is rounded above
        visible: !root.useMosaic
        source: root.picture.toString() !== "" ? root.picture
                : root.mosaic.length > 0 ? root.mosaic[0] : ""
    }

    Grid {
        anchors.fill: parent
        visible: root.useMosaic
        columns: 2
        Repeater {
            model: root.useMosaic ? root.mosaic.slice(0, 4) : []
            delegate: CoverArt {
                required property string modelData
                width: root.width / 2
                height: root.height / 2
                cornerRadius: 0
                source: modelData
            }
        }
    }
}
