import QtQuick

// Options > updates. Not built yet: a placeholder until the tab has its
// settings (see TODO.md).
Item {
    id: root

    Text {
        anchors.centerIn: parent
        text: qsTr("automatic updates are coming on the first major release")
        color: Theme.textSecondary
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontEmptyTitle
    }
}
