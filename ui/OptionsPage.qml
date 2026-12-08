import QtQuick

// Options screen (Figma: Desktop - 12…19). Back chevron, "options" heading,
// tab row; general, files, audio, hotkeys and credits are functional; themes,
// plugins and updates are placeholders.
Item {
    id: root

    required property QtObject settings   // app Settings (language, startupTab, libraryView, closeToTray)
    property int currentTab: 0
    signal back()
    signal browseThemes()   // options › themes › "get new themes"
    signal browsePlugins()  // options › plugins › "get new plugins"

    readonly property var tabs: [qsTr("general"), qsTr("files"), qsTr("audio"), qsTr("hotkeys"),
                                 qsTr("themes"), qsTr("plugins"), qsTr("updates"), qsTr("credits")]

    IconButton {
        x: Theme.pageMargin
        y: Theme.get("Header.backButtonY", 14)
        size: Theme.get("Header.backButtonSize", 75)
        source: Theme.iconSource("chevron_backward")
        onClicked: root.back()
    }

    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        height: Theme.get("Header.headingHeight", 102)
        verticalAlignment: Text.AlignVCenter
        text: qsTr("options")
        color: Theme.textPrimary
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontHeading
    }

    // Tab row: 60px track, selected tab fully rounded.
    Rectangle {
        id: tabBar
        x: Theme.pageMargin
        y: Theme.get("OptionsPage.tabBar.y", 101)
        width: parent.width - Theme.get("OptionsPage.tabBar.width", 72)
        height: Theme.get("OptionsPage.tabBar.height", 60)
        radius: Theme.tabRadius
        color: Theme.surfaceHigh

        readonly property real tabWidth: width / root.tabs.length

        Rectangle {
            x: root.currentTab * tabBar.tabWidth
            width: tabBar.tabWidth
            height: parent.height
            radius: Theme.tabRadius
            color: Theme.accent
            Behavior on x { NumberAnimation { duration: Theme.duration("OptionsPage.tabBar.Rectangle.duration", 160); easing.type: Easing.OutCubic } }
        }

        Row {
            Repeater {
                model: root.tabs
                delegate: Item {
                    required property string modelData
                    required property int index
                    width: tabBar.tabWidth
                    height: tabBar.height
                    Text {
                        anchors.centerIn: parent
                        text: parent.modelData
                        color: parent.index === root.currentTab ? Theme.textOnAccent : Theme.textPrimary
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontBody
                    }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: root.currentTab = parent.index
                    }
                }
            }
        }
    }

    Item {
        id: content
        anchors.top: tabBar.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom

        // general
        Item {
            anchors.fill: parent
            visible: root.currentTab === 0

            OptionRow {
                y: Theme.get("OptionRow.firstY", 125) - height / 2
                label: qsTr("language")
                LanguageDropdown { settings: root.settings }
            }
            OptionRow {
                y: (Theme.get("OptionRow.firstY", 125) + 1 * Theme.get("OptionRow.pitch", 87)) - height / 2
                label: qsTr("startup window")
                Dropdown {
                    model: [qsTr("albums"), qsTr("playlists")]
                    currentIndex: root.settings.startupTab
                    onActivated: (index) => root.settings.startupTab = index
                }
            }
            OptionRow {
                y: (Theme.get("OptionRow.firstY", 125) + 2 * Theme.get("OptionRow.pitch", 87)) - height / 2
                label: qsTr("close to tray")
                OptionCheckBox {
                    // The box (not its hit area) lines up with the dropdowns above.
                    x: Theme.get("OptionsPage.closeToTray.x", -15)
                    anchors.verticalCenter: parent.verticalCenter
                    checked: root.settings.closeToTray
                    onToggled: (on) => root.settings.closeToTray = on
                }
            }
        }

        OptionsFiles {
            anchors.fill: parent
            visible: root.currentTab === 1
        }

        OptionsAudio {
            anchors.fill: parent
            visible: root.currentTab === 2
        }

        OptionsHotkeys {
            anchors.fill: parent
            visible: root.currentTab === 3
        }

        OptionsCredits {
            anchors.fill: parent
            visible: root.currentTab === 7
        }

        OptionsThemes {
            anchors.fill: parent
            visible: root.currentTab === 4
            onBrowse: root.browseThemes()
        }

        OptionsPlugins {
            anchors.fill: parent
            visible: root.currentTab === 5
            onBrowse: root.browsePlugins()
        }

        OptionsUpdates {
            anchors.fill: parent
            visible: root.currentTab === 6
        }
    }
}
