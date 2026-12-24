# Spec Delta

## ADDED Requirements

### Requirement: Release zip packaging

The build SHALL provide a packaging target for the Qt presets that produces a zip containing the built
executable together with all deployed runtime dependencies (Qt DLLs, platform plugin, MinGW runtime), laid out
so that extracting the zip yields a directly runnable application.

#### Scenario: Produce a release zip
- **WHEN** the user builds the `qt-release` preset and runs the `package` target
- **THEN** `build/qt-release/dist/sprite-sheet-gen-<version>-win64.zip` exists and contains a
  `sprite-sheet-gen/` folder with `sprite-sheet-gen.exe`, the Qt DLLs, `platforms/qwindows.dll` and the MinGW runtime DLLs

#### Scenario: Run from the extracted zip
- **WHEN** the zip is extracted to any folder and `sprite-sheet-gen/sprite-sheet-gen.exe` is launched without Qt
  or MinGW on `PATH`
- **THEN** the application window starts without missing-DLL or missing-platform-plugin errors
