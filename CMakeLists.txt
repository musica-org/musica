cmake_minimum_required(VERSION 3.21)

project(Musica VERSION 0.4.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Linux: make `cmake --install` produce a folder that runs on its own, with Qt
# and FFmpeg inside, as on Windows. platform/linux/package.sh turns it on; off,
# the installed Musica uses the system's libraries.
if(UNIX AND NOT APPLE)
    option(MUSICA_BUNDLE "Install Qt, FFmpeg and their dependencies with Musica" OFF)
endif()

find_package(Qt6 6.5 REQUIRED COMPONENTS Quick Multimedia Sql Concurrent Svg Widgets Network)
if(UNIX AND NOT APPLE)
    find_package(Qt6 6.5 REQUIRED COMPONENTS DBus) # media keys (MPRIS)
endif()
qt_standard_project_setup(REQUIRES 6.5)
qt_policy(SET QTP0004 NEW)

# FFmpeg (avformat, avcodec, avutil, swresample), always as shared libraries:
# FFmpeg is LGPL and Musica MIT, so it must stay dynamically linked.
# - Linux (and macOS for now): the system FFmpeg, through pkg-config
#   (MUSICA_BUNDLE: the one platform/linux/build-ffmpeg.sh builds).
# - Windows: vcpkg builds it from vcpkg.json (configure with the vcpkg
#   toolchain, see CMakePresets.json and docs/windows.md) and copies its DLLs
#   next to musica.exe.
add_library(musica_ffmpeg INTERFACE)
if(VCPKG_TOOLCHAIN)
    # Not find_package(FFMPEG): Qt puts its own FindFFMPEG.cmake on the module
    # path, which shadows vcpkg's and only finds avcodec/avformat/avutil, so
    # swresample went unlinked. Look up each library in vcpkg's tree instead
    # (the toolchain points find_* at it, and at debug/ in Debug builds).
    find_path(FFMPEG_INCLUDE_DIR libavcodec/avcodec.h REQUIRED)
    target_include_directories(musica_ffmpeg INTERFACE ${FFMPEG_INCLUDE_DIR})
    foreach(lib avformat avcodec swresample avutil)
        find_library(FFMPEG_${lib}_LIBRARY NAMES ${lib} REQUIRED)
        target_link_libraries(musica_ffmpeg INTERFACE ${FFMPEG_${lib}_LIBRARY})
    endforeach()
else()
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(FFMPEG REQUIRED IMPORTED_TARGET
        libavformat libavcodec libavutil libswresample)
    target_link_libraries(musica_ffmpeg INTERFACE PkgConfig::FFMPEG)
endif()

# Plugins are written in Lua, bundled in third_party/lua.
add_subdirectory(third_party/lua)
# Zips from the theme and plugin catalogs are read with miniz (third_party/miniz).
add_subdirectory(third_party/miniz)

qt_add_executable(musica
    app/main.cpp
    app/Catalog.h          app/Catalog.cpp
    app/Hotkeys.h          app/Hotkeys.cpp
    app/Paths.h            app/Paths.cpp
    app/Plugins.h          app/Plugins.cpp
    app/PluginsApi.cpp
    app/PluginEffects.cpp
    app/Themes.h           app/Themes.cpp
    platform/LegacySettings.h platform/LegacySettings.cpp
    platform/MediaKeys.h
    platform/WindowSnap.h
    audio/Decoder.h        audio/Decoder.cpp
    audio/Loudness.h       audio/Loudness.cpp
    audio/AudioEngine.h    audio/AudioEngine.cpp
    audio/Player.h         audio/Player.cpp
    library/Database.h     library/Database.cpp
    library/TagReader.h    library/TagReader.cpp
    library/AlbumModel.h   library/AlbumModel.cpp
    library/Library.h      library/Library.cpp
    library/Playlists.h    library/Playlists.cpp
)

set_source_files_properties(ui/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(musica
    URI Musica
    VERSION 1.0
    QML_FILES
        ui/Main.qml
        ui/Theme.qml
        ui/TitleBar.qml
        ui/TabSwitch.qml
        ui/IconButton.qml
        ui/AlbumGrid.qml
        ui/PlayerBar.qml
        ui/CoverArt.qml
        ui/AlbumList.qml
        ui/FolderIcon.qml
        ui/Dropdown.qml
        ui/OptionsPage.qml
        ui/OptionsFiles.qml
        ui/AlbumPage.qml
        ui/TrackMenu.qml
        ui/TrackButtons.qml
        ui/QueuePanel.qml
        ui/MetadataPopup.qml
        ui/OptionsCredits.qml
        ui/OptionsAudio.qml
        ui/OptionsHotkeys.qml
        ui/OptionsThemes.qml
        ui/OptionsPlugins.qml
        ui/OptionsUpdates.qml
        ui/PlaylistCover.qml
        ui/PlaylistGrid.qml
        ui/PlaylistPage.qml
        ui/NamePopup.qml
        ui/ConfirmPopup.qml
        ui/DeletePlaylistPopup.qml
        ui/MenuEntry.qml
        ui/PlaylistMenu.qml
        ui/PlaylistList.qml
        ui/OptionRow.qml
        ui/OptionSlider.qml
        ui/OptionCheckBox.qml
        ui/SetupPage.qml
        ui/LanguageDropdown.qml
        ui/PluginUi.qml
        ui/PluginPanel.qml
        ui/ThemeThumbnail.qml
        ui/CatalogPage.qml
    RESOURCES
        ui/assets/icons/close.svg
        ui/assets/icons/keyboard_arrow_up.svg
        ui/assets/icons/keyboard_arrow_down.svg
        ui/assets/icons/pause.svg
        ui/assets/icons/play_arrow_filled.svg
        ui/assets/icons/skip_next_filled.svg
        ui/assets/icons/skip_previous_filled.svg
        ui/assets/icons/shuffle.svg
        ui/assets/icons/shuffle_on.svg
        ui/assets/icons/repeat.svg
        ui/assets/icons/repeat_on.svg
        ui/assets/icons/repeat_one_on.svg
        ui/assets/icons/menu.svg
        ui/assets/icons/settings.svg
        ui/assets/icons/view_grid.svg
        ui/assets/icons/list.svg
        ui/assets/icons/chevron_backward.svg
        ui/assets/icons/dropdown_arrow.svg
        ui/assets/icons/menu_open.svg
        ui/assets/icons/playlist_play.svg
        ui/assets/icons/playlist_add.svg
        ui/assets/icons/info.svg
        ui/assets/icons/check_small.svg
        ui/assets/icons/add.svg
        ui/assets/icons/library_add.svg
        ui/assets/icons/volume_up.svg
        ui/assets/icons/volume_down.svg
        ui/assets/icons/volume_mute.svg
        ui/assets/icons/volume_off.svg
        ui/assets/icons/edit.svg
        ui/assets/icons/add_photo_alternate.svg
        ui/assets/icons/delete.svg
        ui/assets/icons/drag_indicator.svg
        ui/assets/icons/playlist_remove.svg
        ui/assets/icons/extension.svg
        ui/themes/dark.json
        ui/themes/light.json
        ui/themes/oled.json
        ui/themes/expressive.json
        ui/assets/fonts/NeutralSans_Regular.ttf
        ui/assets/fonts/NeutralSans_Meidum.ttf
        ui/assets/fonts/NeutralSans_Bold.ttf
        ui/assets/fonts/NeutralSans_Black.ttf
        ui/assets/images/github.png
        ui/assets/images/lua.svg
        ui/assets/images/musica.svg
        ui/assets/images/musica-tray.svg
        # Built-in plugins (Plugins: :/qt/qml/Musica/plugins/<id>)
        plugins/lyrics/plugin.json
        plugins/lyrics/main.lua
)

# Translations: one Qt Linguist file per language, i18n/musica_<code>.ts
# (docs/translations.md). Each is compiled to a .qm inside the app, under
# :/i18n. Without any, the app is English only and Linguist isn't needed.
file(GLOB MUSICA_TS_FILES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/i18n/musica_*.ts)
if(MUSICA_TS_FILES)
    find_package(Qt6 6.5 REQUIRED COMPONENTS LinguistTools)
    # Also adds `update_translations`, which runs lupdate over the sources.
    qt_add_translations(musica
        TS_FILES ${MUSICA_TS_FILES}
        RESOURCE_PREFIX /i18n
        LUPDATE_OPTIONS -no-obsolete -locations none)
endif()

# i18n/musica.ts is the base every language starts from: all of the app's
# English text, nothing translated. It isn't built into the app (no _<code> in
# its name). `update_translations` refreshes it along with the languages; the
# target exists when Linguist is installed.
find_package(Qt6 6.5 QUIET OPTIONAL_COMPONENTS LinguistTools)
if(TARGET Qt6::lupdate)
    add_custom_target(update_translations_base
        COMMAND Qt6::lupdate -silent -source-language en -no-obsolete -locations none
            ui app audio library platform -ts i18n/musica.ts
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        COMMENT "Updating i18n/musica.ts"
        VERBATIM)
    if(NOT TARGET update_translations)
        add_custom_target(update_translations)
    endif()
    add_dependencies(update_translations update_translations_base)
endif()

target_include_directories(musica PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(musica PRIVATE
    Qt6::Quick
    Qt6::Multimedia
    Qt6::Sql
    Qt6::Concurrent
    Qt6::Svg
    # The tray menu (Qt.labs.platform) falls back to a widgets QMenu where the
    # platform has no native one (Linux without a StatusNotifier host).
    Qt6::Widgets
    Qt6::Network # plugins' musica.http, the catalogs
    musica_ffmpeg
    musica_lua
    musica_miniz
)

# Media keys (platform/MediaKeys.h) and window snapping (platform/WindowSnap.h):
# one implementation per OS.
if(WIN32)
    # System Media Transport Controls through C++/WinRT (Windows SDK headers).
    target_sources(musica PRIVATE platform/windows/MediaKeys.cpp platform/windows/WindowSnap.cpp)
    target_link_libraries(musica PRIVATE windowsapp)
elseif(APPLE)
    target_sources(musica PRIVATE platform/MediaKeys.cpp platform/WindowSnap.cpp)
else()
    target_sources(musica PRIVATE platform/linux/MediaKeys.cpp platform/WindowSnap.cpp)
    target_link_libraries(musica PRIVATE Qt6::DBus)
endif()

if(MSVC)
    # Sources are UTF-8 (string literals like "←" and "“"); without this MSVC
    # reads them in the Windows code page and garbles them.
    target_compile_options(musica PRIVATE /utf-8)
endif()

set_target_properties(musica PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
)

# App icon. The source is ui/assets/images/musica.svg (also the window icon at
# runtime); platform/ holds the per-OS formats generated from it.
if(WIN32)
    target_sources(musica PRIVATE platform/windows/musica.rc)
elseif(APPLE)
    set(MUSICA_ICNS ${CMAKE_CURRENT_SOURCE_DIR}/platform/macos/musica.icns)
    set_source_files_properties(${MUSICA_ICNS} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    target_sources(musica PRIVATE ${MUSICA_ICNS})
    set_target_properties(musica PROPERTIES MACOSX_BUNDLE_ICON_FILE musica.icns)
endif()

# API docs: `cmake --build build --target docs` writes build/docs/html/.
# Settings live in docs/Doxyfile (CI runs it directly to publish to GitHub
# Pages); this only points the output at the build dir. Optional: the target
# exists only when Doxygen is installed, and it is not part of the default build.
find_package(Doxygen OPTIONAL_COMPONENTS dot)
if(DOXYGEN_FOUND)
    set(MUSICA_DOXYFILE ${CMAKE_CURRENT_BINARY_DIR}/Doxyfile)
    if(DOXYGEN_DOT_FOUND)
        set(MUSICA_HAVE_DOT YES)
    else()
        set(MUSICA_HAVE_DOT NO)
    endif()
    file(WRITE ${MUSICA_DOXYFILE}
        "@INCLUDE = ${CMAKE_CURRENT_SOURCE_DIR}/docs/Doxyfile\n"
        "PROJECT_NUMBER = ${PROJECT_VERSION}\n"
        "OUTPUT_DIRECTORY = ${CMAKE_CURRENT_BINARY_DIR}/docs\n"
        "HAVE_DOT = ${MUSICA_HAVE_DOT}\n")
    add_custom_target(docs
        COMMAND Doxygen::doxygen ${MUSICA_DOXYFILE}
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        COMMENT "Generating API docs with Doxygen"
        VERBATIM)
endif()

# Install: `cmake --install build --prefix ~/.local` puts the binary, the
# launcher entry and the icon where Linux desktops look for them, so Wayland
# shows the Musica icon instead of a generic one.
include(GNUInstallDirs)
install(TARGETS musica
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    BUNDLE DESTINATION .)
if(WIN32 OR APPLE)
    # A folder (or .app) that runs on its own: windeployqt / macdeployqt add
    # Qt's libraries, plugins and the QML modules the UI imports. On Windows
    # the vcpkg toolchain (X_VCPKG_APPLOCAL_DEPS_INSTALL) adds the FFmpeg DLLs.
    set(MUSICA_DEPLOY_OPTIONS)
    if(WIN32)
        # Qt Multimedia's FFmpeg backend brings its own, older FFmpeg DLLs
        # (avcodec-61 and co.). Musica decodes with vcpkg's FFmpeg and only uses
        # QAudioSink, which windowsmediaplugin covers, so skip both.
        # The Visual C++ runtime goes in as DLLs, instead of the installer that
        # windeployqt would add for the user to run (as an administrator).
        set(MUSICA_DEPLOY_OPTIONS DEPLOY_TOOL_OPTIONS
            --exclude-plugins ffmpegmediaplugin --no-ffmpeg --no-compiler-runtime)
        set(CMAKE_INSTALL_SYSTEM_RUNTIME_DESTINATION ${CMAKE_INSTALL_BINDIR})
        include(InstallRequiredSystemLibraries)
    endif()
    qt_generate_deploy_qml_app_script(
        TARGET musica
        OUTPUT_SCRIPT MUSICA_DEPLOY_SCRIPT
        NO_TRANSLATIONS
        ${MUSICA_DEPLOY_OPTIONS})
    install(SCRIPT ${MUSICA_DEPLOY_SCRIPT})
endif()
if(MUSICA_BUNDLE)
    if(NOT EXISTS "${FFMPEG_libavcodec_PREFIX}/share/licenses/ffmpeg.txt")
        message(FATAL_ERROR "MUSICA_BUNDLE needs the FFmpeg of platform/linux/build-ffmpeg.sh "
            "(PKG_CONFIG_PATH=<its prefix>/lib/pkgconfig), found ${FFMPEG_libavcodec_PREFIX}.")
    endif()
    # FFmpeg first: the deploy script below looks up what the installed musica
    # needs in lib/ (its RPATH is $ORIGIN/../lib).
    install(DIRECTORY ${FFMPEG_libavcodec_LIBDIR}/ DESTINATION lib
        FILES_MATCHING PATTERN "*.so.*"
        PATTERN "pkgconfig" EXCLUDE)
    install(FILES ${FFMPEG_libavcodec_PREFIX}/share/licenses/ffmpeg.txt DESTINATION licenses)
    # Qt's network access loads OpenSSL 3 at run time, so nothing links to it and
    # the deploy script can't know. Newer distributions only have OpenSSL 4.
    foreach(lib ssl crypto)
        find_library(MUSICA_${lib}_LIBRARY NAMES lib${lib}.so.3 REQUIRED)
        file(REAL_PATH ${MUSICA_${lib}_LIBRARY} real_path)
        install(FILES ${real_path} DESTINATION lib RENAME lib${lib}.so.3)
    endforeach()
    # Libraries of the system are left out, as they have to match it (glibc,
    # graphics drivers, X11 and Wayland, fontconfig), except for the ones not
    # every distribution installs: xcb's helpers, which Qt needs on X11. With
    # libxkbcommon-x11 goes libxkbcommon: the two are one project and must be
    # the same version, as -x11 reaches into the other's internals. With the
    # system's newer libxkbcommon, starting on X11 crashed.
    #
    # Of Qt's plugins, add Wayland (only X11 is there by default) and skip what
    # a desktop app has no use for, the other databases, the GTK theme (it would
    # need the system's GTK) and Qt Multimedia's FFmpeg backend, which brings an
    # older FFmpeg: QAudioSink doesn't go through it.
    qt_generate_deploy_qml_app_script(
        TARGET musica
        OUTPUT_SCRIPT MUSICA_DEPLOY_SCRIPT
        NO_TRANSLATIONS
        # One plain pattern each: Qt writes these into its script unquoted.
        POST_EXCLUDE_REGEXES ^/lib ^/usr/lib
        POST_INCLUDE_REGEXES
            /libxcb-cursor /libxcb-icccm /libxcb-image /libxcb-keysyms
            /libxcb-render-util /libxcb-util /libxkbcommon
        EXCLUDE_PLUGIN_TYPES
            egldeviceintegrations generic multimedia platformthemes qmltooling sqldrivers
        INCLUDE_PLUGIN_TYPES
            wayland-decoration-client wayland-graphics-integration-client wayland-shell-integration
        INCLUDE_PLUGINS qwayland qsqlite qxdgdesktopportal)
    install(SCRIPT ${MUSICA_DEPLOY_SCRIPT})
    install(PROGRAMS platform/linux/AppRun DESTINATION . RENAME musica)
endif()
# Musica's own license (MIT wants it in every copy) and the third-party credits:
# next to bin/ in the Windows folder, in the usual doc folder on Linux.
if(WIN32)
    install(FILES LICENSE CREDITS.md DESTINATION .)
elseif(UNIX AND NOT APPLE)
    install(FILES LICENSE CREDITS.md DESTINATION ${CMAKE_INSTALL_DOCDIR})
endif()
if(VCPKG_TOOLCHAIN)
    # FFmpeg's license travels with its DLLs (LGPL), see CREDITS.md.
    install(FILES "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/share/ffmpeg/copyright"
        DESTINATION licenses RENAME ffmpeg.txt)
endif()
if(UNIX AND NOT APPLE)
    # The launcher points at the installed binary by its full path: desktops
    # start apps with the session's PATH, which often lacks ~/.local/bin even
    # when the shell has it ("could not find the program musica"). The prefix
    # is only final at install time (--prefix), so the Exec line is written then.
    set(MUSICA_DESKTOP_SRC ${CMAKE_CURRENT_SOURCE_DIR}/platform/linux/musica.desktop)
    string(CONFIGURE [[
        set(desktop_dir "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/@CMAKE_INSTALL_DATADIR@/applications")
        set(exe "${CMAKE_INSTALL_PREFIX}/@CMAKE_INSTALL_BINDIR@/musica")
        file(READ "@MUSICA_DESKTOP_SRC@" desktop)
        string(REPLACE "\nExec=musica " "\nExec=\"${exe}\" " desktop "${desktop}")
        message(STATUS "Installing: ${desktop_dir}/musica.desktop (Exec=\"${exe}\")")
        file(WRITE "${desktop_dir}/musica.desktop" "${desktop}")
    ]] MUSICA_DESKTOP_INSTALL @ONLY)
    install(CODE "${MUSICA_DESKTOP_INSTALL}")
    install(FILES ui/assets/images/musica.svg
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
endif()
