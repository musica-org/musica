# Themes

A theme is a JSON file that sets Musica's colours, fonts, corner radii and
some sizes. Pick one in **Options › themes**. Musica ships four themes and
reads your own from a folder.

This page covers what the theme engine can do today, what it can't do yet,
and how to write a theme.

## What it can do

- **Four built-in themes**: *dark* (the default, the original Figma look),
  *light*, *oled* (true black) and *material expressive* (Material 3 colours
  from a purple seed, with rounder shapes). They live in `ui/themes/` and use
  the same format as yours.
- **Your own themes**: one `.json` file, or a folder with a `theme.json` and
  its icons and font, in the themes folder:

  | Windows | Linux | macOS |
  |---|---|---|
  | `%LOCALAPPDATA%\Musica\themes` | `~/.local/share/Musica/themes` | `~/Library/Application Support/Musica/themes` |

  **Options › themes** has an "open themes folder" button, and a "reload"
  button to pick up new or changed files without restarting.
- **Every colour in the app** comes from the theme: 37 colours (listed
  below), including popups, menus, fields, buttons, checkboxes, sliders,
  error messages and hover highlights. None are hard-coded in the UI any
  more.
- **Icons follow the theme.** The bundled icons are redrawn in the theme's
  `icon`, `iconWindow`, `iconActive`, `fieldIcon` and `checkmark` colours,
  and in `textOnAccent` where an icon sits on an accent button.
- **Your own icons**: a folder theme can include `icons/<name>.svg` to
  replace any icon (names as in `ui/assets/icons/`). These are drawn as you
  made them, not recoloured.
- **Your own font**: `fontFile` (a `.ttf` or `.otf` next to `theme.json`) is
  loaded and becomes the font of the whole app, menus and dialogs included.
  `fontFamily` can also name a font that's installed on the computer.
- **Some sizes and shapes**: 8 font sizes, 3 corner radii (window, bars,
  tabs) and 8 layout sizes (title and player bar heights, cover sizes and
  gaps, list rows). Listed below.
- **`extends`**: a theme can start from another theme (a built-in, or one of
  yours) and change only a few values. The built-in *oled* theme works this
  way.
- **Broken themes don't break the app.** A missing value comes from the
  theme it extends, and in the end from *dark*. A wrong value (not a colour,
  a word where a number should be) is ignored the same way. A file that
  isn't valid JSON is left out of the list. Musica logs what it ignored, so
  start it from a terminal to see why a theme looks off.
- **Switching is instant**, with no restart, and is remembered
  (`appearance/theme` in `settings.ini`).
- **Safe to download**: a theme is only data. It can't run code, and an icon
  name can't reach outside the theme's `icons/` folder.
- **Fast**: a theme is read once when you pick it (a few KB, well under a
  millisecond). After that, drawing costs exactly what it did before themes
  existed.

## What it can't do (yet)

- **Most of the layout.** Only the 8 layout sizes below can be themed. The
  rest are still fixed in the QML: about 500 numbers for positions, widths,
  heights, spacing and margins. So a theme can't move things around, make
  rows denser, or resize the options rows. Making these themeable is the
  next step.
- **Most corner radii.** Only the window, bars and tabs follow the theme.
  Popups (19), dialog buttons (17), menus and highlights (12), sliders and
  progress bars (5), checkboxes (2) and about 30 others are fixed. Covers
  have square corners.
- **Some text sizes.** 8 text sizes in the QML are fixed (for example the
  32 px "open repository" button in credits), and so are font weights.
- **Hover and press feedback.** Highlight strengths (5–10% of `hover`),
  the 60% press dimming and the 40% disabled dimming are fixed. So are the
  10 animation durations, so a theme can't change motion.
- **A theme can only have one font.** There's one `fontFamily` for
  everything, and `fontFile` loads a single file. Separate fonts for
  headings and body text, or extra weights from more files, aren't
  supported.
- **Backgrounds**: only flat colours. No pictures, gradients, blur or
  transparency effects.
- **Tooltips and scroll bars** use Qt's default look, not the theme.
- **Folder pickers** are the system's own dialogs.
- **The app icon** (taskbar, window, launcher) doesn't change.
- **Material Expressive** is about colours and three radii for now. It
  doesn't have Material's shape morphing, spring animations or Google Sans
  Flex (not bundled), because those need the layout, motion and font parts
  above.
