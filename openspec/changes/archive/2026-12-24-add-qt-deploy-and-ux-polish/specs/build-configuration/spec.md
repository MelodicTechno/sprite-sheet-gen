# Spec Delta

## MODIFIED Requirements

### Requirement: Runnable from the build output

The `qt-*` presets SHALL deploy the required Qt runtime libraries and platform plugin next to the built
executable during the build, so the executable can be launched directly from the build output directory
without requiring Qt's `bin` directory on the user's `PATH`. The project run script SHALL remain usable.

#### Scenario: Run via project script
- **WHEN** a user runs the project's run script for a configured preset on a machine where Qt is installed
  at the resolved Qt root
- **THEN** the executable starts successfully because the Qt runtime library directory is available on its search path

#### Scenario: Launch executable directly
- **WHEN** a user runs `build/<qt-preset>/sprite-sheet-gen.exe` directly from a shell whose `PATH` does not
  contain Qt's `bin` directory
- **THEN** the application starts successfully because the Qt libraries and platform plugin are deployed next
  to the executable
