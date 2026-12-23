# Design

## Context

见 `proposal.md` 的 Why。约束补充：

- 现有 `CMakeLists.txt` 只定义了一个控制台可执行目标，源文件为 `src/main.cpp`，无任何外部依赖；
  编译设置全部通过 `target_*` 表达，包含 `compile_commands.json` 回拷与安装规则。
- `CMakePresets.json` 现有 `debug` / `release` 两个 configure preset：`Ninja` 生成器、`clang++`、
  `CMAKE_TOOLCHAIN_FILE=$env{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake`。
- 本机 Qt：`E:\qt\6.10.2\mingw_64`（官方 installer 布局，CMake 包在 `lib/cmake/Qt6`），
  工具链 `E:\qt\Tools\mingw1310_64`（MinGW GCC 13.1.0 64-bit）；没有 MSVC 套件的 Qt。
- Qt 的 `mingw_64` 二进制是 Itanium/MinGW ABI + libstdc++，与默认 Windows 目标下的 `clang++`（MSVC ABI）不兼容，
  因此 Qt 构建必须走 MinGW 编译器。

## Goals / Non-Goals

**Goals:**
- 一套新增的 Qt 构建路径（preset + CMake 逻辑），对本地 `E:\qt` 开箱可用。
- Qt 根目录可覆盖、失败信息可诊断、与现有 Clang preset 互不干扰。

**Non-Goals:**
- 不实现精灵图生成的实际功能界面（仅保留最小可运行的 Qt 窗口用于验证依赖接通）。
- 不做发布打包 / `windeployqt` 部署；不引入 Qt 插件、翻译、资源系统。
- 不把 Qt 放进 `vcpkg.json`，也不构建 vcpkg 版 Qt。
- 不改动 Clang preset 的既有行为（编译器、生成器、toolchain、产物形态）。

## Decisions

### D1：新增 `qt-debug` / `qt-release` preset，使用 Qt 自带 MinGW

- 新增 configure preset `qt-debug` / `qt-release`，build preset 同名：
  - `generator: "Ninja"`，`binaryDir: ${sourceDir}/build/<preset>`
  - `CMAKE_CXX_COMPILER: E:/qt/Tools/mingw1310_64/bin/g++.exe`
  - `CMAKE_C_COMPILER: E:/qt/Tools/mingw1310_64/bin/gcc.exe`
  - `CMAKE_BUILD_TYPE`、`CMAKE_EXPORT_COMPILE_COMMANDS=ON`
  - `CMAKE_TOOLCHAIN_FILE: $env{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake`（保留 vcpkg）
  - `VCPKG_TARGET_TRIPLET: x64-mingw-dynamic`（避免 MSVC triplet 与 MinGW 冲突）
  - `SPRITE_SHEET_GEN_WITH_QT: ON`
- 现有 `debug` / `release` preset 完全不动（仅新增 `SPRITE_SHEET_GEN_WITH_QT: OFF` 需要改动它们 —— 见 D2 的取舍）。
- 备选：把编译器改成 `clang++ --target=x86_64-w64-mingw32`（放弃）—— ABI/链接细节风险高，
  且需要额外配置 sysroot；备选：全面切 MinGW（放弃）—— 用户明确要求保留 Clang 路径。
- 需要 `ninja` 在 PATH 上（现有 Clang preset 已依赖它），不新增生成器要求。

### D2：用 cache option `SPRITE_SHEET_GEN_WITH_QT` 隔离 Qt 路径

- 在 `CMakeLists.txt` 顶部声明 `option(SPRITE_SHEET_GEN_WITH_QT "Link Qt 6 and build the GUI target" ON)`。
- 现有 Clang `debug` / `release` preset 显式加 `SPRITE_SHEET_GEN_WITH_QT: OFF`，保证其配置/构建行为不变；
  其余场景默认 ON，符合“Qt 是项目依赖”的定位。
- `src/main.cpp` 用 `#if SPRITE_SHEET_GEN_WITH_QT` 分两路：Qt 路径创建 `QApplication` + 显示版本号的最小窗口；
  非 Qt 路径保留现有控制台版本输出。这样 Clang preset 仍可配置、构建、运行。
- 备选：让 Qt 成为无条件硬依赖（放弃）—— 会让现有 Clang preset 直接配置失败，与规格「Clang preset 保留可用」冲突。

### D3：Qt 根目录解析：缓存变量 > 环境变量 > 默认值，`HINTS` 查找

