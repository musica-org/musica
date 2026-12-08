import QtQuick
import QtQuick.Dialogs
import Musica.Core

// First-run setup (Figma: "First boot", Desktop - 22/23/26/27/28). A welcome
// screen, then one question per step: albums folder, playlists folder, close
// to tray, hotkeys, and "you're all set!". Main.qml shows it until
// `finished` (settings: ui/setupDone); the step counter goes in the title bar.
Rectangle {
    id: root

    required property QtObject settings   // app Settings (closeToTray)
    /// Without a tray "close to tray" does nothing, so its step is left out.
    property bool trayAvailable: true
    /// -1 for the welcome screen, then an index into `steps`.
    property int step: -1
    readonly property var steps: trayAvailable ? ["albums", "playlists", "tray", "hotkeys", "done"]
                                               : ["albums", "playlists", "hotkeys", "done"]
    readonly property string current: step < 0 ? "welcome" : steps[step]
    /// "step 1/5" for the title bar; empty on the welcome screen.
    readonly property string stepLabel: step < 0 ? "" : "step " + (step + 1) + "/" + steps.length

    /// The setup is over; `openHotkeys` when it ended on "edit hotkeys".
    signal finished(bool openHotkeys)

    function next() {
        if (step + 1 < steps.length)
            step++
        else
            finished(false)
    }

    color: Theme.surface

    // A Figma setup button: 62px pill, accent or #454545, 36px text.
    component SetupButton: Rectangle {
        id: button
        property alias text: label.text
        property bool primary: false
        signal clicked()

        height: Theme.get("SetupPage.button.height", 62)
        radius: Theme.buttonRadius
        color: primary ? (mouse.containsMouse ? Theme.accentHover : Theme.accent) : Theme.surfaceHigh

        Rectangle { // hover on the secondary button
            anchors.fill: parent
            radius: parent.radius
            visible: !button.primary
            color: Theme.hover
            opacity: mouse.containsMouse ? Theme.hoverOpacity : 0
        }
        Text {
            id: label
            anchors.centerIn: parent
            color: button.primary ? Theme.textOnAccent : Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSection
        }
        MouseArea {
            id: mouse
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: button.clicked()
        }
    }

    // 36px text on 40px lines, as the Figma's questions.
    component Message: Text {
        anchors.horizontalCenter: parent.horizontalCenter
        width: Math.min(implicitWidth, root.width - 2 * Theme.pageMargin,
                        Theme.get("SetupPage.Message.width", 800))
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        lineHeight: Theme.get("SetupPage.Message.lineHeight", 40)
        lineHeightMode: Text.FixedHeight
        color: Theme.textPrimary
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontSection
    }

    // ---- Welcome (Desktop - 22) ----
    Column {
        anchors.centerIn: parent
        anchors.verticalCenterOffset: Theme.get("SetupPage.welcome.verticalCenterOffset", 54)
        visible: root.current === "welcome"

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            width: Math.min(implicitWidth, root.width - 2 * Theme.pageMargin)
            height: Theme.get("SetupPage.welcome.title.height", 70)
            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignHCenter
            fontSizeMode: Text.HorizontalFit // a narrow window shrinks it
            minimumPixelSize: Theme.fontHeading
            text: "welcome to MUSICA."
            color: Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.get("SetupPage.welcome.title.fontSize", 128)
        }
        Item { width: 1; height: Theme.get("SetupPage.welcome.titleGap", 71) }
        Message { text: "let’s get you started."; lineHeight: Theme.get("SetupPage.welcome.subtitle.lineHeight", 28) }
        Item { width: 1; height: Theme.get("SetupPage.welcome.buttonsGap", 80) }
        SetupButton {
            anchors.horizontalCenter: parent.horizontalCenter
            width: Theme.get("SetupPage.welcome.button.width", 210)
            primary: true
            text: "ok"
            onClicked: root.next()
        }
        Item { width: 1; height: Theme.get("SetupPage.welcome.button.spacing", 18) }
        SetupButton {
            anchors.horizontalCenter: parent.horizontalCenter
            width: Theme.get("SetupPage.welcome.button.width", 210)
            text: "no thanks"
            onClicked: root.finished(false)
        }
    }

    // ---- Questions (Desktop - 23/26/27, and close to tray) ----
    Column {
        anchors.centerIn: parent
        visible: root.current !== "welcome" && root.current !== "done"
        spacing: Theme.get("SetupPage.question.spacing", 57)

        Message {
            text: root.current === "albums"
                  ? "do you already have some albums saved on your computer? if so, add an “albums” folder here."
                  : root.current === "playlists"
                  ? "do you already have your playlists on your system? if so, add a “playlists” folder here."
                  : root.current === "tray"
                  ? "when you close the window, should musica keep playing from the system tray?"
                  : "do you want to review and/or edit your keybinds?"
        }
        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            readonly property real buttonWidth: Math.min(Theme.get("SetupPage.question.button.width", 370),
                                                         (root.width - 2 * Theme.pageMargin) / 2)
            SetupButton {
                width: parent.buttonWidth
                primary: true
                text: root.current === "albums" ? "add albums"
                      : root.current === "playlists" ? "add playlists"
                      : root.current === "tray" ? "yes" : "edit hotkeys"
                onClicked: {
                    if (root.current === "albums" || root.current === "playlists") {
                        folderDialog.target = root.current
                        folderDialog.open()
                    } else if (root.current === "tray") {
                        root.settings.closeToTray = true
                        root.next()
                    } else {
                        root.finished(true)
                    }
                }
            }
            SetupButton {
                width: parent.buttonWidth
                text: root.current === "tray" ? "no" : "skip"
                onClicked: {
                    if (root.current === "tray")
                        root.settings.closeToTray = false
                    root.next()
                }
            }
        }
    }

    // ---- All set (Desktop - 28) ----
    Column {
        anchors.centerIn: parent
        visible: root.current === "done"

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            height: Theme.get("SetupPage.done.title.height", 40)
            verticalAlignment: Text.AlignVCenter
            text: "you’re all set!"
            color: Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.get("SetupPage.done.title.fontSize", 96)
        }
        Item { width: 1; height: Theme.get("SetupPage.done.titleGap", 51) }
        Message { text: "you’re ready to start listening to your music. enjoy your experience!"; width: Math.min(implicitWidth, Theme.get("SetupPage.done.Message.width", 560)) }
        Item { width: 1; height: Theme.get("SetupPage.done.buttonGap", 33) }
        SetupButton {
            anchors.horizontalCenter: parent.horizontalCenter
            width: Theme.get("SetupPage.question.button.width", 370)
            primary: true
            text: "start"
            onClicked: root.finished(false)
        }
    }

    FolderDialog {
        id: folderDialog
        property string target: "albums"
        title: target === "albums" ? "Choose albums folder" : "Choose playlists folder"
        onAccepted: {
            if (target === "albums")
                Library.setAlbumsFolder(selectedFolder)
            else
                Library.setPlaylistsFolder(selectedFolder)
            root.next()
        }
    }
}
