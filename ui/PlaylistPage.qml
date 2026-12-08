import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs
import Musica.Core

// Playlist page, in the album page's style: picture (or mosaic), name, song
// count and length, play / play next / add to queue, and the song list.
// Songs that can't be found are shown dimmed as "missing" and are skipped
// when playing. Like the album page, a single click only selects a song.
//
// Editing (not in the Figma, styled like the rest of the page): rename,
// picture and delete buttons in the header (the picture also by clicking the
// cover); per row a "remove from playlist" button and right-click entry, and
// a drag handle in place of the number to reorder. Changes go straight to the
// .m3u8 file; errors show in the pill (Playlists.failed).
Item {
    id: root

    property string playlistPath
    property real rightInset: 0
    property var playlist: ({})
    signal back()

    readonly property var tracks: playlist.tracks || []
    // What actually plays: the songs that exist.
    readonly property var playable: tracks.filter(t => !t.missing)
    // `cover` is the playlist's own picture (a url, empty without one).
    readonly property bool hasPicture: String(playlist.cover || "") !== ""

    // Drag to reorder: the row being dragged, and the gap it would drop into
    // (0 = before the first row, tracks.length = after the last), or -1.
    property int dragFrom: -1
    property int dropIndex: -1
    readonly property int rowHeight: Theme.get("TrackPage.rowHeight", 64)

    function removeRow(index) {
        Playlists.removeAt(root.playlistPath, index)
        list.currentIndex = -1
    }
    function finishDrag() {
        const from = root.dragFrom, gap = root.dropIndex
        root.dragFrom = -1
        root.dropIndex = -1
        if (from < 0 || gap < 0)
            return
        const to = gap > from ? gap - 1 : gap
        if (to !== from && Playlists.move(root.playlistPath, from, to))
            list.currentIndex = to
    }

    function reload() {
        const y = list.contentY
        root.playlist = root.playlistPath ? Playlists.details(root.playlistPath) : ({})
        if (root.playlistPath && !root.playlist.path) {
            root.back() // the file was deleted or moved away
            return
        }
        list.contentY = y // an edit made elsewhere shouldn't jump the list to the top
    }
    onPlaylistPathChanged: reload()
    Connections {
        target: Playlists
        function onListChanged() { if (root.visible || root.playlistPath) root.reload() }
        function onRenamed(oldPath, newPath) { if (oldPath === root.playlistPath) root.playlistPath = newPath }
    }

    // Index of a row within `playable` (rows before it that are missing don't count).
    function playableIndex(row) {
        let n = 0
        for (let i = 0; i < row; ++i)
            if (!root.tracks[i].missing)
                ++n
        return n
    }

    function formatTime(ms) {
        const s = Math.round(ms / 1000)
        const m = Math.floor(s / 60)
        return m + ":" + String(s % 60).padStart(2, "0")
    }
    function formatTotal(ms) {
        if (ms < 60000)
            return qsTr("%1 sec").arg(Math.round(ms / 1000))
        const min = Math.round(ms / 60000)
        return min >= 60 ? qsTr("%1 h %2 min").arg(Math.floor(min / 60)).arg(min % 60)
                         : qsTr("%1 min").arg(min)
    }

    IconButton {
        x: Theme.pageMargin
        y: Theme.get("Header.backButtonY", 14)
        size: Theme.get("Header.backButtonSize", 75)
        source: Theme.iconSource("chevron_backward")
        onClicked: root.back()
    }

    // ---- Header ----
    PlaylistCover {
        id: cover
        x: Theme.get("TrackPage.cover.x", 135)
        y: Theme.get("TrackPage.cover.y", 30)
        width: Theme.get("TrackPage.cover.width", 220)
        height: Theme.get("TrackPage.cover.height", 220)
        picture: root.playlist.cover || ""
        mosaic: root.playlist.mosaic || []

        // Click to change the picture: dim it and show the picture icon on hover.
        Rectangle {
            anchors.fill: parent
            color: Theme.coverDim
            opacity: coverMouse.containsMouse ? Theme.get("PlaylistPage.clickToChange.opacity", 0.45) : 0
            Behavior on opacity { NumberAnimation { duration: Theme.duration("PlaylistPage.clickToChange.duration", 120) } }
            Image {
                anchors.centerIn: parent
                width: Theme.get("PlaylistPage.clickToChange.Image.width", 48); height: width
                source: Theme.iconSource("add_photo_alternate")
                sourceSize: Qt.size(width, height)
            }
        }
        MouseArea {
            id: coverMouse
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: pictureMenu.popup()
        }
    }

    Column {
        anchors.left: cover.right
        anchors.leftMargin: Theme.get("TrackPage.info.leftMargin", 40)
        anchors.right: parent.right
        anchors.rightMargin: Theme.get("TrackPage.info.rightMargin", 48)
        anchors.verticalCenter: cover.verticalCenter
        spacing: Theme.get("TrackPage.info.spacing", 6)

        Text {
            text: qsTr("playlist")
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontBody
        }
        Text {
            width: parent.width
            height: Theme.get("TrackPage.title.height", 72)
            verticalAlignment: Text.AlignVCenter
            text: root.playlist.name || ""
            color: Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontHeading
            fontSizeMode: Text.HorizontalFit
            minimumPixelSize: Theme.get("TrackPage.title.minimumPixelSize", 36)
            elide: Text.ElideRight
        }
        Text {
            text: {
                const n = root.tracks.length
                let s = n === 1 ? qsTr("1 song") : qsTr("%1 songs").arg(n)
                if (root.playable.length > 0)
                    s += " · " + root.formatTotal(root.playlist.totalMs || 0)
                if (root.playlist.missing > 0)
                    s += " · " + qsTr("%1 missing").arg(root.playlist.missing)
                return s
            }
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontBody
        }
        Item { width: 1; height: Theme.get("TrackPage.info.buttonsGap", 8) }
        Row {
            spacing: Theme.get("TrackPage.buttons.spacing", 20)

            Row { // playing: needs songs that exist
                spacing: Theme.get("TrackPage.buttons.spacing", 20)
                opacity: root.playable.length > 0 ? 1.0 : Theme.disabledOpacity
                enabled: root.playable.length > 0

                Rectangle { // play pill
                    width: Theme.get("TrackPage.playPill.width", 160)
                    height: Theme.get("TrackPage.playPill.height", 52)
                    radius: Theme.tabRadius
                    color: playMouse.containsMouse ? Theme.accentHover : Theme.accent
                    Row {
                        anchors.centerIn: parent
                        spacing: Theme.get("TrackPage.playPill.spacing", 8)
                        Image {
                            anchors.verticalCenter: parent.verticalCenter
                            width: Theme.get("TrackPage.playPill.iconSize", 28); height: width
                            source: Theme.iconSource("play_arrow_filled", "textOnAccent")
                            sourceSize: Qt.size(width, height)
                        }
                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            text: qsTr("play")
                            color: Theme.textOnAccent
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontField
                        }
                    }
                    MouseArea {
                        id: playMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: Player.playTracks(root.playable)
                    }
                }
                IconButton {
                    anchors.verticalCenter: parent.verticalCenter
                    source: Theme.iconSource("playlist_play")
                    toolTip: qsTr("play playlist next")
                    onClicked: Player.playNext(root.playable)
                }
                IconButton {
                    anchors.verticalCenter: parent.verticalCenter
                    source: Theme.iconSource("playlist_add")
                    toolTip: qsTr("add playlist to queue")
                    onClicked: Player.addToQueue(root.playable)
                }
                IconButton {
                    anchors.verticalCenter: parent.verticalCenter
                    source: Theme.iconSource("library_add")
                    toolTip: qsTr("add to another playlist")
                    onClicked: playlistMenu.openFor(root.playable)
                }
            }

            Rectangle { // between playing and editing
                anchors.verticalCenter: parent.verticalCenter
                width: Theme.get("PlaylistPage.buttonsDivider.width", 1)
                height: Theme.get("PlaylistPage.buttonsDivider.height", 32)
                color: Theme.menuDivider
            }

            Row {
                anchors.verticalCenter: parent.verticalCenter
                spacing: Theme.get("TrackPage.buttons.spacing", 20)
                IconButton {
                    source: Theme.iconSource("edit")
                    toolTip: qsTr("rename")
                    onClicked: renamePopup.ask(root.playlist.name || "")
                }
                IconButton {
                    source: Theme.iconSource("add_photo_alternate")
                    toolTip: qsTr("change picture")
                    onClicked: pictureMenu.popup()
                }
                IconButton {
                    source: Theme.iconSource("delete")
                    toolTip: qsTr("delete playlist")
                    onClicked: deletePopup.ask(root.playlistPath)
                }
            }
        }
    }

    // ---- Editing ----
    NamePopup {
        id: renamePopup
        title: qsTr("rename playlist")
        confirmLabel: qsTr("rename")
        validate: (name) => name.trim() ? Playlists.checkName(name, root.playlistPath) : ""
        onAccepted: (name) => Playlists.rename(root.playlistPath, name) // the page follows (onRenamed)
    }

    // The page goes back by itself once the file is gone (reload()).
    DeletePlaylistPopup { id: deletePopup }

    Menu {
        id: pictureMenu
        topPadding: Theme.get("Menu.padding", 8)
        bottomPadding: Theme.get("Menu.padding", 8)
        background: Rectangle {
            implicitWidth: Theme.get("Menu.width", 220)
            radius: Theme.tabRadius
            color: Theme.surfaceHigh
            border.color: Theme.menuBorder
        }
        MenuEntry {
            text: root.hasPicture ? qsTr("change picture") : qsTr("choose picture")
            iconSource: Theme.iconSource("add_photo_alternate")
            onTriggered: pictureDialog.open()
        }
        MenuEntry {
            visible: root.hasPicture
            text: qsTr("remove picture")
            iconSource: Theme.iconSource("delete")
            onTriggered: Playlists.clearPicture(root.playlistPath)
        }
    }

    FileDialog {
        id: pictureDialog
        title: qsTr("choose a picture for “%1”").arg(root.playlist.name || "")
        nameFilters: [qsTr("images (%1)").arg("*.jpg *.jpeg *.png *.webp")]
        onAccepted: Playlists.setPicture(root.playlistPath, selectedFile)
    }

    TrackMenu {
        id: menu
        property int row: -1
        removeLabel: qsTr("remove from playlist")
        onRemoveRequested: root.removeRow(row)
    }
    // Missing songs can't play: their right-click menu only removes them.
    Menu {
        id: missingMenu
        property int row: -1
        topPadding: Theme.get("Menu.padding", 8)
        bottomPadding: Theme.get("Menu.padding", 8)
        background: Rectangle {
            implicitWidth: Theme.get("Menu.width", 220)
            radius: Theme.tabRadius
            color: Theme.surfaceHigh
            border.color: Theme.menuBorder
        }
        MenuEntry {
            text: qsTr("remove from playlist")
            iconSource: Theme.iconSource("playlist_remove")
            onTriggered: root.removeRow(missingMenu.row)
        }
    }
    PlaylistMenu { id: playlistMenu }

    // ---- Song list ----
    Rectangle {
        anchors.top: cover.bottom
        anchors.topMargin: Theme.get("TrackPage.list.topMargin", 30)
        anchors.left: parent.left
        anchors.leftMargin: Theme.pageMargin
        anchors.right: parent.right
        anchors.rightMargin: Theme.pageMargin + root.rightInset
        anchors.bottom: parent.bottom
        anchors.bottomMargin: Theme.get("TrackPage.list.bottomMargin", 24)
        radius: Theme.barRadius
        Behavior on anchors.rightMargin { NumberAnimation { duration: Theme.duration("TrackPage.list.duration", 200); easing.type: Easing.OutCubic } }
        color: Theme.surface

        Text {
            anchors.centerIn: parent
            visible: root.tracks.length === 0
            text: qsTr("this playlist is empty.")
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontNowPlaying
        }

        ListView {
            id: list
            anchors.fill: parent
            anchors.margins: Theme.get("TrackPage.list.margins", 16)
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            model: root.tracks
            currentIndex: -1
            onCountChanged: currentIndex = -1
            // Keep every row alive while dragging, so scrolling away doesn't
            // destroy the dragged row (and its mouse grab).
            cacheBuffer: root.dragFrom >= 0 ? root.tracks.length * root.rowHeight : 320

            // Where the dragged row would land.
            Rectangle {
                parent: list.contentItem
                z: 10
                visible: root.dragFrom >= 0 && root.dropIndex >= 0
                         && root.dropIndex !== root.dragFrom && root.dropIndex !== root.dragFrom + 1
                x: Theme.get("PlaylistPage.dropMarker.x", 8)
                width: list.width - Theme.get("PlaylistPage.dropMarker.inset", 16)
                height: Theme.get("PlaylistPage.dropMarker.height", 3)
                radius: Theme.get("PlaylistPage.dropMarker.radius", 1.5)
                y: root.dropIndex * root.rowHeight - Theme.get("PlaylistPage.dropMarker.yOffset", 1.5)
                color: Theme.accent
            }

            // While dragging near the top or bottom edge, scroll that way.
            property real dragViewY: -1 // pointer y within the list, while dragging
            function updateDrop() {
                const y = list.dragViewY + list.contentY
                root.dropIndex = Math.max(0, Math.min(list.count, Math.round(y / root.rowHeight)))
            }
            Timer {
                interval: 16
                repeat: true
                running: root.dragFrom >= 0
                onTriggered: {
                    const edge = 48
                    let step = 0
                    if (list.dragViewY < edge)
                        step = -Math.ceil((edge - list.dragViewY) / 4)
                    else if (list.dragViewY > list.height - edge)
                        step = Math.ceil((list.dragViewY - list.height + edge) / 4)
                    if (step === 0)
                        return
                    const maxY = Math.max(0, list.contentHeight - list.height)
                    list.contentY = Math.max(0, Math.min(maxY, list.contentY + step))
                    list.updateDrop()
                }
            }

            delegate: Item {
                id: row
                required property var modelData
                required property int index
                readonly property bool missing: modelData.missing
                readonly property bool current: !missing && Player.currentPath === modelData.path
                readonly property bool selected: ListView.isCurrentItem
                readonly property bool dragging: root.dragFrom === index
                readonly property bool hovered: root.dragFrom < 0
                                                && (rowMouse.containsMouse || handleMouse.containsMouse
                                                    || removeButton.hovered || (!missing && buttons.anyHovered))

                width: ListView.view.width
                height: root.rowHeight
                opacity: dragging ? Theme.get("PlaylistPage.draggedRowOpacity", 0.4) : 1.0

                Rectangle {
                    anchors.fill: parent
                    radius: Theme.tabRadius
                    color: Theme.hover
                    opacity: row.selected ? Theme.selectedOpacity : row.hovered ? Theme.hoverOpacity : 0
                }

                MouseArea {
                    id: rowMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                    onClicked: (mouse) => {
                        list.currentIndex = row.index
                        if (mouse.button !== Qt.RightButton)
                            return
                        if (row.missing) {
                            missingMenu.row = row.index
                            missingMenu.popup()
                        } else {
                            menu.row = row.index
                            menu.openFor(root.playable, root.playableIndex(row.index),
                                         [row.modelData], qsTr("play from here"))
                        }
                    }
                    onDoubleClicked: (mouse) => {
                        if (mouse.button === Qt.LeftButton && !row.missing)
                            Player.playTracks(root.playable, root.playableIndex(row.index))
                    }
                }

                Text { // position, or a note on the playing song
                    x: Theme.get("TrackPage.numberColumn.x", 16)
                    width: Theme.get("TrackPage.numberColumn.width", 48)
                    anchors.verticalCenter: parent.verticalCenter
                    horizontalAlignment: Text.AlignHCenter
                    visible: !handle.visible
                    text: row.current ? "♪" : row.index + 1
                    color: row.current ? Theme.accent : Theme.textSecondary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontField
                }

                // Drag handle, in place of the number while the row is hovered.
                Image {
                    id: handle
                    x: Theme.get("TrackPage.numberColumn.x", 16) + (Theme.get("TrackPage.numberColumn.width", 48) - width) / 2
                    anchors.verticalCenter: parent.verticalCenter
                    width: Theme.get("PlaylistPage.handle.width", 28); height: width
                    visible: row.hovered || row.dragging
                    source: Theme.iconSource("drag_indicator")
                    sourceSize: Qt.size(width, height)
                }
                MouseArea {
                    id: handleMouse
                    x: Theme.get("TrackPage.numberColumn.x", 16)
                    width: Theme.get("TrackPage.numberColumn.width", 48)
                    height: parent.height
                    hoverEnabled: true
                    preventStealing: true
                    cursorShape: pressed ? Qt.ClosedHandCursor : Qt.OpenHandCursor
                    onPressed: {
                        list.currentIndex = row.index
                        root.dragFrom = row.index
                    }
                    onPositionChanged: (mouse) => {
                        if (!pressed)
                            return
                        list.dragViewY = mapToItem(list, mouse.x, mouse.y).y
                        list.updateDrop()
                    }
                    onReleased: root.finishDrag()
                    onCanceled: { root.dragFrom = -1; root.dropIndex = -1 }
                }

                CoverArt {
                    id: thumb
                    x: Theme.get("PlaylistPage.thumb.x", 76)
                    width: Theme.get("PlaylistPage.thumb.width", 44)
                    height: Theme.get("PlaylistPage.thumb.height", 44)
                    anchors.verticalCenter: parent.verticalCenter
                    source: row.modelData.cover || ""
                    opacity: row.missing ? Theme.disabledOpacity : 1.0
                }

                Column {
                    anchors.left: thumb.right
                    anchors.leftMargin: Theme.get("PlaylistPage.row.textLeftMargin", 16)
                    anchors.right: buttons.left
                    anchors.rightMargin: Theme.get("TrackPage.row.textRightMargin", 24)
                    anchors.verticalCenter: parent.verticalCenter
                    opacity: row.missing ? Theme.dimOpacity : 1.0
                    Text {
                        width: parent.width
                        text: row.modelData.title
                        color: row.current ? Theme.accent : Theme.textPrimary
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontNowPlaying
                        elide: Text.ElideRight
                    }
                    Text {
                        width: parent.width
                        text: row.missing ? qsTr("missing: %1").arg(row.modelData.path || qsTr("not a local file"))
                              : [row.modelData.artist, row.modelData.album].filter(s => s).join(" · ")
                        visible: text.length > 0
                        color: Theme.textSecondary
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontBody
                        elide: row.missing ? Text.ElideMiddle : Text.ElideRight
                    }
                }

                TrackButtons {
                    id: buttons
                    visible: !row.missing
                    anchors.right: removeButton.left
                    anchors.rightMargin: Theme.get("PlaylistPage.buttons.rightMargin", 14)
                    anchors.verticalCenter: parent.verticalCenter
                    playLabel: qsTr("play from here")
                    opacity: row.hovered || row.selected ? 1.0 : Theme.dimOpacity
                    onPlay: Player.playTracks(root.playable, root.playableIndex(row.index))
                    onPlayNext: Player.playNext([row.modelData])
                    onAddToQueue: Player.addToQueue([row.modelData])
                    onAddToPlaylist: playlistMenu.openFor([row.modelData])
                }

                IconButton {
                    id: removeButton
                    anchors.right: duration.left
                    anchors.rightMargin: Theme.get("PlaylistPage.removeButton.rightMargin", 32)
                    anchors.verticalCenter: parent.verticalCenter
                    size: Theme.get("PlaylistPage.removeButton.size", 28)
                    source: Theme.iconSource("playlist_remove")
                    toolTip: qsTr("remove from playlist")
                    opacity: row.hovered || row.selected ? 1.0 : Theme.dimOpacity
                    onClicked: root.removeRow(row.index)
                }

                Text {
                    id: duration
                    anchors.right: parent.right
                    anchors.rightMargin: Theme.get("TrackPage.duration.rightMargin", 24)
                    anchors.verticalCenter: parent.verticalCenter
                    width: Theme.get("TrackPage.duration.width", 56)
                    horizontalAlignment: Text.AlignRight
                    text: !row.missing && row.modelData.durationMs > 0 ? root.formatTime(row.modelData.durationMs) : ""
                    color: Theme.textSecondary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontField
                }
            }
        }
    }
}
