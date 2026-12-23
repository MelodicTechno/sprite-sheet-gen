# Proposal

## Why

项目当前只有控制台骨架，没有任何 GUI/图形依赖。下一步要实现精灵图生成器的桌面界面与图像处理，
需要引入 Qt 6（Core/Gui/Widgets）。本机已安装 Qt 6.10.2 的 `mingw_64` 构建（`E:\qt`），
必须先让构建系统能发现、链接并运行它，后续功能开发才有落点。

## What Changes

- 新增一套面向 Qt 的 CMake configure/build preset，使用 Qt 自带的 MinGW（`E:\qt\Tools\mingw1310_64`）
  作为编译器，与 `E:\qt` 的 Qt 二进制 ABI 匹配；现有 Clang `debug` / `release` preset 保持不变。
- 通过 `find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)` 接入 Qt，并把
  `Qt6::Core` / `Qt6::Gui` / `Qt6::Widgets` 链接到 `sprite-sheet-gen` 目标。
- Qt 定位方式：CMake 缓存变量 / 环境变量提供的 Qt 根目录（默认指向 `E:\qt\6.10.2\mingw_64`），
  不把绝对路径写死到唯一位置；同时确保 Qt 构建时 `CMAKE_PREFIX_PATH` 生效。
- 可执行文件改为 `WIN32` GUI 程序（`qt_add_executable` 或等效 `WIN32_EXECUTABLE` 设置），不再弹控制台窗口。
- Qt preset 仍保留 vcpkg toolchain，但目标 triplet 设为 `x64-mingw-dynamic`，避免 MSVC triplet 与 MinGW 冲突；
  `vcpkg.json` 仍为空依赖清单（Qt 不走 vcpkg）。
- 文档补充：README 增加 Qt 版本、路径、preset 名称与构建/运行方式（含 Qt 运行时 DLL 的可见性说明）。

## Capabilities

### New Capabilities

- `build-configuration`: 项目的构建配置行为——工具链 preset 集合、第三方依赖（当前为 Qt 6）的定位与链接、
  以及可执行目标的形态（控制台 / WIN32 GUI）。

### Modified Capabilities

（无：项目此前没有已存在的 spec）

## Impact

- 受影响代码：`CMakeLists.txt`、`CMakePresets.json`、`vcpkg.json`（可能仅注释/无改动）、`src/main.cpp`、
  `scripts/build.bat`、`scripts/run.bat`、`README.md`。
- 新增依赖：Qt 6.10.2（Core / Gui / Widgets），来源为本地安装 `E:\qt`，不通过 vcpkg。
- 运行时影响：可执行文件依赖 Qt DLL（`Qt6Core.dll`、`Qt6Gui.dll`、`Qt6Widgets.dll`），
  从构建目录直接运行需要 Qt 的 `bin` 目录在 `PATH` 中（或在构建/运行脚本中注入）。
- 兼容性：现有 Clang preset 与命令行版本输出行为不作为回归目标，但保留其构建路径不被破坏；
  Qt preset 是新增，不强制替换现有工作流。
