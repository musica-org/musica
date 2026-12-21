# Theme details {#theme_details}

Every number of the layout that a theme can override in its `details`
section (see [Themes](themes.md)), with its default and where it is used.
Generated from the QML, where each is a `Theme.get("key", default)` (or
`Theme.duration`: milliseconds, scaled by `animationSpeed`). Shared keys
(`Header`, `TrackPage`, `Popup`, `Menu`, `List`, `Grid`, `Field`,
`OptionRow`, `Library`) come first and change every place that uses them.
Keys named after a type (`Rectangle.height`) belong to an object without
an id; the "Where" column shows which.

476 keys.

## Field

| Key | Default | Where |
|---|---|---|
| `Field.height` | 41 | `CatalogPage.qml:265` `height: 41`<br>`Dropdown.qml:9` `implicitHeight: 41`<br>`NamePopup.qml:75` `height: 41` … |

## Grid

| Key | Default | Where |
|---|---|---|
| `Grid.captionGap` | 8 | `AlbumGrid.qml:58` `anchors.topMargin: 8`<br>`PlaylistGrid.qml:79` `anchors.topMargin: 8` |
| `Grid.hoverDuration` | 120 ms | `AlbumGrid.qml:53` `Behavior on scale { NumberAnimation { duration: 120 } }`<br>`PlaylistGrid.qml:74` `Behavior on scale { NumberAnimation { duration: 120 } }` |
| `Grid.hoverScale` | 1.03 | `AlbumGrid.qml:52` `scale: hover.containsMouse ? 1.03 : 1.0`<br>`PlaylistGrid.qml:73` `scale: hover.containsMouse ? 1.03 : 1.0` |
| `Grid.topMargin` | 8 | `AlbumGrid.qml:33` `topMargin: 8`<br>`PlaylistGrid.qml:36` `topMargin: 8` |

## Header

| Key | Default | Where |
|---|---|---|
| `Header.backButtonSize` | 75 | `AlbumPage.qml:47` `size: 75`<br>`CatalogPage.qml:238` `size: 75`<br>`OptionsPage.qml:22` `size: 75` … |
| `Header.backButtonY` | 14 | `AlbumPage.qml:46` `y: 14`<br>`CatalogPage.qml:237` `y: 14`<br>`OptionsPage.qml:21` `y: 14` … |
| `Header.headingHeight` | 102 | `CatalogPage.qml:245` `height: 102`<br>`Main.qml:219` `height: 102`<br>`OptionsPage.qml:29` `height: 102` |

## Library

| Key | Default | Where |
|---|---|---|
| `Library.gridSideMargin` | 120 | `Main.qml:275` `anchors.leftMargin: 120`<br>`Main.qml:276` `anchors.rightMargin: 120`<br>`Main.qml:287` `anchors.leftMargin: 120` … |
| `Library.gridTopMargin` | 41 | `Main.qml:271` `anchors.topMargin: 41`<br>`Main.qml:283` `anchors.topMargin: 41` |
| `Library.listTopMargin` | 62 | `Main.qml:296` `anchors.topMargin: 62`<br>`Main.qml:307` `anchors.topMargin: 62` |

## List

| Key | Default | Where |
|---|---|---|
| `List.coverX` | 42 | `AlbumList.qml:45` `x: 42`<br>`AlbumList.qml:56` `anchors.rightMargin: 42`<br>`PlaylistList.qml:56` `x: 42` … |
| `List.highlight.bottomMargin` | 12 | `AlbumList.qml:36` `anchors.bottomMargin: Theme.listRowPitch - Theme.listCoverSize - 12`<br>`PlaylistList.qml:47` `anchors.bottomMargin: Theme.listRowPitch - Theme.listCoverSize - 12` |
| `List.highlight.leftMargin` | 30 | `AlbumList.qml:34` `anchors.leftMargin: 30`<br>`PlaylistList.qml:45` `anchors.leftMargin: 30` |
| `List.highlight.rightMargin` | 30 | `AlbumList.qml:35` `anchors.rightMargin: 30`<br>`PlaylistList.qml:46` `anchors.rightMargin: 30` |
| `List.highlight.topMargin` | -6 | `AlbumList.qml:37` `anchors.topMargin: -6`<br>`PlaylistList.qml:48` `anchors.topMargin: -6` |
| `List.subtitleY` | 95.5 | `AlbumList.qml:67` `y: 95.5 - height / 2`<br>`PlaylistList.qml:95` `y: 95.5 - height / 2` |
| `List.textGap` | 22 | `AlbumList.qml:54` `anchors.leftMargin: 22`<br>`PlaylistList.qml:82` `x: 42 + Theme.listCoverSize + 22` |
| `List.titleY` | 50.5 | `AlbumList.qml:57` `y: 50.5 - height / 2`<br>`PlaylistList.qml:84` `y: (row.isNew ? 71 : 50.5) - height / 2` |

## Menu

| Key | Default | Where |
|---|---|---|
| `Menu.dividerHeight` | 1 | `PlaylistMenu.qml:68` `contentItem: Rectangle { implicitHeight: 1; color: Theme.menuDivider }`<br>`TrackMenu.qml:89` `contentItem: Rectangle { implicitHeight: 1; color: Theme.menuDivider }`<br>`TrackMenu.qml:101` `contentItem: Rectangle { implicitHeight: 1; color: Theme.menuDivider }` |
| `Menu.padding` | 8 | `PlayerBar.qml:364` `topPadding: 8`<br>`PlayerBar.qml:365` `bottomPadding: 8`<br>`PlaylistMenu.qml:42` `topPadding: 8` … |
| `Menu.width` | 220 | `PlayerBar.qml:367` `implicitWidth: 220`<br>`PlaylistPage.qml:274` `implicitWidth: 220`<br>`PlaylistPage.qml:312` `implicitWidth: 220` … |

## OptionRow

| Key | Default | Where |
|---|---|---|
| `OptionRow.firstY` | 125 | `OptionsAudio.qml:19` `function rowY(n) { return 125 + n * 87 }`<br>`OptionsPage.qml:109` `y: 125 - height / 2`<br>`OptionsPage.qml:114` `y: (125 + 1 * 87) - height / 2` … |
| `OptionRow.label.gap` | 32 | `OptionRow.qml:22` `width: Math.min(implicitWidth, slot.x - root.labelX - 32)` |
| `OptionRow.label.minimumPixelSize` | 24 | `OptionRow.qml:28` `minimumPixelSize: 24` |
| `OptionRow.pitch` | 87 | `OptionsAudio.qml:19` `function rowY(n) { return 125 + n * 87 }`<br>`OptionsPage.qml:114` `y: (125 + 1 * 87) - height / 2`<br>`OptionsPage.qml:123` `y: (125 + 2 * 87) - height / 2` |
| `OptionRow.slot.width` | 337 | `Dropdown.qml:8` `implicitWidth: 337`<br>`OptionRow.qml:31` `Item { id: slot; x: 551; width: 337; height: parent.height }`<br>`OptionsAudio.qml:202` `width: 551 + 337 - x` … |
| `OptionRow.slot.x` | 551 | `OptionRow.qml:31` `Item { id: slot; x: 551; width: 337; height: parent.height }`<br>`OptionsAudio.qml:71` `x: Math.max(238, crossfadeRow.labelRight + 15) - 551`<br>`OptionsAudio.qml:179` `x: Math.max(238, equalizerRow.labelRight + 15) - 551` … |

## Popup

| Key | Default | Where |
|---|---|---|
| `Popup.borderWidth` | 2 | `ConfirmPopup.qml:32` `border.width: 2`<br>`MetadataPopup.qml:36` `border.width: 2`<br>`NamePopup.qml:48` `border.width: 2` |
| `Popup.titleBarHeight` | 39 | `ConfirmPopup.qml:38` `height: 39`<br>`MetadataPopup.qml:45` `height: 39`<br>`MetadataPopup.qml:76` `height: Math.min(contentHeight, (root.parent ? root.parent.height - 12` … |

## TrackPage

