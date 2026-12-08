import QtQuick
import Musica.Core

// Options > themes. No Figma design: it follows options > files (36px section
// headings at x=36). One card per theme with a thumbnail drawn in its colours;
// click to switch. The user's themes live in Themes.folder (docs/themes.md).
// Below them, themes from the catalog (musica-org/themes, ThemeCatalog),
// fetched only once "browse themes" is pressed.
Flickable {
    id: root

    clip: true
    contentHeight: column.height + Theme.get("OptionsThemes.bottomRoom", 40)
    boundsBehavior: Flickable.StopAtBounds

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
        signal clicked()
        width: label.implicitWidth + Theme.get("OptionsThemes.button.padding", 48)
        height: Theme.get("OptionsThemes.button.height", 40)
        radius: height / 2
        color: pillMouse.containsMouse && enabled ? Theme.buttonHover : Theme.button
        Text {
            id: label
            anchors.centerIn: parent
            color: pill.enabled ? Theme.textPrimary : Theme.textSecondary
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

    // A tiny Musica in a theme's colours (`p`: a theme's preview, see
    // Themes.themes).
    component Thumbnail: Rectangle {
        id: thumb
        required property var p
        height: Theme.get("OptionsThemes.thumbnail.height", 160)
        radius: Theme.get("OptionsThemes.thumbnail.radius", 6)
        color: p.background
        clip: true

        Rectangle { // title bar with the albums | playlists switch
            width: parent.width
            height: 28
            color: thumb.p.surface
            Rectangle {
                anchors.centerIn: parent
                width: 96; height: 14; radius: 7
                color: thumb.p.surfaceHigh
                Rectangle { width: 48; height: 14; radius: 7; color: thumb.p.accent }
            }
        }
        Rectangle { // "your library"
            x: 78; y: 38; width: 100; height: 9; radius: 4
            color: thumb.p.textPrimary
        }
        Row { // album covers with their captions
            x: 30; y: 58
            spacing: 14
            Repeater {
                model: 5
                delegate: Column {
                    spacing: 4
                    Rectangle { width: 28; height: 28; radius: 3; color: thumb.p.surfaceHigh }
                    Rectangle { width: 22; height: 4; radius: 2; color: thumb.p.textPrimary }
                    Rectangle { width: 16; height: 4; radius: 2; color: thumb.p.textSecondary }
                }
            }
        }
        Rectangle { // player bar with the progress bar
            y: parent.height - 34
            width: parent.width
            height: 48
            radius: 12
            color: thumb.p.surface
            Rectangle {
                x: 60; y: 18; width: parent.width - 120; height: 4; radius: 2
                color: thumb.p.surfaceHigh
                Rectangle { width: parent.width * 0.4; height: 4; radius: 2; color: thumb.p.accent }
            }
        }
    }

    // A theme: thumbnail (a tiny Musica in its colours), name, and who made it.
    component ThemeCard: Item {
        id: card
        required property var modelData
        readonly property var p: modelData.preview
        readonly property bool selected: Themes.current === modelData.id

        width: Theme.get("OptionsThemes.card.width", 256)
        height: thumb.height + Theme.get("OptionsThemes.card.textRoom", 90)

        Rectangle { // selection ring
            anchors.fill: thumb
            anchors.margins: -Theme.get("OptionsThemes.selection.gap", 6)
            radius: thumb.radius + Theme.get("OptionsThemes.selection.gap", 6)
            color: "transparent"
            border.width: Theme.get("OptionsThemes.selection.width", 3)
            border.color: Theme.accent
            visible: card.selected
        }

        Thumbnail {
            id: thumb
            width: parent.width
            p: card.p
        }

        Text {
            id: name
            y: thumb.height + Theme.get("OptionsThemes.card.nameGap", 12)
            width: parent.width
            text: card.modelData.name
            color: Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontField
            elide: Text.ElideRight
        }
        Text {
            anchors.top: name.bottom
            anchors.topMargin: 2
            width: parent.width
            text: card.modelData.description || card.modelData.author
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontBody
            wrapMode: Text.Wrap
            maximumLineCount: 2
            elide: Text.ElideRight
        }

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: Themes.current = card.modelData.id
        }
    }

    // A theme in the catalog: its screenshot (or, once installed, its
    // thumbnail), name, author, version and license, what it is, and a
    // button to install, update or use it.
    component CatalogCard: Item {
        id: entry
        required property var modelData
        readonly property string themeId: "user/" + modelData.id
        readonly property var local: Themes.themes.find(t => t.id === themeId) || null
        readonly property bool busy: ThemeCatalog.installing.indexOf(modelData.id) >= 0

        width: Theme.get("OptionsThemes.card.width", 256)
        height: picture.height + info.height + Theme.get("OptionsThemes.catalog.textRoom", 72)

        Rectangle {
            id: picture
            width: parent.width
            height: Theme.get("OptionsThemes.thumbnail.height", 160)
            radius: Theme.get("OptionsThemes.thumbnail.radius", 6)
            color: Theme.surface
            clip: true
            Thumbnail {
                anchors.fill: parent
                visible: entry.local !== null && entry.modelData.fromCatalog
                p: entry.local ? entry.local.preview : ({})
            }
            Image {
                anchors.fill: parent
                visible: !(entry.local !== null && entry.modelData.fromCatalog)
                source: entry.modelData.screenshot || ""
                fillMode: Image.PreserveAspectCrop
                asynchronous: true
            }
            Text {
                anchors.centerIn: parent
                visible: !entry.modelData.screenshot && !(entry.local !== null && entry.modelData.fromCatalog)
                text: qsTr("no picture")
                color: Theme.textSecondary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontBody
            }
        }

        Column {
            id: info
            y: picture.height + Theme.get("OptionsThemes.card.nameGap", 12)
            width: parent.width
            spacing: 2
            Text {
                width: parent.width
                text: entry.modelData.name
                color: Theme.textPrimary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontField
                elide: Text.ElideRight
            }
            Text {
                width: parent.width
                text: qsTr("by %1 · %2 · %3").arg(entry.modelData.author)
                      .arg(entry.modelData.version).arg(entry.modelData.license)
                color: Theme.textSecondary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontBody
                elide: Text.ElideRight
            }
            Text {
                width: parent.width
                text: entry.modelData.description
                color: Theme.textSecondary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontBody
                wrapMode: Text.Wrap
                maximumLineCount: 3
                elide: Text.ElideRight
            }
        }

        Row {
            anchors.bottom: parent.bottom
            spacing: Theme.get("OptionsThemes.catalog.buttonSpacing", 12)
            PillButton {
                readonly property var m: entry.modelData
                enabled: !entry.busy && m.compatible
                         && !(m.fromCatalog && !m.update && Themes.current === entry.themeId)
                text: entry.busy ? qsTr("installing…")
                    : !m.compatible ? qsTr("needs Musica %1").arg(m.musica)
                    : m.update ? qsTr("update to %1").arg(m.version)
                    : m.fromCatalog ? (Themes.current === entry.themeId ? qsTr("in use") : qsTr("use"))
                    : m.installed ? qsTr("replace")
                    : qsTr("install")
                onClicked: {
                    if (m.update || !m.installed)
                        ThemeCatalog.install(m.id)
                    else if (m.fromCatalog)
                        Themes.current = entry.themeId
                    else
                        replacePopup.ask(m)
                }
            }
            PillButton {
                text: qsTr("homepage")
                onClicked: Qt.openUrlExternally(entry.modelData.homepage)
            }
        }
    }

    readonly property var builtIn: Themes.themes.filter(t => t.builtIn)
    readonly property var own: Themes.themes.filter(t => !t.builtIn)

    Column {
        id: column
        width: root.width
        topPadding: Theme.get("OptionsThemes.topPadding", 20)
        spacing: Theme.get("OptionsThemes.spacing", 24)

        SectionHeading { text: qsTr("built-in themes") }

        Flow {
            x: Theme.pageMargin
            width: root.width - 2 * Theme.pageMargin
            spacing: Theme.get("OptionsThemes.cardSpacing", 32)
            Repeater {
                model: root.builtIn
                delegate: ThemeCard {}
            }
        }

        SectionHeading { text: qsTr("custom themes") }

        Flow {
            x: Theme.pageMargin
            width: root.width - 2 * Theme.pageMargin
            spacing: Theme.get("OptionsThemes.cardSpacing", 32)
            visible: root.own.length > 0
            Repeater {
                model: root.own
                delegate: ThemeCard {}
            }
        }

        Note {
            text: (root.own.length === 0 ? qsTr("you don't have any themes yet!") + " " : "")
                  + qsTr("put a theme's folder or .json file in the themes folder, and it shows up here.")
        }

        Row {
            x: Theme.pageMargin
            spacing: Theme.get("OptionsThemes.buttonSpacing", 16)
            PillButton { text: qsTr("open themes folder"); onClicked: Themes.openFolder() }
            PillButton { text: qsTr("reload"); onClicked: Themes.reload() }
        }

        SectionHeading { text: qsTr("more themes") }

        Note {
            text: ThemeCatalog.status === ""
                  ? qsTr("themes other people made and shared, ready to install. the list comes from GitHub when you open it.")
                : ThemeCatalog.status === "loading" ? qsTr("loading the list…")
                : ThemeCatalog.status === "failed" ? qsTr("couldn't load the list: %1").arg(ThemeCatalog.error)
                : ThemeCatalog.entries.length === 0 ? qsTr("nobody has shared a theme yet. yours could be the first!")
                : qsTr("installed themes show up under custom themes too.")
        }

        PillButton {
            x: Theme.pageMargin
            visible: ThemeCatalog.status === "" || ThemeCatalog.status === "failed"
            text: ThemeCatalog.status === "failed" ? qsTr("try again") : qsTr("browse themes")
            onClicked: ThemeCatalog.refresh()
        }

        Flow {
            x: Theme.pageMargin
            width: root.width - 2 * Theme.pageMargin
            spacing: Theme.get("OptionsThemes.cardSpacing", 32)
            visible: ThemeCatalog.status === "ready" && ThemeCatalog.entries.length > 0
            Repeater {
                model: ThemeCatalog.entries
                delegate: CatalogCard {}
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
