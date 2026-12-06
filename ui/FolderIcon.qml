import QtQuick

// Folder glyph from the Figma files tab (two rounded rectangles; optional "+").
Item {
    id: root

    property color color: Theme.folder
    property bool plus: false

    implicitWidth: Theme.get("FolderIcon.implicitWidth", 80)
    implicitHeight: Theme.get("FolderIcon.implicitHeight", 64)

    Rectangle { // tab
        width: Theme.get("FolderIcon.tab.width", 48.889)
        height: Theme.get("FolderIcon.tab.height", 27.927)
        radius: Theme.get("FolderIcon.tab.radius", 8)
        color: root.color
    }
    Rectangle { // body
        y: Theme.get("FolderIcon.body.y", 9.31)
        width: Theme.get("FolderIcon.body.width", 80)
        height: Theme.get("FolderIcon.body.height", 54.691)
        radius: Theme.get("FolderIcon.body.radius", 8)
        color: root.color
    }
    Rectangle {
        visible: root.plus
        x: Theme.get("FolderIcon.Rectangle.x", 28); y: Theme.get("FolderIcon.Rectangle.y", 34)
        width: Theme.get("FolderIcon.Rectangle.width", 24); height: Theme.get("FolderIcon.Rectangle.height", 6)
        radius: Theme.get("FolderIcon.Rectangle.radius", 2)
        color: Theme.folderMark
    }
    Rectangle {
        visible: root.plus
        x: Theme.get("FolderIcon.Rectangle.x_2", 37); y: Theme.get("FolderIcon.Rectangle.y_2", 25)
        width: Theme.get("FolderIcon.Rectangle.width_2", 6); height: Theme.get("FolderIcon.Rectangle.height_2", 24)
        radius: Theme.get("FolderIcon.Rectangle.radius_2", 2)
        color: Theme.folderMark
    }
}