| Key | Default | Where |
|---|---|---|
| `TrackPage.buttons.spacing` | 20 | `AlbumPage.qml:105` `spacing: 20`<br>`PlaylistPage.qml:171` `spacing: 20`<br>`PlaylistPage.qml:174` `spacing: 20` … |
| `TrackPage.cover.height` | 220 | `AlbumPage.qml:58` `height: 220`<br>`PlaylistPage.qml:103` `height: 220` |
| `TrackPage.cover.width` | 220 | `AlbumPage.qml:57` `width: 220`<br>`PlaylistPage.qml:102` `width: 220` |
| `TrackPage.cover.x` | 135 | `AlbumPage.qml:55` `x: 135`<br>`PlaylistPage.qml:100` `x: 135` |
| `TrackPage.cover.y` | 30 | `AlbumPage.qml:56` `y: 30`<br>`PlaylistPage.qml:101` `y: 30` |
| `TrackPage.duration.rightMargin` | 24 | `AlbumPage.qml:277` `anchors.rightMargin: 24`<br>`PlaylistPage.qml:557` `anchors.rightMargin: 24` |
| `TrackPage.duration.width` | 56 | `AlbumPage.qml:279` `width: 56`<br>`PlaylistPage.qml:559` `width: 56` |
| `TrackPage.info.buttonsGap` | 8 | `AlbumPage.qml:103` `Item { width: 1; height: 8 }`<br>`PlaylistPage.qml:169` `Item { width: 1; height: 8 }` |
| `TrackPage.info.leftMargin` | 40 | `AlbumPage.qml:64` `anchors.leftMargin: 40`<br>`PlaylistPage.qml:131` `anchors.leftMargin: 40` |
| `TrackPage.info.rightMargin` | 48 | `AlbumPage.qml:66` `anchors.rightMargin: 48`<br>`PlaylistPage.qml:133` `anchors.rightMargin: 48` |
| `TrackPage.info.spacing` | 6 | `AlbumPage.qml:68` `spacing: 6`<br>`PlaylistPage.qml:135` `spacing: 6` |
| `TrackPage.list.bottomMargin` | 24 | `AlbumPage.qml:173` `anchors.bottomMargin: 24`<br>`PlaylistPage.qml:334` `anchors.bottomMargin: 24` |
| `TrackPage.list.duration` | 200 ms | `AlbumPage.qml:175` `Behavior on anchors.rightMargin { NumberAnimation { duration: 200; eas`<br>`PlaylistPage.qml:336` `Behavior on anchors.rightMargin { NumberAnimation { duration: 200; eas` |
| `TrackPage.list.margins` | 16 | `AlbumPage.qml:181` `anchors.margins: 16`<br>`PlaylistPage.qml:351` `anchors.margins: 16` |
| `TrackPage.list.topMargin` | 30 | `AlbumPage.qml:167` `anchors.topMargin: 30`<br>`PlaylistPage.qml:328` `anchors.topMargin: 30` |
| `TrackPage.numberColumn.width` | 48 | `AlbumPage.qml:226` `width: 48`<br>`PlaylistPage.qml:449` `width: 48`<br>`PlaylistPage.qml:462` `x: 16 + (48 - width) / 2` … |
| `TrackPage.numberColumn.x` | 16 | `AlbumPage.qml:225` `x: 16`<br>`PlaylistPage.qml:448` `x: 16`<br>`PlaylistPage.qml:462` `x: 16 + (48 - width) / 2` … |
| `TrackPage.playPill.height` | 52 | `AlbumPage.qml:109` `height: 52`<br>`PlaylistPage.qml:180` `height: 52` |
| `TrackPage.playPill.iconSize` | 28 | `AlbumPage.qml:117` `width: 28; height: width`<br>`PlaylistPage.qml:188` `width: 28; height: width` |
| `TrackPage.playPill.spacing` | 8 | `AlbumPage.qml:114` `spacing: 8`<br>`PlaylistPage.qml:185` `spacing: 8` |
| `TrackPage.playPill.width` | 160 | `AlbumPage.qml:108` `width: 160`<br>`PlaylistPage.qml:179` `width: 160` |
| `TrackPage.row.textRightMargin` | 24 | `AlbumPage.qml:239` `anchors.rightMargin: 24`<br>`PlaylistPage.qml:505` `anchors.rightMargin: 24` |
| `TrackPage.rowHeight` | 64 | `AlbumPage.qml:199` `height: 64`<br>`PlaylistPage.qml:34` `readonly property int rowHeight: 64` |
| `TrackPage.title.height` | 72 | `AlbumPage.qml:78` `height: 72`<br>`PlaylistPage.qml:145` `height: 72` |
| `TrackPage.title.minimumPixelSize` | 36 | `AlbumPage.qml:85` `minimumPixelSize: 36`<br>`PlaylistPage.qml:152` `minimumPixelSize: 36` |

## AlbumGrid

| Key | Default | Where |
|---|---|---|
| `AlbumGrid.cell.Column.spacing` | 1 | `AlbumGrid.qml:60` `spacing: 1` |
| `AlbumGrid.cell.Text.fontSize` | 14 | `AlbumGrid.qml:75` `font.pixelSize: 14` |

## AlbumPage

| Key | Default | Where |
|---|---|---|
| `AlbumPage.buttons.rightMargin` | 32 | `AlbumPage.qml:263` `anchors.rightMargin: 32` |
| `AlbumPage.row.textLeftMargin` | 80 | `AlbumPage.qml:237` `anchors.leftMargin: 80` |

## CatalogPage

| Key | Default | Where |
|---|---|---|
| `CatalogPage.badge.height` | 26 | `CatalogPage.qml:221` `height: 26` |
| `CatalogPage.badge.margin` | 10 | `CatalogPage.qml:376` `x: tilePicture.width - width - 10`<br>`CatalogPage.qml:377` `y: 10`<br>`CatalogPage.qml:448` `x: bigPicture.width - width - 10` … |
| `CatalogPage.badge.padding` | 20 | `CatalogPage.qml:220` `width: badgeText.implicitWidth + 20` |
| `CatalogPage.button.height` | 40 | `CatalogPage.qml:151` `height: 40` |
| `CatalogPage.button.padding` | 48 | `CatalogPage.qml:150` `width: label.implicitWidth + 48` |
| `CatalogPage.details.bottomRoom` | 36 | `CatalogPage.qml:434` `contentHeight: Math.max(bigPicture.height, info.height) + 36` |
| `CatalogPage.details.buttonGap` | 8 | `CatalogPage.qml:513` `Item { width: 1; height: 8 }` |
| `CatalogPage.details.buttonSpacing` | 12 | `CatalogPage.qml:516` `spacing: 12` |
| `CatalogPage.details.columnSpacing` | 16 | `CatalogPage.qml:489` `columnSpacing: 16` |
| `CatalogPage.details.gap` | 36 | `CatalogPage.qml:437` `readonly property real gap: 36` |
| `CatalogPage.details.labelWidth` | 80 | `CatalogPage.qml:487` `readonly property real labelWidth: 80` |
| `CatalogPage.details.rowSpacing` | 6 | `CatalogPage.qml:490` `rowSpacing: 6` |
| `CatalogPage.details.spacing` | 14 | `CatalogPage.qml:458` `spacing: 14` |
| `CatalogPage.details.wideWidth` | 760 | `CatalogPage.qml:436` `readonly property bool wide: width >= 760` |
| `CatalogPage.details.y` | 117 | `CatalogPage.qml:428` `y: 117` |
| `CatalogPage.filter.width` | 270 | `CatalogPage.qml:285` `width: 270` |
| `CatalogPage.grid.bottomMargin` | 36 | `CatalogPage.qml:341` `bottomMargin: 36` |
| `CatalogPage.grid.gap` | 28 | `CatalogPage.qml:330` `readonly property real gap: 28` |
| `CatalogPage.grid.topMargin` | 28 | `CatalogPage.qml:335` `y: toolbar.y + toolbar.height + 28` |
| `CatalogPage.message.spacing` | 20 | `CatalogPage.qml:298` `spacing: 20` |
| `CatalogPage.picture.iconOpacity` | 0.5 | `CatalogPage.qml:202` `opacity: picture.installedPlugin && picture.installedPlugin.icon ? 1 :` |
| `CatalogPage.picture.radius` | 8 | `CatalogPage.qml:179` `radius: 8` |
| `CatalogPage.search.leftPadding` | 20 | `CatalogPage.qml:266` `leftPadding: 20` |
| `CatalogPage.search.rightPadding` | 20 | `CatalogPage.qml:267` `rightPadding: 20` |
| `CatalogPage.search.width` | 400 | `CatalogPage.qml:263` `width: Math.min(400,` |
| `CatalogPage.tile.buttonGap` | 14 | `CatalogPage.qml:415` `y: tileText.y + tileText.height + 14` |
| `CatalogPage.tile.highlightMargin` | 8 | `CatalogPage.qml:355` `anchors.margins: -8` |
| `CatalogPage.tile.hoverOpacity` | 0.06 | `CatalogPage.qml:358` `opacity: tileMouse.containsMouse ? 0.06 : 0` |
| `CatalogPage.tile.nameGap` | 12 | `CatalogPage.qml:383` `y: tilePicture.height + 12` |
| `CatalogPage.tile.textRoom` | 200 | `CatalogPage.qml:344` `cellHeight: Math.round((cellWidth - gap) * 10 / 16) + 200` |
| `CatalogPage.tile.width` | 300 | `CatalogPage.qml:331` `readonly property real tileWidth: Math.min(300, room)` |
| `CatalogPage.toolbar.spacing` | 16 | `CatalogPage.qml:258` `spacing: 16` |
| `CatalogPage.toolbar.y` | 101 | `CatalogPage.qml:257` `y: 101` |

