import QtQuick
import QtQuick.Dialogs
import Musica.Core

// Options > files (Figma: Desktop - 19). Default folders (Albums, Playlists)
// and custom folders; 64px rows on a 76px pitch.
Flickable {
    id: root

    clip: true
    contentHeight: column.height + Theme.get("OptionsFiles.contentHeight", 40)
    boundsBehavior: Flickable.StopAtBounds

    component SectionHeading: Item {
        property alias text: label.text
        property real centerY: Theme.get("OptionsFiles.SectionHeading.centerY", 32)
        width: parent ? parent.width : 0
        height: Theme.get("OptionsFiles.SectionHeading.height", 64)
        Text {
            id: label
            x: Theme.pageMargin
            y: parent.centerY - height / 2
            color: Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSection
        }
    }

    // One folder row: icon, then either name + path, or path only.
    component FolderRow: Item {
        id: folderRow
        property string name: ""
        property string path: ""
        property color iconColor: Theme.folder
        property bool plus: false
        property bool removable: false
        signal clicked()
        signal removeClicked()

        width: parent ? parent.width : 0
        height: Theme.get("OptionsFiles.folderRow.height", 64)

        FolderIcon {
            x: Theme.pageMargin
            color: folderRow.iconColor
            plus: folderRow.plus
        }
        Text {
            x: Theme.get("OptionsFiles.textX", 135)
            y: (folderRow.path ? Theme.get("OptionsFiles.folderRow.Text.y", 14) : Theme.get("OptionsFiles.rowCenterY", 37)) - height / 2
            visible: folderRow.name.length > 0
            text: folderRow.name
            color: Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSection
        }
        Text {
            id: pathText
            x: Theme.get("OptionsFiles.textX", 135)
            y: (folderRow.name ? Theme.get("OptionsFiles.pathText.y", 50) : Theme.get("OptionsFiles.rowCenterY", 37)) - height / 2
            width: Math.min(implicitWidth, folderRow.width - x - Theme.get("OptionsFiles.pathRightRoom", 90))
            visible: folderRow.path.length > 0
            text: folderRow.path
            color: Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontField
            elide: Text.ElideMiddle
        }
        MouseArea {
            id: rowMouse
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: folderRow.clicked()
        }
        IconButton {
            visible: folderRow.removable && (rowMouse.containsMouse || hovered)
            readonly property bool hovered: removeHover.hovered
            HoverHandler { id: removeHover }
            anchors.left: pathText.right
            anchors.leftMargin: Theme.get("OptionsFiles.folderRow.IconButton.leftMargin", 20)
            y: Theme.get("OptionsFiles.rowCenterY", 37) - height / 2
            size: Theme.get("OptionsFiles.folderRow.IconButton.size", 24)
            source: Theme.iconSource("close")
            onClicked: folderRow.removeClicked()
        }
    }

    Column {
        id: column
        width: root.width
        topPadding: Theme.get("OptionsFiles.column.topPadding", 20)
        spacing: Theme.get("OptionsFiles.column.spacing", 12)

        SectionHeading { text: qsTr("Default folders"); height: Theme.get("OptionsFiles.column.SectionHeading.height", 69); centerY: Theme.get("OptionsFiles.column.SectionHeading.centerY", 22) }

        FolderRow {
            name: qsTr("Albums")
            path: Library.albumsFolder
            onClicked: { dialog.target = "albums"; dialog.open() }
        }
        FolderRow {
            name: qsTr("Playlists")
            path: Library.playlistsFolder
            onClicked: { dialog.target = "playlists"; dialog.open() }
        }

        SectionHeading { text: qsTr("Custom folders") }

        Repeater {
            model: Library.folders
            delegate: FolderRow {
                required property string modelData
                path: modelData
                removable: true
                onRemoveClicked: Library.removeFolder(modelData)
            }
        }

        FolderRow {
            name: qsTr("Add a folder")
            iconColor: Theme.folderAdd
            plus: true
            onClicked: { dialog.target = "custom"; dialog.open() }
        }
    }

    FolderDialog {
        id: dialog
        property string target: "custom"
        title: target === "albums" ? qsTr("Choose albums folder")
             : target === "playlists" ? qsTr("Choose playlists folder") : qsTr("Add a folder")
        onAccepted: {
            if (target === "albums")
                Library.setAlbumsFolder(selectedFolder)
            else if (target === "playlists")
                Library.setPlaylistsFolder(selectedFolder)
            else
                Library.addFolder(selectedFolder)
        }
    }
}
