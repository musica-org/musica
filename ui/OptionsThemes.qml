import QtQuick
import Musica.Core

// Options > themes. No Figma design: it follows options > files (36px section
// headings at x=36). One card per theme with a thumbnail drawn in its colours;
// click to switch. The user's themes live in Themes.folder (docs/themes.md).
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
        color: pillMouse.containsMouse ? Theme.buttonHover : Theme.button
        Text {
            id: label
            anchors.centerIn: parent
            color: Theme.textPrimary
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

        Rectangle {
            id: thumb
            width: parent.width
            height: Theme.get("OptionsThemes.thumbnail.height", 160)
            radius: Theme.get("OptionsThemes.thumbnail.radius", 6)
            color: card.p.background
            clip: true

            Rectangle { // title bar with the albums | playlists switch
                width: parent.width
                height: 28
                color: card.p.surface
                Rectangle {
                    anchors.centerIn: parent
                    width: 96; height: 14; radius: 7
                    color: card.p.surfaceHigh
                    Rectangle { width: 48; height: 14; radius: 7; color: card.p.accent }
                }
            }
            Rectangle { // "your library"
                x: 78; y: 38; width: 100; height: 9; radius: 4
                color: card.p.textPrimary
            }
            Row { // album covers with their captions
                x: 30; y: 58
                spacing: 14
                Repeater {
                    model: 5
                    delegate: Column {
                        spacing: 4
                        Rectangle { width: 28; height: 28; radius: 3; color: card.p.surfaceHigh }
                        Rectangle { width: 22; height: 4; radius: 2; color: card.p.textPrimary }
                        Rectangle { width: 16; height: 4; radius: 2; color: card.p.textSecondary }
                    }
                }
            }
            Rectangle { // player bar with the progress bar
                y: parent.height - 34
                width: parent.width
                height: 48
                radius: 12
                color: card.p.surface
                Rectangle {
                    x: 60; y: 18; width: parent.width - 120; height: 4; radius: 2
                    color: card.p.surfaceHigh
                    Rectangle { width: parent.width * 0.4; height: 4; radius: 2; color: card.p.accent }
                }
            }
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
                  + qsTr("put a theme's folder or .json file in the themes folder, and it shows up here.") + " "
                  + qsTr("tip: download themes from GitHub!")
        }

        Row {
            x: Theme.pageMargin
            spacing: Theme.get("OptionsThemes.buttonSpacing", 16)
            PillButton { text: qsTr("open themes folder"); onClicked: Themes.openFolder() }
            PillButton { text: qsTr("reload"); onClicked: Themes.reload() }
        }
    }
}