## ConfirmPopup

| Key | Default | Where |
|---|---|---|
| `ConfirmPopup.Item.height` | 2 | `ConfirmPopup.qml:96` `Item { width: 1; height: 2 }` |
| `ConfirmPopup.Text.bottomPadding` | 20 | `ConfirmPopup.qml:54` `bottomPadding: 20` |
| `ConfirmPopup.Text.topPadding` | 20 | `ConfirmPopup.qml:53` `topPadding: 20` |
| `ConfirmPopup.Text.width` | 48 | `ConfirmPopup.qml:52` `width: parent.width - 48` |
| `ConfirmPopup.Text.x` | 24 | `ConfirmPopup.qml:51` `x: 24` |
| `ConfirmPopup.buttonRow.spacing` | 2 | `ConfirmPopup.qml:66` `spacing: 2` |
| `ConfirmPopup.buttonRow.width` | 4 | `ConfirmPopup.qml:65` `width: parent.width - 4` |
| `ConfirmPopup.buttonRow.x` | 2 | `ConfirmPopup.qml:64` `x: 2` |
| `ConfirmPopup.width` | 460 | `ConfirmPopup.qml:20` `width: 460` |

## CoverArt

| Key | Default | Where |
|---|---|---|
| `CoverArt.noteSize` | 0.35 | `CoverArt.qml:45` `font.pixelSize: root.height * 0.35` |

## Dropdown

| Key | Default | Where |
|---|---|---|
| `Dropdown.Popup.implicitHeight` | 12 | `Dropdown.qml:58` `implicitHeight: contentItem.implicitHeight + 12` |
| `Dropdown.Popup.margins` | 12 | `Dropdown.qml:61` `margins: 12` |
| `Dropdown.Popup.padding` | 6 | `Dropdown.qml:59` `padding: 6` |
| `Dropdown.Popup.y` | 4 | `Dropdown.qml:56` `y: root.height + 4` |
| `Dropdown.Rectangle.opacity` | 0.9 | `Dropdown.qml:16` `opacity: root.hovered ? 0.9 : 1.0` |
| `Dropdown.Rectangle.radius` | 20 | `Dropdown.qml:71` `radius: 20` |
| `Dropdown.Text.leftPadding` | 20 | `Dropdown.qml:20` `leftPadding: 20` |
| `Dropdown.option.Text.leftPadding` | 8 | `Dropdown.qml:47` `leftPadding: 8` |

## FolderIcon

| Key | Default | Where |
|---|---|---|
| `FolderIcon.Rectangle.height` | 6 | `FolderIcon.qml:29` `width: 24; height: 6` |
| `FolderIcon.Rectangle.height_2` | 24 | `FolderIcon.qml:36` `width: 6; height: 24` |
| `FolderIcon.Rectangle.radius` | 2 | `FolderIcon.qml:30` `radius: 2` |
| `FolderIcon.Rectangle.radius_2` | 2 | `FolderIcon.qml:37` `radius: 2` |
| `FolderIcon.Rectangle.width` | 24 | `FolderIcon.qml:29` `width: 24; height: 6` |
| `FolderIcon.Rectangle.width_2` | 6 | `FolderIcon.qml:36` `width: 6; height: 24` |
| `FolderIcon.Rectangle.x` | 28 | `FolderIcon.qml:28` `x: 28; y: 34` |
| `FolderIcon.Rectangle.x_2` | 37 | `FolderIcon.qml:35` `x: 37; y: 25` |
| `FolderIcon.Rectangle.y` | 34 | `FolderIcon.qml:28` `x: 28; y: 34` |
| `FolderIcon.Rectangle.y_2` | 25 | `FolderIcon.qml:35` `x: 37; y: 25` |
| `FolderIcon.body.height` | 54.691 | `FolderIcon.qml:22` `height: 54.691` |
| `FolderIcon.body.radius` | 8 | `FolderIcon.qml:23` `radius: 8` |
| `FolderIcon.body.width` | 80 | `FolderIcon.qml:21` `width: 80` |
| `FolderIcon.body.y` | 9.31 | `FolderIcon.qml:20` `y: 9.31` |
| `FolderIcon.implicitHeight` | 64 | `FolderIcon.qml:11` `implicitHeight: 64` |
| `FolderIcon.implicitWidth` | 80 | `FolderIcon.qml:10` `implicitWidth: 80` |
| `FolderIcon.tab.height` | 27.927 | `FolderIcon.qml:15` `height: 27.927` |
| `FolderIcon.tab.radius` | 8 | `FolderIcon.qml:16` `radius: 8` |
| `FolderIcon.tab.width` | 48.889 | `FolderIcon.qml:14` `width: 48.889` |

## IconButton

| Key | Default | Where |
|---|---|---|
| `IconButton.badge.size` | 10 | `IconButton.qml:46` `width: 10` |
| `IconButton.hoverHighlight.duration` | 120 ms | `IconButton.qml:39` `Behavior on opacity { NumberAnimation { duration: 120 } }` |
| `IconButton.hoverHighlight.width` | 12 | `IconButton.qml:34` `width: root.size + 12` |
| `IconButton.mouse.margins` | -6 | `IconButton.qml:55` `anchors.margins: -6` |
| `IconButton.size` | 32 | `IconButton.qml:9` `property int size: 32` |
| `IconButton.toolTipdelay` | 500 | `IconButton.qml:16` `ToolTip.delay: 500` |

## Main

| Key | Default | Where |
|---|---|---|
| `Main.albumPage.rightInset` | 12 | `Main.qml:351` `rightInset: window.sidePanel ? window.sidePanel.width - 12 : 0` |
| `Main.divider.height` | 1 | `Main.qml:196` `height: 1` |
| `Main.emptyState.spacing` | 6 | `Main.qml:320` `spacing: 6` |
| `Main.emptyState.verticalCenterOffset` | 30 | `Main.qml:318` `anchors.verticalCenterOffset: 30` |
| `Main.libraryPage.Text.fontSize` | 13 | `Main.qml:265` `font.pixelSize: 13` |
| `Main.libraryPage.Text.rightMargin` | 48 | `Main.qml:259` `anchors.rightMargin: 48` |
| `Main.libraryPage.Text.y` | 80 | `Main.qml:260` `y: 80` |
| `Main.newPlaylist.rightMargin` | 24 | `Main.qml:250` `anchors.rightMargin: 24` |
| `Main.newPlaylist.size` | 39 | `Main.qml:247` `size: 39` |
| `Main.newPlaylist.y` | 30 | `Main.qml:248` `y: 30` |
| `Main.playlistPage.rightInset` | 12 | `Main.qml:363` `rightInset: window.sidePanel ? window.sidePanel.width - 12 : 0` |
| `Main.queuePanel.y` | 101 | `Main.qml:447` `y: divider.y + divider.height + 101` |
| `Main.toast.bottomMargin` | 16 | `Main.qml:497` `anchors.bottomMargin: 16` |
| `Main.toast.duration` | 180 ms | `Main.qml:512` `Behavior on opacity { NumberAnimation { duration: 180 } }` |
| `Main.toast.height` | 40 | `Main.qml:499` `height: 40` |
| `Main.toast.width` | 48 | `Main.qml:498` `width: toastText.implicitWidth + 48` |
| `Main.viewToggle.rightMargin` | 48 | `Main.qml:233` `anchors.rightMargin: 48` |
| `Main.viewToggle.size` | 39 | `Main.qml:230` `size: 39` |
| `Main.viewToggle.y` | 30 | `Main.qml:231` `y: 30` |
| `Main.window.grip` | 6 | `Main.qml:622` `readonly property int grip: 6` |
| `Main.window.height` | 1024 | `Main.qml:11` `height: Math.min(1024, Screen.desktopAvailableHeight * 0.9)` |
| `Main.window.minimumHeight` | 600 | `Main.qml:13` `minimumHeight: 600` |
| `Main.window.minimumWidth` | 900 | `Main.qml:12` `minimumWidth: 900` |
| `Main.window.width` | 1440 | `Main.qml:10` `width: Math.min(1440, Screen.desktopAvailableWidth * 0.9)` |

## MenuEntry