- `CMakeLists.txt`：
  - `set(QT_ROOT "$ENV{QT_ROOT}" CACHE PATH ...)`；若为空则默认 `E:/qt/6.10.2/mingw_64`（仅在 `WIN32` 上）。
  - `list(PREPEND CMAKE_PREFIX_PATH "${QT_ROOT}")`
  - `find_package(Qt6 6.10 REQUIRED COMPONENTS Core Gui Widgets)`，未找到时 `REQUIRED` 自己给出缺哪个模块的错误。
  - 预先检查 `${QT_ROOT}/lib/cmake/Qt6/Qt6Config.cmake` 是否存在，不存在时 `message(FATAL_ERROR ...)`
    直接指出「检查 QT_ROOT 缓存变量 / QT_ROOT 环境变量，当前为 …」。
- `QT_ROOT` 缓存变量名与 preset 的 `cacheVariables` 一致，便于在命令行 `-DQT_ROOT=...` 覆盖。
- 备选：仅在 preset 里写 `CMAKE_PREFIX_PATH` 绝对路径（放弃）—— 无法在未改文件的情况下换 Qt，且报错不直观。

### D4：GUI 可执行形态用 `qt_add_executable` + `WIN32_EXECUTABLE`

- Qt 路径下用 `qt_add_executable(sprite-sheet-gen ...)` 创建目标（自带 `Qt6::EntryPoint` 处理 `WinMain`），
  并设 `WIN32_EXECUTABLE TRUE`；非 Qt 路径仍用 `add_executable`。
- 两种路径共用同一套 `FILE_SET HEADERS`、include 目录、`target_compile_features`、安装与
  `compile_commands.json` 同步逻辑，避免重复；仅在目标类型与链接库上有分支。
- 链接：`target_link_libraries(sprite-sheet-gen PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets)`。
- 备选：`add_executable` + 手写 `WinMain` / 链接 `Qt6::EntryPoint`（放弃）—— 多写入口胶水，`qt_add_executable` 已覆盖。

### D5：运行时 DLL 通过脚本注入 PATH

- `scripts/build.bat` / `scripts/run.bat` 的 preset 白名单扩展为 `debug | release | qt-debug | qt-release`
  （`qt-*` 也接受短写 `qt`？不做，保持显式名称）。
- `run.bat` 在启动 `qt-*` 产物前把 `%QT_ROOT%\bin`（缺省 `E:\qt\6.10.2\mingw_64\bin`）前插到 `PATH`，并同样处理
  MinGW 运行时 DLL（`E:\qt\Tools\mingw1310_64\bin`）；`QT_ROOT` 环境变量可覆盖 Qt bin 位置。
- 备选：构建后 `windeployqt` 拷贝 DLL（放弃）—— 属于部署，超出本变更范围。

## Risks / Trade-offs

- [vcpkg toolchain 在 MinGW triplet 下缺少预编译三元组或需首次编译] → 依赖为空，toolchain 主要是挂载；
  若 configure 因 triplet 报错，退路是从 `qt-*` preset 移除 `CMAKE_TOOLCHAIN_FILE`（不影响 Qt 接入），并在任务中记录决策。
- [MinGW 运行时 DLL（`libstdc++-6.dll`、`libgcc_s_seh-1.dll`、`libwinpthread-1.dll`）缺失导致启动失败] →
  `run.bat` 同时把 MinGW `bin` 加入 `PATH`；README 说明。
- [`qt_add_executable` 在 `WIN32_EXECUTABLE` 下手动运行无控制台输出，调试不便] → 验证用退出码与最小窗口；文档说明。
- [写死默认路径 `E:/qt/6.10.2/mingw_64` 在别的机器不成立] → 可覆盖 `QT_ROOT`，且失败信息直接说明需要的覆盖方式。
- [`qt_add_executable` 需要 `CMAKE_AUTOMOC` 等自动处理] → 本变更无 Q_OBJECT 类，不需要 moc；后续加 QObject 时再开启 `AUTOMOC`。

## Migration Plan

- 纯新增路径：直接合入新 preset 与 `CMakeLists.txt` 分支即可生效；无需数据或仓库迁移。
- 回滚：删除 `qt-*` preset 与 `CMakeLists.txt` 中的 `SPRITE_SHEET_GEN_WITH_QT` 分支，恢复 `src/main.cpp` 与脚本白名单。

## Open Questions

- Qt 的部署方式（`windeployqt` / 打包安装器）留待功能成型后再定，不影响本次接入。
