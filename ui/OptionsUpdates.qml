import QtQuick

// Options > updates: whether Musica looks for new versions of the themes and
// plugins installed from the catalogs. Its own updates aren't built yet (see
// TODO.md).
Item {
    id: root

    required property QtObject settings   // app Settings (checkUpdates)

    OptionRow {
        id: row
        y: Theme.get("OptionRow.firstY", 125) - height / 2
        label: qsTr("theme and plugin updates")
        OptionCheckBox {
            x: Theme.get("OptionsPage.closeToTray.x", -15)
            anchors.verticalCenter: parent.verticalCenter
            checked: root.settings.checkUpdates
            onToggled: (on) => root.settings.checkUpdates = on
        }
    }
    Column {
        x: Theme.pageMargin
        y: row.y + row.height + Theme.get("OptionsUpdates.notes.topMargin", 16)
        width: root.width - 2 * Theme.pageMargin
        spacing: Theme.get("OptionsUpdates.notes.spacing", 24)

        component Note: Text {
            width: parent.width
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontField
            wrapMode: Text.Wrap
        }
        Note { text: qsTr("looks for updates when Musica starts and every 30 minutes, and tells you when there are any. nothing is installed until you say so.") }
        Note { text: qsTr("automatic updates for Musica itself are coming on the first major release.") }
    }
}
