# Spec Delta

## MODIFIED Requirements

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
