# build-configuration Specification

## Purpose

定义项目如何被配置与构建：可用的工具链 preset、第三方依赖（Qt 6）的定位与链接方式，以及可执行目标的形态，使不同机器上的构建结果可预期、可诊断。

## Requirements

### Requirement: Qt 6 as declared dependency

The build SHALL require Qt 6 with the Core, Gui and Widgets modules and SHALL link all three to the
`sprite-sheet-gen` executable target. Configuration MUST fail with an actionable message when Qt 6 or
any of those modules cannot be found.

#### Scenario: Qt 6 present
- **WHEN** CMake configures with a valid Qt 6 root containing Core, Gui and Widgets
- **THEN** configuration succeeds and the `sprite-sheet-gen` target links against Qt6 Core, Gui and Widgets

#### Scenario: Qt 6 missing
- **WHEN** CMake configures with a Qt root that is absent or lacks one of the required modules
- **THEN** configuration fails, and the error identifies that Qt 6 (Core/Gui/Widgets) could not be found

### Requirement: Configurable Qt root location

The Qt installation root SHALL be overridable without editing project files, through a CMake cache
variable or environment variable, and SHALL default to the machine's installed Qt 6.10.2 mingw_64 root
(`E:/qt/6.10.2/mingw_64`).

#### Scenario: Default root used
- **WHEN** configuring with no Qt root override provided
- **THEN** CMake looks for Qt 6 under the default installed Qt mingw_64 root

#### Scenario: Override root
- **WHEN** configuring with the Qt root override pointed at another Qt 6 installation
- **THEN** CMake resolves Qt 6 from that location instead of the default root

### Requirement: Qt-capable toolchain presets

The project SHALL provide configure and build presets that use Qt's bundled MinGW toolchain so that the
produced binary is ABI-compatible with the installed Qt mingw_64 build; these presets SHALL remain
usable for the vcpkg toolchain with the `x64-mingw-dynamic` triplet.

#### Scenario: Qt preset configures and builds
- **WHEN** a user runs the Qt configure preset followed by its build preset on a machine with the
  installed Qt MinGW toolchain
- **THEN** configuration and build complete and produce the `sprite-sheet-gen` executable

#### Scenario: Existing Clang presets preserved
- **WHEN** a user lists available presets
- **THEN** the pre-existing Clang `debug` and `release` presets are still present and usable

### Requirement: Windows GUI executable form

The `sprite-sheet-gen` executable SHALL be built as a Windows GUI-subsystem application so that launching
it does not open a console window.

#### Scenario: Launch without console window
- **WHEN** the built executable is started on Windows
- **THEN** no console window is created for it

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

### Requirement: Continuous integration on GitHub Actions

The repository SHALL provide a GitHub Actions workflow running on a Windows runner that installs Qt 6 (MinGW) and
builds the Qt release preset, runs the packaging target, and uploads the resulting `sprite-sheet-gen-*-win64.zip`
as a build artifact. The workflow SHALL also verify that the Clang (no-Qt) `debug` preset still builds.

#### Scenario: Push or pull request
- **WHEN** a commit is pushed to `main` or a pull request is opened
- **THEN** the workflow runs the Qt release build + package job and the Clang debug job, and the release zip is
  available as a downloadable artifact

#### Scenario: Tagged release
- **WHEN** a `v*` git tag is pushed
- **THEN** the packaged zip is attached to the GitHub Release for that tag
