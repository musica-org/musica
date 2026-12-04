import QtQuick
import Musica.Core

// "delete playlist" confirmation, shared by the playlist page and the
// right-click menu of the playlists grid and list. Moves the playlist (and its
// picture) to the system trash; errors show in the pill (Playlists.failed).
ConfirmPopup {
    id: root

    property string path

    function ask(playlistPath) {
        const p = Playlists.details(playlistPath)
        if (!p.path)
            return
        root.path = p.path
        root.message = "move “" + p.name + "” to the trash?"
                + (String(p.cover || "") !== "" ? " its picture goes too." : "")
                + "\nthe songs themselves stay in your library."
        root.open()
    }

    title: "delete playlist"
    buttons: ["cancel", "move to trash"]
    onChosen: (index) => {
        if (index === 1)
            Playlists.remove(root.path)
    }
}
