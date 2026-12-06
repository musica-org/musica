import QtQuick
import Musica.Core

// Bottom player bar (Figma: Rectangle 2 at y=909, 115px tall).
Rectangle {
    id: root

    property bool queueOpen: false
    signal settingsClicked()
    signal menuClicked()

    implicitHeight: Theme.playerBarHeight
    color: Theme.surface
    radius: Theme.barRadius

    /// m:ss, or h:mm:ss for an hour or more.
    function formatTime(ms) {
        const s = Math.max(0, Math.floor(ms / 1000))
        const h = Math.floor(s / 3600)
        const m = Math.floor(s / 60) % 60
        const ss = String(s % 60).padStart(2, "0")
        return h > 0 ? h + ":" + String(m).padStart(2, "0") + ":" + ss : m + ":" + ss
    }

    // Time labels either side of the progress bar: their width, and their gap to it.
    readonly property real timeWidth: 56
    readonly property real timeGap: 12
    // Shuffle and repeat sit outside the times (not in the Figma, which has
    // no design for them): their size, and their gap to the times.
    readonly property real modeSize: 24
    readonly property real modeGap: 12
    readonly property real sideWidth: timeGap + timeWidth + modeGap + modeSize
    // Half the width of the middle block (title column, or bar plus times and
    // shuffle / repeat, whichever is wider), so the right-side controls can
    // make room for it.
    readonly property real centerHalfWidth: Math.max(481 / 2, progress.width / 2 + sideWidth)

    // Transport: prev / play-pause / next, 32px icons, 34px apart, starting 55px from the left.
    Row {
        x: 55
        anchors.verticalCenter: parent.verticalCenter
        spacing: 34

        IconButton {
            source: Theme.iconSource("skip_previous_filled")
            enabled: Player.hasTrack
            onClicked: Player.previous()
        }
        IconButton {
            source: Player.playing ? Theme.iconSource("pause") : Theme.iconSource("play_arrow_filled")
            enabled: Player.hasTrack
            onClicked: Player.toggle()
        }
        IconButton {
            source: Theme.iconSource("skip_next_filled")
            enabled: Player.hasTrack
            onClicked: Player.next()
        }
    }

    // Now playing: song title, then "album · artist" underneath; progress below.
    Column {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 12
        width: 481
        spacing: 0

        Text {
            width: parent.width
            height: 32
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            text: Player.title
            color: Theme.accent
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontNowPlaying
            elide: Text.ElideRight
        }
        Text {
            width: parent.width
            height: 24
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            visible: Player.hasTrack
            text: [Player.album, Player.artist].filter(s => s.length > 0).join(" · ")
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontBody
            elide: Text.ElideRight
        }
    }

    Item {
        id: progress
        // 472 in the Figma; narrower on small windows so the times and
        // shuffle / repeat stay clear of the transport buttons and the
        // right-side controls (256px with their margin, plus a 24px gap).
        width: Math.max(120, Math.min(472, 2 * (root.width / 2 - 256 - 24 - root.sideWidth)))
        height: 10
        anchors.horizontalCenter: parent.horizontalCenter
        y: 79

        readonly property real fraction: Player.duration > 0
                                         ? Math.min(1, Player.position / Player.duration) : 0

        Rectangle {
            anchors.fill: parent
            radius: 5
            color: Theme.track
        }
        Rectangle {
            width: Math.max(height, parent.width * progress.fraction)
            height: parent.height
            radius: 5
            color: Theme.accent
            visible: Player.hasTrack
        }
        MouseArea {
            anchors.fill: parent
            anchors.margins: -8 // easier to hit
            enabled: Player.hasTrack
            cursorShape: Qt.PointingHandCursor
            onClicked: (mouse) => Player.seekFraction((mouse.x - 8) / progress.width)
        }
    }

    // Elapsed time on the left of the bar, time left on the right. Whole
    // seconds, so the two always add up to the song's length.
    component TimeLabel: Text {
        width: root.timeWidth
        anchors.verticalCenter: progress.verticalCenter
        visible: Player.hasTrack && Player.duration > 0
        color: Theme.textSecondary
        font.family: Theme.fontFamily
        font.pixelSize: 14
    }
    TimeLabel {
        id: elapsed
        anchors.right: progress.left
        anchors.rightMargin: root.timeGap
        horizontalAlignment: Text.AlignRight
        text: root.formatTime(Player.position)
    }
    TimeLabel {
        id: remaining
        anchors.left: progress.right
        anchors.leftMargin: root.timeGap
        horizontalAlignment: Text.AlignLeft
        text: "-" + root.formatTime(Math.floor(Player.duration / 1000) * 1000
                                    - Math.floor(Player.position / 1000) * 1000)
    }

    // Shuffle (left of the times) and repeat (right). Accent-colored when on.
    IconButton {
        anchors.right: elapsed.left
        anchors.rightMargin: root.modeGap
        anchors.verticalCenter: progress.verticalCenter
        size: root.modeSize
        source: Player.shuffle ? Theme.iconSource("shuffle_on") : Theme.iconSource("shuffle")
        toolTip: Player.shuffle ? "shuffle: on" : "shuffle: off"
        onClicked: Player.shuffle = !Player.shuffle
    }
    IconButton {
        anchors.left: remaining.right
        anchors.leftMargin: root.modeGap
        anchors.verticalCenter: progress.verticalCenter
        size: root.modeSize
        source: Player.repeat === Player.RepeatOne ? Theme.iconSource("repeat_one_on")
                : Player.repeat === Player.RepeatAll ? Theme.iconSource("repeat_on")
                : Theme.iconSource("repeat")
        toolTip: Player.repeat === Player.RepeatOne ? "repeat: this song"
                 : Player.repeat === Player.RepeatAll ? "repeat: the queue"
                 : "repeat: off"
        onClicked: Player.cycleRepeat()
    }

    // Right side: volume, menu, settings.
    Row {
        id: rightControls
        anchors.right: parent.right
        anchors.rightMargin: 64
        anchors.verticalCenter: parent.verticalCenter
        spacing: 48

        // Volume: speaker icon (click to mute) + slider. The slider is a share
        // of the "global app volume" option. On narrow windows only the icon
        // shows; the mouse wheel over it changes the volume too.
        Row {
            id: volume
            anchors.verticalCenter: parent.verticalCenter
            spacing: 12

            // Room between the middle block and the menu/settings buttons.
            readonly property real room: root.width / 2 - root.centerHalfWidth - 64 - 32 * 2 - 48 * 2 - 32 - 12 - 24
            readonly property real sliderWidth: Math.min(120, room)

            IconButton {
                id: speaker
                anchors.verticalCenter: parent.verticalCenter
                source: Player.volume <= 0 ? Theme.iconSource("volume_off")
                        : Player.volume < 1 / 3 ? Theme.iconSource("volume_mute")
                        : Player.volume < 2 / 3 ? Theme.iconSource("volume_down")
                        : Theme.iconSource("volume_up")
                toolTip: Player.volume <= 0 ? "unmute"
                         : "volume " + Math.round(Player.volume * 100) + "%"
                onClicked: Player.toggleMute()
            }

            Item {
                id: volumeTrack
                visible: volume.sliderWidth >= 60
                width: visible ? volume.sliderWidth : 0
                height: 10
                anchors.verticalCenter: parent.verticalCenter

                Rectangle {
                    anchors.fill: parent
                    radius: 5
                    color: Theme.track
                }
                Rectangle {
                    width: Math.max(height, parent.width * Player.volume)
                    height: parent.height
                    radius: 5
                    color: Theme.accent
                    visible: Player.volume > 0
                }
                MouseArea {
                    anchors.fill: parent
                    anchors.margins: -8 // easier to hit
                    cursorShape: Qt.PointingHandCursor
                    function set(mouseX) {
                        const f = Math.max(0, Math.min(1, (mouseX - 8) / volumeTrack.width))
                        Player.volume = f
                    }
                    onPressed: (mouse) => set(mouse.x)
                    onPositionChanged: (mouse) => { if (pressed) set(mouse.x) }
                }
            }

            WheelHandler {
                target: null
                onWheel: (event) => {
                    Player.volume += event.angleDelta.y > 0 ? 0.05 : -0.05
                }
            }
        }

        IconButton {
            source: root.queueOpen ? Theme.iconSource("menu_open") : Theme.iconSource("menu")
            toolTip: root.queueOpen ? "hide queue" : "show queue"
            onClicked: root.menuClicked()
        }
        IconButton {
            source: Theme.iconSource("settings")
            onClicked: root.settingsClicked()
        }
    }
}
