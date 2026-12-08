import QtQuick
import QtQuick.Controls.Basic
import Musica.Core

// "show metadata" popup, styled after the Figma notification popups (Frame 12):
// #373737 body, 2px #2b2b2b border, 19px radius, 39px accent title bar,
// #595959 pill button. Wider than the notifications, with 14px text, so long
// tags stay readable. Values can be selected and copied.
Popup {
    id: root

    property string title: ""
    property var sections: []

    function show(track) {
        root.title = track.title || ""
        root.sections = Library.fileMetadata(track.path).sections || []
        root.open()
    }

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(Theme.get("MetadataPopup.width", 560), parent ? parent.width - Theme.get("MetadataPopup.windowMargin", 80) : Theme.get("MetadataPopup.width", 560))
    height: Math.min(implicitHeight, parent ? parent.height - Theme.get("MetadataPopup.windowMarginV", 120) : Theme.get("MetadataPopup.maxHeight", 600))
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
        id: column
        spacing: 0

        Rectangle { // title bar
            width: parent.width
            height: Theme.get("Popup.titleBarHeight", 39)
            color: Theme.accent
            topLeftRadius: Theme.popupRadius
            topRightRadius: Theme.popupRadius
            Text {
                anchors.centerIn: parent
                width: parent.width - Theme.get("MetadataPopup.titleBar.Text.width", 32)
                horizontalAlignment: Text.AlignHCenter
                text: qsTr("metadata")
                color: Theme.textOnAccent
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontField
                elide: Text.ElideRight
            }
        }

        Text {
            x: Theme.get("MetadataPopup.column.Text.x", 20)
            width: parent.width - Theme.get("MetadataPopup.column.Text.width", 40)
            topPadding: Theme.get("MetadataPopup.column.Text.topPadding", 14)
            bottomPadding: Theme.get("MetadataPopup.column.Text.bottomPadding", 4)
            text: root.title
            color: Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontField
            elide: Text.ElideRight
        }

        Flickable {
            id: flick
            width: parent.width
            height: Math.min(contentHeight, (root.parent ? root.parent.height - Theme.get("MetadataPopup.windowMarginV", 120) : Theme.get("MetadataPopup.maxHeight", 600)) - Theme.get("Popup.titleBarHeight", 39) - Theme.get("MetadataPopup.headerRoom", 46) - Theme.get("MetadataPopup.footerRoom", 58))
            contentHeight: sectionsColumn.implicitHeight
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar { policy: flick.contentHeight > flick.height ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff }

            Column {
                id: sectionsColumn
                x: Theme.get("MetadataPopup.sectionsColumn.x", 20)
                width: flick.width - Theme.get("MetadataPopup.sectionsColumn.width", 40)
                bottomPadding: Theme.get("MetadataPopup.sectionsColumn.bottomPadding", 8)

                Repeater {
                    model: root.sections
                    delegate: Column {
                        id: section
                        required property var modelData
                        width: sectionsColumn.width
                        topPadding: Theme.get("MetadataPopup.section.topPadding", 12)
                        spacing: Theme.get("MetadataPopup.section.spacing", 4)

                        Text {
                            text: section.modelData.title
                            color: Theme.accent
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontBody
                            bottomPadding: Theme.get("MetadataPopup.section.Text.bottomPadding", 2)
                        }

                        Repeater {
                            model: section.modelData.rows
                            delegate: Row {
                                id: entry
                                required property var modelData
                                width: section.width
                                spacing: Theme.get("MetadataPopup.entry.spacing", 12)

                                Text {
                                    width: Theme.get("MetadataPopup.entry.Text.width", 120)
                                    text: entry.modelData.key
                                    color: Theme.textSecondary
                                    font.family: Theme.fontFamily
                                    font.pixelSize: Theme.get("MetadataPopup.entry.Text.fontSize", 14)
                                    elide: Text.ElideRight
                                }
                                TextEdit {
                                    width: entry.width - Theme.get("MetadataPopup.entry.TextEdit.width", 132)
                                    text: entry.modelData.value
                                    color: Theme.textPrimary
                                    font.family: Theme.fontFamily
                                    font.pixelSize: Theme.get("MetadataPopup.entry.TextEdit.fontSize", 14)
                                    wrapMode: TextEdit.Wrap
                                    readOnly: true
                                    selectByMouse: true
                                    selectionColor: Theme.accent
                                    selectedTextColor: Theme.textOnAccent
                                }
                            }
                        }
                    }
                }
            }
        }

        Item { width: 1; height: Theme.get("MetadataPopup.column.Item.height", 10) }

        Rectangle { // close pill (Figma: #595959, 34px, radius 17)
            x: Theme.get("MetadataPopup.closePill.x", 2)
            width: parent.width - Theme.get("MetadataPopup.closePill.width", 4)
            height: Theme.buttonHeight
            radius: Theme.buttonRadius
            color: closeMouse.containsMouse ? Theme.buttonHover : Theme.button
            Text {
                anchors.centerIn: parent
                text: qsTr("close")
                color: Theme.textPrimary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontField
            }
            MouseArea {
                id: closeMouse
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: root.close()
            }
        }

        Item { width: 1; height: Theme.get("MetadataPopup.column.Item.height_2", 2) }
    }
}
