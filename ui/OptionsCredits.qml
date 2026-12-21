import QtQuick

// Options > credits (Figma: Desktop - 18), adjusted to the project as it is:
// MIT license (the repo's LICENSE), the real font/icon/library credits from
// CREDITS.md, and no placeholder rows for people who aren't named yet.
Item {
    id: root

    readonly property url repositoryUrl: "https://github.com/musica-org/musica"
    readonly property string signature:
        qsTr("made with %1").arg("<font color=\"#c93b3b\">&lt;3</font>")
    // At small window sizes the signature moves from the bottom-right corner to
    // the end of the scrolling column, so it never overlaps the GitHub panel.
    readonly property bool signatureInCorner:
        githubPanel.y + githubPanel.height + 24 < signatureText.y

    component Heading: Text {
        color: Theme.textPrimary
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontHeading
        height: Theme.get("OptionsCredits.Heading.height", 72)
        verticalAlignment: Text.AlignVCenter
    }
    component Line: Text {
        color: Theme.textPrimary
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontNowPlaying
        width: parent ? parent.width : implicitWidth
        wrapMode: Text.Wrap
        lineHeight: Theme.get("OptionsCredits.Line.lineHeight", 40)
        lineHeightMode: Text.FixedHeight
    }

    // ---- Left: credits + special thanks ----
    Flickable {
        id: flick
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: luaLogo.left
        anchors.leftMargin: Theme.pageMargin
        anchors.rightMargin: Theme.get("OptionsCredits.flick.rightMargin", 40)
        contentHeight: column.height
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        Column {
            id: column
            width: flick.width
            topPadding: Theme.get("OptionsCredits.column.topPadding", 80)

            Heading { text: qsTr("credits") }
            Line { text: qsTr("fonts: %1").arg(qsTr("Neutral Sans by Barry Shawn")) }
            Line { text: qsTr("icons: %1").arg(qsTr("Material Symbols by Google")) }
            Line { text: qsTr("built with: %1").arg("Qt 6, FFmpeg, SQLite") }
            Line { text: qsTr("license: %1").arg("MIT") }
            Line { text: qsTr("hosting and repository: %1").arg("GitHub") }
            Line { text: qsTr("version: %1").arg(Qt.application.version); color: Theme.textSecondary }

            // Push "special thanks" towards the bottom when there's room.
            Item {
                width: 1
                height: Math.max(Theme.get("OptionsCredits.push.minHeight", 48), flick.height - column.topPadding
                                  - 2 * Theme.get("OptionsCredits.Heading.height", 72) - 6 * Theme.get("OptionsCredits.Line.lineHeight", 40)
                                  - 5 * Theme.get("OptionsCredits.thanksLineHeight", 28) - Theme.get("OptionsCredits.push.bottomRoom", 40))
            }

            Heading { text: qsTr("special thanks") }
            Repeater {
                model: [qsTr("Barry Shawn, for Neutral Sans"), qsTr("Lua.org, for Lua"), qsTr("the contributors"), qsTr("GitHub"), qsTr("and you, of course")]
                delegate: Line {
                    required property string modelData
                    text: modelData
                    lineHeight: Theme.get("OptionsCredits.thanksLineHeight", 28)
                }
            }
            Item { width: 1; height: Theme.get("OptionsCredits.column.Item.height", 24) }
            Text {
                visible: !root.signatureInCorner
                textFormat: Text.StyledText
                text: root.signature
                color: Theme.textPrimary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontField
                bottomPadding: Theme.get("OptionsCredits.column.Text.bottomPadding", 24)
            }
        }
    }

    // ---- Right: GitHub panel ----
    Column {
        id: githubPanel
        anchors.right: parent.right
        anchors.rightMargin: Theme.pageMargin
        y: Theme.get("OptionsCredits.githubPanel.y", 46)
        width: Theme.get("OptionsCredits.githubPanel.width", 280)
        spacing: Theme.get("OptionsCredits.githubPanel.spacing", 16)

        Image {
            id: githubImage
            // 221px as in Figma; smaller when the window is short.
            readonly property real side: Math.max(Theme.get("OptionsCredits.githubImageMinSize", 96), Math.min(Theme.get("OptionsCredits.githubImageSize", 221),
                                                root.height - githubPanel.y - Theme.get("OptionsCredits.githubRoomBelowImage", 220)))
            anchors.horizontalCenter: parent.horizontalCenter
            width: side
            height: side
            source: "assets/images/github.png"
            sourceSize: Qt.size(side, side)
            fillMode: Image.PreserveAspectFit
        }
        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            text: qsTr("check out the GitHub repository to report bugs, contribute or fork the project!")
            color: Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontField
            lineHeight: Theme.get("OptionsCredits.githubPanel.Text.lineHeight", 20)
            lineHeightMode: Text.FixedHeight
        }
        Rectangle { // "open repository" (Figma: 280x67, accent, radius 17, 32px text)
            width: parent.width
            height: Theme.get("OptionsCredits.openRepository.height", 67)
            radius: Theme.tabRadius
            color: repoMouse.containsMouse ? Theme.accentHover : Theme.accent
            Text {
                anchors.centerIn: parent
                // A longer translation shrinks to fit the button, then is cut short.
                width: Math.min(implicitWidth, parent.width - Theme.get("OptionsCredits.openRepository.Text.padding", 32))
                horizontalAlignment: Text.AlignHCenter
                text: qsTr("open repository")
                color: Theme.textOnAccent
                font.family: Theme.fontFamily
                font.pixelSize: Theme.get("OptionsCredits.openRepository.Text.fontSize", 32)
                fontSizeMode: Text.HorizontalFit
                minimumPixelSize: Theme.get("OptionsCredits.openRepository.Text.minimumPixelSize", 20)
                elide: Text.ElideRight
            }
            MouseArea {
                id: repoMouse
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: Qt.openUrlExternally(root.repositoryUrl)
            }
        }
    }

    // ---- The Lua logo, just left of GitHub's (Figma: Desktop - 18) ----
    // Lua.org's terms: unmodified, and scaled only as a whole.
    Image {
        id: luaLogo
        readonly property real side: githubImage.side * Theme.get("OptionsCredits.luaLogo.scale", 0.593)
        x: githubPanel.x + (githubPanel.width - githubImage.side) / 2 - Theme.get("OptionsCredits.luaLogo.gap", 2) - side
        y: githubPanel.y + (githubImage.side - side) / 2
        width: side
        height: side
        source: "assets/images/lua.svg"
        sourceSize: Qt.size(side, side)
        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: Qt.openUrlExternally("https://www.lua.org/")
        }
    }

    // ---- Bottom right: signature ----
    Text {
        id: signatureText
        visible: root.signatureInCorner
        anchors.right: parent.right
        anchors.rightMargin: Theme.pageMargin
        anchors.bottom: parent.bottom
        anchors.bottomMargin: Theme.get("OptionsCredits.signatureText.bottomMargin", 18)
        textFormat: Text.StyledText
        text: root.signature
        color: Theme.textPrimary
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontField
    }
}
