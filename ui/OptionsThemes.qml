import QtQuick

// Options > themes. Not built yet: a placeholder until the tab has its
// settings (see TODO.md).
Item {
    id: root

    Text {
        anchors.centerIn: parent
        text: "themes are coming later in development"
        color: Theme.textSecondary
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontEmptyTitle
    }
}