| Key | Default | Where |
|---|---|---|
| `MenuEntry.iconSize` | 24 | `MenuEntry.qml:28` `width: 24; height: width` |
| `MenuEntry.item.Item.implicitHeight` | 44 | `MenuEntry.qml:20` `implicitHeight: 44` |
| `MenuEntry.item.Item.implicitWidth` | 28 | `MenuEntry.qml:19` `implicitWidth: row.implicitWidth + (item.subMenu ? 28 : 0)` |
| `MenuEntry.item.Rectangle.leftMargin` | 6 | `MenuEntry.qml:58` `anchors.leftMargin: 6` |
| `MenuEntry.item.Rectangle.rightMargin` | 6 | `MenuEntry.qml:59` `anchors.rightMargin: 6` |
| `MenuEntry.item.implicitHeight` | 44 | `MenuEntry.qml:12` `implicitHeight: 44` |
| `MenuEntry.item.leftPadding` | 16 | `MenuEntry.qml:13` `leftPadding: 16` |
| `MenuEntry.item.rightPadding` | 16 | `MenuEntry.qml:14` `rightPadding: 16` |
| `MenuEntry.row.spacing` | 12 | `MenuEntry.qml:24` `spacing: 12` |
| `MenuEntry.subMenuArrowRoom` | 28 | `MenuEntry.qml:38` `- (item.subMenu ? 28 : 0))` |

## MetadataPopup

| Key | Default | Where |
|---|---|---|
| `MetadataPopup.closePill.width` | 4 | `MetadataPopup.qml:144` `width: parent.width - 4` |
| `MetadataPopup.closePill.x` | 2 | `MetadataPopup.qml:143` `x: 2` |
| `MetadataPopup.column.Item.height` | 10 | `MetadataPopup.qml:140` `Item { width: 1; height: 10 }` |
| `MetadataPopup.column.Item.height_2` | 2 | `MetadataPopup.qml:164` `Item { width: 1; height: 2 }` |
| `MetadataPopup.column.Text.bottomPadding` | 4 | `MetadataPopup.qml:65` `bottomPadding: 4` |
| `MetadataPopup.column.Text.topPadding` | 14 | `MetadataPopup.qml:64` `topPadding: 14` |
| `MetadataPopup.column.Text.width` | 40 | `MetadataPopup.qml:63` `width: parent.width - 40` |
| `MetadataPopup.column.Text.x` | 20 | `MetadataPopup.qml:62` `x: 20` |
| `MetadataPopup.entry.Text.fontSize` | 14 | `MetadataPopup.qml:118` `font.pixelSize: 14` |
| `MetadataPopup.entry.Text.width` | 120 | `MetadataPopup.qml:114` `width: 120` |
| `MetadataPopup.entry.TextEdit.fontSize` | 14 | `MetadataPopup.qml:126` `font.pixelSize: 14` |
| `MetadataPopup.entry.TextEdit.width` | 132 | `MetadataPopup.qml:122` `width: entry.width - 132` |
| `MetadataPopup.entry.spacing` | 12 | `MetadataPopup.qml:111` `spacing: 12` |
| `MetadataPopup.footerRoom` | 58 | `MetadataPopup.qml:76` `height: Math.min(contentHeight, (root.parent ? root.parent.height - 12` |
| `MetadataPopup.headerRoom` | 46 | `MetadataPopup.qml:76` `height: Math.min(contentHeight, (root.parent ? root.parent.height - 12` |
| `MetadataPopup.maxHeight` | 600 | `MetadataPopup.qml:24` `height: Math.min(implicitHeight, parent ? parent.height - 120 : 600)`<br>`MetadataPopup.qml:76` `height: Math.min(contentHeight, (root.parent ? root.parent.height - 12` |
| `MetadataPopup.section.Text.bottomPadding` | 2 | `MetadataPopup.qml:102` `bottomPadding: 2` |
| `MetadataPopup.section.spacing` | 4 | `MetadataPopup.qml:95` `spacing: 4` |
| `MetadataPopup.section.topPadding` | 12 | `MetadataPopup.qml:94` `topPadding: 12` |
| `MetadataPopup.sectionsColumn.bottomPadding` | 8 | `MetadataPopup.qml:86` `bottomPadding: 8` |
| `MetadataPopup.sectionsColumn.width` | 40 | `MetadataPopup.qml:85` `width: flick.width - 40` |
| `MetadataPopup.sectionsColumn.x` | 20 | `MetadataPopup.qml:84` `x: 20` |
| `MetadataPopup.titleBar.Text.width` | 32 | `MetadataPopup.qml:51` `width: parent.width - 32` |
| `MetadataPopup.width` | 560 | `MetadataPopup.qml:23` `width: Math.min(560, parent ? parent.width - 80 : 560)`<br>`MetadataPopup.qml:23` `width: Math.min(560, parent ? parent.width - 80 : 560)` |
| `MetadataPopup.windowMargin` | 80 | `MetadataPopup.qml:23` `width: Math.min(560, parent ? parent.width - 80 : 560)` |
| `MetadataPopup.windowMarginV` | 120 | `MetadataPopup.qml:24` `height: Math.min(implicitHeight, parent ? parent.height - 120 : 600)`<br>`MetadataPopup.qml:76` `height: Math.min(contentHeight, (root.parent ? root.parent.height - 12` |

## NamePopup

| Key | Default | Where |
|---|---|---|
| `NamePopup.Item.height` | 20 | `NamePopup.qml:69` `Item { width: 1; height: 20 }` |
| `NamePopup.Item.height_2` | 2 | `NamePopup.qml:151` `Item { width: 1; height: 2 }` |
| `NamePopup.Row.spacing` | 2 | `NamePopup.qml:110` `spacing: 2` |
| `NamePopup.Row.width` | 4 | `NamePopup.qml:109` `width: parent.width - 4` |
| `NamePopup.Row.x` | 2 | `NamePopup.qml:108` `x: 2` |
| `NamePopup.field.Rectangle.borderWidth` | 2 | `NamePopup.qml:88` `border.width: root.problem && field.text.trim() ? 2 : 0` |
| `NamePopup.field.leftPadding` | 20 | `NamePopup.qml:76` `leftPadding: 20` |
| `NamePopup.field.rightPadding` | 20 | `NamePopup.qml:77` `rightPadding: 20` |
| `NamePopup.field.width` | 40 | `NamePopup.qml:74` `width: parent.width - 40` |
| `NamePopup.field.x` | 20 | `NamePopup.qml:73` `x: 20` |
| `NamePopup.pill.width` | 2 | `NamePopup.qml:117` `width: (parent.width - 2) / 2` |
| `NamePopup.whyTheNameCanTBeUsed.fontSize` | 14 | `NamePopup.qml:103` `font.pixelSize: 14` |
| `NamePopup.whyTheNameCanTBeUsed.height` | 30 | `NamePopup.qml:98` `height: 30` |
| `NamePopup.whyTheNameCanTBeUsed.width` | 60 | `NamePopup.qml:97` `width: parent.width - 60` |
| `NamePopup.whyTheNameCanTBeUsed.x` | 30 | `NamePopup.qml:96` `x: 30` |
| `NamePopup.width` | 420 | `NamePopup.qml:35` `width: 420` |

## OptionCheckBox

| Key | Default | Where |
|---|---|---|
| `OptionCheckBox.Image.width` | 24 | `OptionCheckBox.qml:25` `width: 24; height: width` |
| `OptionCheckBox.Rectangle.borderWidth` | 2 | `OptionCheckBox.qml:20` `border.width: root.checked ? 0 : 2` |
| `OptionCheckBox.Rectangle.height` | 18 | `OptionCheckBox.qml:17` `height: 18` |
| `OptionCheckBox.Rectangle.width` | 18 | `OptionCheckBox.qml:16` `width: 18` |
| `OptionCheckBox.height` | 48 | `OptionCheckBox.qml:12` `height: 48` |
| `OptionCheckBox.hoverStateLayer.height` | 40 | `OptionCheckBox.qml:33` `width: 40; height: 40; radius: 20` |
| `OptionCheckBox.hoverStateLayer.radius` | 20 | `OptionCheckBox.qml:33` `width: 40; height: 40; radius: 20` |
| `OptionCheckBox.hoverStateLayer.width` | 40 | `OptionCheckBox.qml:33` `width: 40; height: 40; radius: 20` |
| `OptionCheckBox.width` | 48 | `OptionCheckBox.qml:11` `width: 48` |

## OptionSlider

