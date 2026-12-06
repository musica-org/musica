import QtQuick
import QtQuick.Controls.Basic
import Musica.Core

// Options > audio (Figma: Desktop - 13). The "input device" row is left out:
// Musica never records. Row centres at 125 + n*87, as in the general tab.
// ReplayGain and the equalizer aren't in the Figma: they follow the rows
// above (docs/steps/08-equalizer-replaygain.md). The tab scrolls when the
// window is too short for all of it.
Flickable {
    id: root

    contentWidth: width
    contentHeight: eqBands.y + eqBands.height + 48
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: ScrollBar { policy: root.contentHeight > root.height ? ScrollBar.AsNeeded : ScrollBar.AlwaysOff }

    component Value: Text {
        anchors.verticalCenter: parent.verticalCenter
        color: Theme.textSecondary
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontField
    }

    OptionRow {
        y: 125 - height / 2
        label: "output device"
        Dropdown {
            id: deviceBox
            readonly property var devices: Player.outputDevices
            readonly property int savedIndex: devices.findIndex(d => d.id === Player.outputDevice)
            model: devices.map(d => d.name)
            currentIndex: Math.max(0, savedIndex)
            // The chosen device is unplugged: playback uses the default meanwhile.
            displayText: savedIndex < 0 ? "not connected, using default" : currentText
            onActivated: (index) => Player.outputDevice = devices[index].id
        }
    }

    OptionRow {
        y: 212 - height / 2
        label: "global app volume"
        OptionSlider {
            id: maxSlider
            anchors.verticalCenter: parent.verticalCenter
            from: 0.1
            to: 1.0
            stepSize: 0.05
            snapMode: Slider.SnapAlways
            value: Player.globalVolume
            onMoved: Player.globalVolume = value
        }
        Value {
            x: maxSlider.width + 20
            text: Math.round(Player.globalVolume * 100) + "%"
        }
    }

    OptionRow {
        y: 299 - height / 2
        label: "crossfade?"
        OptionCheckBox {
            // Figma: right after the label (x=238 on the canvas).
            x: 238 - 551
            anchors.verticalCenter: parent.verticalCenter
            checked: Player.crossfade
            onToggled: (on) => Player.crossfade = on
        }
        Value {
            visible: !Player.crossfade
            text: "off: songs still play back to back, without gaps"
            font.pixelSize: Theme.fontBody
        }
    }

    OptionRow {
        y: 386 - height / 2
        labelX: 128
        label: "how much?"
        enabled: Player.crossfade

        // "0s ——— 5s" scale above the slider (Figma).
        Item {
            x: -8
            y: -22
            width: fadeSlider.width
            height: 28
            Text {
                id: zero
                anchors.verticalCenter: parent.verticalCenter
                text: "0s"
                color: Theme.textPrimary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontField
            }
            Rectangle {
                anchors.left: zero.right
                anchors.leftMargin: 6
                anchors.right: five.left
                anchors.rightMargin: 6
                anchors.verticalCenter: parent.verticalCenter
                height: 1
                color: Theme.textPrimary
            }
            Text {
                id: five
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                text: "5s"
                color: Theme.textPrimary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontField
            }
        }
        OptionSlider {
            id: fadeSlider
            x: -8
            y: 14
            width: 354
            showStop: true
            from: 0
            to: 5
            stepSize: 0.5
            snapMode: Slider.SnapAlways
            value: Player.crossfadeSeconds
            onMoved: Player.crossfadeSeconds = value
        }
        Value {
            x: fadeSlider.x + fadeSlider.width + 20
            y: fadeSlider.y + fadeSlider.height / 2 - height / 2
            anchors.verticalCenter: undefined
            text: Player.crossfadeSeconds.toFixed(1) + "s"
        }
    }

    OptionRow {
        y: 473 - height / 2
        label: "replaygain"
        Dropdown {
            id: rgBox
            model: ["off", "track", "album", "global"]
            currentIndex: Player.replayGain
            onActivated: (index) => Player.replayGain = index
        }
        Value {
            // Under the dropdown: what the playing song gets.
            anchors.verticalCenter: undefined
            y: rgBox.height + 6
            font.pixelSize: Theme.fontBody
            // Songs without tags are measured in the background after a scan.
            readonly property int songsLeft: Library.loudnessLeft
            readonly property string progress: songsLeft > 0 ? " · measuring loudness, " + songsLeft
                                                               + (songsLeft === 1 ? " song" : " songs") + " to go" : ""
            text: {
                if (Player.replayGain === 0)
                    return "off: every song plays at its own loudness"
                if (!Player.hasTrack)
                    return ["", "every song at about the same loudness",
                            "albums keep their quiet and loud songs",
                            "album gain for albums played in order, track gain for the rest"][Player.replayGain]
                           + progress
                const g = Player.currentReplayGain
                if (isNaN(g))
                    return (songsLeft > 0 ? "this song isn't measured yet" : "this song couldn't be measured") + progress
                return "this song: " + (g > 0 ? "+" : "") + g.toFixed(1) + " dB" + progress
            }
        }
    }

    OptionRow {
        y: 560 - height / 2
        label: "equalizer?"
        OptionCheckBox {
            x: 238 - 551 // like crossfade?: right after the label
            anchors.verticalCenter: parent.verticalCenter
            checked: Player.equalizer
            onToggled: (on) => Player.equalizer = on
        }
        Dropdown {
            enabled: Player.equalizer
            opacity: enabled ? 1.0 : 0.4
            readonly property var presets: Player.equalizerPresets
            model: presets
            currentIndex: presets.indexOf(Player.equalizerPreset)
            displayText: currentIndex < 0 ? Player.equalizerPreset : currentText // "custom"
            onActivated: (index) => Player.equalizerPreset = presets[index]
        }
    }

    // 10 bands, 31 Hz … 16 kHz, -12…+12 dB: the value above each slider, the
    // frequency below. Double-click a slider to put it back to 0.
    Row {
        id: eqBands
        x: 36
        y: 560 + 41
        width: 551 + 337 - x
        height: 240
        enabled: Player.equalizer
        opacity: enabled ? 1.0 : 0.4

        Repeater {
            model: ["31", "62", "125", "250", "500", "1k", "2k", "4k", "8k", "16k"]
            delegate: Item {
                id: band
                required property int index
                required property string modelData
                readonly property real gain: Player.equalizerGains[index]
                width: eqBands.width / 10
                height: eqBands.height

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: (band.gain > 0 ? "+" : "") + band.gain
                    color: Theme.textSecondary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontBody
                }
                Item {
                    y: 32
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 44
                    height: parent.height - 64
                    OptionSlider {
                        // The audio-tab slider, turned upright.
                        anchors.centerIn: parent
                        width: parent.height
                        rotation: -90
                        from: -12
                        to: 12
                        stepSize: 0.5
                        snapMode: Slider.SnapAlways
                        value: band.gain
                        onMoved: Player.setEqualizerGain(band.index, value)
                    }
                    TapHandler {
                        onDoubleTapped: Player.setEqualizerGain(band.index, 0)
                    }
                }
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.bottom: parent.bottom
                    text: band.modelData
                    color: Theme.textPrimary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontField
                }
            }
        }
    }
}
