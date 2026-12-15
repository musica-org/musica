import QtQuick
import QtQuick.Controls.Basic
import Musica.Core

// "get new themes" and "get new plugins": a catalog (musica-org/themes or
// musica-org/plugins, through ThemeCatalog or PluginCatalog) as a page of
// its own, opened from options › themes or options › plugins. No Figma
// design: the header follows options (back chevron, 66px heading), the rest
// is a store in the manner of KDE's "Get New Stuff": search and a filter, a
// grid of tiles, and a details view for one entry with its picture and
// buttons. The list is fetched every time the page opens; one fetched before
// (in the background, see Catalog) shows meanwhile.
Item {
    id: root

    /// "themes" or "plugins".
    property string kind: "themes"
    readonly property bool plugins: kind === "plugins"
    readonly property QtObject catalog: plugins ? PluginCatalog : ThemeCatalog

    signal back()

    property string query: ""
    property int filter: 0        // 0 all, 1 installed, 2 updates
    property string openId: ""    // the entry whose details are shown; "" the grid

    readonly property var entries: catalog.entries
    readonly property var shown: entries.filter(e => {
        if (root.filter === 1 && !isInstalled(e)) return false
        if (root.filter === 2 && !e.update) return false
        const q = root.query.trim().toLowerCase()
        return q === "" || [e.name, e.author, e.description].some(t => (t || "").toLowerCase().includes(q))
    })
    readonly property var opened: entries.find(e => e.id === openId) || null
    readonly property int updates: entries.filter(e => e.update).length

    onVisibleChanged: {
        if (!visible)
            return
        openId = ""
        catalog.refresh()
    }

    // The back chevron leaves the details first, then the page.
    function goBack() {
        if (openId !== "")
            openId = ""
        else
            back()
    }

    // The installed copy: a theme in Themes.themes, a plugin in Plugins.plugins.
    function themeId(e) { return "user/" + e.id }
    function local(e) {
        return plugins ? Plugins.plugins.find(p => p.id === e.id) || null
                       : Themes.themes.find(t => t.id === themeId(e)) || null
    }
    // Plugins built into Musica are listed too (to show what they are), but
    // can't be installed over.
    function builtIn(e) { const p = plugins ? local(e) : null; return p !== null && p.builtIn }
    function isInstalled(e) { return e.installed || builtIn(e) }
    function busy(e) { return catalog.installing.indexOf(e.id) >= 0 }
    function inUse(e) {
        if (!plugins) return Themes.current === themeId(e)
        const p = local(e)
        return p !== null && p.enabled
    }

    // What the permissions let a plugin do, as options › plugins says it.
    function permissionText(permission) {
        switch (permission) {
        case "network": return qsTr("use the internet")
        case "library": return qsTr("change covers, tags and playlists in your library")
        case "audio": return qsTr("change the sound")
        }
        return permission
    }
    // What an update may do that the installed plugin may not: it stays on
    // after updating, so these are asked for first.
    function newPermissions(e) {
        const p = plugins ? local(e) : null
        return p === null ? [] : (e.permissions || []).filter(permission => p.permissions.indexOf(permission) < 0)
    }
    function permissionsText(e) { return (e.permissions || []).map(permissionText).join(", ") }

    // What an entry's main button says and does.
    function action(e) {
        if (busy(e)) return qsTr("installing...")
        if (builtIn(e)) return qsTr("built into Musica")
        if (!e.compatible) return qsTr("needs Musica %1").arg(e.musica)
        if (e.update) return qsTr("update to %1").arg(e.version)
        if (e.fromCatalog) {
            if (plugins) return inUse(e) ? qsTr("turn off") : qsTr("turn on")
            return inUse(e) ? qsTr("in use") : qsTr("use")
        }
        if (e.installed) return qsTr("replace")
        return qsTr("install")
    }
    function actionEnabled(e) {
        return !busy(e) && !builtIn(e) && e.compatible && !(!plugins && e.fromCatalog && !e.update && inUse(e))
    }
    // The main button stands out when it installs, updates or turns on.
    function actionPrimary(e) {
        return actionEnabled(e) && (e.update || !e.installed || (e.fromCatalog && !inUse(e)))
    }
    function act(e) {
        if (e.update && newPermissions(e).length > 0)
            updatePopup.ask(e)
        else if (e.update)
            catalog.install(e.id)
        else if (e.installed && !e.fromCatalog)
            replacePopup.ask(e)
        else if (!e.installed && plugins && (e.permissions || []).length > 0)
            installPopup.ask(e)
        else if (!e.installed)
            install(e)
        else if (!plugins)
            Themes.current = themeId(e)
        else if (inUse(e))
            Plugins.setEnabled(e.id, false)
        else if ((e.permissions || []).length > 0)
            turnOnPopup.ask(e)
        else
            Plugins.setEnabled(e.id, true)
    }
    // Plugins from the catalog are turned on once installed: installing one
    // is asking for it (and its permissions were shown first).
    function install(e) {
        if (plugins)
            turnOnAfter = turnOnAfter.concat([e.id])
        catalog.install(e.id)
    }
    function remove(e) {
        if (plugins)
            Plugins.remove(e.id)
        else if (!catalog.remove(e.id)) {
            failedPopup.message = qsTr("“%1” couldn't be removed: is it open somewhere?").arg(e.name)
            failedPopup.open()
        }
    }

    // Plugins to turn on once they're installed.
    property var turnOnAfter: []

    component PillButton: Rectangle {
        id: pill
        property alias text: label.text
        property bool primary: false
        signal clicked()
        width: label.implicitWidth + Theme.get("CatalogPage.button.padding", 48)
        height: Theme.get("CatalogPage.button.height", 40)
        radius: height / 2
        color: primary && enabled ? (pillMouse.containsMouse ? Theme.accentHover : Theme.accent)
                                  : (pillMouse.containsMouse && enabled ? Theme.buttonHover : Theme.button)
        Text {
            id: label
            anchors.centerIn: parent
            color: !pill.enabled ? Theme.textSecondary : pill.primary ? Theme.textOnAccent : Theme.textPrimary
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

    // An entry's picture: its screenshot; without one, a theme's thumbnail
    // once installed, or a plugin's icon; else a plain placeholder.
    component Picture: Rectangle {
        id: picture
        required property var entry
        readonly property var installedTheme: !root.plugins && entry && entry.fromCatalog ? root.local(entry) : null
        readonly property var installedPlugin: root.plugins && entry ? root.local(entry) : null
        color: Theme.surface
        radius: Theme.get("CatalogPage.picture.radius", 8)
        clip: true
        Image {
            id: shot
            anchors.fill: parent
            source: picture.entry && picture.entry.screenshot || ""
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
        }
        Loader { // only made when there's a theme to draw: an empty preview has no colours
            anchors.fill: parent
            active: shot.status !== Image.Ready && picture.installedTheme !== null
            sourceComponent: ThemeThumbnail { p: picture.installedTheme.preview }
        }
        Image { // a plugin: its own icon, or the plugins icon
            anchors.centerIn: parent
            visible: root.plugins && shot.status !== Image.Ready
            width: Math.min(parent.width, parent.height) * 0.4
            height: width
            sourceSize: Qt.size(width, height)
            source: picture.installedPlugin && picture.installedPlugin.icon ? picture.installedPlugin.icon
                                                                            : Theme.iconSource("extension")
            fillMode: Image.PreserveAspectFit
            opacity: picture.installedPlugin && picture.installedPlugin.icon ? 1 : Theme.get("CatalogPage.picture.iconOpacity", 0.5)
        }
        Text {
            anchors.centerIn: parent
            visible: !root.plugins && shot.status !== Image.Ready && picture.installedTheme === null
            text: shot.status === Image.Loading ? qsTr("loading...") : qsTr("no picture")
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontBody
        }
    }

    // "installed" or "update" over a picture's corner.
    component Badge: Rectangle {
        required property var entry
        readonly property string label: entry.update ? qsTr("update") : root.builtIn(entry) ? qsTr("built in")
                                      : entry.installed ? qsTr("installed") : ""
        visible: label !== ""
        width: badgeText.implicitWidth + Theme.get("CatalogPage.badge.padding", 20)
        height: Theme.get("CatalogPage.badge.height", 26)
        radius: height / 2
        color: Theme.accent
        Text {
            id: badgeText
            anchors.centerIn: parent
            text: parent.label
            color: Theme.textOnAccent
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontBody
        }
    }

    // ---- Header ----
    IconButton {
        x: Theme.pageMargin
        y: Theme.get("Header.backButtonY", 14)
        size: Theme.get("Header.backButtonSize", 75)
        source: Theme.iconSource("chevron_backward")
        onClicked: root.goBack()
    }

    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        height: Theme.get("Header.headingHeight", 102)
        verticalAlignment: Text.AlignVCenter
        text: root.plugins ? qsTr("get new plugins") : qsTr("get new themes")
        color: Theme.textPrimary
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontHeading
    }

    // ---- Search and filter ----
    Row {
        id: toolbar
        x: Math.round((root.width - width) / 2)
        y: Theme.get("CatalogPage.toolbar.y", 101)
        spacing: Theme.get("CatalogPage.toolbar.spacing", 16)
        visible: root.openId === ""

        TextField {
            id: search
            width: Math.min(Theme.get("CatalogPage.search.width", 400),
                            root.width - 2 * Theme.pageMargin - filterBox.width - toolbar.spacing)
            height: Theme.get("Field.height", 41)
            leftPadding: Theme.get("CatalogPage.search.leftPadding", 20)
            rightPadding: Theme.get("CatalogPage.search.rightPadding", 20)
            placeholderText: root.plugins ? qsTr("search plugins") : qsTr("search themes")
            placeholderTextColor: Theme.fieldPlaceholder
            color: Theme.fieldText
            selectionColor: Theme.accent
            selectedTextColor: Theme.textOnAccent
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontField
            background: Rectangle {
                radius: height / 2
                color: Theme.field
            }
            onTextChanged: root.query = text
            Keys.onEscapePressed: text = ""
        }

        Dropdown {
            id: filterBox
            width: Theme.get("CatalogPage.filter.width", 270)
            model: [qsTr("all"), qsTr("installed"),
                    root.updates > 0 ? qsTr("updates (%1)").arg(root.updates) : qsTr("updates")]
            currentIndex: root.filter
            onActivated: (index) => root.filter = index
        }
    }

    // ---- Loading, errors, nothing found ----
    Column {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.verticalCenter: grid.verticalCenter
        width: grid.room
        spacing: Theme.get("CatalogPage.message.spacing", 20)
        visible: root.openId === "" && (root.catalog.status !== "ready" || root.shown.length === 0)

        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            text: root.catalog.status === "failed"
                  ? (root.plugins ? qsTr("couldn't load the plugins: %1") : qsTr("couldn't load the themes: %1")).arg(root.catalog.error)
                : root.catalog.status !== "ready" ? (root.plugins ? qsTr("loading the plugins...") : qsTr("loading the themes..."))
                : root.entries.length === 0 ? (root.plugins ? qsTr("nobody has shared a plugin yet. yours could be the first!")
                                                            : qsTr("nobody has shared a theme yet. yours could be the first!"))
                : root.filter === 1 && root.query.trim() === "" ? qsTr("you haven't installed any of these yet.")
                : root.filter === 2 && root.query.trim() === "" ? qsTr("everything is up to date.")
                : (root.plugins ? qsTr("no plugins match “%1”.") : qsTr("no themes match “%1”.")).arg(root.query.trim())
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontField
        }
        PillButton {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: root.catalog.status === "failed"
            text: qsTr("try again")
            onClicked: root.catalog.refresh()
        }
    }

    // ---- The grid ----
    GridView {
        id: grid
        // As many tiles of one width as fit (and as there are), centred.
        readonly property real room: root.width - 2 * Theme.pageMargin
        readonly property real gap: Theme.get("CatalogPage.grid.gap", 28)
        readonly property real tileWidth: Math.min(Theme.get("CatalogPage.tile.width", 300), room)
        readonly property int columns: Math.max(1, Math.min(root.shown.length,
                                                            Math.floor((room + gap) / (tileWidth + gap))))
        x: Math.round((root.width - (columns * cellWidth - gap)) / 2)
        y: toolbar.y + toolbar.height + Theme.get("CatalogPage.grid.topMargin", 28)
        width: columns * cellWidth
        height: root.height - y
        visible: root.openId === "" && root.catalog.status === "ready"
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        bottomMargin: Theme.get("CatalogPage.grid.bottomMargin", 36)

        cellWidth: tileWidth + gap
        cellHeight: Math.round((cellWidth - gap) * 10 / 16) + Theme.get("CatalogPage.tile.textRoom", 200)

        model: root.shown
        delegate: Item {
            id: tile
            required property var modelData
            width: grid.cellWidth - grid.gap
            height: grid.cellHeight - grid.gap

            Rectangle { // hover highlight
                anchors.fill: parent
                anchors.margins: -Theme.get("CatalogPage.tile.highlightMargin", 8)
                radius: Theme.highlightRadius
                color: Theme.hover
                opacity: tileMouse.containsMouse ? Theme.get("CatalogPage.tile.hoverOpacity", 0.06) : 0
            }

            MouseArea {
                id: tileMouse
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: root.openId = tile.modelData.id
            }

            Picture {
                id: tilePicture
                width: parent.width
                height: Math.round(width * 10 / 16)
                entry: tile.modelData
            }
            Badge {
                x: tilePicture.width - width - Theme.get("CatalogPage.badge.margin", 10)
                y: Theme.get("CatalogPage.badge.margin", 10)
                entry: tile.modelData
            }

            Column {
                id: tileText
                y: tilePicture.height + Theme.get("CatalogPage.tile.nameGap", 12)
                width: parent.width
                spacing: 2
                Text {
                    width: parent.width
                    text: tile.modelData.name
                    color: Theme.textPrimary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontField
                    elide: Text.ElideRight
                }
                Text {
                    width: parent.width
                    text: qsTr("by %1").arg(tile.modelData.author)
                    color: Theme.textSecondary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontBody
                    elide: Text.ElideRight
                }
                Text {
                    width: parent.width
                    text: tile.modelData.description
                    color: Theme.textSecondary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontBody
                    wrapMode: Text.Wrap
                    maximumLineCount: 2
                    elide: Text.ElideRight
                }
            }

            PillButton {
                y: tileText.y + tileText.height + Theme.get("CatalogPage.tile.buttonGap", 14)
                primary: root.actionPrimary(tile.modelData)
                enabled: root.actionEnabled(tile.modelData)
                text: root.action(tile.modelData)
                onClicked: root.act(tile.modelData)
            }
        }
    }

    // ---- One theme's details ----
    Flickable {
        id: details
        x: Theme.pageMargin
        y: Theme.get("CatalogPage.details.y", 117)
        width: root.width - 2 * Theme.pageMargin
        height: root.height - y
        visible: root.opened !== null
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        contentHeight: Math.max(bigPicture.height, info.height) + Theme.get("CatalogPage.details.bottomRoom", 36)

        readonly property bool wide: width >= Theme.get("CatalogPage.details.wideWidth", 760)
        readonly property real gap: Theme.get("CatalogPage.details.gap", 36)

        Picture {
            id: bigPicture
            // Narrow: small enough that the name and buttons below show too.
            width: details.wide ? Math.round(details.width * 0.58)
                                : Math.min(details.width, Math.round(details.height * 0.5 * 16 / 10))
            height: Math.round(width * 10 / 16)
            entry: root.opened
        }
        Badge {
            x: bigPicture.width - width - Theme.get("CatalogPage.badge.margin", 10)
            y: Theme.get("CatalogPage.badge.margin", 10)
            entry: root.opened || ({})
        }

        Column {
            id: info
            x: details.wide ? bigPicture.width + details.gap : 0
            y: details.wide ? 0 : bigPicture.height + details.gap
            width: details.wide ? details.width - x : details.width
            spacing: Theme.get("CatalogPage.details.spacing", 14)

            Text {
                width: parent.width
                text: root.opened ? root.opened.name : ""
                color: Theme.textPrimary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSection
                wrapMode: Text.Wrap
            }
            Text {
                width: parent.width
                text: root.opened ? qsTr("by %1").arg(root.opened.author) : ""
                color: Theme.textSecondary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontField
                wrapMode: Text.Wrap
            }
            Text {
                width: parent.width
                text: root.opened ? root.opened.description : ""
                color: Theme.textPrimary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontBody
                wrapMode: Text.Wrap
                lineHeight: 1.2
            }
            Grid { // version, license, …
                id: facts
                readonly property real labelWidth: Theme.get("CatalogPage.details.labelWidth", 80)
                columns: 2
                columnSpacing: Theme.get("CatalogPage.details.columnSpacing", 16)
                rowSpacing: Theme.get("CatalogPage.details.rowSpacing", 6)
                Repeater {
                    model: !root.opened ? [] : [
                        qsTr("version"), root.opened.fromCatalog && root.opened.update
                            ? qsTr("%1 (you have %2)").arg(root.opened.version).arg(root.opened.installedVersion)
                            : root.opened.version,
                        qsTr("license"), root.opened.license,
                        qsTr("needs"), qsTr("Musica %1 or newer").arg(root.opened.musica)
                    ].concat(!root.plugins ? [] : [
                        qsTr("may"), root.permissionsText(root.opened) || qsTr("nothing more than show things in Musica")
                    ])
                    delegate: Text {
                        required property string modelData
                        required property int index
                        width: index % 2 === 0 ? facts.labelWidth : info.width - facts.labelWidth - facts.columnSpacing
                        wrapMode: Text.Wrap
                        text: modelData
                        color: index % 2 === 0 ? Theme.textSecondary : Theme.textPrimary
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontBody
                    }
                }
            }
            Item { width: 1; height: Theme.get("CatalogPage.details.buttonGap", 8) }
            Flow {
                width: parent.width
                spacing: Theme.get("CatalogPage.details.buttonSpacing", 12)
                PillButton {
                    visible: root.opened !== null
                    primary: root.opened !== null && root.actionPrimary(root.opened)
                    enabled: root.opened !== null && root.actionEnabled(root.opened)
                    text: root.opened ? root.action(root.opened) : ""
                    onClicked: root.act(root.opened)
                }
                PillButton {
                    visible: root.opened !== null && root.opened.fromCatalog && !root.builtIn(root.opened)
                    enabled: root.opened !== null && !root.busy(root.opened)
                    text: qsTr("remove")
                    onClicked: removePopup.ask(root.opened)
                }
                PillButton {
                    text: qsTr("homepage")
                    onClicked: Qt.openUrlExternally(root.opened.homepage)
                }
            }
        }
    }

    ConfirmPopup {
        id: replacePopup
        property var entry: ({})
        function ask(e) {
            entry = e
            open()
        }
        title: qsTr("replace “%1”?").arg(entry.name || "")
        message: (root.plugins ? qsTr("you already have a plugin called “%1” in the plugins folder. installing this one deletes it.")
                               : qsTr("you already have a theme called “%1” in the themes folder. installing this one deletes it."))
                 .arg(entry.id || "")
        buttons: [qsTr("cancel"), qsTr("replace")]
        onChosen: (index) => {
            if (index === 1)
                root.catalog.install(entry.id)
        }
    }

    // A plugin that asks for permissions: what it may do, before it's installed.
    ConfirmPopup {
        id: installPopup
        property var entry: ({})
        function ask(e) {
            entry = e
            open()
        }
        title: qsTr("install “%1”?").arg(entry.name || "")
        message: qsTr("this plugin will be able to %1. it's turned on once it's installed.").arg(root.permissionsText(entry))
        buttons: [qsTr("cancel"), qsTr("install")]
        onChosen: (index) => {
            if (index === 1)
                root.install(entry)
        }
    }

    // An update that asks for more permissions than the installed version.
    ConfirmPopup {
        id: updatePopup
        property var entry: ({})
        property string added: ""
        function ask(e) {
            entry = e
            added = root.newPermissions(e).map(root.permissionText).join(", ")
            open()
        }
        title: qsTr("update “%1”?").arg(entry.name || "")
        message: qsTr("the new version will also be able to %1.").arg(added)
        buttons: [qsTr("cancel"), qsTr("update")]
        onChosen: (index) => {
            if (index === 1)
                root.catalog.install(entry.id)
        }
    }

    ConfirmPopup {
        id: turnOnPopup
        property var entry: ({})
        function ask(e) {
            entry = e
            open()
        }
        title: qsTr("turn on “%1”?").arg(entry.name || "")
        message: qsTr("this plugin will be able to %1.").arg(root.permissionsText(entry))
        buttons: [qsTr("cancel"), qsTr("turn on")]
        onChosen: (index) => {
            if (index === 1)
                Plugins.setEnabled(entry.id, true)
        }
    }

    ConfirmPopup {
        id: removePopup
        property var entry: ({})
        function ask(e) {
            entry = e
            open()
        }
        title: qsTr("remove “%1”?").arg(entry.name || "")
        message: root.plugins ? qsTr("it's moved to the trash. you can install it again from here.")
               : Themes.current === "user/" + entry.id
                 ? qsTr("it's the theme you're using: Musica goes back to the dark theme.")
                 : qsTr("it's deleted from the themes folder. you can install it again from here.")
        buttons: [qsTr("cancel"), qsTr("remove")]
        onChosen: (index) => {
            if (index === 1)
                root.remove(entry)
        }
    }

    ConfirmPopup {
        id: failedPopup
        alert: true
        title: qsTr("oops!")
        buttons: [qsTr("ok")]
    }

    Connections {
        target: root.catalog
        function onInstallFailed(id, error) {
            root.turnOnAfter = root.turnOnAfter.filter(t => t !== id)
            // Several can fail at once: list them all.
            const line = qsTr("“%1” couldn't be installed. %2").arg(id).arg(error)
            failedPopup.message = failedPopup.opened ? failedPopup.message + "\n\n" + line : line
            failedPopup.open()
        }
        function onInstalled(id) {
            if (root.turnOnAfter.indexOf(id) >= 0) {
                root.turnOnAfter = root.turnOnAfter.filter(t => t !== id)
                // main.cpp also reloads on installed(), but QML hears the
                // signal first: look at the folder now, to find the plugin.
                Plugins.reload()
                Plugins.setEnabled(id, true)
            }
        }
    }
}
