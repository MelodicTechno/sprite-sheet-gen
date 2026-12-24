# spritesheet-export Specification

## Purpose

把当前预览中的排布导出为只含 spritesheet 图像的 PNG 文件，让用户指定保存文件夹与文件名并避免误覆盖已有文件。

## Requirements

### Requirement: Export dialog asks for folder and file name

Pressing the export button SHALL open a dialog that lets the user pick the destination folder and edit the file
name, pre-filled with `spritesheet.png`.

#### Scenario: Default file name offered
- **WHEN** the user opens the export dialog
- **THEN** the file name field is pre-filled with `spritesheet.png` and the user can change it before confirming

#### Scenario: Confirming folder and name
- **WHEN** the user picks a folder, enters `heroes.png` and confirms
- **THEN** the sheet is written to `<chosen folder>/heroes.png`

### Requirement: Exported PNG matches the preview exactly

The written PNG SHALL contain the same sprite order, column count, cell size and zero-padding layout shown in the
preview, and no other content.

#### Scenario: Exported file equals the composed sheet
- **WHEN** the preview shows 6 sprites of 64x64 in 3 columns and the user exports to `spritesheet.png`
- **THEN** the written file is a 192x128 PNG whose cell content matches the current preview order

### Requirement: Overwrite confirmation for an existing file

If a file with the chosen name already exists in the destination folder, the application SHALL ask for
confirmation before overwriting; declining SHALL write nothing.

#### Scenario: Existing file, user confirms overwrite
- **WHEN** `spritesheet.png` already exists in the chosen folder and the user confirms overwriting
- **THEN** the existing file is replaced with the current sheet

#### Scenario: Existing file, user declines
- **WHEN** the target file already exists and the user declines overwriting
- **THEN** the existing file is left untouched and no export occurs

### Requirement: Export requires imported sprites

The export action SHALL be unavailable when no sprites have been imported, so an empty sheet is never written.

#### Scenario: No sprites imported
- **WHEN** the application starts with no sprites imported
- **THEN** the export button is disabled and no export dialog can be opened

### Requirement: Export failures are reported

If writing the PNG fails, the application SHALL report the failure and SHALL NOT leave a partially written file
at the target path.

#### Scenario: Unwritable destination
- **WHEN** the chosen folder is not writable and the user confirms the export
- **THEN** an error message names the failure and no partial `spritesheet.png` remains in that folder
