# Proposal

## Why

`qt-release` 构建产物已经通过 windeployqt 把 Qt 运行时拷到 exe 旁，但要把工具发给别人还得手动挑文件、手动压缩；
需要一个一键产出「包含完整程序（exe + Qt DLL + 平台插件 + MinGW 运行时）」的 release zip。

## What Changes

- `CMakeLists.txt`（Qt + WIN32 分支）新增 `package` 目标：把 exe 拷到 `build/<preset>/dist/sprite-sheet-gen/`，
  用 `windeployqt --no-translations --compiler-runtime` 部署运行时，再用 `cmake -E tar --format=zip`
  打包成 `build/<preset>/dist/sprite-sheet-gen-<version>-win64.zip`。
- 新增 `scripts/package.bat`：一条命令完成 `cmake --preset qt-release` → 构建 → `--target package`。
- `README.md` 补「打包发布」小节（命令、zip 位置与内容、解压即可运行）。

**Breaking**：无。

## Capabilities

### New Capabilities

（无）

### Modified Capabilities

- `build-configuration`: 新增「Release zip packaging」要求（构建系统提供打包目标，产出可直接解压运行的完整 zip）。

## Impact

- 受影响代码：`CMakeLists.txt`、新增 `scripts/package.bat`、`README.md`。
- 依赖：无新增；打包依赖 Qt 自带的 `windeployqt`（找不到时 `package` 目标不创建并给出 WARNING）。