- **Recolouring is limited to the bundled icons.** It works only on their
  five known colours. Your own icons are used as you drew them; to tint them
  for another theme, ship a second set.
- **No automatic reload.** Musica doesn't watch the themes folder, so press
  "reload" after editing a theme.
- **No in-app theme editor**, and the reasons a value was ignored only show
  up in the log, not in the app.
- **No following the system's light or dark mode** (left out on purpose).

## Writing a theme

The simplest theme extends a built-in one and changes a few colours:

```json
{
    "name": "sunset",
    "author": "you",
    "description": "Dark, with an orange accent.",
    "extends": "dark",
    "colors": {
        "accent": "#ff7a3d",
        "accentHover": "#ff9563",
        "iconActive": "#ff7a3d"
    }
}
```

- **Metadata**: `name` (shown in Options › themes; defaults to the file
  name), `author`, `description`, and `extends` (a theme id: `dark`,
  `light`, `oled`, `expressive`, or the file or folder name of one of
  yours).
- **Values** go in sections: `colors`, `fonts`, `shapes`, `layout`. The
  sections only group them for people reading the file; key names are
  unique across sections.
- **Colours**: `"#rrggbb"`, `"#aarrggbb"` (alpha first, as in Qt) or an SVG
  colour name (`"black"`).
- **Numbers**: pixels at 100% scaling.

A folder theme looks like this:

```
themes/
  my-theme/
    theme.json        // "fontFile": "MyFont.ttf"
    MyFont.ttf
    icons/
      play_arrow_filled.svg
      pause.svg
```

`ui/themes/dark.json` sets every key and is the full reference. The keys:

### colors
| Key | What it colours |
|---|---|
| `background` | window body, popups |
| `surface` | title bar, player bar, queue panel |
| `surfaceHigh` | tab switch track, menus, cover placeholders |
| `textPrimary`, `textSecondary`, `textDisabled` | text |
| `accent` | selected tab, now playing, progress, primary buttons, popup title bars |
| `accentHover`, `accentDisabled` | primary buttons when hovered or disabled |
| `textOnAccent` | text and icons on `accent` |
| `icon` | most icons |
| `iconWindow` | minimize, maximize, close |
| `iconActive` | shuffle and repeat when on |
| `hover` | hover and selection highlights (drawn at 5–10%) |
| `coverDim` | dims a playlist picture on hover (45%) |
| `track` | the empty part of the progress and volume bars |
| `divider` | the line under the title bar |
| `field`, `fieldText`, `fieldPlaceholder`, `fieldHighlight`, `fieldIcon` | dropdowns, text fields, hotkey pills |
| `button`, `buttonHover` | secondary buttons |
| `popupBorder`, `scrim` | popup border, the dimming behind popups |
| `menuBorder`, `menuDivider` | context menus |
| `error`, `errorText` | a field's error border and message |
| `checkbox`, `checkmark` | ticked checkbox |
| `sliderActive`, `sliderInactive` | equalizer and crossfade sliders |
| `folder`, `folderAdd`, `folderMark` | folder icons in Options › files |

### fonts
`fontFamily`, `fontFile` (folder themes only), and the sizes `fontLogo`,
`fontHeading`, `fontEmptyTitle`, `fontListTitle`, `fontSection`,
`fontField`, `fontNowPlaying`, `fontBody`.

### shapes
`windowRadius`, `barRadius`, `tabRadius`.

### layout
`titleBarHeight`, `playerBarHeight`, `coverSize`, `coverGapX`, `coverGapY`,
`captionHeight`, `listCoverSize`, `listRowPitch`.

## How it works
`app/Themes.cpp` finds the themes and merges the chosen one over what it
extends, and over *dark*. It checks every value against the type *dark*
gives it and hands the result to QML. `ui/Theme.qml` exposes each value
under its key, so the UI uses `Theme.accent` and so on. A theme change
updates every binding at once. Icons go through an image provider
(`Theme.iconSource("name")`, i.e. `image://icon/name`) that recolours the
bundled SVG, or serves the theme's own.
