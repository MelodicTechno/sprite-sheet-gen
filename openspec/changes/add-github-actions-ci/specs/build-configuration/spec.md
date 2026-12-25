# Spec Delta

## ADDED Requirements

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
