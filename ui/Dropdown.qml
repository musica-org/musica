import QtQuick
import QtQuick.Controls.Basic

// Pill dropdown from the Figma options screen: 337x41, #d9d9d9, black 20px text.
ComboBox {
    id: root

    implicitWidth: Theme.get("OptionRow.slot.width", 337)
    implicitHeight: Theme.get("Field.height", 41)
    font.family: Theme.fontFamily
    font.pixelSize: Theme.fontField

    background: Rectangle {
        radius: root.height / 2
        color: Theme.field
        opacity: root.hovered ? Theme.get("Dropdown.Rectangle.opacity", 0.9) : 1.0
    }

    contentItem: Text {
        leftPadding: Theme.get("Dropdown.Text.leftPadding", 20)
        rightPadding: root.indicator.width
        text: root.displayText
        font: root.font
        color: Theme.fieldText
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    indicator: Image {
        x: root.width - width
        width: root.height
        height: root.height
        source: Theme.iconSource("dropdown_arrow")
        sourceSize: Qt.size(width, height)
    }

    delegate: ItemDelegate {
        id: option
        required property int index
        required property var modelData
        width: ListView.view.width
        highlighted: root.highlightedIndex === index
        contentItem: Text {
            text: option.modelData
            font: root.font
            color: Theme.fieldText
            leftPadding: Theme.get("Dropdown.option.Text.leftPadding", 8)
        }
        background: Rectangle {
            radius: Theme.highlightRadius
            color: option.highlighted ? Theme.fieldHighlight : "transparent"
        }
    }

    popup: Popup {
        y: root.height + Theme.get("Dropdown.Popup.y", 4)
        width: root.width
        implicitHeight: contentItem.implicitHeight + Theme.get("Dropdown.Popup.implicitHeight", 12)
        padding: Theme.get("Dropdown.Popup.padding", 6)
        // Stays inside the window: a long list scrolls instead of running off it.
        margins: Theme.get("Dropdown.Popup.margins", 12)
        contentItem: ListView {
            clip: true
            implicitHeight: contentHeight
            model: root.popup.visible ? root.delegateModel : null
            currentIndex: root.highlightedIndex
            boundsBehavior: Flickable.StopAtBounds
            ScrollIndicator.vertical: ScrollIndicator {}
        }
        background: Rectangle {
            radius: Theme.get("Dropdown.Rectangle.radius", 20)
            color: Theme.field
        }
    }
}
