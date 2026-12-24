# Spec Delta

## MODIFIED Requirements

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
