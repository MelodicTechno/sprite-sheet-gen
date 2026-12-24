# spritesheet-layout Specification

## Purpose

把导入的 sprites 按零 padding 的网格拼成 spritesheet 并在窗口预览，同时允许用户用鼠标拖动重排顺序，松手后自动吸附回网格。

## Requirements

### Requirement: Zero-padding grid layout

The preview SHALL arrange sprites in a grid of uniform cells with no padding and no gaps between sprites, so
the sheet dimensions equal `columns * cell_width` by `rows * cell_height`.

#### Scenario: Sheet dimensions for a full grid
- **WHEN** 6 sprites of 64x64 are laid out with 3 columns
- **THEN** the sheet is 2 rows by 3 columns and measures 192x128 pixels with adjacent sprites touching

#### Scenario: Final row partially filled
- **WHEN** the sprite count is not a multiple of the column count
- **THEN** the last row contains the remaining sprites and occupies the same cell height as other rows

### Requirement: Column count defaults to a near-square grid

The column count SHALL default to `ceil(sqrt(sprite_count))` for the imported set, so the sheet is as close to
square as possible.

#### Scenario: Default columns for 16 sprites
- **WHEN** 16 sprites are imported
- **THEN** the default column count is 4

#### Scenario: Default columns for 10 sprites
- **WHEN** 10 sprites are imported
- **THEN** the default column count is 4 (3 rows)

### Requirement: User-adjustable column count

The main window SHALL provide a column-count control; changing it SHALL re-flow the preview immediately.
The column count MUST be clamped to at least 1 and at most the number of imported sprites.

#### Scenario: User increases columns
- **WHEN** 9 sprites are laid out with 3 columns and the user sets columns to 5
- **THEN** the preview re-flows to 5 columns and 2 rows without changing sprite order

#### Scenario: Out-of-range column value
- **WHEN** the user enters a column count of 0 or a value greater than the sprite count
- **THEN** the value is clamped to 1 or to the sprite count respectively

### Requirement: Preview reflects the current arrangement

The window SHALL display the composed spritesheet for the current sprite order, column count and cell size,
and SHALL show enough of the sheet to inspect every sprite.

#### Scenario: Preview after import
- **WHEN** a folder with 8 valid PNGs is imported
- **THEN** the preview area shows all 8 sprites arranged in the default grid

### Requirement: Drag to reorder with automatic snap back to the grid

The user SHALL be able to drag a sprite with the mouse onto another grid cell to reorder: the dragged sprite
takes the target position and the sprites in between shift accordingly. On mouse release the arrangement MUST
snap back to the grid with no leftover offset; releasing outside any cell MUST leave the order unchanged.

#### Scenario: Drop on another sprite's cell
- **WHEN** the user drags sprite at position 0 and releases it over the cell at position 2
- **THEN** the dragged sprite ends up at position 2, the sprites previously at positions 1 and 2 shift to 0 and 1,
  and the preview shows the reordered grid with no gaps

#### Scenario: Drop outside the grid
- **WHEN** the user starts dragging a sprite and releases the mouse outside any grid cell
- **THEN** the sprite order and the preview remain unchanged

#### Scenario: Cancelled drag
- **WHEN** the user presses Esc during a drag
- **THEN** the drag is cancelled and the sprite order remains unchanged

### Requirement: Undo and redo for arrangement changes

The main window SHALL provide undo and redo for sprite reordering, column-count changes, and importing a new
folder set, reachable from toolbar buttons and keyboard shortcuts (`Ctrl+Z` undo, `Ctrl+Y` / `Ctrl+Shift+Z` redo).
Undoing an import SHALL restore the previously imported sprites, their column count and the export availability;
the first import (when there were no sprites before) leaves nothing to undo.

#### Scenario: Undo a reorder
- **WHEN** the user reorders sprites and then triggers undo
- **THEN** the sprite order and preview return to the state before that reorder, and redo restores the reorder

#### Scenario: Undo a column change
- **WHEN** the user changes the column count from 4 to 2 and then triggers undo
- **THEN** the column count returns to 4 and the preview re-flows accordingly

#### Scenario: History cleared on import
- **WHEN** the application has no sprites loaded and the user imports a folder for the first time
- **THEN** undo and redo are unavailable until an arrangement change happens

#### Scenario: Undo an import
- **WHEN** sprites are already loaded and the user imports another folder
- **THEN** undo returns to the previously imported sprites and column count, and redo returns to the newly
  imported set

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
