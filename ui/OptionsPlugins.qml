import QtQuick
import Musica.Core

// Options > plugins (docs/plugins.md). The Figma only has the empty state
// (Desktop - 16: "404 - nothing found…" and the GitHub tip); the list follows
// options > themes (36px section headings at x=36). Plugin folders dropped
// anywhere on the tab are installed.
Item {
    id: root

    readonly property var plugins: Plugins.plugins

    signal browse(bool updates)   // the plugin catalog's page (CatalogPage): "get new plugins", or the updates

    component SectionHeading: Text {
        x: Theme.pageMargin
        color: Theme.textPrimary
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontSection
    }

    component Note: Text {
        x: Theme.pageMargin
        width: root.width - 2 * Theme.pageMargin
        color: Theme.textSecondary
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontField
        wrapMode: Text.Wrap
    }

    component PillButton: Rectangle {
        id: pill
        property alias text: label.text
        property bool primary: false
        signal clicked()
        width: label.implicitWidth + Theme.get("OptionsPlugins.button.padding", 48)
        height: Theme.get("OptionsPlugins.button.height", 40)
        radius: height / 2
        color: primary ? (pillMouse.containsMouse ? Theme.accentHover : Theme.accent)
                       : (pillMouse.containsMouse ? Theme.buttonHover : Theme.button)
        Text {
            id: label
            anchors.centerIn: parent
            color: pill.primary ? Theme.textOnAccent : Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontField
        }
        MouseArea {
            id: pillMouse
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: pill.clicked()
        }
    }

    component Buttons: Row {
        spacing: Theme.get("OptionsPlugins.buttonSpacing", 16)
        PillButton { text: qsTr("open plugins folder"); onClicked: Plugins.openFolder() }
        PillButton { text: qsTr("reload"); onClicked: Plugins.reload() }
        PillButton { text: qsTr("get new plugins"); onClicked: root.browse(false) }
    }

    // What each permission lets a plugin do, as shown before turning it on.
    function permissionText(permission) {
        switch (permission) {
        case "network": return qsTr("use the internet")
        case "library": return qsTr("change covers, tags and playlists in your library")
        case "audio": return qsTr("change the sound")
        }
        return permission
    }

    // A plugin: icon, name and version, who made it, what it does, what it
    // may do, why it stopped; on/off, its settings (when it has some) and
    // remove on the right. The settings open below, lined up with the text.
    component PluginRow: Item {
        id: row
        required property var modelData
        readonly property bool broken: modelData.error !== "" && !modelData.enabled
        readonly property var settingsUi: (Plugins.ui[modelData.id] || {}).settings || null
        property bool expanded: false

        x: Theme.pageMargin
        width: root.width - 2 * Theme.pageMargin
        height: Math.max(icon.height, info.implicitHeight)
                + (settingsBox.visible ? settingsBox.topMargin + settingsBox.height : 0)

        Rectangle {
            id: icon
            width: Theme.get("OptionsPlugins.icon.size", 56)
            height: width
            radius: Theme.get("OptionsPlugins.icon.radius", 12)
            color: Theme.surfaceHigh
            clip: true
            Text { // first letter when the plugin has no icon.png
                anchors.centerIn: parent
                visible: row.modelData.icon === ""
                text: row.modelData.name.charAt(0).toUpperCase()
                color: Theme.textPrimary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontNowPlaying
            }
            Image {
                anchors.fill: parent
                visible: row.modelData.icon !== ""
                source: row.modelData.icon
                sourceSize: Qt.size(width, height)
                fillMode: Image.PreserveAspectCrop
            }
        }

        Column {
            id: info
            anchors.left: icon.right
            anchors.leftMargin: Theme.get("OptionsPlugins.info.leftMargin", 20)
            anchors.right: controls.left
            anchors.rightMargin: Theme.get("OptionsPlugins.info.rightMargin", 16)
            spacing: Theme.get("OptionsPlugins.info.spacing", 2)

            Text {
                width: parent.width
                text: row.modelData.version ? row.modelData.name + " " + row.modelData.version
                                            : row.modelData.name
                color: Theme.textPrimary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontField
                elide: Text.ElideRight
            }
            Text {
                width: parent.width
                visible: text !== ""
                text: row.modelData.builtIn ? qsTr("built into Musica")
                      : row.modelData.author ? qsTr("by %1").arg(row.modelData.author) : ""
                color: Theme.textSecondary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontBody
                elide: Text.ElideRight
            }
            Text {
                width: parent.width
                visible: text !== ""
                text: row.modelData.description
                color: Theme.textSecondary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontBody
                wrapMode: Text.Wrap
            }
            Text {
                width: parent.width
                visible: row.modelData.permissions.length > 0
                text: qsTr("can %1").arg(row.modelData.permissions.map(root.permissionText).join(", "))
                color: Theme.textSecondary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontBody
                wrapMode: Text.Wrap
            }
            Text {
                width: parent.width
                visible: row.broken
                text: row.modelData.error
                color: Theme.errorText
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontBody
                wrapMode: Text.Wrap
            }
        }

        Row {
            id: controls
            anchors.right: parent.right
            anchors.verticalCenter: icon.verticalCenter
            spacing: Theme.get("OptionsPlugins.controls.spacing", 8)
            IconButton {
                anchors.verticalCenter: parent.verticalCenter
                visible: row.settingsUi !== null
                source: Theme.iconSource(row.expanded ? "keyboard_arrow_up" : "keyboard_arrow_down")
                toolTip: row.expanded ? qsTr("hide settings") : qsTr("settings")
                onClicked: row.expanded = !row.expanded
            }
            OptionCheckBox {
                checked: row.modelData.enabled
                onToggled: (checked) => {
                    if (checked && row.modelData.permissions.length > 0)
                        turnOnPopup.ask(row.modelData)
                    else
                        Plugins.setEnabled(row.modelData.id, checked)
                }
            }
            IconButton {
                anchors.verticalCenter: parent.verticalCenter
                visible: !row.modelData.builtIn
                source: Theme.iconSource("delete")
                toolTip: qsTr("remove")
                onClicked: removePopup.ask(row.modelData)
            }
        }

        // The plugin's own settings (musica.ui.settings).
        PluginUi {
            id: settingsBox
            readonly property real topMargin: Theme.get("OptionsPlugins.settings.topMargin", 20)
            x: info.x
            y: Math.max(icon.height, info.implicitHeight) + topMargin
            width: info.width
            visible: row.expanded && row.settingsUi !== null
            pluginId: row.modelData.id
            node: row.settingsUi || ({})
        }
    }

    // No plugins yet (Figma, Desktop - 16).
    Column {
        anchors.centerIn: parent
        visible: root.plugins.length === 0
        spacing: Theme.get("OptionsPlugins.empty.spacing", 8)
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: qsTr("404 - nothing found...")
            color: Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontEmptyTitle
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: qsTr("tip: download plugins from GitHub!")
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontField
        }
        Item { width: 1; height: Theme.get("OptionsPlugins.empty.buttonGap", 24) }
        Buttons { anchors.horizontalCenter: parent.horizontalCenter }
    }

    Flickable {
        anchors.fill: parent
        visible: root.plugins.length > 0
        clip: true
        contentHeight: column.height + Theme.get("OptionsPlugins.bottomRoom", 40)
        boundsBehavior: Flickable.StopAtBounds

        Column {
            id: column
            width: root.width
            topPadding: Theme.get("OptionsPlugins.topPadding", 20)
            spacing: Theme.get("OptionsPlugins.spacing", 24)

            PillButton { // opens the catalog on its updates
                x: Theme.pageMargin
                visible: PluginCatalog.updates > 0
                primary: true
                text: PluginCatalog.updates === 1 ? qsTr("1 update available")
                                                : qsTr("%1 updates available").arg(PluginCatalog.updates)
                onClicked: root.browse(true)
            }

            SectionHeading { text: qsTr("installed plugins") }

            Repeater {
                model: root.plugins
                delegate: PluginRow {}
            }

            Note {
                text: qsTr("drop a plugin's folder or zip here to install it, or put it in the plugins folder.")
            }

            Buttons { x: Theme.pageMargin }
        }
    }

    // Shown while plugin folders are dragged over the tab.
    DropArea {
        id: drop
        anchors.fill: parent
        onEntered: (drag) => drag.accept(Qt.CopyAction)
        onDropped: (drop) => {
            if (drop.hasUrls)
                Plugins.install(drop.urls)
        }
        Rectangle {
            anchors.fill: parent
            anchors.margins: Theme.get("OptionsPlugins.drop.margins", 16)
            visible: drop.containsDrag
            radius: Theme.get("OptionsPlugins.drop.radius", 24)
            color: Theme.background
            opacity: Theme.get("OptionsPlugins.drop.opacity", 0.92)
            border.width: Theme.get("OptionsPlugins.drop.borderWidth", 3)
            border.color: Theme.accent
            Text {
                anchors.centerIn: parent
                text: qsTr("drop to install")
                color: Theme.textPrimary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSection
            }
        }
    }

    ConfirmPopup {
        id: turnOnPopup
        property var plugin: ({})
        function ask(p) {
            plugin = p
            open()
        }
        title: qsTr("turn on “%1”?").arg(plugin.name || "")
        message: qsTr("this plugin will be able to %1.")
                 .arg((plugin.permissions || []).map(root.permissionText).join(", "))
        buttons: [qsTr("cancel"), qsTr("turn on")]
        onChosen: (index) => {
            if (index === 1)
                Plugins.setEnabled(plugin.id, true)
        }
    }

    ConfirmPopup {
        id: removePopup
        property var plugin: ({})
        function ask(p) {
            plugin = p
            open()
        }
        title: qsTr("remove plugin")
        message: qsTr("move “%1” to the trash?").arg(plugin.name || "")
        buttons: [qsTr("cancel"), qsTr("remove")]
        onChosen: (index) => {
            if (index === 1)
                Plugins.remove(plugin.id)
        }
    }
}
