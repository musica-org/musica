import QtQuick

// Custom window title bar (Figma: Frame 1). Draggable; double-click toggles maximize.
Rectangle {
    id: root

    required property Window window
    property alias currentTab: tabs.currentIndex
    property bool showTabs: true

    implicitHeight: Theme.titleBarHeight
    color: Theme.surface
    // FullScreen too: that's what Qt reports after Win+Up (see Main.qml).
    readonly property bool maximized: root.window.visibility === Window.Maximized
                                      || root.window.visibility === Window.FullScreen

    topLeftRadius: root.maximized ? 0 : Theme.barRadius
    topRightRadius: topLeftRadius

    function toggleMaximized() {
        if (root.maximized)
            root.window.showNormal()
        else
            root.window.showMaximized()
    }

    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.LeftButton
        onPressed: root.window.startSystemMove()
        onDoubleClicked: root.toggleMaximized()
    }

    Text {
        // Logo box is 163px wide at the left edge, text centered in it.
        x: 0
        width: Theme.get("TitleBar.logo.width", 163)
        anchors.verticalCenter: parent.verticalCenter
        horizontalAlignment: Text.AlignHCenter
        text: "MUSICA"
        color: Theme.textPrimary
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontLogo
    }

    TabSwitch {
        id: tabs
        anchors.centerIn: parent
        visible: root.showTabs
    }

    Row {
        anchors.right: parent.right
        anchors.rightMargin: Theme.get("TitleBar.Row.rightMargin", 30)
        anchors.verticalCenter: parent.verticalCenter
        anchors.verticalCenterOffset: Theme.get("TitleBar.Row.verticalCenterOffset", 0.5)

        IconButton {
            size: Theme.get("TitleBar.windowButtonSize", 24)
            source: Theme.iconSource("keyboard_arrow_down")
            onClicked: root.window.showMinimized()
        }
        IconButton {
            size: Theme.get("TitleBar.windowButtonSize", 24)
            source: Theme.iconSource("keyboard_arrow_up")
            onClicked: root.toggleMaximized()
        }
        IconButton {
            size: Theme.get("TitleBar.windowButtonSize", 24)
            source: Theme.iconSource("close")
            onClicked: root.window.close()
        }
    }
}
