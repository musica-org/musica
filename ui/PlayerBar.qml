import QtQuick
import QtQuick.Controls.Basic
import Musica.Core

// Bottom player bar (Figma: Rectangle 2 at y=909, 115px tall).
Rectangle {
    id: root

    property bool queueOpen: false
    /// The open plugin panel's key ("plugin/id"), or "".
    property string openPanel: ""
    signal settingsClicked()
    signal menuClicked()
    /// A plugin panel was picked (Plugins.panels key): open or close it.
    signal panelClicked(string key)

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
    readonly property real timeWidth: Theme.get("PlayerBar.timeWidth", 56)
    readonly property real timeGap: Theme.get("PlayerBar.timeGap", 12)
    // Shuffle and repeat sit outside the times (not in the Figma, which has
    // no design for them): their size, and their gap to the times.
    readonly property real modeSize: Theme.get("PlayerBar.modeSize", 24)
    readonly property real modeGap: Theme.get("PlayerBar.modeGap", 12)
    readonly property real sideWidth: timeGap + timeWidth + modeGap + modeSize
    // Half the width of the middle block (title column, or bar plus times and
    // shuffle / repeat, whichever is wider), so the right-side controls can
    // make room for it.
    readonly property real centerHalfWidth: Math.max(nowPlaying.width / 2, progress.width / 2 + sideWidth)
    // The right-side controls with only the speaker icon (no volume slider),
    // and the least gap between them and the middle block.
    readonly property real rightMinWidth: rightControls.anchors.rightMargin + speaker.width
                                          + queueButton.width + settingsButton.width + 2 * rightControls.spacing
                                          + (panelsButton.visible ? panelsButton.width + rightControls.spacing : 0)
    readonly property real controlsGap: Theme.get("PlayerBar.controlsGap", 24)

    // Transport: prev / play-pause / next, 32px icons, 34px apart, starting 55px from the left.
    Row {
        x: Theme.get("PlayerBar.transport.x", 55)
        anchors.verticalCenter: parent.verticalCenter
        spacing: Theme.get("PlayerBar.transport.spacing", 34)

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
        id: nowPlaying
        anchors.horizontalCenter: parent.horizontalCenter
        y: Theme.get("PlayerBar.nowPlaying.y", 12)
        width: Theme.get("PlayerBar.nowPlaying.width", 481)
        spacing: 0

        Text {
            width: parent.width
            height: Theme.get("PlayerBar.nowPlaying.titleHeight", 32)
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
            height: Theme.get("PlayerBar.nowPlaying.subtitleHeight", 24)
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
        width: Math.max(Theme.get("PlayerBar.progress.minWidth", 120),
                        Math.min(Theme.get("PlayerBar.progress.width", 472),
                                 2 * (root.width / 2 - root.rightMinWidth - root.controlsGap - root.sideWidth)))
        height: Theme.get("PlayerBar.progress.height", 10)
        anchors.horizontalCenter: parent.horizontalCenter
        y: Theme.get("PlayerBar.progress.y", 79)

        readonly property real fraction: Player.duration > 0
                                         ? Math.min(1, Player.position / Player.duration) : 0

        Rectangle {
            anchors.fill: parent
            radius: Theme.trackRadius
            color: Theme.track
        }
        Rectangle {
            width: Math.max(height, parent.width * progress.fraction)
            height: parent.height
            radius: Theme.trackRadius
            color: Theme.accent
            visible: Player.hasTrack
        }
        MouseArea {
            anchors.fill: parent
            anchors.margins: Theme.get("PlayerBar.progress.hitMargin", -8) // easier to hit
            enabled: Player.hasTrack
            cursorShape: Qt.PointingHandCursor
            onClicked: (mouse) => Player.seekFraction((mouse.x + anchors.margins) / progress.width)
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
        font.pixelSize: Theme.get("PlayerBar.TimeLabel.fontSize", 14)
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
        toolTip: Player.shuffle ? qsTr("shuffle: on") : qsTr("shuffle: off")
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
        toolTip: Player.repeat === Player.RepeatOne ? qsTr("repeat: this song")
                 : Player.repeat === Player.RepeatAll ? qsTr("repeat: the queue")
                 : qsTr("repeat: off")
        onClicked: Player.cycleRepeat()
    }

    // Right side: volume, menu, settings.
    Row {
        id: rightControls
        anchors.right: parent.right
        anchors.rightMargin: Theme.get("PlayerBar.rightControls.rightMargin", 64)
        anchors.verticalCenter: parent.verticalCenter
        spacing: Theme.get("PlayerBar.rightControls.spacing", 48)

        // Volume: speaker icon (click to mute) + slider. The slider is a share
        // of the "global app volume" option. On narrow windows only the icon
        // shows, and hovering it pops the slider up vertically above it (not
        // in the Figma); the mouse wheel over it changes the volume too.
        Row {
            id: volume
            anchors.verticalCenter: parent.verticalCenter
            spacing: Theme.get("PlayerBar.volume.spacing", 12)

            // Room between the middle block and the menu/settings buttons.
            readonly property real room: root.width / 2 - root.centerHalfWidth - root.rightMinWidth - spacing - root.controlsGap
            readonly property real sliderWidth: Math.min(Theme.get("PlayerBar.volume.sliderWidth", 120), room)

            IconButton {
                id: speaker
                anchors.verticalCenter: parent.verticalCenter
                source: Player.volume <= 0 ? Theme.iconSource("volume_off")
                        : Player.volume < 1 / 3 ? Theme.iconSource("volume_mute")
                        : Player.volume < 2 / 3 ? Theme.iconSource("volume_down")
                        : Theme.iconSource("volume_up")
                // The pop-up slider shows the level itself.
                toolTip: !volumeTrack.visible ? ""
                         : Player.volume <= 0 ? qsTr("unmute")
                         : qsTr("volume %1%").arg(Math.round(Player.volume * 100))
                onClicked: Player.toggleMute()
                onHoveredChanged: {
                    if (hovered && !volumeTrack.visible)
                        volumePopup.open()
                    else
                        volumeHide.restart()
                }
            }

            // Vertical slider above the speaker when the bar has no room for
            // the flat one. Stays open while the mouse is on the icon or on
            // it (or dragging), and closes a moment after it leaves both.
            Popup {
                id: volumePopup
                parent: speaker
                x: (speaker.width - width) / 2
                y: -height - Theme.get("PlayerBar.volumePopup.gap", 20)
                width: Theme.get("PlayerBar.volumePopup.width", 44)
                height: Theme.get("PlayerBar.volumePopup.height", 160)
                padding: Theme.get("PlayerBar.volumePopup.padding", 16)
                closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent
                focus: false

                background: Rectangle {
                    radius: width / 2
                    color: Theme.surface
                    border.color: Theme.menuBorder
                    border.width: Theme.get("PlayerBar.volumePopup.borderWidth", 1)
                }

                contentItem: Item {
                    HoverHandler {
                        id: popupHover
                        onHoveredChanged: if (!hovered) volumeHide.restart()
                    }

                    Rectangle { // track
                        id: verticalTrack
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: Theme.get("PlayerBar.volumeTrack.height", 10)
                        height: parent.height
                        radius: Theme.trackRadius
                        color: Theme.track

                        Rectangle { // level, from the bottom
                            anchors.bottom: parent.bottom
                            width: parent.width
                            height: Math.max(width, parent.height * Player.volume)
                            radius: Theme.trackRadius
                            color: Theme.accent
                            visible: Player.volume > 0
                        }
                    }
                    MouseArea {
                        id: verticalMouse
                        anchors.fill: parent
                        anchors.margins: Theme.get("PlayerBar.volumePopup.hitMargin", -8)
                        cursorShape: Qt.PointingHandCursor
                        function set(mouseY) {
                            const f = 1 - (mouseY + anchors.margins) / verticalTrack.height
                            Player.volume = Math.max(0, Math.min(1, f))
                        }
                        onPressed: (mouse) => set(mouse.y)
                        onPositionChanged: (mouse) => { if (pressed) set(mouse.y) }
                        onReleased: volumeHide.restart()
                    }
                    WheelHandler {
                        target: null
                        onWheel: (event) => {
                            Player.volume += event.angleDelta.y > 0 ? 0.05 : -0.05
                        }
                    }
                }
            }
            Timer {
                id: volumeHide
                interval: Theme.get("PlayerBar.volumePopup.hideDelay", 300) // not an animation: never 0
                onTriggered: {
                    if (volumeTrack.visible || (!speaker.hovered && !popupHover.hovered && !verticalMouse.pressed))
                        volumePopup.close()
                }
            }

            Item {
                id: volumeTrack
                visible: volume.sliderWidth >= 60
                onVisibleChanged: if (visible) volumePopup.close()
                width: visible ? volume.sliderWidth : 0
                height: Theme.get("PlayerBar.volumeTrack.height", 10)
                anchors.verticalCenter: parent.verticalCenter

                Rectangle {
                    anchors.fill: parent
                    radius: Theme.trackRadius
                    color: Theme.track
                }
                Rectangle {
                    width: Math.max(height, parent.width * Player.volume)
                    height: parent.height
                    radius: Theme.trackRadius
                    color: Theme.accent
                    visible: Player.volume > 0
                }
                MouseArea {
                    anchors.fill: parent
                    anchors.margins: Theme.get("PlayerBar.volumeTrack.hitMargin", -8) // easier to hit
                    cursorShape: Qt.PointingHandCursor
                    function set(mouseX) {
                        const f = Math.max(0, Math.min(1, (mouseX + anchors.margins) / volumeTrack.width))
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

        // Plugin panels (not in the Figma): shown when a plugin has one. One
        // panel opens and closes with it; several are picked from a menu.
        IconButton {
            id: panelsButton
            readonly property var panels: Plugins.panels
            visible: panels.length > 0
            anchors.verticalCenter: parent.verticalCenter
            source: Theme.iconSource("extension")
            toolTip: panels.length === 1 ? panels[0].title : qsTr("plugins")
            onClicked: {
                if (panels.length === 1)
                    root.panelClicked(panels[0].key)
                else
                    panelsMenu.popup(panelsButton, 0, -panelsMenu.implicitHeight)
            }
            Menu {
                id: panelsMenu
                topPadding: Theme.get("Menu.padding", 8)
                bottomPadding: Theme.get("Menu.padding", 8)
                background: Rectangle {
                    implicitWidth: Theme.get("Menu.width", 220)
                    radius: Theme.tabRadius
                    color: Theme.surfaceHigh
                    border.color: Theme.menuBorder
                }
                Instantiator {
                    model: panelsButton.panels
                    delegate: MenuEntry {
                        required property var modelData
                        text: modelData.title === modelData.name ? modelData.title
                                                                 : qsTr("%1 (%2)").arg(modelData.title).arg(modelData.name)
                        iconSource: Theme.iconSource("extension")
                        onTriggered: root.panelClicked(modelData.key)
                    }
                    onObjectAdded: (index, object) => panelsMenu.insertItem(index, object)
                    onObjectRemoved: (index, object) => panelsMenu.removeItem(object)
                }
            }
        }
        IconButton {
            id: queueButton
            source: root.queueOpen ? Theme.iconSource("menu_open") : Theme.iconSource("menu")
            toolTip: root.queueOpen ? qsTr("hide queue") : qsTr("show queue")
            onClicked: root.menuClicked()
        }
        IconButton {
            id: settingsButton
            source: Theme.iconSource("settings")
            badge: ThemeCatalog.updates + PluginCatalog.updates > 0
            toolTip: badge ? qsTr("there are updates for your themes or plugins") : ""
            onClicked: root.settingsClicked()
        }
    }
}
