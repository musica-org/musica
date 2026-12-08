import QtQuick
import QtQuick.Controls.Basic
import Musica.Core

// "get new themes": the theme catalog (musica-org/themes, ThemeCatalog) as a
// page of its own, opened from options › themes. No Figma design: the header
// follows options (back chevron, 66px heading), the rest is a store in the
// manner of KDE's "Get New Stuff": search and a filter, a grid of tiles, and
// a details view for one theme with its picture and buttons. The list is
// fetched when the page opens, never in the background.
Item {
    id: root

    signal back()

    property string query: ""
    property int filter: 0        // 0 all, 1 installed, 2 updates
    property string openId: ""    // the theme whose details are shown; "" the grid

    readonly property var entries: ThemeCatalog.entries
    readonly property var shown: entries.filter(e => {
        if (root.filter === 1 && !e.installed) return false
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
        if (ThemeCatalog.status === "" || ThemeCatalog.status === "failed")
            ThemeCatalog.refresh()
    }

    // The back chevron leaves the details first, then the page.
    function goBack() {
        if (openId !== "")
            openId = ""
        else
            back()
    }

    function themeId(e) { return "user/" + e.id }
    function local(e) { return Themes.themes.find(t => t.id === themeId(e)) || null }

    // What a theme's main button says and does.
    function action(e) {
        if (ThemeCatalog.installing.indexOf(e.id) >= 0) return qsTr("installing...")
        if (!e.compatible) return qsTr("needs Musica %1").arg(e.musica)
        if (e.update) return qsTr("update to %1").arg(e.version)
        if (e.fromCatalog) return Themes.current === themeId(e) ? qsTr("in use") : qsTr("use")
        if (e.installed) return qsTr("replace")
        return qsTr("install")
    }
    function actionEnabled(e) {
        return ThemeCatalog.installing.indexOf(e.id) < 0 && e.compatible
               && !(e.fromCatalog && !e.update && Themes.current === themeId(e))
    }
    function act(e) {
        if (e.update || !e.installed)
            ThemeCatalog.install(e.id)
        else if (e.fromCatalog)
            Themes.current = themeId(e)
        else
            replacePopup.ask(e)
    }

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

    // A theme's picture: its screenshot; without one, its thumbnail once
    // installed; else a plain placeholder.
    component Picture: Rectangle {
        id: picture
        required property var entry
        readonly property var installedTheme: entry && entry.fromCatalog ? root.local(entry) : null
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
        ThemeThumbnail {
            anchors.fill: parent
            visible: shot.status !== Image.Ready && picture.installedTheme !== null
            p: picture.installedTheme ? picture.installedTheme.preview : ({})
        }
        Text {
            anchors.centerIn: parent
            visible: shot.status !== Image.Ready && picture.installedTheme === null
            text: shot.status === Image.Loading ? qsTr("loading...") : qsTr("no picture")
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontBody
        }
    }

    // "installed" or "update" over a picture's corner.
    component Badge: Rectangle {
        required property var entry
        readonly property string label: entry.update ? qsTr("update") : entry.installed ? qsTr("installed") : ""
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
        text: qsTr("get new themes")
        color: Theme.textPrimary
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontHeading
    }

    // ---- Search and filter ----
    Row {
        id: toolbar
        x: Theme.pageMargin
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
            placeholderText: qsTr("search themes")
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
            width: Theme.get("CatalogPage.filter.width", 220)
            model: [qsTr("all"), qsTr("installed"),
                    root.updates > 0 ? qsTr("updates (%1)").arg(root.updates) : qsTr("updates")]
            currentIndex: root.filter
            onActivated: (index) => root.filter = index
        }
    }

    // ---- Loading, errors, nothing found ----
    Column {
        anchors.centerIn: grid
        width: grid.width
        spacing: Theme.get("CatalogPage.message.spacing", 20)
        visible: root.openId === "" && (ThemeCatalog.status !== "ready" || root.shown.length === 0)

        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            text: ThemeCatalog.status === "failed" ? qsTr("couldn't load the themes: %1").arg(ThemeCatalog.error)
                : ThemeCatalog.status !== "ready" ? qsTr("loading the themes...")
                : root.entries.length === 0 ? qsTr("nobody has shared a theme yet. yours could be the first!")
                : root.filter === 1 && root.query.trim() === "" ? qsTr("you haven't installed any of these yet.")
                : root.filter === 2 && root.query.trim() === "" ? qsTr("everything is up to date.")
                : qsTr("no themes match “%1”.").arg(root.query.trim())
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontField
        }
        PillButton {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: ThemeCatalog.status === "failed"
            text: qsTr("try again")
            onClicked: ThemeCatalog.refresh()
        }
    }

    // ---- The grid ----
    GridView {
        id: grid
        x: Theme.pageMargin
        y: toolbar.y + toolbar.height + Theme.get("CatalogPage.grid.topMargin", 28)
        width: root.width - 2 * Theme.pageMargin
        height: root.height - y
        visible: root.openId === "" && ThemeCatalog.status === "ready"
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        bottomMargin: Theme.get("CatalogPage.grid.bottomMargin", 36)

        readonly property real gap: Theme.get("CatalogPage.grid.gap", 28)
        readonly property int columns: Math.max(1, Math.floor((width + gap) / (Theme.get("CatalogPage.tile.minWidth", 260) + gap)))
        cellWidth: Math.floor((width + gap) / columns)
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
                primary: root.actionEnabled(tile.modelData) && (tile.modelData.fromCatalog || !tile.modelData.installed)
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
                    ]
                    delegate: Text {
                        required property string modelData
                        required property int index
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
                    primary: root.opened !== null && root.actionEnabled(root.opened)
                             && (root.opened.fromCatalog || !root.opened.installed)
                    enabled: root.opened !== null && root.actionEnabled(root.opened)
                    text: root.opened ? root.action(root.opened) : ""
                    onClicked: root.act(root.opened)
                }
                PillButton {
                    visible: root.opened !== null && root.opened.fromCatalog
                    enabled: root.opened !== null && ThemeCatalog.installing.indexOf(root.opened.id) < 0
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
        message: qsTr("you already have a theme called “%1” in the themes folder. installing this one deletes it.")
                 .arg(entry.id || "")
        buttons: [qsTr("cancel"), qsTr("replace")]
        onChosen: (index) => {
            if (index === 1)
                ThemeCatalog.install(entry.id)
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
        message: Themes.current === "user/" + entry.id
                 ? qsTr("it's the theme you're using: Musica goes back to the dark theme.")
                 : qsTr("it's deleted from the themes folder. you can install it again from here.")
        buttons: [qsTr("cancel"), qsTr("remove")]
        onChosen: (index) => {
            if (index === 1 && !ThemeCatalog.remove(entry.id)) {
                failedPopup.message = qsTr("“%1” couldn't be removed: is it open somewhere?").arg(entry.name)
                failedPopup.open()
            }
        }
    }

    ConfirmPopup {
        id: failedPopup
        alert: true
        title: qsTr("oops!")
        buttons: [qsTr("ok")]
    }

    Connections {
        target: ThemeCatalog
        function onInstallFailed(id, error) {
            // Several can fail at once: list them all.
            const line = qsTr("“%1” couldn't be installed. %2").arg(id).arg(error)
            failedPopup.message = failedPopup.opened ? failedPopup.message + "\n\n" + line : line
            failedPopup.open()
        }
    }
}