| Key | Default | Where |
|---|---|---|
| `OptionSlider.Item.height` | 16 | `OptionSlider.qml:24` `height: 16` |
| `OptionSlider.Rectangle.height` | 44 | `OptionSlider.qml:58` `height: 44` |
| `OptionSlider.Rectangle.radius` | 2 | `OptionSlider.qml:59` `radius: 2` |
| `OptionSlider.Rectangle.width` | 2 | `OptionSlider.qml:57` `width: root.pressed ? 2 : 4` |
| `OptionSlider.Rectangle.width2` | 4 | `OptionSlider.qml:57` `width: root.pressed ? 2 : 4` |
| `OptionSlider.Rectangle.x` | 4 | `OptionSlider.qml:55` `x: root.leftPadding + root.handleX + (4 - width) / 2` |
| `OptionSlider.activeTrack.bottomLeftRadius` | 16 | `OptionSlider.qml:31` `topLeftRadius: 16; bottomLeftRadius: 16` |
| `OptionSlider.activeTrack.bottomRightRadius` | 2 | `OptionSlider.qml:32` `topRightRadius: 2; bottomRightRadius: 2` |
| `OptionSlider.activeTrack.topLeftRadius` | 16 | `OptionSlider.qml:31` `topLeftRadius: 16; bottomLeftRadius: 16` |
| `OptionSlider.activeTrack.topRightRadius` | 2 | `OptionSlider.qml:32` `topRightRadius: 2; bottomRightRadius: 2` |
| `OptionSlider.activeTrack.width` | 6 | `OptionSlider.qml:27` `width: Math.max(0, root.handleX - 6)` |
| `OptionSlider.implicitHeight` | 44 | `OptionSlider.qml:15` `implicitHeight: 44` |
| `OptionSlider.implicitWidth` | 344 | `OptionSlider.qml:14` `implicitWidth: 344`<br>`PluginUi.qml:199` `width: Math.min(root.width, 344)` |
| `OptionSlider.inactiveTrack.bottomLeftRadius` | 2 | `OptionSlider.qml:40` `topLeftRadius: 2; bottomLeftRadius: 2` |
| `OptionSlider.inactiveTrack.bottomRightRadius` | 16 | `OptionSlider.qml:41` `topRightRadius: 16; bottomRightRadius: 16` |
| `OptionSlider.inactiveTrack.topLeftRadius` | 2 | `OptionSlider.qml:40` `topLeftRadius: 2; bottomLeftRadius: 2` |
| `OptionSlider.inactiveTrack.topRightRadius` | 16 | `OptionSlider.qml:41` `topRightRadius: 16; bottomRightRadius: 16` |
| `OptionSlider.inactiveTrack.x` | 6 | `OptionSlider.qml:35` `x: root.handleX + root.handle.width + 6` |
| `OptionSlider.stopIndicator.height` | 4 | `OptionSlider.qml:48` `width: 4; height: 4; radius: 2` |
| `OptionSlider.stopIndicator.radius` | 2 | `OptionSlider.qml:48` `width: 4; height: 4; radius: 2` |
| `OptionSlider.stopIndicator.rightMargin` | 4 | `OptionSlider.qml:46` `anchors.rightMargin: 4` |
| `OptionSlider.stopIndicator.width` | 4 | `OptionSlider.qml:48` `width: 4; height: 4; radius: 2` |

## OptionsAudio

| Key | Default | Where |
|---|---|---|
| `OptionsAudio.Item.height` | 28 | `OptionsAudio.qml:89` `height: 28` |
| `OptionsAudio.Item.x` | -8 | `OptionsAudio.qml:86` `x: -8` |
| `OptionsAudio.Item.y` | -22 | `OptionsAudio.qml:87` `y: -22` |
| `OptionsAudio.Rectangle.height` | 1 | `OptionsAudio.qml:104` `height: 1` |
| `OptionsAudio.Rectangle.leftMargin` | 6 | `OptionsAudio.qml:100` `anchors.leftMargin: 6` |
| `OptionsAudio.Rectangle.rightMargin` | 6 | `OptionsAudio.qml:102` `anchors.rightMargin: 6` |
| `OptionsAudio.Value.x` | 20 | `OptionsAudio.qml:59` `x: maxSlider.width + 20`<br>`OptionsAudio.qml:131` `x: fadeSlider.x + fadeSlider.width + 20` |
| `OptionsAudio.Value.y` | 6 | `OptionsAudio.qml:150` `y: rgBox.height + 6` |
| `OptionsAudio.band.Item.height` | 64 | `OptionsAudio.qml:228` `height: parent.height - 64` |
| `OptionsAudio.band.Item.width` | 44 | `OptionsAudio.qml:227` `width: 44` |
| `OptionsAudio.band.Item.y` | 32 | `OptionsAudio.qml:225` `y: 32` |
| `OptionsAudio.checkboxGap` | 15 | `OptionsAudio.qml:71` `x: Math.max(238, crossfadeRow.labelRight + 15) - 551`<br>`OptionsAudio.qml:179` `x: Math.max(238, equalizerRow.labelRight + 15) - 551` |
| `OptionsAudio.checkboxX` | 238 | `OptionsAudio.qml:71` `x: Math.max(238, crossfadeRow.labelRight + 15) - 551`<br>`OptionsAudio.qml:179` `x: Math.max(238, equalizerRow.labelRight + 15) - 551` |
| `OptionsAudio.contentHeight` | 48 | `OptionsAudio.qml:14` `contentHeight: eqBands.y + eqBands.height + 48` |
| `OptionsAudio.crossfadeLengthLabelX` | 128 | `OptionsAudio.qml:80` `labelX: 128` |
| `OptionsAudio.eqBands.gap` | 41 | `OptionsAudio.qml:201` `y: root.rowY(5) + 41` |
| `OptionsAudio.eqBands.height` | 240 | `OptionsAudio.qml:203` `height: 240` |
| `OptionsAudio.fadeSlider.width` | 354 | `OptionsAudio.qml:121` `width: 354` |
| `OptionsAudio.fadeSlider.x` | -8 | `OptionsAudio.qml:119` `x: -8` |
| `OptionsAudio.fadeSlider.y` | 14 | `OptionsAudio.qml:120` `y: 14` |

## OptionsCredits

| Key | Default | Where |
|---|---|---|
| `OptionsCredits.Heading.height` | 72 | `OptionsCredits.qml:21` `height: 72`<br>`OptionsCredits.qml:64` `- 2 * 72 - 6 * 40` |
| `OptionsCredits.Line.lineHeight` | 40 | `OptionsCredits.qml:30` `lineHeight: 40`<br>`OptionsCredits.qml:64` `- 2 * 72 - 6 * 40` |
| `OptionsCredits.column.Item.height` | 24 | `OptionsCredits.qml:77` `Item { width: 1; height: 24 }` |
| `OptionsCredits.column.Text.bottomPadding` | 24 | `OptionsCredits.qml:85` `bottomPadding: 24` |
| `OptionsCredits.column.topPadding` | 80 | `OptionsCredits.qml:50` `topPadding: 80` |
| `OptionsCredits.flick.rightMargin` | 40 | `OptionsCredits.qml:42` `anchors.rightMargin: 40` |
| `OptionsCredits.githubImageMinSize` | 96 | `OptionsCredits.qml:102` `readonly property real side: Math.max(96, Math.min(221,` |
| `OptionsCredits.githubImageSize` | 221 | `OptionsCredits.qml:102` `readonly property real side: Math.max(96, Math.min(221,` |
| `OptionsCredits.githubPanel.Text.lineHeight` | 20 | `OptionsCredits.qml:119` `lineHeight: 20` |
| `OptionsCredits.githubPanel.spacing` | 16 | `OptionsCredits.qml:97` `spacing: 16` |
| `OptionsCredits.githubPanel.width` | 280 | `OptionsCredits.qml:96` `width: 280` |
| `OptionsCredits.githubPanel.y` | 46 | `OptionsCredits.qml:95` `y: 46` |
| `OptionsCredits.githubRoomBelowImage` | 220 | `OptionsCredits.qml:103` `root.height - githubPanel.y - 220))` |
| `OptionsCredits.luaLogo.gap` | 2 | `OptionsCredits.qml:155` `x: githubPanel.x + (githubPanel.width - githubImage.side) / 2 - 2 - si` |
| `OptionsCredits.luaLogo.scale` | 0.593 | `OptionsCredits.qml:154` `readonly property real side: githubImage.side * 0.593` |
| `OptionsCredits.openRepository.Text.fontSize` | 32 | `OptionsCredits.qml:135` `font.pixelSize: 32` |
| `OptionsCredits.openRepository.Text.minimumPixelSize` | 20 | `OptionsCredits.qml:137` `minimumPixelSize: 20` |
| `OptionsCredits.openRepository.Text.padding` | 32 | `OptionsCredits.qml:130` `width: Math.min(implicitWidth, parent.width - 32)` |
| `OptionsCredits.openRepository.height` | 67 | `OptionsCredits.qml:124` `height: 67` |
| `OptionsCredits.push.bottomRoom` | 40 | `OptionsCredits.qml:65` `- 5 * 28 - 40)` |
| `OptionsCredits.push.minHeight` | 48 | `OptionsCredits.qml:63` `height: Math.max(48, flick.height - column.topPadding` |
| `OptionsCredits.signatureText.bottomMargin` | 18 | `OptionsCredits.qml:175` `anchors.bottomMargin: 18` |
| `OptionsCredits.thanksLineHeight` | 28 | `OptionsCredits.qml:65` `- 5 * 28 - 40)`<br>`OptionsCredits.qml:74` `lineHeight: 28` |

