# sprite-import Specification

## Purpose

从用户选择的文件夹导入 PNG 精灵图并确定统一单元格尺寸，为后续网格排布和导出提供一致、可预期的输入。

## Requirements

### Requirement: Import PNG files from a chosen folder

When the user picks a folder, the application SHALL load every `.png` file located directly in that folder
(non-recursive, extension matched case-insensitively) and SHALL ignore all other files.

#### Scenario: Folder with PNGs and other files
- **WHEN** the user chooses a folder containing several `.png` files and other files (e.g. `.txt`, `.jpg`)
- **THEN** all `.png` files are imported and the non-PNG files are ignored

#### Scenario: Uppercase extension
- **WHEN** the folder contains files named with an uppercase extension such as `hero.PNG`
- **THEN** those files are imported as PNG images

#### Scenario: Folder without PNG files
- **WHEN** the user chooses a folder that contains no `.png` files
- **THEN** the application reports that there is nothing to import and leaves the current sprite list unchanged

### Requirement: Deterministic import order

Imported sprites SHALL be ordered by file name in ascending natural order (case-insensitive, digit runs
compared by numeric value, so `frame_2.png` precedes `frame_10.png`), so that repeated imports of the same
folder produce the same initial arrangement.

#### Scenario: Same folder imported twice
- **WHEN** the same folder is imported twice in a row
- **THEN** both imports produce the same sprite order

#### Scenario: Numeric segments compared by value
- **WHEN** the folder contains `frame_2.png`, `frame_10.png` and `frame_1.png`
- **THEN** the imported order is `frame_1.png`, `frame_2.png`, `frame_10.png`

### Requirement: Unified cell determined by the smallest image

The cell size SHALL be the smallest width and smallest height among all imported images. Sprites whose
width or height exceeds the cell size SHALL be center-cropped to the cell; images equal to the cell size
SHALL be used unchanged.

#### Scenario: All images share the same size
- **WHEN** every imported image is 64x64 pixels
- **THEN** the cell size is 64x64 and no image is cropped

#### Scenario: Mixed image sizes
- **WHEN** the imported images include a 64x64 image and a 128x128 image
- **THEN** the cell size is 64x64 and the 128x128 image is center-cropped to 64x64 for layout and export

### Requirement: Unreadable images are skipped with feedback

If a `.png` file cannot be decoded as an image, the application SHALL skip that file, SHALL report which file
failed, and SHALL still import the remaining files.

#### Scenario: One corrupt PNG among good ones
- **WHEN** the folder contains three valid PNGs and one corrupt `.png` file
- **THEN** the three valid images are imported and a message identifies the skipped file

### Requirement: Native folder chooser shows PNG files

Choosing the import folder SHALL use the native Windows file dialog with files visible (no folder-only filter),
filtered to `*.png`, and SHALL provide a "选择文件夹" button that returns the highlighted folder when a folder entry
is selected, or the currently browsed folder otherwise, as the chosen folder. Confirming a selected PNG with the
dialog's open action SHALL import the folder containing that file. Choosing a folder that contains no PNG SHALL
show the existing "no PNG" message while keeping the dialog open so the user can pick another folder, and SHALL
leave the current sprite list unchanged. Cancelling SHALL leave the current sprite list unchanged.

#### Scenario: Select a folder entry
- **WHEN** the user single-clicks a sub-folder entry in the parent folder and presses the "选择文件夹" button
- **THEN** that highlighted folder is used for import and its PNG files are loaded

#### Scenario: Pick the currently browsed folder
- **WHEN** the user navigates into folder A (seeing its PNG files) and presses the "选择文件夹" button
- **THEN** folder A is used for import and its PNG files are loaded

#### Scenario: Select a PNG file
- **WHEN** the user selects `frame_00.png` inside folder A and confirms with the open action
- **THEN** folder A is used for import and its PNG files are loaded

#### Scenario: Folder without PNGs
- **WHEN** the user picks a folder that contains no PNG files
- **THEN** the application shows the "no PNG" message, leaves the current sprite list unchanged, and keeps the
  folder chooser open for another selection

#### Scenario: Cancel
- **WHEN** the user cancels the dialog
- **THEN** the current sprite list and preview remain unchanged
