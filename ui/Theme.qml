pragma Singleton
import QtQuick
import Musica.Core

// The current theme's values (app/Themes.cpp loads them from a JSON file;
// ui/themes/dark.json lists every key and documents the format in
// docs/themes.md). Names match the JSON keys. Changing the theme updates
// every binding below at once.
QtObject {
    readonly property var v: Themes.values

    /// One number of the layout: the theme's "details" value for `key`
    /// ("File.object.property"), or `fallback`, the design's own value.
    function get(key, fallback) {
        const value = v[key]
        return value === undefined ? fallback : value
    }

    /// An animation length in ms (a detail like get()), scaled by animationSpeed.
    function duration(key, fallback) {
        return animationSpeed > 0 ? get(key, fallback) / animationSpeed : 0
    }

    /// URL of a bundled icon (ui/assets/icons/<name>.svg) in the theme's colours,
    /// or the theme's own icons/<name>.svg. `colorKey` (optional) draws it all
    /// in that colour, e.g. "textOnAccent" for an icon on an accent button.
    function iconSource(name, colorKey) {
        return "image://icon/" + name + "?" + Themes.revision + (colorKey ? "&" + colorKey : "")
    }

    // Colors
    readonly property color background: v.background
    readonly property color surface: v.surface
    readonly property color surfaceHigh: v.surfaceHigh
    readonly property color textPrimary: v.textPrimary
    readonly property color textSecondary: v.textSecondary
    readonly property color textDisabled: v.textDisabled
    readonly property color accent: v.accent
    readonly property color accentHover: v.accentHover
    readonly property color accentDisabled: v.accentDisabled
    readonly property color textOnAccent: v.textOnAccent
    readonly property color icon: v.icon
    readonly property color iconWindow: v.iconWindow
    readonly property color iconActive: v.iconActive
    readonly property color hover: v.hover
    readonly property color coverDim: v.coverDim
    readonly property color track: v.track
    readonly property color divider: v.divider
    readonly property color field: v.field
    readonly property color fieldText: v.fieldText
    readonly property color fieldPlaceholder: v.fieldPlaceholder
    readonly property color fieldHighlight: v.fieldHighlight
    readonly property color fieldIcon: v.fieldIcon
    readonly property color button: v.button
    readonly property color buttonHover: v.buttonHover
    readonly property color popupBorder: v.popupBorder
    readonly property color scrim: v.scrim
    readonly property color menuBorder: v.menuBorder
    readonly property color menuDivider: v.menuDivider
    readonly property color error: v.error
    readonly property color errorText: v.errorText
    readonly property color checkbox: v.checkbox
    readonly property color checkmark: v.checkmark
    readonly property color sliderActive: v.sliderActive
    readonly property color sliderInactive: v.sliderInactive
    readonly property color folder: v.folder
    readonly property color folderAdd: v.folderAdd
    readonly property color folderMark: v.folderMark

    // Typography
    readonly property string fontFamily: v.fontFamily
    readonly property int fontLogo: v.fontLogo
    readonly property int fontHeading: v.fontHeading
    readonly property int fontEmptyTitle: v.fontEmptyTitle
    readonly property int fontListTitle: v.fontListTitle
    readonly property int fontSection: v.fontSection
    readonly property int fontField: v.fontField
    readonly property int fontNowPlaying: v.fontNowPlaying
    readonly property int fontBody: v.fontBody

    // Shapes
    readonly property real windowRadius: v.windowRadius
    readonly property real barRadius: v.barRadius
    readonly property real tabRadius: v.tabRadius
    readonly property real popupRadius: v.popupRadius
    readonly property real buttonRadius: v.buttonRadius
    readonly property real highlightRadius: v.highlightRadius
    readonly property real trackRadius: v.trackRadius
    readonly property real checkboxRadius: v.checkboxRadius
    readonly property real queueRadius: v.queueRadius
    readonly property real coverRadius: v.coverRadius

    // Layout
    readonly property int titleBarHeight: v.titleBarHeight
    readonly property int playerBarHeight: v.playerBarHeight
    readonly property int coverSize: v.coverSize
    readonly property int coverGapX: v.coverGapX
    readonly property int coverGapY: v.coverGapY
    readonly property int captionHeight: v.captionHeight
    readonly property int listCoverSize: v.listCoverSize
    readonly property int listRowPitch: v.listRowPitch
    readonly property int pageMargin: v.pageMargin
    readonly property int buttonHeight: v.buttonHeight

    // Effects: how strongly hover, selection, pressing and dimming show
    readonly property real hoverOpacity: v.hoverOpacity
    readonly property real listHoverOpacity: v.listHoverOpacity
    readonly property real iconHoverOpacity: v.iconHoverOpacity
    readonly property real selectedOpacity: v.selectedOpacity
    readonly property real pressedOpacity: v.pressedOpacity
    readonly property real disabledOpacity: v.disabledOpacity
    readonly property real dimOpacity: v.dimOpacity

    // Motion: 1 = as designed, 2 = twice as fast, 0 = no animations
    readonly property real animationSpeed: v.animationSpeed
}
