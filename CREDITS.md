# Credits

Third-party assets bundled with Musica.

## Font
- **Neutral Sans** by Barry Shawn (項再強), https://barryshawn.com/.
  Files: `ui/assets/fonts/` (Regular, Medium, Bold, Black).
  License: SIL Open Font License 1.1, see `ui/assets/fonts/OFL.txt`.
  Also published with the API docs (`docs/Doxyfile`), its license beside it.

## Icons
- **Material Symbols** by Google, Apache License 2.0.
  Most icons in `ui/assets/icons/` are exported from the Material 3 Design Kit
  used in the Figma design; `playlist_play`, `playlist_add`, `info`, `shuffle`,
  `repeat`, `repeat_one` and `extension` (plugin panels) come from
  https://github.com/google/material-design-icons. All are recolored to
  `#E7E0E8`; the `*_on` variants of shuffle and repeat use the accent `#C054FF`.

## Images
- **GitHub mark** (`ui/assets/images/github.png`), from the Figma design, used
  to link to the repository in options › credits, per GitHub's logo usage
  guidelines.
- **Lua logo** (`ui/assets/images/lua.svg`), from the Figma design, in
  options › credits, linking to https://www.lua.org/. Copyright © 1998
  Lua.org, graphic design by Alexandre Nakonechnyj; freely usable, unmodified
  and in its own proportions (https://www.lua.org/images/).

## Libraries
- **Qt 6** (LGPL v3), **FFmpeg** (LGPL v2.1+, or GPL depending on the build),
  **SQLite** (public domain).
- **Lua 5.4.9** by Lua.org, PUC-Rio (MIT), the language of plugins. Its
  library sources are bundled unchanged in `third_party/lua/` and built into
  the app; license in `third_party/lua/LICENSE`. https://www.lua.org
- **miniz 3.1.2** by Rich Geldreich and others (MIT), which unpacks the zips
  of themes downloaded from the catalog. The release's `miniz.c` and
  `miniz.h` are bundled unchanged in `third_party/miniz/`; license in
  `third_party/miniz/LICENSE`. https://github.com/richgel999/miniz
- On Windows the app folder ships **FFmpeg** as DLLs built by vcpkg
  (`vcpkg.json`): LGPL v2.1+, no GPL parts, dynamically linked so it can be
  swapped. Its license is installed as `licenses/ffmpeg.txt`, and the source is
  at https://ffmpeg.org (version pinned by the vcpkg baseline). The Qt DLLs
  that windeployqt adds are LGPL v3 (https://www.qt.io/licensing).
- The Linux packages ship **FFmpeg** as shared libraries built by
  `platform/linux/build-ffmpeg.sh` (the Flatpak: by its manifest, with the same
  options): LGPL v2.1+, no GPL parts, unmodified; the script has the version and
  where its source is. Its license is installed with it.
- The AppImage and the Linux tarball also ship **Qt** (LGPL v3, as shared
  libraries from the Qt installer, with the **ICU** they need, Unicode License),
  **OpenSSL 3** (Apache License 2.0), the **xcb-util** libraries and
  **libxkbcommon** (MIT). The AppImage starts with the AppImage project's
  **type2-runtime** (MIT).
- The Windows folder and installer ship Microsoft's **Visual C++ runtime** DLLs,
  as Visual Studio's license allows. The installer is made with **Inno Setup**.
