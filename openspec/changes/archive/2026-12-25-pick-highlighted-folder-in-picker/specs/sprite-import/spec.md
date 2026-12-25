# Spec Delta

## MODIFIED Requirements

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
