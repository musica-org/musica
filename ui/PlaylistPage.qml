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
    readonly property int rowHeight: 64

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
            return Math.round(ms / 1000) + " sec"
        const min = Math.round(ms / 60000)
        return min >= 60 ? Math.floor(min / 60) + " h " + (min % 60) + " min" : min + " min"
    }

    IconButton {
        x: 36
        y: 14
        size: 75
        source: Theme.iconSource("chevron_backward")
        onClicked: root.back()
    }

    // ---- Header ----
    PlaylistCover {
        id: cover
        x: 135
        y: 30
        width: 220
        height: 220
        picture: root.playlist.cover || ""
        mosaic: root.playlist.mosaic || []

        // Click to change the picture: dim it and show the picture icon on hover.
        Rectangle {
            anchors.fill: parent
            color: Theme.coverDim
            opacity: coverMouse.containsMouse ? 0.45 : 0
            Behavior on opacity { NumberAnimation { duration: 120 } }
            Image {
                anchors.centerIn: parent
                width: 48; height: 48
                source: Theme.iconSource("add_photo_alternate")
                sourceSize: Qt.size(48, 48)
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
        anchors.leftMargin: 40
        anchors.right: parent.right
        anchors.rightMargin: 48
        anchors.verticalCenter: cover.verticalCenter
        spacing: 6

        Text {
            text: "playlist"
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontBody
        }
        Text {
            width: parent.width
            height: 72
            verticalAlignment: Text.AlignVCenter
            text: root.playlist.name || ""
            color: Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontHeading
            fontSizeMode: Text.HorizontalFit
            minimumPixelSize: 36
            elide: Text.ElideRight
        }
        Text {
            text: {
                const n = root.tracks.length
                let s = n + (n === 1 ? " song" : " songs")
                if (root.playable.length > 0)
                    s += " · " + root.formatTotal(root.playlist.totalMs || 0)
                if (root.playlist.missing > 0)
                    s += " · " + root.playlist.missing + " missing"
                return s
            }
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontBody
        }
        Item { width: 1; height: 8 }
        Row {
            spacing: 20

            Row { // playing: needs songs that exist
                spacing: 20
                opacity: root.playable.length > 0 ? 1.0 : 0.4
                enabled: root.playable.length > 0

                Rectangle { // play pill
                    width: 160
                    height: 52
                    radius: Theme.tabRadius
                    color: playMouse.containsMouse ? Theme.accentHover : Theme.accent
                    Row {
                        anchors.centerIn: parent
                        spacing: 8
                        Image {
                            anchors.verticalCenter: parent.verticalCenter
                            width: 28; height: 28
                            source: Theme.iconSource("play_arrow_filled", "textOnAccent")
                            sourceSize: Qt.size(28, 28)
                        }
                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            text: "play"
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
                    toolTip: "play playlist next"
                    onClicked: Player.playNext(root.playable)
                }
                IconButton {
                    anchors.verticalCenter: parent.verticalCenter
                    source: Theme.iconSource("playlist_add")
                    toolTip: "add playlist to queue"
                    onClicked: Player.addToQueue(root.playable)
                }
                IconButton {
                    anchors.verticalCenter: parent.verticalCenter
                    source: Theme.iconSource("library_add")
                    toolTip: "add to another playlist"
                    onClicked: playlistMenu.openFor(root.playable)
                }
            }

            Rectangle { // between playing and editing
                anchors.verticalCenter: parent.verticalCenter
                width: 1
                height: 32
                color: Theme.menuDivider
            }

            Row {
                anchors.verticalCenter: parent.verticalCenter
                spacing: 20
                IconButton {
                    source: Theme.iconSource("edit")
                    toolTip: "rename"
                    onClicked: renamePopup.ask(root.playlist.name || "")
                }
                IconButton {
                    source: Theme.iconSource("add_photo_alternate")
                    toolTip: "change picture"
                    onClicked: pictureMenu.popup()
                }
                IconButton {
                    source: Theme.iconSource("delete")
                    toolTip: "delete playlist"
                    onClicked: deletePopup.ask(root.playlistPath)
                }
            }
        }
    }

    // ---- Editing ----
    NamePopup {
        id: renamePopup
        title: "rename playlist"
        confirmLabel: "rename"
        validate: (name) => name.trim() ? Playlists.checkName(name, root.playlistPath) : ""
        onAccepted: (name) => Playlists.rename(root.playlistPath, name) // the page follows (onRenamed)
    }

    // The page goes back by itself once the file is gone (reload()).
    DeletePlaylistPopup { id: deletePopup }

    Menu {
        id: pictureMenu
        topPadding: 8
        bottomPadding: 8
        background: Rectangle {
            implicitWidth: 220
            radius: Theme.tabRadius
            color: Theme.surfaceHigh
            border.color: Theme.menuBorder
        }
        MenuEntry {
            text: root.hasPicture ? "change picture" : "choose picture"
            iconSource: Theme.iconSource("add_photo_alternate")
            onTriggered: pictureDialog.open()
        }
        MenuEntry {
            visible: root.hasPicture
            text: "remove picture"
            iconSource: Theme.iconSource("delete")
            onTriggered: Playlists.clearPicture(root.playlistPath)
        }
    }

    FileDialog {
        id: pictureDialog
        title: "choose a picture for “" + (root.playlist.name || "") + "”"
        nameFilters: ["images (*.jpg *.jpeg *.png *.webp)"]
        onAccepted: Playlists.setPicture(root.playlistPath, selectedFile)
    }

    TrackMenu {
        id: menu
        property int row: -1
        removeLabel: "remove from playlist"
        onRemoveRequested: root.removeRow(row)
    }
    // Missing songs can't play: their right-click menu only removes them.
    Menu {
        id: missingMenu
        property int row: -1
        topPadding: 8
        bottomPadding: 8
        background: Rectangle {
            implicitWidth: 220
            radius: Theme.tabRadius
            color: Theme.surfaceHigh
            border.color: Theme.menuBorder
        }
        MenuEntry {
            text: "remove from playlist"
            iconSource: Theme.iconSource("playlist_remove")
            onTriggered: root.removeRow(missingMenu.row)
        }
    }
    PlaylistMenu { id: playlistMenu }

    // ---- Song list ----
    Rectangle {
        anchors.top: cover.bottom
        anchors.topMargin: 30
        anchors.left: parent.left
        anchors.leftMargin: 36
        anchors.right: parent.right
        anchors.rightMargin: 36 + root.rightInset
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 24
        radius: Theme.barRadius
        Behavior on anchors.rightMargin { NumberAnimation { duration: 200; easing.type: Easing.OutCubic } }
        color: Theme.surface

        Text {
            anchors.centerIn: parent
            visible: root.tracks.length === 0
            text: "this playlist is empty."
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontNowPlaying
        }

        ListView {
            id: list
            anchors.fill: parent
            anchors.margins: 16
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
                x: 8
                width: list.width - 16
                height: 3
                radius: 1.5
                y: root.dropIndex * root.rowHeight - 1.5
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
                opacity: dragging ? 0.4 : 1.0

                Rectangle {
                    anchors.fill: parent
                    radius: Theme.tabRadius
                    color: Theme.hover
                    opacity: row.selected ? 0.1 : row.hovered ? 0.06 : 0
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
                                         [row.modelData], "play from here")
                        }
                    }
                    onDoubleClicked: (mouse) => {
                        if (mouse.button === Qt.LeftButton && !row.missing)
                            Player.playTracks(root.playable, root.playableIndex(row.index))
                    }
                }

                Text { // position, or a note on the playing song
                    x: 16
                    width: 48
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
                    x: 16 + (48 - width) / 2
                    anchors.verticalCenter: parent.verticalCenter
                    width: 28; height: 28
                    visible: row.hovered || row.dragging
                    source: Theme.iconSource("drag_indicator")
                    sourceSize: Qt.size(28, 28)
                }
                MouseArea {
                    id: handleMouse
                    x: 16
                    width: 48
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
                    x: 76
                    width: 44
                    height: 44
                    anchors.verticalCenter: parent.verticalCenter
                    source: row.modelData.cover || ""
                    opacity: row.missing ? 0.4 : 1.0
                }

                Column {
                    anchors.left: thumb.right
                    anchors.leftMargin: 16
                    anchors.right: buttons.left
                    anchors.rightMargin: 24
                    anchors.verticalCenter: parent.verticalCenter
                    opacity: row.missing ? 0.45 : 1.0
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
                        text: row.missing ? "missing: " + (row.modelData.path || "not a local file")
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
                    anchors.rightMargin: 14
                    anchors.verticalCenter: parent.verticalCenter
                    playLabel: "play from here"
                    opacity: row.hovered || row.selected ? 1.0 : 0.45
                    onPlay: Player.playTracks(root.playable, root.playableIndex(row.index))
                    onPlayNext: Player.playNext([row.modelData])
                    onAddToQueue: Player.addToQueue([row.modelData])
                    onAddToPlaylist: playlistMenu.openFor([row.modelData])
                }

                IconButton {
                    id: removeButton
                    anchors.right: duration.left
                    anchors.rightMargin: 32
                    anchors.verticalCenter: parent.verticalCenter
                    size: 28
                    source: Theme.iconSource("playlist_remove")
                    toolTip: "remove from playlist"
                    opacity: row.hovered || row.selected ? 1.0 : 0.45
                    onClicked: root.removeRow(row.index)
                }

                Text {
                    id: duration
                    anchors.right: parent.right
                    anchors.rightMargin: 24
                    anchors.verticalCenter: parent.verticalCenter
                    width: 56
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
