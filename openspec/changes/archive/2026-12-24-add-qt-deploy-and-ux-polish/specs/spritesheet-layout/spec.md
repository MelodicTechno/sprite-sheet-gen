# Spec Delta

## ADDED Requirements

### Requirement: Undo and redo for arrangement changes

The main window SHALL provide undo and redo for sprite reordering and column-count changes, reachable from
toolbar buttons and keyboard shortcuts (`Ctrl+Z` undo, `Ctrl+Y` / `Ctrl+Shift+Z` redo). A new import SHALL
clear the history.

#### Scenario: Undo a reorder
- **WHEN** the user reorders sprites and then triggers undo
- **THEN** the sprite order and preview return to the state before that reorder, and redo restores the reorder

#### Scenario: Undo a column change
- **WHEN** the user changes the column count from 4 to 2 and then triggers undo
- **THEN** the column count returns to 4 and the preview re-flows accordingly

#### Scenario: History cleared on import
- **WHEN** the user imports a new folder
- **THEN** undo and redo become unavailable until another arrangement change happens

### Requirement: Sheet information display

The window SHALL display the current frame count and composed sheet size in pixels, and SHALL update it when
sprites, columns, order, undo or redo change.

#### Scenario: Info after import
- **WHEN** 6 sprites of 64x64 are imported with the default 3 columns
- **THEN** the window shows 6 frames and a sheet size of 192x128

#### Scenario: Info after column change
- **WHEN** the column count changes to 2 for those sprites
- **THEN** the displayed sheet size becomes 128x192

### Requirement: Preview zoom control

The main window SHALL provide a zoom control with "fit to window" (default, never scaling above 100%), 50%,
100% and 200%. Zooming SHALL change only the display; drag reordering SHALL keep working at every zoom level.

#### Scenario: Fit mode for a large sheet
- **WHEN** the sheet is larger than the viewport and zoom is "fit to window"
- **THEN** the sheet is scaled down so the whole sheet is visible without scrolling

#### Scenario: Drag at 200% zoom
- **WHEN** zoom is 200% and the user drags sprite 0 onto the second cell
- **THEN** the reorder is applied to the same sprite indices as at 100% zoom

### Requirement: Last used folder is remembered

The import and export dialogs SHALL default to the folder used the last time for the same purpose, persisted
across application restarts.

#### Scenario: Reopen import dialog
- **WHEN** the user imported from folder A, restarted the application, and opens the import dialog again
- **THEN** the dialog starts in folder A
