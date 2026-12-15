# Themes

A theme is a JSON file that sets Musica's colours, icons, fonts, shapes,
layout and motion. Pick one in **Options › themes**. Musica ships four themes and
reads your own from a folder.

This page covers what the theme engine can do today, what it can't do yet,
and how to write a theme.

## What it can do

- **Four built-in themes**: *dark* (the default, the original Figma look),
  *light*, *oled* (true black) and *material expressive* (Material 3 colours
  from a purple seed, rounded covers, rounder popups and buttons). They live in `ui/themes/` and use
  the same format as yours.
- **Your own themes**: one `.json` file, or a folder with a `theme.json` and
  its icons and font, in the themes folder:

  | Windows | Linux | macOS |
  |---|---|---|
  | `%LOCALAPPDATA%\Musica\themes` | `~/.local/share/Musica/themes` | `~/Library/Application Support/Musica/themes` |

  A zip put in the folder is unpacked there (with the same checks as a
  catalog download) and moved to the trash: it may hold `.json` themes,
  theme folders, or one theme's files (the folder is named after the zip),
  also inside one more folder, as GitHub's "download ZIP" makes them.

  The folder is watched: a theme added, changed or removed shows up at once,
  and the theme in use is reapplied as soon as its file is saved, so you can
  edit a theme and watch Musica change. **Options › themes** has an "open
  themes folder" button, and a "reload" button for when a change isn't
  noticed (some network drives don't report them).
- **Themes other people share**: **Options › themes › get new themes**
  opens a page of its own with the
  [theme catalog](https://github.com/musica-org/themes): search, a filter
  (all, installed, updates), a grid of themes, and a page for each with its
  picture, details and buttons to install, update, use or remove it. The
  list is fetched every time that page opens, and in the background when
  Musica starts and every 30 minutes, to tell you when a theme you installed
  from it has an update (**Options › updates** turns that off). Each
  theme's zip is checked against the catalog's sha256 before it's unpacked
  and installed into the themes folder (with the catalog theme it
  `extends`, if any). To share yours, see the catalog's README.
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
- **The whole layout.** Every size, position, gap, margin, corner radius and
  text size in the UI can be changed, at two levels:
  - **Named keys** for the shared design decisions (listed below): e.g.
    `popupRadius` rounds every popup, `buttonHeight` resizes every dialog
    button, `pageMargin` moves every page's left edge, `coverRadius` rounds
    every cover (album art, playlist mosaics, small covers in lists, each in
    proportion to its size).
  - **Details**: any single number, by name, e.g. `"PlayerBar.progress.height":
    6`. All 368 are listed, with their defaults and where they're used, in
    [Theme details](theme-details.md). Keys shared by several screens
    (`TrackPage.*` for the album and playlist pages, `Popup.*`, `Menu.*`,
    `List.*`, `Grid.*`, …) change all of them together. Sizes that follow from
    others (the player bar's progress and volume bars, the credits spacer,
    the equalizer's width) are worked out from them, so they stay consistent.
- **Feedback strength**: how strong hover, selection, pressing, disabled and
  dimmed states look (`effects`).
- **Motion**: `animationSpeed` speeds up or slows down every animation (0 turns
  them off), and each of the 11 animations has its own length in `details`.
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
  millisecond). After that, drawing costs what it did before themes existed;
  rounded covers add a mask only when `coverRadius` isn't 0.
- **The defaults are the design**: with *dark*, every screen is pixel for
  pixel what it was before themes existed (checked on 12 screens).

## What it can't do (yet)

- **Rearrange the UI.** A theme changes numbers, not structure. It can move
  and resize things, but it can't swap the order of the player controls, hide
  a button, put the queue on the left or add elements.
- **Typos in details go unnoticed.** Named keys are checked, and an unknown
  one is logged, but detail keys are only checked for being numbers. A
  misspelt one is accepted and does nothing. Use the names from
  [Theme details](theme-details.md).
- **Detail names follow the code.** Some are generic (`Rectangle.height`,
  for an object without an id; the details page shows which) and they can
  change when the UI is reworked, which would quietly drop that override.
  Named keys are the stable part.
- **A few numbers stay fixed on purpose**: logic values (a song's position
  in a list, "nothing dragged"), 1 px spacer widths, effect internals, and
  the thumbnails in Options › themes (they draw other themes, so their
  layout isn't the current theme's).
- **Easing curves** are fixed: `animationSpeed` and the details change how
  long animations take, not how they move. No springs.
- **Font weights and styles** are fixed, and **a theme can only have one
  font**: one `fontFamily` for everything, and `fontFile` loads a single
  file. Separate fonts for headings and body text, or extra weights from
  more files, aren't supported.
- **Backgrounds**: only flat colours. No pictures, gradients, blur or
  transparency effects.
- **Tooltips and scroll bars** use Qt's default look, not the theme.
- **Folder pickers** are the system's own dialogs.
- **The app icon** (taskbar, window, launcher) doesn't change.
- **Material Expressive** has its colours and shapes, but not Material's
  shape morphing or spring motion, nor Google Sans Flex (not bundled).
- **Recolouring is limited to the bundled icons.** It works only on their
  five known colours. Your own icons are used as you drew them; to tint them
  for another theme, ship a second set.
- **No in-app theme editor** (a separate one is being made:
  [Musica Theme Creator](https://github.com/musica-org/theme-creator)), and
  the reasons a value was ignored only show up in the log, not in the app.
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
- **Values** go in sections: `colors`, `fonts`, `shapes`, `layout`,
  `effects`, `motion` and `details`. The sections only group them for people
  reading the file; key names are unique across sections.
- **Colours**: `"#rrggbb"`, `"#aarrggbb"` (alpha first, as in Qt) or an SVG
  colour name (`"black"`).
- **Numbers**: pixels at 100% scaling (opacities from 0 to 1, animation
  lengths in milliseconds).

Layout changes look like this:

```json
{
    "name": "roomy",
    "extends": "dark",
    "shapes": { "coverRadius": 20, "popupRadius": 28, "buttonRadius": 20 },
    "layout": { "buttonHeight": 40, "coverSize": 200 },
    "motion": { "animationSpeed": 0.7 },
    "details": {
        "PlayerBar.progress.height": 6,
        "TrackPage.rowHeight": 72,
        "Grid.hoverScale": 1.06
    }
}
```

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
| Key | Rounds | Default |
|---|---|---|
| `windowRadius` | the window | 41 |
| `barRadius` | title and player bars, the album and playlist track panels | 39.5 |
| `tabRadius` | tab switches, play buttons, track rows, menus, "new playlist" tiles, the credits button | 17 |
| `popupRadius` | popups and their title bars | 19 |
| `buttonRadius` | dialog buttons, hotkey pills | 17 |
| `highlightRadius` | hover highlights in lists, menus, dropdowns | 12 |
| `trackRadius` | progress and volume bars | 5 |
| `checkboxRadius` | checkboxes | 2 |
| `queueRadius` | the queue panel's top corners | 36 |
| `coverRadius` | covers, at grid size (smaller covers in proportion) | 0 |

### layout
`titleBarHeight` 79, `playerBarHeight` 115, `coverSize` 177, `coverGapX`
55, `coverGapY` 38, `captionHeight` 64, `listCoverSize` 142,
`listRowPitch` 167, `pageMargin` 36 (left edge of pages and options),
`buttonHeight` 34 (dialog buttons).

### effects
How strong states show, from 0 to 1: `hoverOpacity` 0.06 (rows),
`listHoverOpacity` 0.05 (list view rows), `iconHoverOpacity` 0.08 (icon
buttons, checkboxes), `selectedOpacity` 0.1, `pressedOpacity` 0.6,
`disabledOpacity` 0.4, `dimOpacity` 0.45 (row buttons until hovered, played
songs in the queue).

### motion
`animationSpeed` 1: 2 is twice as fast, 0.5 half as fast, 0 turns
animations off.

### details
Any of the numbers in [Theme details](theme-details.md), by key.

## How it works
`app/Themes.cpp` finds the themes and merges the chosen one over what it
extends, and over *dark*. It checks every value against the type *dark*
gives it and hands the result to QML. `ui/Theme.qml` exposes each value
under its key, so the UI uses `Theme.accent` and so on; every other number
in the QML is a `Theme.get("File.object.property", default)`, which returns
the theme's detail or the default written in place. A theme change updates
every binding at once. `docs/theme-details.md` is generated from those calls. Icons go through an image provider
(`Theme.iconSource("name")`, i.e. `image://icon/name`) that recolours the
bundled SVG, or serves the theme's own.

`app/Catalog.cpp` is the catalog (one for themes, one for plugins; the
page is `ui/CatalogPage.qml`): it reads
`https://musica-org.github.io/themes/index.json`, downloads an entry's zip,
checks its sha256, unpacks it with miniz (`third_party/miniz`; nothing
outside the theme's folder, no links, at most 80 MB unpacked) and moves it
into the themes folder. Installed versions are kept in the settings under
`catalog/themes/<id>`, and the versions the update message was shown for
under `catalog/told-themes/<id>`.