## OptionsFiles

| Key | Default | Where |
|---|---|---|
| `OptionsFiles.SectionHeading.centerY` | 32 | `OptionsFiles.qml:16` `property real centerY: 32` |
| `OptionsFiles.SectionHeading.height` | 64 | `OptionsFiles.qml:18` `height: 64` |
| `OptionsFiles.column.SectionHeading.centerY` | 22 | `OptionsFiles.qml:95` `SectionHeading { text: qsTr("default folders"); height: 69; centerY: 2` |
| `OptionsFiles.column.SectionHeading.height` | 69 | `OptionsFiles.qml:95` `SectionHeading { text: qsTr("default folders"); height: 69; centerY: 2` |
| `OptionsFiles.column.spacing` | 12 | `OptionsFiles.qml:93` `spacing: 12` |
| `OptionsFiles.column.topPadding` | 20 | `OptionsFiles.qml:92` `topPadding: 20` |
| `OptionsFiles.contentHeight` | 40 | `OptionsFiles.qml:11` `contentHeight: column.height + 40` |
| `OptionsFiles.folderRow.IconButton.leftMargin` | 20 | `OptionsFiles.qml:81` `anchors.leftMargin: 20` |
| `OptionsFiles.folderRow.IconButton.size` | 24 | `OptionsFiles.qml:83` `size: 24` |
| `OptionsFiles.folderRow.Text.y` | 14 | `OptionsFiles.qml:50` `y: (folderRow.path ? 14 : 37) - height / 2` |
| `OptionsFiles.folderRow.height` | 64 | `OptionsFiles.qml:41` `height: 64` |
| `OptionsFiles.pathRightRoom` | 90 | `OptionsFiles.qml:61` `width: Math.min(implicitWidth, folderRow.width - x - 90)` |
| `OptionsFiles.pathText.y` | 50 | `OptionsFiles.qml:60` `y: (folderRow.name ? 50 : 37) - height / 2` |
| `OptionsFiles.rowCenterY` | 37 | `OptionsFiles.qml:50` `y: (folderRow.path ? 14 : 37) - height / 2`<br>`OptionsFiles.qml:60` `y: (folderRow.name ? 50 : 37) - height / 2`<br>`OptionsFiles.qml:82` `y: 37 - height / 2` |
| `OptionsFiles.textX` | 135 | `OptionsFiles.qml:49` `x: 135`<br>`OptionsFiles.qml:59` `x: 135` |

## OptionsHotkeys

| Key | Default | Where |
|---|---|---|
| `OptionsHotkeys.Text.y` | 36 | `OptionsHotkeys.qml:41` `y: 36` |
| `OptionsHotkeys.column.Item.height` | 8 | `OptionsHotkeys.qml:145` `Item { width: 1; height: 8 }` |
| `OptionsHotkeys.column.bottomPadding` | 32 | `OptionsHotkeys.qml:60` `bottomPadding: 32` |
| `OptionsHotkeys.column.spacing` | 25 | `OptionsHotkeys.qml:59` `spacing: 25` |
| `OptionsHotkeys.flick.topMargin` | 72 | `OptionsHotkeys.qml:51` `anchors.topMargin: 72` |
| `OptionsHotkeys.linkMouse.margins` | -6 | `OptionsHotkeys.qml:32` `anchors.margins: -6` |
| `OptionsHotkeys.pill.Text.leftPadding` | 20 | `OptionsHotkeys.qml:83` `leftPadding: 20` |
| `OptionsHotkeys.pill.Text.rightPadding` | 20 | `OptionsHotkeys.qml:84` `rightPadding: 20` |
| `OptionsHotkeys.pill.opacity` | 0.9 | `OptionsHotkeys.qml:78` `opacity: pillMouse.containsMouse && !row.recording ? 0.9 : 1.0` |
| `OptionsHotkeys.row.Row.spacing` | 20 | `OptionsHotkeys.qml:130` `spacing: 20` |
| `OptionsHotkeys.row.Row.x` | 24 | `OptionsHotkeys.qml:128` `x: pill.width + 24` |

## OptionsPage

| Key | Default | Where |
|---|---|---|
| `OptionsPage.closeToTray.x` | -15 | `OptionsPage.qml:127` `x: -15`<br>`OptionsUpdates.qml:16` `x: -15` |
| `OptionsPage.tabBar.Rectangle.duration` | 160 ms | `OptionsPage.qml:55` `Behavior on x { NumberAnimation { duration: 160; easing.type: Easing.O` |
| `OptionsPage.tabBar.dotMargin` | 6 | `OptionsPage.qml:78` `anchors.leftMargin: 6` |
| `OptionsPage.tabBar.dotSize` | 8 | `OptionsPage.qml:81` `width: 8` |
| `OptionsPage.tabBar.height` | 60 | `OptionsPage.qml:43` `height: 60` |
| `OptionsPage.tabBar.width` | 72 | `OptionsPage.qml:42` `width: parent.width - 72` |
| `OptionsPage.tabBar.y` | 101 | `OptionsPage.qml:41` `y: 101` |

## OptionsPlugins

| Key | Default | Where |
|---|---|---|
| `OptionsPlugins.bottomRoom` | 40 | `OptionsPlugins.qml:239` `contentHeight: column.height + 40` |
| `OptionsPlugins.button.height` | 40 | `OptionsPlugins.qml:37` `height: 40` |
| `OptionsPlugins.button.padding` | 48 | `OptionsPlugins.qml:36` `width: label.implicitWidth + 48` |
| `OptionsPlugins.buttonSpacing` | 16 | `OptionsPlugins.qml:58` `spacing: 16` |
| `OptionsPlugins.controls.spacing` | 8 | `OptionsPlugins.qml:173` `spacing: 8` |
| `OptionsPlugins.drop.borderWidth` | 3 | `OptionsPlugins.qml:288` `border.width: 3` |
| `OptionsPlugins.drop.margins` | 16 | `OptionsPlugins.qml:283` `anchors.margins: 16` |
| `OptionsPlugins.drop.opacity` | 0.92 | `OptionsPlugins.qml:287` `opacity: 0.92` |
| `OptionsPlugins.drop.radius` | 24 | `OptionsPlugins.qml:285` `radius: 24` |
| `OptionsPlugins.empty.buttonGap` | 24 | `OptionsPlugins.qml:231` `Item { width: 1; height: 24 }` |
| `OptionsPlugins.empty.spacing` | 8 | `OptionsPlugins.qml:216` `spacing: 8` |
| `OptionsPlugins.icon.radius` | 12 | `OptionsPlugins.qml:93` `radius: 12` |
| `OptionsPlugins.icon.size` | 56 | `OptionsPlugins.qml:91` `width: 56` |
| `OptionsPlugins.info.leftMargin` | 20 | `OptionsPlugins.qml:116` `anchors.leftMargin: 20` |
| `OptionsPlugins.info.rightMargin` | 16 | `OptionsPlugins.qml:118` `anchors.rightMargin: 16` |
| `OptionsPlugins.info.spacing` | 2 | `OptionsPlugins.qml:119` `spacing: 2` |
| `OptionsPlugins.settings.topMargin` | 20 | `OptionsPlugins.qml:202` `readonly property real topMargin: 20` |
| `OptionsPlugins.spacing` | 24 | `OptionsPlugins.qml:246` `spacing: 24` |
| `OptionsPlugins.topPadding` | 20 | `OptionsPlugins.qml:245` `topPadding: 20` |

## OptionsThemes

| Key | Default | Where |
|---|---|---|
| `OptionsThemes.bottomRoom` | 40 | `OptionsThemes.qml:14` `contentHeight: column.height + 40` |
| `OptionsThemes.button.height` | 40 | `OptionsThemes.qml:39` `height: 40` |
| `OptionsThemes.button.padding` | 48 | `OptionsThemes.qml:38` `width: label.implicitWidth + 48` |
| `OptionsThemes.buttonSpacing` | 16 | `OptionsThemes.qml:165` `spacing: 16` |
| `OptionsThemes.card.nameGap` | 12 | `OptionsThemes.qml:87` `y: thumb.height + 12` |
| `OptionsThemes.card.textRoom` | 90 | `OptionsThemes.qml:67` `height: thumb.height + 90` |
| `OptionsThemes.card.width` | 256 | `OptionsThemes.qml:66` `width: 256` |
| `OptionsThemes.cardSpacing` | 32 | `OptionsThemes.qml:138` `spacing: 32`<br>`OptionsThemes.qml:150` `spacing: 32` |
| `OptionsThemes.selection.gap` | 6 | `OptionsThemes.qml:71` `anchors.margins: -6`<br>`OptionsThemes.qml:72` `radius: thumb.radius + 6` |
| `OptionsThemes.selection.width` | 3 | `OptionsThemes.qml:74` `border.width: 3` |
| `OptionsThemes.spacing` | 24 | `OptionsThemes.qml:122` `spacing: 24` |
| `OptionsThemes.thumbnail.height` | 160 | `ThemeThumbnail.qml:10` `height: 160` |
| `OptionsThemes.thumbnail.radius` | 6 | `ThemeThumbnail.qml:11` `radius: 6` |
| `OptionsThemes.topPadding` | 20 | `OptionsThemes.qml:121` `topPadding: 20` |

