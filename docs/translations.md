# Translations

Musica's UI is written in English (lowercase, as in the Figma). Every other
language is a Qt Linguist file, `i18n/musica_<code>.ts`, built into the app.
Adding a language needs no change to the code.

## How it works
- UI strings go through `qsTr("…")` in QML (`tr("…")` in C++).
- At build time each `i18n/musica_<code>.ts` is compiled to a `.qm` and
  bundled under `:/i18n` (`CMakeLists.txt`). With no languages the app is
  English only, and Qt Linguist isn't needed to build it.
- At startup `main.cpp` loads the translation for `ui/language` in
  `settings.ini`, or, when that's empty, for the system's language.
- Options › general › language lists English and every bundled language, by
  its own name (`ui/LanguageDropdown.qml`). Choosing one saves it and switches
  the whole UI at once, no restart.
- The first-run setup starts with the same choice, a dropdown and "ok",
  when the app has at least one translation (`docs/steps/12-first-run.md`).
- Names that C++ hands to QML and also keeps as keys (hotkey actions,
  equalizer presets, "system default") are marked with `QT_TRANSLATE_NOOP`
  and shown through `qsTranslate("Hotkeys" or "Player", …)`, so the saved
  value stays English.
- Not translated: the app's name, and what comes from the user's files and
  the system (tags, playlist and theme names, folder paths, the output
  devices' names, "Unknown artist" on albums without one, which is stored in
  the library).

`<code>` is a language code as Qt names locales: `it`, `de`, `pt_BR`. A
regional file is picked before the plain language (`pt_BR` before `pt`).

## The base file
`i18n/musica.ts` is what every translation starts from: all of the app's
English text, with nothing translated. It isn't a language (no `_<code>` in
its name), so it isn't built into the app. Don't translate it or edit it by
hand: it's written from the sources (see **Updating after string changes**).

## Adding a language
1. Copy the base file, with the language's code in the name:
   ```sh
   cp i18n/musica.ts i18n/musica_it.ts
   ```
2. Translate it in Qt Linguist (`linguist i18n/musica_it.ts`) or any editor
   that reads `.ts` files.
3. Reconfigure and build: `cmake -B build && cmake --build build`. The new
   language shows in Options › general.

## Updating after string changes
This refreshes the base file and every language from the sources (new
strings are added unfinished, removed ones dropped). Run it after changing
the UI's text, and commit the result. It needs `lupdate`, from Qt's tools
(`qt6-tools` on Arch):
```sh
cmake --build build --target update_translations
```

## Checking layouts with the test language
Translations are often longer than the English: about a third longer in
German. To see where text would overflow without waiting for a real
language, start Musica with `MUSICA_PSEUDO_LANGUAGE=1` (any build):
```sh
MUSICA_PSEUDO_LANGUAGE=1 ./build/musica
```
Every UI string then comes out about 40% longer, accented and in brackets
(`[ŷöûr lîbràrý~~~~]`). A missing bracket means text is cut off; text running
into a control means the layout doesn't make room for it.

Layouts make room for longer text: nothing is placed at a fixed spot right
after translated text (follow where the text ends, as `OptionRow.labelRight`
does), and text in a fixed space shrinks to fit (`fontSizeMode`, with a
`minimumPixelSize`), and only then is cut short with an ellipsis.

## Writing translatable strings
- Everything is lowercase, starts of sentences too, except proper names
  (Musica, ReplayGain, GitHub, Neutral Sans) and units or acronyms (MB, API).
  Translations follow the same rule.
- Keep the whole sentence in one string, with `%1` for values:
  `qsTr("added %1 to “%2”").arg(what).arg(name)`, not pieces joined with `+`.
- Counts: one string for one and one for more,
  `n === 1 ? qsTr("1 song") : qsTr("%1 songs").arg(n)`. Qt's `%n` plurals
  would need an English `.ts` file for the English forms, so the app keeps
  to two forms; languages with more (Polish, Russian) use the one that fits
  best.
- Names of things the user made (playlists, albums, tags) are never
  translated.
