import QtQuick

// One options row (Figma: Desktop - 12/13): 36px label on the left, control
// slot at x=551 (337px wide, the dropdown width). Put the control inside.
Item {
    id: root

    property alias label: labelText.text
    property real labelX: Theme.pageMargin
    default property alias control: slot.data
    /// Where the label ends, for a control placed right after it.
    readonly property real labelRight: labelText.x + labelText.contentWidth

    width: parent ? parent.width : 0
    height: Theme.get("Field.height", 41)
    opacity: enabled ? 1.0 : Theme.disabledOpacity

    Text {
        id: labelText
        x: root.labelX
        // Up to the controls: a longer translation shrinks, then is cut short.
        width: Math.min(implicitWidth, slot.x - root.labelX - Theme.get("OptionRow.label.gap", 32))
        anchors.verticalCenter: parent.verticalCenter
        color: Theme.textPrimary
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontSection
        fontSizeMode: Text.HorizontalFit
        minimumPixelSize: Theme.get("OptionRow.label.minimumPixelSize", 24)
        elide: Text.ElideRight
    }
    Item { id: slot; x: Theme.get("OptionRow.slot.x", 551); width: Theme.get("OptionRow.slot.width", 337); height: parent.height }
}
