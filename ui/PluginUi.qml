import QtQuick
import QtQuick.Controls.Basic
import Musica.Core

// Draws a plugin's widget (musica.ui, docs/plugins.md) with Musica's own
// components: a tree from Plugins.ui, its properties overridden by
// Plugins.uiState (musica.ui.update and the user's changes). Rows and
// columns load their children as PluginUi again. Not in the Figma: it reuses
// the options screens' controls (checkbox, slider, dropdown, the fields of
// the name popups).
Item {
    id: root

    property string pluginId
    property var node: ({})
    /// In a column the widget takes the whole width; in a row, its own.
    property bool fill: true

    readonly property var widgetState: ((Plugins.uiState[pluginId] || {})[node.key]) || ({})

    // A property as last set: by update() or the user, else from the tree.
    function prop(name, fallback) {
        if (widgetState[name] !== undefined)
            return widgetState[name]
        return node[name] !== undefined ? node[name] : fallback
    }
    // Calls the plugin's onClick / onChange.
    function invoke(name, value) {
        const callback = prop(name, 0)
        if (callback)
            Plugins.invoke(pluginId, callback, value)
    }

    visible: prop("visible", true)
    implicitWidth: loader.item ? loader.item.implicitWidth : 0
    implicitHeight: visible && loader.item ? loader.item.implicitHeight : 0
    width: fill && parent ? parent.width : implicitWidth
    height: implicitHeight

    Loader {
        id: loader
        width: root.width
        sourceComponent: {
            switch (root.node.type) {
            case "column": return columnWidget
            case "row": return rowWidget
            case "text": return textWidget
            case "divider": return dividerWidget
            case "image": return imageWidget
            case "button": return buttonWidget
            case "toggle": return toggleWidget
            case "slider": return sliderWidget
            case "field": return fieldWidget
            case "dropdown": return dropdownWidget
            case "list": return listWidget
            }
            return null
        }
    }

    component Label: Text {
        width: parent ? parent.width : implicitWidth
        visible: text !== ""
        color: Theme.textPrimary
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontBody
        wrapMode: Text.Wrap
    }

    // Children: each a PluginUi, loaded by URL (a file can't contain itself).
    component Child: Loader {
        required property var modelData
        property bool fill: true
        width: fill ? parent.width : implicitWidth
        Component.onCompleted: setSource(Qt.resolvedUrl("PluginUi.qml"),
                                         { pluginId: root.pluginId, node: modelData, fill: fill })
    }

    Component {
        id: columnWidget
        Column {
            spacing: root.prop("spacing", Theme.get("PluginUi.spacing", 16))
            Repeater {
                model: root.node.children || []
                delegate: Child {}
            }
        }
    }

    Component {
        id: rowWidget
        Flow {
            spacing: root.prop("spacing", Theme.get("PluginUi.rowSpacing", 12))
            Repeater {
                model: root.node.children || []
                delegate: Child { fill: false }
            }
        }
    }

    Component {
        id: textWidget
        Text {
            readonly property string textStyle: root.prop("style", "body")
            width: root.fill ? root.width : implicitWidth
            text: root.prop("text", "")
            color: root.prop("accent", false) ? Theme.accent
                 : textStyle === "secondary" ? Theme.textSecondary : Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: textStyle === "title" ? Theme.fontNowPlaying
                          : textStyle === "heading" ? Theme.fontField : Theme.fontBody
            wrapMode: Text.Wrap
        }
    }

    // A thin line across, between parts of a panel or settings.
    Component {
        id: dividerWidget
        Item {
            implicitHeight: line.height + 2 * Theme.get("PluginUi.divider.margin", 4)
            Rectangle {
                id: line
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width
                height: Theme.get("PluginUi.divider.height", 1)
                color: Theme.divider
                opacity: Theme.get("PluginUi.divider.opacity", 0.4)
            }
        }
    }

    Component {
        id: imageWidget
        Image {
            width: root.prop("width", Theme.get("PluginUi.image.size", 96))
            height: root.prop("height", width)
            source: root.prop("source", "")
            sourceSize: Qt.size(width, height)
            fillMode: Image.PreserveAspectFit
            asynchronous: true
        }
    }

    Component {
        id: buttonWidget
        Rectangle {
            implicitWidth: label.implicitWidth + Theme.get("PluginUi.button.padding", 40)
            implicitHeight: Theme.get("PluginUi.button.height", 36)
            width: implicitWidth
            radius: height / 2
            color: mouse.containsMouse ? Theme.buttonHover : Theme.button
            opacity: root.prop("enabled", true) ? 1 : Theme.disabledOpacity
            Text {
                id: label
                anchors.centerIn: parent
                text: root.prop("text", "")
                color: Theme.textPrimary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontBody
            }
            MouseArea {
                id: mouse
                anchors.fill: parent
                hoverEnabled: true
                enabled: root.prop("enabled", true)
                cursorShape: Qt.PointingHandCursor
                onClicked: root.invoke("onClick")
            }
        }
    }

    Component {
        id: toggleWidget
        Row {
            spacing: Theme.get("PluginUi.toggle.spacing", 4)
            OptionCheckBox {
                checked: root.prop("value", false)
                onToggled: (checked) => root.invoke("onChange", checked)
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                width: root.fill ? root.width - x : implicitWidth
                text: root.prop("text", "")
                color: Theme.textPrimary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontBody
                wrapMode: Text.Wrap
            }
        }
    }

    Component {
        id: sliderWidget
        Column {
            spacing: Theme.get("PluginUi.labelGap", 4)
            Label { text: root.prop("text", "") }
            OptionSlider {
                id: control
                width: Math.min(root.width, Theme.get("OptionSlider.implicitWidth", 344))
                from: root.prop("min", 0)
                to: root.prop("max", 100)
                stepSize: root.prop("step", 1)
                value: root.prop("value", from)
                // Once let go, not at every step of a drag.
                onPressedChanged: if (!pressed) root.invoke("onChange", value)
            }
        }
    }

    Component {
        id: fieldWidget
        Column {
            spacing: Theme.get("PluginUi.labelGap", 4)
            Label { text: root.prop("text", "") }
            TextField {
                width: Math.min(root.width, Theme.get("OptionRow.slot.width", 337))
                height: Theme.get("Field.height", 41)
                leftPadding: Theme.get("PluginUi.field.padding", 20)
                rightPadding: Theme.get("PluginUi.field.padding", 20)
                text: root.prop("value", "")
                placeholderText: root.prop("placeholder", "")
                placeholderTextColor: Theme.fieldPlaceholder
                echoMode: root.prop("secret", false) ? TextInput.Password : TextInput.Normal
                color: Theme.fieldText
                selectionColor: Theme.accent
                selectedTextColor: Theme.textOnAccent
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontField
                background: Rectangle {
                    radius: height / 2
                    color: Theme.field
                }
                // On Enter or leaving the field, when the text changed.
                onEditingFinished: {
                    if (text !== root.prop("value", ""))
                        root.invoke("onChange", text)
                }
            }
        }
    }

    Component {
        id: dropdownWidget
        Column {
            spacing: Theme.get("PluginUi.labelGap", 4)
            readonly property var options: root.prop("options", [])
            Label { text: root.prop("text", "") }
            Dropdown {
                width: Math.min(root.width, implicitWidth)
                model: parent.options.map(o => o.label)
                currentIndex: Math.max(0, parent.options.findIndex(o => o.value === root.prop("value", undefined)))
                onActivated: (index) => root.invoke("onChange", parent.options[index].value)
            }
        }
    }

    Component {
        id: listWidget
        Column {
            Repeater {
                model: root.prop("items", [])
                delegate: Rectangle {
                    id: entry
                    required property var modelData
                    required property int index
                    readonly property bool clickable: root.prop("onClick", 0) !== 0
                    width: root.width
                    height: Math.max(cover.visible ? cover.height : 0, texts.implicitHeight)
                            + 2 * Theme.get("PluginUi.list.padding", 8)
                    radius: Theme.highlightRadius
                    color: clickable && entryMouse.containsMouse ? Theme.surfaceHigh : "transparent"

                    Image {
                        id: cover
                        x: Theme.get("PluginUi.list.padding", 8)
                        anchors.verticalCenter: parent.verticalCenter
                        visible: entry.modelData.image !== ""
                        width: visible ? Theme.get("PluginUi.list.imageSize", 40) : 0
                        height: width
                        source: entry.modelData.image
                        sourceSize: Qt.size(width, height)
                        fillMode: Image.PreserveAspectCrop
                        asynchronous: true
                    }
                    Column {
                        id: texts
                        anchors.left: cover.right
                        anchors.leftMargin: Theme.get("PluginUi.list.padding", 8) * (cover.visible ? 1.5 : 0)
                        anchors.right: parent.right
                        anchors.rightMargin: Theme.get("PluginUi.list.padding", 8)
                        anchors.verticalCenter: parent.verticalCenter
                        Text {
                            width: parent.width
                            text: entry.modelData.title
                            color: Theme.textPrimary
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontBody
                            elide: Text.ElideRight
                        }
                        Text {
                            width: parent.width
                            visible: text !== ""
                            text: entry.modelData.subtitle
                            color: Theme.textSecondary
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontBody
                            elide: Text.ElideRight
                        }
                    }
                    MouseArea {
                        id: entryMouse
                        anchors.fill: parent
                        enabled: entry.clickable
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: root.invoke("onClick", entry.index + 1) // Lua counts from 1
                    }
                }
            }
        }
    }
}
