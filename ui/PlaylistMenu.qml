import QtQuick
import QtQuick.Controls.Basic
import Musica.Core

// "add to playlist": your playlists, then "new playlist". Used as a submenu
// of the right-click menu and on its own from the row/header buttons.
// Songs already in the chosen playlist trigger a question first.
Menu {
    id: root

    property var tracks: []

    // Opens at the mouse for the given tracks (the button use).
    function openFor(tracks) {
        root.tracks = tracks
        root.popup()
    }

    function songs(n) { return n === 1 ? qsTr("1 song") : qsTr("%1 songs").arg(n) }

    function addTo(path, name) {
        const list = root.tracks
        const dups = Playlists.countDuplicates(path, list)
        if (dups === 0) {
            Playlists.addTracks(path, list, false)
            return
        }
        confirm.path = path
        confirm.list = list
        confirm.all = dups === list.length
        confirm.title = qsTr("already in “%1”").arg(name)
        confirm.message = confirm.all
            ? (list.length === 1 ? qsTr("this song is already in the playlist. add it again?")
                                 : qsTr("these songs are already in the playlist. add them again?"))
            : qsTr("%1 of %2 are already in the playlist.").arg(songs(dups)).arg(songs(list.length))
        confirm.buttons = confirm.all ? [qsTr("cancel"), qsTr("add anyway")]
                                      : [qsTr("cancel"), qsTr("add all"), qsTr("skip duplicates")]
        confirm.open()
    }

    title: qsTr("add to playlist")
    topPadding: Theme.get("Menu.padding", 8)
    bottomPadding: Theme.get("Menu.padding", 8)
    delegate: MenuEntry { iconSource: subMenu ? Theme.iconSource("library_add") : "" }

    background: Rectangle {
        implicitWidth: Theme.get("PlaylistMenu.width", 300)
        radius: Theme.tabRadius
        color: Theme.surfaceHigh
        border.color: Theme.menuBorder
    }

    Instantiator {
        model: Playlists.list
        delegate: MenuEntry {
            required property var modelData
            text: modelData.name
            iconSource: Theme.iconSource("library_add")
            onTriggered: root.addTo(modelData.path, modelData.name)
        }
        onObjectAdded: (index, object) => root.insertItem(index, object)
        onObjectRemoved: (index, object) => root.removeItem(object)
    }

    MenuSeparator {
        visible: Playlists.list.length > 0
        height: visible ? implicitHeight : 0
        contentItem: Rectangle { implicitHeight: Theme.get("Menu.dividerHeight", 1); color: Theme.menuDivider }
    }
    MenuEntry {
        text: qsTr("new playlist")
        iconSource: Theme.iconSource("add")
        onTriggered: namePopup.ask("")
    }

    NamePopup {
        id: namePopup
        title: qsTr("new playlist")
        confirmLabel: qsTr("create")
        validate: (name) => name.trim() ? Playlists.checkName(name) : ""
        onAccepted: (name) => Playlists.create(name, root.tracks)
    }

    ConfirmPopup {
        id: confirm
        property string path
        property var list: []
        property bool all: false
        onChosen: (index) => {
            if (index === 0)
                return // cancel
            // "add anyway" / "add all" keep duplicates; "skip duplicates" doesn't.
            Playlists.addTracks(path, list, !all && index === 2)
        }
    }
}
