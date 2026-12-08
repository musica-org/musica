import QtQuick
import QtQuick.Controls.Basic

// A question with up to three answers, in the Figma notification style
// (Frame 12): accent title bar, 12–16px message, #595959 pill buttons with
// the last one highlighted. `chosen(index)` reports the button. With `alert`
// it is one of the Figma's error notes ("oops!", "missing files!"): red
// title bar and no highlighted button.
Popup {
    id: root

    property string title
    property string message
    property var buttons: [qsTr("cancel"), qsTr("ok")]
    property bool alert: false
    signal chosen(int index)

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Theme.get("ConfirmPopup.width", 460)
    modal: true
    focus: true
    padding: 0
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    Overlay.modal: Rectangle { color: Theme.scrim }

    background: Rectangle {
        radius: Theme.popupRadius
        color: Theme.background
        border.color: Theme.popupBorder
        border.width: Theme.get("Popup.borderWidth", 2)
    }

    contentItem: Column {
        Rectangle {
            width: parent.width
            height: Theme.get("Popup.titleBarHeight", 39)
            color: root.alert ? Theme.error : Theme.accent
            topLeftRadius: Theme.popupRadius
            topRightRadius: Theme.popupRadius
            Text {
                anchors.centerIn: parent
                text: root.title
                color: Theme.textOnAccent
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontField
            }
        }
        Text {
            x: Theme.get("ConfirmPopup.Text.x", 24)
            width: parent.width - Theme.get("ConfirmPopup.Text.width", 48)
            topPadding: Theme.get("ConfirmPopup.Text.topPadding", 20)
            bottomPadding: Theme.get("ConfirmPopup.Text.bottomPadding", 20)
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            text: root.message
            color: Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontBody
        }
        Row {
            id: buttonRow
            x: Theme.get("ConfirmPopup.buttonRow.x", 2)
            width: parent.width - Theme.get("ConfirmPopup.buttonRow.width", 4)
            spacing: Theme.get("ConfirmPopup.buttonRow.spacing", 2)
            Repeater {
                model: root.buttons
                delegate: Rectangle {
                    id: pill
                    required property string modelData
                    required property int index
                    readonly property bool primary: !root.alert && index === root.buttons.length - 1
                    width: (buttonRow.width - 2 * (root.buttons.length - 1)) / root.buttons.length
                    height: Theme.buttonHeight
                    radius: Theme.buttonRadius
                    color: primary ? (mouse.containsMouse ? Theme.accentHover : Theme.accent)
                                   : (mouse.containsMouse ? Theme.buttonHover : Theme.button)
                    Text {
                        anchors.centerIn: parent
                        text: pill.modelData
                        color: pill.primary ? Theme.textOnAccent : Theme.textPrimary
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontField
                    }
                    MouseArea {
                        id: mouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: { root.close(); root.chosen(pill.index) }
                    }
                }
            }
        }
        Item { width: 1; height: Theme.get("ConfirmPopup.Item.height", 2) }
    }
}