## OptionsUpdates

| Key | Default | Where |
|---|---|---|
| `OptionsUpdates.notes.spacing` | 24 | `OptionsUpdates.qml:26` `spacing: 24` |
| `OptionsUpdates.notes.topMargin` | 16 | `OptionsUpdates.qml:24` `y: row.y + row.height + 16` |

## PlayerBar

| Key | Default | Where |
|---|---|---|
| `PlayerBar.TimeLabel.fontSize` | 14 | `PlayerBar.qml:149` `font.pixelSize: 14` |
| `PlayerBar.controlsGap` | 24 | `PlayerBar.qml:47` `readonly property real controlsGap: 24` |
| `PlayerBar.modeGap` | 12 | `PlayerBar.qml:36` `readonly property real modeGap: 12` |
| `PlayerBar.modeSize` | 24 | `PlayerBar.qml:35` `readonly property real modeSize: 24` |
| `PlayerBar.nowPlaying.subtitleHeight` | 24 | `PlayerBar.qml:93` `height: 24` |
| `PlayerBar.nowPlaying.titleHeight` | 32 | `PlayerBar.qml:82` `height: 32` |
| `PlayerBar.nowPlaying.width` | 481 | `PlayerBar.qml:77` `width: 481` |
| `PlayerBar.nowPlaying.y` | 12 | `PlayerBar.qml:76` `y: 12` |
| `PlayerBar.progress.height` | 10 | `PlayerBar.qml:113` `height: 10` |
| `PlayerBar.progress.hitMargin` | -8 | `PlayerBar.qml:134` `anchors.margins: -8` |
| `PlayerBar.progress.minWidth` | 120 | `PlayerBar.qml:110` `width: Math.max(120,` |
| `PlayerBar.progress.width` | 472 | `PlayerBar.qml:111` `Math.min(472,` |
| `PlayerBar.progress.y` | 79 | `PlayerBar.qml:115` `y: 79` |
| `PlayerBar.rightControls.rightMargin` | 64 | `PlayerBar.qml:195` `anchors.rightMargin: 64` |
| `PlayerBar.rightControls.spacing` | 48 | `PlayerBar.qml:197` `spacing: 48` |
| `PlayerBar.timeGap` | 12 | `PlayerBar.qml:32` `readonly property real timeGap: 12` |
| `PlayerBar.timeWidth` | 56 | `PlayerBar.qml:31` `readonly property real timeWidth: 56` |
| `PlayerBar.transport.spacing` | 34 | `PlayerBar.qml:53` `spacing: 34` |
| `PlayerBar.transport.x` | 55 | `PlayerBar.qml:51` `x: 55` |
| `PlayerBar.volume.sliderWidth` | 120 | `PlayerBar.qml:210` `readonly property real sliderWidth: Math.min(120, room)` |
| `PlayerBar.volume.spacing` | 12 | `PlayerBar.qml:206` `spacing: 12` |
| `PlayerBar.volumePopup.borderWidth` | 1 | `PlayerBar.qml:250` `border.width: 1` |
| `PlayerBar.volumePopup.gap` | 20 | `PlayerBar.qml:239` `y: -height - 20` |
| `PlayerBar.volumePopup.height` | 160 | `PlayerBar.qml:241` `height: 160` |
| `PlayerBar.volumePopup.hideDelay` | 300 | `PlayerBar.qml:299` `interval: 300` |
| `PlayerBar.volumePopup.hitMargin` | -8 | `PlayerBar.qml:279` `anchors.margins: -8` |
| `PlayerBar.volumePopup.padding` | 16 | `PlayerBar.qml:242` `padding: 16` |
| `PlayerBar.volumePopup.width` | 44 | `PlayerBar.qml:240` `width: 44` |
| `PlayerBar.volumeTrack.height` | 10 | `PlayerBar.qml:262` `width: 10`<br>`PlayerBar.qml:311` `height: 10` |
| `PlayerBar.volumeTrack.hitMargin` | -8 | `PlayerBar.qml:328` `anchors.margins: -8` |

## PlaylistGrid

| Key | Default | Where |
|---|---|---|
| `PlaylistGrid.cell.Text.maximumLineCount` | 3 | `PlaylistGrid.qml:87` `maximumLineCount: 3` |
| `PlaylistGrid.theNewPlaylistTile.Image.width` | 64 | `PlaylistGrid.qml:60` `width: 64; height: width` |
| `PlaylistGrid.theNewPlaylistTile.borderWidth` | 2 | `PlaylistGrid.qml:55` `border.width: 2` |

## PlaylistList

| Key | Default | Where |
|---|---|---|
| `PlaylistList.nameText.y` | 71 | `PlaylistList.qml:84` `y: (row.isNew ? 71 : 50.5) - height / 2` |
| `PlaylistList.newPlaylist.Image.width` | 56 | `PlaylistList.qml:74` `width: 56; height: width` |
| `PlaylistList.newPlaylist.borderWidth` | 2 | `PlaylistList.qml:70` `border.width: 2` |

## PlaylistMenu

| Key | Default | Where |
|---|---|---|
| `PlaylistMenu.width` | 300 | `PlaylistMenu.qml:47` `implicitWidth: 300` |

## PlaylistPage

| Key | Default | Where |
|---|---|---|
| `PlaylistPage.buttons.rightMargin` | 14 | `PlaylistPage.qml:532` `anchors.rightMargin: 14` |
| `PlaylistPage.buttonsDivider.height` | 32 | `PlaylistPage.qml:231` `height: 32` |
| `PlaylistPage.buttonsDivider.width` | 1 | `PlaylistPage.qml:230` `width: 1` |
| `PlaylistPage.clickToChange.Image.width` | 48 | `PlaylistPage.qml:115` `width: 48; height: width` |
| `PlaylistPage.clickToChange.duration` | 120 ms | `PlaylistPage.qml:112` `Behavior on opacity { NumberAnimation { duration: 120 } }` |
| `PlaylistPage.clickToChange.opacity` | 0.45 | `PlaylistPage.qml:111` `opacity: coverMouse.containsMouse ? 0.45 : 0` |
| `PlaylistPage.draggedRowOpacity` | 0.4 | `PlaylistPage.qml:414` `opacity: dragging ? 0.4 : 1.0` |
| `PlaylistPage.dropMarker.height` | 3 | `PlaylistPage.qml:369` `height: 3` |
| `PlaylistPage.dropMarker.inset` | 16 | `PlaylistPage.qml:368` `width: list.width - 16` |
| `PlaylistPage.dropMarker.radius` | 1.5 | `PlaylistPage.qml:370` `radius: 1.5` |
| `PlaylistPage.dropMarker.x` | 8 | `PlaylistPage.qml:367` `x: 8` |
| `PlaylistPage.dropMarker.yOffset` | 1.5 | `PlaylistPage.qml:371` `y: root.dropIndex * root.rowHeight - 1.5` |
| `PlaylistPage.handle.width` | 28 | `PlaylistPage.qml:464` `width: 28; height: width` |
| `PlaylistPage.removeButton.rightMargin` | 32 | `PlaylistPage.qml:545` `anchors.rightMargin: 32` |
| `PlaylistPage.removeButton.size` | 28 | `PlaylistPage.qml:547` `size: 28` |
| `PlaylistPage.row.textLeftMargin` | 16 | `PlaylistPage.qml:503` `anchors.leftMargin: 16` |
| `PlaylistPage.thumb.height` | 44 | `PlaylistPage.qml:495` `height: 44` |
| `PlaylistPage.thumb.width` | 44 | `PlaylistPage.qml:494` `width: 44` |
| `PlaylistPage.thumb.x` | 76 | `PlaylistPage.qml:493` `x: 76` |

## PluginPanel

| Key | Default | Where |
|---|---|---|
| `PluginPanel.bottomRoom` | 16 | `PluginPanel.qml:63` `contentHeight: content.height + 16` |
| `PluginPanel.contentTop` | 16 | `PluginPanel.qml:55` `anchors.topMargin: 16` |

## PluginUi

