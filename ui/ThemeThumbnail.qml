import QtQuick

// A tiny Musica in a theme's colours: title bar with the tab switch, the
// heading, album covers and the player bar. `p` is a theme's preview (see
// Themes.themes). Its layout is fixed on purpose: it draws other themes, so
// it doesn't follow the current one's details (docs/themes.md).
Rectangle {
    id: thumb
    required property var p
    height: Theme.get("OptionsThemes.thumbnail.height", 160)
    radius: Theme.get("OptionsThemes.thumbnail.radius", 6)
    color: p.background
    clip: true

    Rectangle { // title bar with the albums | playlists switch
        width: parent.width
        height: 28
        color: thumb.p.surface
        Rectangle {
            anchors.centerIn: parent
            width: 96; height: 14; radius: 7
            color: thumb.p.surfaceHigh
            Rectangle { width: 48; height: 14; radius: 7; color: thumb.p.accent }
        }
    }
    Rectangle { // "your library"
        x: 78; y: 38; width: 100; height: 9; radius: 4
        color: thumb.p.textPrimary
    }
    Row { // album covers with their captions
        x: 30; y: 58
        spacing: 14
        Repeater {
            model: 5
            delegate: Column {
                spacing: 4
                Rectangle { width: 28; height: 28; radius: 3; color: thumb.p.surfaceHigh }
                Rectangle { width: 22; height: 4; radius: 2; color: thumb.p.textPrimary }
                Rectangle { width: 16; height: 4; radius: 2; color: thumb.p.textSecondary }
            }
        }
    }
    Rectangle { // player bar with the progress bar
        y: parent.height - 34
        width: parent.width
        height: 48
        radius: 12
        color: thumb.p.surface
        Rectangle {
            x: 60; y: 18; width: parent.width - 120; height: 4; radius: 2
            color: thumb.p.surfaceHigh
            Rectangle { width: parent.width * 0.4; height: 4; radius: 2; color: thumb.p.accent }
        }
    }
}
