# Spec Delta

## ADDED Requirements

### Requirement: Native folder chooser shows PNG files

Choosing the import folder SHALL use the native Windows file dialog with files visible (no folder-only filter),
filtered to `*.png`, with its confirmation button labelled "选择文件夹". Confirming a selected folder SHALL import
that folder; confirming a selected PNG SHALL import the folder containing that file. Cancelling SHALL leave the
current sprite list unchanged.

#### Scenario: Select a folder entry
- **WHEN** the user single-clicks a folder in the dialog and presses "选择文件夹"
- **THEN** that folder's PNG files are imported

#### Scenario: Select a PNG file
- **WHEN** the user selects `frame_00.png` inside folder A and presses "选择文件夹"
- **THEN** folder A is used for import and its PNG files are loaded

#### Scenario: Cancel
- **WHEN** the user cancels the dialog
- **THEN** the current sprite list and preview remain unchanged
