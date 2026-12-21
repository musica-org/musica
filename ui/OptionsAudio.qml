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
    contentHeight: eqBands.y + eqBands.height + Theme.get("OptionsAudio.contentHeight", 48)
    clip: true
    boundsBehavior: Flickable.StopAtBounds

    // Rows sit on a fixed pitch (Figma: 125, 212, … 560, centred there).
    function rowY(n) { return Theme.get("OptionRow.firstY", 125) + n * Theme.get("OptionRow.pitch", 87) }
    ScrollBar.vertical: ScrollBar { policy: root.contentHeight > root.height ? ScrollBar.AsNeeded : ScrollBar.AlwaysOff }

    component Value: Text {
        anchors.verticalCenter: parent.verticalCenter
        color: Theme.textSecondary
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontField
    }

    OptionRow {
        y: root.rowY(0) - height / 2
        label: qsTr("output device")
        Dropdown {
            id: deviceBox
            readonly property var devices: Player.outputDevices
            readonly property int savedIndex: devices.findIndex(d => d.id === Player.outputDevice)
            // "system default" is Musica's own name (Player.cpp); the others are the OS's.
            model: devices.map(d => qsTranslate("Player", d.name))
            currentIndex: Math.max(0, savedIndex)
            // The chosen device is unplugged: playback uses the default meanwhile.
            displayText: savedIndex < 0 ? qsTr("not connected, using default") : currentText
            onActivated: (index) => Player.outputDevice = devices[index].id
        }
    }

    OptionRow {
        y: root.rowY(1) - height / 2
        label: qsTr("global app volume")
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
            x: maxSlider.width + Theme.get("OptionsAudio.Value.x", 20)
            text: Math.round(Player.globalVolume * 100) + "%"
        }
    }

    OptionRow {
        id: crossfadeRow
        y: root.rowY(2) - height / 2
        label: qsTr("crossfade?")
        OptionCheckBox {
            // Figma: right after the label (x=238 on the canvas), pushed
            // right when a translation makes the label longer.
            x: Math.max(Theme.get("OptionsAudio.checkboxX", 238), crossfadeRow.labelRight + Theme.get("OptionsAudio.checkboxGap", 15)) - Theme.get("OptionRow.slot.x", 551)
            anchors.verticalCenter: parent.verticalCenter
            checked: Player.crossfade
            onToggled: (on) => Player.crossfade = on
        }
    }

    OptionRow {
        y: root.rowY(3) - height / 2
        labelX: Theme.get("OptionsAudio.crossfadeLengthLabelX", 128)
        label: qsTr("how much?")
        enabled: Player.crossfade

        // "0s ——— 5s" scale above the slider (Figma).
        Item {
            x: Theme.get("OptionsAudio.Item.x", -8)
            y: Theme.get("OptionsAudio.Item.y", -22)
            width: fadeSlider.width
            height: Theme.get("OptionsAudio.Item.height", 28)
            Text {
                id: zero
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("%1s").arg(0)
                color: Theme.textPrimary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontField
            }
            Rectangle {
                anchors.left: zero.right
                anchors.leftMargin: Theme.get("OptionsAudio.Rectangle.leftMargin", 6)
                anchors.right: five.left
                anchors.rightMargin: Theme.get("OptionsAudio.Rectangle.rightMargin", 6)
                anchors.verticalCenter: parent.verticalCenter
                height: Theme.get("OptionsAudio.Rectangle.height", 1)
                color: Theme.textPrimary
            }
            Text {
                id: five
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("%1s").arg(5)
                color: Theme.textPrimary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontField
            }
        }
        OptionSlider {
            id: fadeSlider
            x: Theme.get("OptionsAudio.fadeSlider.x", -8)
            y: Theme.get("OptionsAudio.fadeSlider.y", 14)
            width: Theme.get("OptionsAudio.fadeSlider.width", 354)
            showStop: true
            from: 0
            to: 5
            stepSize: 0.5
            snapMode: Slider.SnapAlways
            value: Player.crossfadeSeconds
            onMoved: Player.crossfadeSeconds = value
        }
        Value {
            x: fadeSlider.x + fadeSlider.width + Theme.get("OptionsAudio.Value.x", 20)
            y: fadeSlider.y + fadeSlider.height / 2 - height / 2
            anchors.verticalCenter: undefined
            text: qsTr("%1s").arg(Player.crossfadeSeconds.toFixed(1))
        }
    }

    OptionRow {
        y: root.rowY(4) - height / 2
        label: qsTr("ReplayGain")
        Dropdown {
            id: rgBox
            model: [qsTr("off"), qsTr("track"), qsTr("album"), qsTr("global")]
            currentIndex: Player.replayGain
            onActivated: (index) => Player.replayGain = index
        }
        Value {
            // Under the dropdown: what the playing song gets.
            anchors.verticalCenter: undefined
            y: rgBox.height + Theme.get("OptionsAudio.Value.y", 6)
            font.pixelSize: Theme.fontBody
            // Songs without tags are measured in the background after a scan.
            readonly property int songsLeft: Library.loudnessLeft
            readonly property string progress: songsLeft === 1 ? " · " + qsTr("measuring loudness, 1 song to go")
                                             : songsLeft > 1 ? " · " + qsTr("measuring loudness, %1 songs to go").arg(songsLeft)
                                             : ""
            text: {
                if (Player.replayGain === 0)
                    return qsTr("every song plays at its own loudness")
                if (!Player.hasTrack)
                    return ["", qsTr("every song at about the same loudness"),
                            qsTr("albums keep their quiet and loud songs"),
                            qsTr("album gain for albums played in order, track gain for the rest")][Player.replayGain]
                           + progress
                const g = Player.currentReplayGain
                if (isNaN(g))
                    return (songsLeft > 0 ? qsTr("this song isn't measured yet") : qsTr("this song couldn't be measured")) + progress
                return qsTr("this song: %1 dB").arg((g > 0 ? "+" : "") + g.toFixed(1)) + progress
            }
        }
    }

    OptionRow {
        id: equalizerRow
        y: root.rowY(5) - height / 2
        label: qsTr("equalizer?")
        OptionCheckBox {
            // like crossfade?: right after the label
            x: Math.max(Theme.get("OptionsAudio.checkboxX", 238), equalizerRow.labelRight + Theme.get("OptionsAudio.checkboxGap", 15)) - Theme.get("OptionRow.slot.x", 551)
            anchors.verticalCenter: parent.verticalCenter
            checked: Player.equalizer
            onToggled: (on) => Player.equalizer = on
        }
        Dropdown {
            enabled: Player.equalizer
            opacity: enabled ? 1.0 : Theme.disabledOpacity
            readonly property var presets: Player.equalizerPresets
            // Preset names are also the saved setting: shown translated, kept in English.
            model: presets.map(p => qsTranslate("Player", p))
            currentIndex: presets.indexOf(Player.equalizerPreset)
            displayText: currentIndex < 0 ? qsTranslate("Player", Player.equalizerPreset) : currentText // "custom"
            onActivated: (index) => Player.equalizerPreset = presets[index]
        }
    }

    // 10 bands, 31 Hz … 16 kHz, -12…+12 dB: the value above each slider, the
    // frequency below. Double-click a slider to put it back to 0.
    Row {
        id: eqBands
        x: Theme.pageMargin
        y: root.rowY(5) + Theme.get("OptionsAudio.eqBands.gap", 41)
        width: Theme.get("OptionRow.slot.x", 551) + Theme.get("OptionRow.slot.width", 337) - x
        height: Theme.get("OptionsAudio.eqBands.height", 240)
        enabled: Player.equalizer
        opacity: enabled ? 1.0 : Theme.disabledOpacity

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
                    y: Theme.get("OptionsAudio.band.Item.y", 32)
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: Theme.get("OptionsAudio.band.Item.width", 44)
                    height: parent.height - Theme.get("OptionsAudio.band.Item.height", 64)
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
