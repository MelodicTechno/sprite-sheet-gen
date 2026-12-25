# Design

## Context

见 `proposal.md`。`CMakePresets.json` 的 `qt-*` preset 里编译器写死为 `E:/qt/Tools/mingw1310_64/bin/{g++,gcc}.exe`，
toolchain 用 `$env{VCPKG_ROOT}`；`CMakeLists.txt` 用 `$ENV{QT_ROOT}` / 默认 `E:/qt/6.10.2/mingw_64`，
并在 Qt 分支 link 后调用 `${QT_ROOT}/bin/windeployqt.exe`，`package` 目标再部署到 `dist/` 并压缩。

## Decisions

### D1：不改本地 preset 的编译器路径，CI 用命令行 `-D` 覆盖

- 本地 preset 保持不动（`E:/qt/...` 开箱可用）。
- CI 里 `cmake --preset qt-release -DCMAKE_CXX_COMPILER=<Qt>/Tools/mingw1310_64/bin/g++.exe -DCMAKE_C_COMPILER=.../gcc.exe`。
- `QT_ROOT` 用环境变量传 `install-qt-action` 的 `QT_ROOT_DIR`（`CMakeLists.txt` 优先读 `$ENV{QT_ROOT}`）。
- `VCPKG_ROOT` 用 GitHub windows runner 自带的 `VCPKG_INSTALLATION_ROOT`。
- windeployqt 的 `--compiler-runtime` 需要 MinGW bin 在 PATH：构建步骤里把 `Qt/Tools/mingw1310_64/bin` 加进 `PATH`。
- 备选：改 preset 用 `$env{QT_MINGW_ROOT}`（放弃：会破坏本地零配置用法）。

### D2：工作流结构（`.github/workflows/ci.yml`）

- 触发：`push`（`main`、tags `v*`）、`pull_request`、`workflow_dispatch`。
- 两个构建作业开头都有两个环境准备步骤（windows-latest 镜像上实测缺这两个，`cmake --preset` 会失败）：
  - **Install Ninja**：`choco install ninja -y`（runner PATH 里没有 Ninja，preset 的 Ninja 生成器找不到）。
  - **Prepare vcpkg**：依次试 `VCPKG_INSTALLATION_ROOT`、`C:\vcpkg`，都没有则 `git clone --depth 1` + `bootstrap-vcpkg.bat`
    到 `$RUNNER_TEMP\vcpkg`，写进 `GITHUB_ENV` 的 `VCPKG_ROOT`（preset 的 toolchain 是 `$env{VCPKG_ROOT}/scripts/...`）。
- `build-qt-release`（windows-latest）：checkout → 环境准备 → install-qt-action（`version: 6.10.2`、`arch: win64_mingw`、
  `tools: tools_mingw1310`、`cache: true`）→ 在脚本里令 `QT_ROOT=$env:QT_ROOT_DIR`、把 MinGW `bin` 加进 PATH →
  configure/build/package → `upload-artifact`（`if-no-files-found: error`）。
- `build-clang-debug`（**windows-2022**）：checkout → 环境准备 → `cmake --preset debug` + build + 运行控制台 exe。
  用 windows-2022 是因为 windows-latest 的 MSVC 14.52 STL 要求 Clang ≥ 22，而镜像自带 LLVM 是 Clang 20，
  编译 `<iostream>` 会触发 STL1000 静态断言。
- `release`（ubuntu-latest，`needs: build-qt-release`，`if: startsWith(github.ref, 'refs/tags/v')`）：
  `download-artifact` → `softprops/action-gh-release@v2` 上传 zip。
- 备选：只在 tag 上构建（放弃：PR 验证是主要目的）。

### D3：文档

- `README.md` 新增「CI」小节：工作流文件、两个作业做什么、artifact 名与位置、如何打 tag 发 Release；
  本地命令不受影响。

## Risks / Trade-offs

- [install-qt-action 的 Qt 6.10.2 是否在 aqt 归档中存在 / MinGW tools 名是否 `tools_mingw1310`] →
  以实际镜像为准；工作流可调；本地无法跑 Actions，推上去后看第一次运行结果。
- [windows-latest 的 vcpkg 三元组 `x64-mingw-dynamic` 首次拉取/构建] → 依赖为空，manifest 只解析不编译，
  且 vcpkg 自带 community triplet，预期很快；若报错可去掉该 preset 的 toolchain（备选）。
- [clang job 依赖 runner 预装的 clang/ninja] → windows-latest 自带 LLVM 与 Ninja，若缺失则补 `llvm-mingw` 安装步骤。
