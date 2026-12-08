import QtQuick
import QtQuick.Controls.Basic
import Musica.Core

// Asks for a name, in the style of the Figma notification popups (Frame 12):
// accent title bar, #373737 body with a 2px #2b2b2b border, #595959 pill
// buttons. The name is checked as you type (`validate` returns "" or a
// reason); Enter confirms, Esc cancels.
Popup {
    id: root

    property string title: qsTr("new playlist")
    property string confirmLabel: qsTr("create")
    property var validate: (name) => ""
    signal accepted(string name)

    readonly property string problem: validate(field.text)
    readonly property bool canConfirm: field.text.trim() !== "" && problem === ""

    function ask(initialText) {
        field.text = initialText || ""
        root.open()
        field.forceActiveFocus()
        field.selectAll()
    }
    function confirm() {
        if (!root.canConfirm)
            return
        root.accepted(field.text.trim())
        root.close()
    }

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Theme.get("NamePopup.width", 420)
    modal: true
    focus: true
    padding: 0
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    onOpened: field.forceActiveFocus()

    Overlay.modal: Rectangle { color: Theme.scrim }

    background: Rectangle {
        radius: Theme.popupRadius
        color: Theme.background
        border.color: Theme.popupBorder
        border.width: Theme.get("Popup.borderWidth", 2)
    }

    contentItem: Column {
        spacing: 0

        Rectangle { // title bar
            width: parent.width
            height: Theme.get("Popup.titleBarHeight", 39)
            color: Theme.accent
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

        Item { width: 1; height: Theme.get("NamePopup.Item.height", 20) }

        TextField {
            id: field
            x: Theme.get("NamePopup.field.x", 20)
            width: parent.width - Theme.get("NamePopup.field.width", 40)
            height: Theme.get("Field.height", 41)
            leftPadding: Theme.get("NamePopup.field.leftPadding", 20)
            rightPadding: Theme.get("NamePopup.field.rightPadding", 20)
            placeholderText: qsTr("name")
            placeholderTextColor: Theme.fieldPlaceholder
            color: Theme.fieldText
            selectionColor: Theme.accent
            selectedTextColor: Theme.textOnAccent
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontField
            background: Rectangle {
                radius: height / 2
                color: Theme.field
                border.width: root.problem && field.text.trim() ? Theme.get("NamePopup.field.Rectangle.borderWidth", 2) : 0
                border.color: Theme.error
            }
            Keys.onReturnPressed: root.confirm()
            Keys.onEnterPressed: root.confirm()
        }

        Text { // why the name can't be used
            x: Theme.get("NamePopup.whyTheNameCanTBeUsed.x", 30)
            width: parent.width - Theme.get("NamePopup.whyTheNameCanTBeUsed.width", 60)
            height: Theme.get("NamePopup.whyTheNameCanTBeUsed.height", 30)
            verticalAlignment: Text.AlignVCenter
            text: field.text.trim() ? root.problem : ""
            color: Theme.errorText
            font.family: Theme.fontFamily
            font.pixelSize: Theme.get("NamePopup.whyTheNameCanTBeUsed.fontSize", 14)
            elide: Text.ElideRight
        }

        Row {
            x: Theme.get("NamePopup.Row.x", 2)
            width: parent.width - Theme.get("NamePopup.Row.width", 4)
            spacing: Theme.get("NamePopup.Row.spacing", 2)

            component PillButton: Rectangle {
                id: pill
                property string label
                property bool primary: false
                signal clicked()
                width: (parent.width - Theme.get("NamePopup.pill.width", 2)) / 2
                height: Theme.buttonHeight
                radius: Theme.buttonRadius
                color: primary ? (enabled ? (pillMouse.containsMouse ? Theme.accentHover : Theme.accent)
                                          : Theme.accentDisabled)
                               : (pillMouse.containsMouse ? Theme.buttonHover : Theme.button)
                Text {
                    anchors.centerIn: parent
                    text: pill.label
                    color: !pill.enabled ? Theme.textDisabled : pill.primary ? Theme.textOnAccent : Theme.textPrimary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontField
                }
                MouseArea {
                    id: pillMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: pill.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                    onClicked: pill.clicked()
                }
            }

            PillButton {
                label: qsTr("cancel")
                onClicked: root.close()
            }
            PillButton {
                label: root.confirmLabel
                primary: true
                enabled: root.canConfirm
                onClicked: root.confirm()
            }
        }

        Item { width: 1; height: Theme.get("NamePopup.Item.height_2", 2) }
    }
}