| Key | Default | Where |
|---|---|---|
| `PluginUi.button.height` | 36 | `PluginUi.qml:148` `implicitHeight: 36` |
| `PluginUi.button.padding` | 40 | `PluginUi.qml:147` `implicitWidth: label.implicitWidth + 40` |
| `PluginUi.divider.height` | 1 | `PluginUi.qml:125` `height: 1` |
| `PluginUi.divider.margin` | 4 | `PluginUi.qml:120` `implicitHeight: line.height + 2 * 4` |
| `PluginUi.divider.opacity` | 0.4 | `PluginUi.qml:127` `opacity: 0.4` |
| `PluginUi.field.padding` | 20 | `PluginUi.qml:218` `leftPadding: 20`<br>`PluginUi.qml:219` `rightPadding: 20` |
| `PluginUi.image.size` | 96 | `PluginUi.qml:135` `width: root.prop("width", 96)` |
| `PluginUi.labelGap` | 4 | `PluginUi.qml:195` `spacing: 4`<br>`PluginUi.qml:213` `spacing: 4`<br>`PluginUi.qml:245` `spacing: 4` |
| `PluginUi.list.imageSize` | 40 | `PluginUi.qml:278` `width: visible ? 40 : 0` |
| `PluginUi.list.padding` | 8 | `PluginUi.qml:269` `+ 2 * 8`<br>`PluginUi.qml:275` `x: 8`<br>`PluginUi.qml:288` `anchors.leftMargin: 8 * (cover.visible ? 1.5 : 0)` … |
| `PluginUi.rowSpacing` | 12 | `PluginUi.qml:93` `spacing: root.prop("spacing", 12)` |
| `PluginUi.spacing` | 16 | `PluginUi.qml:82` `spacing: root.prop("spacing", 16)` |
| `PluginUi.toggle.spacing` | 4 | `PluginUi.qml:175` `spacing: 4` |

## QueuePanel

| Key | Default | Where |
|---|---|---|
| `QueuePanel.Row.rightMargin` | 24 | `QueuePanel.qml:59` `anchors.rightMargin: 24` |
| `QueuePanel.Row.spacing` | 18 | `QueuePanel.qml:61` `spacing: 18` |
| `QueuePanel.Text.width` | 48 | `QueuePanel.qml:78` `width: parent.width - 48` |
| `QueuePanel.Text.y` | 120 | `QueuePanel.qml:77` `y: 120` |
| `QueuePanel.art.height` | 44 | `QueuePanel.qml:140` `height: 44` |
| `QueuePanel.art.width` | 44 | `QueuePanel.qml:139` `width: 44` |
| `QueuePanel.art.x` | 8 | `QueuePanel.qml:137` `x: 8` |
| `QueuePanel.duration` | 200 ms | `PluginPanel.qml:23` `Behavior on x { NumberAnimation { duration: 200; easing.type: Easing.O`<br>`QueuePanel.qml:24` `Behavior on x { NumberAnimation { duration: 200; easing.type: Easing.O` |
| `QueuePanel.heading.x` | 24 | `PluginPanel.qml:30` `x: 24`<br>`PluginPanel.qml:60` `anchors.leftMargin: 24`<br>`PluginPanel.qml:61` `anchors.rightMargin: 24` … |
| `QueuePanel.heading.y` | 20 | `PluginPanel.qml:31` `y: 20`<br>`QueuePanel.qml:32` `y: 20` |
| `QueuePanel.linkMouse.margins` | -6 | `QueuePanel.qml:50` `anchors.margins: -6` |
| `QueuePanel.list.bottomMargin` | 8 | `QueuePanel.qml:95` `anchors.bottomMargin: root.bottomInset + 8` |
| `QueuePanel.list.leftMargin` | 10 | `QueuePanel.qml:96` `anchors.leftMargin: 10` |
| `QueuePanel.list.rightMargin` | 10 | `QueuePanel.qml:97` `anchors.rightMargin: 10` |
| `QueuePanel.list.spacing` | 2 | `QueuePanel.qml:99` `spacing: 2` |
| `QueuePanel.list.topMargin` | 12 | `QueuePanel.qml:91` `anchors.topMargin: 12` |
| `QueuePanel.remove.rightMargin` | 8 | `QueuePanel.qml:179` `anchors.rightMargin: 8` |
| `QueuePanel.remove.size` | 20 | `QueuePanel.qml:181` `size: 20` |
| `QueuePanel.row.Column.leftMargin` | 12 | `QueuePanel.qml:146` `anchors.leftMargin: 12` |
| `QueuePanel.row.Column.rightMargin` | 6 | `QueuePanel.qml:148` `anchors.rightMargin: 6` |
| `QueuePanel.row.Text.fontSize` | 13 | `QueuePanel.qml:163` `font.pixelSize: 13` |
| `QueuePanel.row.height` | 60 | `QueuePanel.qml:125` `height: 60` |
| `QueuePanel.width` | 303 | `PluginPanel.qml:16` `width: 303`<br>`QueuePanel.qml:16` `width: 303` |

## SetupPage

| Key | Default | Where |
|---|---|---|
| `SetupPage.Message.lineHeight` | 40 | `SetupPage.qml:78` `lineHeight: 40` |
| `SetupPage.Message.width` | 800 | `SetupPage.qml:75` `800)` |
| `SetupPage.button.height` | 62 | `SetupPage.qml:44` `height: 62`<br>`SetupPage.qml:95` `height: 62` |
| `SetupPage.done.Message.width` | 560 | `SetupPage.qml:209` `Message { text: qsTr("you’re ready to start listening to your music. e` |
| `SetupPage.done.buttonGap` | 33 | `SetupPage.qml:210` `Item { width: 1; height: 33 }` |
| `SetupPage.done.title.fontSize` | 96 | `SetupPage.qml:206` `font.pixelSize: 96` |
| `SetupPage.done.title.height` | 40 | `SetupPage.qml:201` `height: 40` |
| `SetupPage.done.titleGap` | 51 | `SetupPage.qml:208` `Item { width: 1; height: 51 }` |
| `SetupPage.language.spacing` | 18 | `SetupPage.qml:90` `spacing: 18` |
| `SetupPage.question.button.width` | 370 | `SetupPage.qml:94` `width: 370`<br>`SetupPage.qml:162` `readonly property real buttonWidth: Math.min(370,`<br>`SetupPage.qml:213` `width: 370` |
| `SetupPage.question.spacing` | 57 | `SetupPage.qml:149` `spacing: 57` |
| `SetupPage.welcome.button.spacing` | 18 | `SetupPage.qml:136` `Item { width: 1; height: 18 }` |
| `SetupPage.welcome.button.width` | 210 | `SetupPage.qml:100` `width: 210`<br>`SetupPage.qml:131` `width: 210`<br>`SetupPage.qml:139` `width: 210` |
| `SetupPage.welcome.buttonsGap` | 80 | `SetupPage.qml:128` `Item { width: 1; height: 80 }` |
| `SetupPage.welcome.subtitle.lineHeight` | 28 | `SetupPage.qml:127` `Message { text: qsTr("let’s get you started."); lineHeight: 28 }` |
| `SetupPage.welcome.title.fontSize` | 128 | `SetupPage.qml:124` `font.pixelSize: 128` |
| `SetupPage.welcome.title.height` | 70 | `SetupPage.qml:116` `height: 70` |
| `SetupPage.welcome.titleGap` | 71 | `SetupPage.qml:126` `Item { width: 1; height: 71 }` |
| `SetupPage.welcome.verticalCenterOffset` | 54 | `SetupPage.qml:110` `anchors.verticalCenterOffset: 54` |

## TabSwitch

| Key | Default | Where |
|---|---|---|
| `TabSwitch.implicitHeight` | 60 | `TabSwitch.qml:11` `implicitHeight: 60` |
| `TabSwitch.implicitWidth` | 512 | `TabSwitch.qml:10` `implicitWidth: 512` |
| `TabSwitch.selectedHalf.duration` | 160 ms | `TabSwitch.qml:29` `Behavior on x { NumberAnimation { duration: 160; easing.type: Easing.O` |

## TitleBar

| Key | Default | Where |
|---|---|---|
| `TitleBar.Row.rightMargin` | 30 | `TitleBar.qml:69` `anchors.rightMargin: 30` |
| `TitleBar.Row.verticalCenterOffset` | 0.5 | `TitleBar.qml:71` `anchors.verticalCenterOffset: 0.5` |
| `TitleBar.logo.width` | 163 | `TitleBar.qml:41` `width: 163` |
| `TitleBar.stepLabel.x` | 34 | `TitleBar.qml:52` `x: 34` |
| `TitleBar.windowButtonSize` | 24 | `TitleBar.qml:74` `size: 24`<br>`TitleBar.qml:79` `size: 24`<br>`TitleBar.qml:84` `size: 24` |

## TrackButtons

| Key | Default | Where |
|---|---|---|
| `TrackButtons.size` | 28 | `TrackButtons.qml:10` `property int size: 28` |
| `TrackButtons.spacing` | 14 | `TrackButtons.qml:18` `spacing: 14` |
