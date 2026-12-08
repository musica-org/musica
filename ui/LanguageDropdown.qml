import QtQuick

// The UI language: English, then each translation built into the app
// (main.cpp, docs/translations.md), by its own name. Until one is chosen the
// system's language shows, when there is a translation for it. Choosing one
// saves it (ui/language), and Main.qml switches the UI to it at once.
// Used in Options › general and on the first screen of the setup.
Dropdown {
    id: root

    required property QtObject settings   // app Settings (language)

    readonly property var codes: musicaLanguages
    readonly property int systemIndex: {
        for (const tag of Qt.locale().uiLanguages) {
            const code = tag.replace("-", "_")
            const i = Math.max(codes.indexOf(code), codes.indexOf(code.split("_")[0]))
            if (i >= 0)
                return i
        }
        return 0
    }

    model: codes.map(code => code === "en" ? "english"
                                           : Qt.locale(code).nativeLanguageName.toLowerCase())
    currentIndex: settings.language ? Math.max(0, codes.indexOf(settings.language)) : systemIndex
    onActivated: (index) => settings.language = codes[index]
}
