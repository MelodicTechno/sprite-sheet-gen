# Design

## Context

见 `proposal.md`。现有：Qt 分支 demo 发布流程为链接后 `windeployqt --no-translations --compiler-runtime`
把运行时拷到 `build/qt-release/`；`SPRITE_SHEET_GEN_WINDEPLOYQT` 已在 configure 时定位到 `${QT_ROOT}/bin/windeployqt.exe`。

## Decisions

### D1：CMake 自定义目标 `package`（Qt + WIN32 分支，windeployqt 可用时）

- 目录：`dist_root = ${CMAKE_BINARY_DIR}/dist`，`stage = dist_root/sprite-sheet-gen`，
  zip = `dist_root/sprite-sheet-gen-${PROJECT_VERSION}-win64.zip`。
- 步骤（`add_custom_target(package DEPENDS sprite-sheet-gen)`，全部 `cmake -E` 命令，VERBATIM）：
  1. `cmake -E rm -rf stage`
  2. `cmake -E make_directory stage`
  3. `cmake -E copy $<TARGET_FILE:sprite-sheet-gen> stage/`
  4. `windeployqt --no-translations --compiler-runtime stage/sprite-sheet-gen.exe`
  5. `cmake -E make_directory ${CMAKE_BINARY_DIR}/dist`（chdir 前先保证存在）
  6. `cmake -E chdir dist_root cmake -E tar cf <zip> --format=zip -- sprite-sheet-gen`
- 不传 `--debug/--release`（沿用部署步骤的经验：官方 MinGW Qt 只有 release 插件）。
- 找不到 windeployqt 时不创建 `package` 目标并 `message(WARNING)`（与部署步骤一致）。
- 备选：CPack ZIP generator（放弃：还得把 windeployqt 的输出接进 install 规则，绕；直接用 cmake -E tar 更短）。

### D2：`scripts/package.bat`

- 固定走 `qt-release`：`cmake --preset qt-release` → `cmake --build --preset qt-release` →
  `cmake --build --preset qt-release --target package`；非 qt-release 参数返回 2（与 build.bat 一致风格，ASCII 输出）。

### D3：README

- 「打包发布」小节：`scripts\package.bat`，zip 路径与内容，解压即用。

## Risks / Trade-offs

- [cmake -E tar 的 zip 里目录结构/权限] → `-E chdir` 到 dist 再 tar `sprite-sheet-gen` 目录，解压后得到同名文件夹；验证时实际解压并运行 exe。
- [重复打包含旧文件] → 打包前 `rm -rf stage` 保证干净。
- [windeployqt 仅在 Windows 可执行] → 整个 `package` 目标只在 `WIN32 AND SPRITE_SHEET_GEN_WITH_QT` 下定义。
