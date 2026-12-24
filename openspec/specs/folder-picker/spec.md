# folder-picker Specification

## Purpose

提供一个带 PNG 缩略图预览的文件夹选择对话框，让用户在导入前就能确认文件夹里有哪些图片，支持目录导航与确认/取消。

## Requirements

### Requirement: Show folder contents while choosing a folder

When the user opens the import folder picker, the dialog SHALL show the sub-folders and a thumbnail grid of every
`.png` file (extension matched case-insensitively, non-recursive) in the currently browsed folder, plus a count of
PNG files found.

#### Scenario: Folder with PNGs
- **WHEN** the dialog opens on a folder containing 13 readable `.png` files and 2 non-PNG files
- **THEN** the dialog shows 13 thumbnails with their file names, the non-PNG files are not listed, and the count reads 13

#### Scenario: Unreadable PNG in the folder
- **WHEN** the folder contains a `.png` file that cannot be decoded as an image
- **THEN** it is listed but not counted as a readable PNG, the count shows it separately as unreadable, and its tooltip marks it as unreadable

#### Scenario: Empty folder
- **WHEN** the dialog opens on a folder with no `.png` files
- **THEN** the dialog shows an empty thumbnail area and a count of 0, and a folder can still be selected

### Requirement: Navigate folders inside the picker

The dialog SHALL let the user navigate into sub-folders (double-click a folder entry) and back to the parent folder,
updating the path display and the thumbnail grid accordingly.

#### Scenario: Enter a sub-folder
- **WHEN** the user double-clicks a sub-folder entry
- **THEN** the dialog browses that sub-folder and shows its sub-folders and PNG thumbnails

#### Scenario: Go to parent folder
- **WHEN** the user presses the up-level button
- **THEN** the dialog browses the parent folder

### Requirement: Confirm or cancel the folder selection

Confirming the picker SHALL return the currently browsed folder as the folder to import; cancelling SHALL return
nothing and SHALL leave the current sprite list and preview unchanged.

#### Scenario: Confirm current folder
- **WHEN** the user is browsing folder A and confirms
- **THEN** folder A is used for import and its PNGs are loaded as before

#### Scenario: Cancel the picker
- **WHEN** the user cancels the picker after importing sprites earlier
- **THEN** the previously imported sprites and preview remain unchanged

### Requirement: Picker starts at the last import folder

The picker SHALL open at the folder used for the last successful import when that folder still exists.

#### Scenario: Reopen picker after restart
- **WHEN** the user imported from folder A, restarted the app, and opens the picker again
- **THEN** the picker starts browsing folder A
