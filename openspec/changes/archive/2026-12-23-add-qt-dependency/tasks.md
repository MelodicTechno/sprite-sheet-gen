# Tasks

## 1. CMake 侧 Qt 接入

- [x] 1.1 在 `CMakeLists.txt` 声明 `option(SPRITE_SHEET_GEN_WITH_QT ... ON)`，并在 `WIN32` 下解析 `QT_ROOT`（缓存变量 > 环境变量 > 默认 `E:/qt/6.10.2/mingw_64`）；验证配置时状态信息能打印解析后的 `QT_ROOT`，且传入 `-DQT_ROOT=<另一路径>` 时该输出随之变化
- [x] 1.2 在 Qt 分支中先检查 `${QT_ROOT}/lib/cmake/Qt6/Qt6Config.cmake` 是否存在，缺失时 `FATAL_ERROR` 并提示 `QT_ROOT` 的覆盖方式；验证指向不存在目录时 configure 失败且报错文本包含该提示
- [x] 1.3 在 Qt 分支中 `list(PREPEND CMAKE_PREFIX_PATH "${QT_ROOT}")` 后 `find_package(Qt6 6.10 REQUIRED COMPONENTS Core Gui Widgets)`，并 `target_link_libraries(sprite-sheet-gen PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets)`；验证配置日志中 `Qt6` 版本为 6.10.2 且三个组件均被找到
- [x] 1.4 在 Qt 分支用 `qt_add_executable` 创建目标并设 `WIN32_EXECUTABLE TRUE`，与非 Qt 分支共用 `FILE_SET HEADERS`、include 目录、`cxx_std_20`、安装与 `compile_commands.json` 回拷逻辑；验证两分支都无重复定义且 `cmake --build` 通过
- [x] 1.5 更新 `src/main.cpp`：`#if SPRITE_SHEET_GEN_WITH_QT` 分支创建 `QApplication` 并显示带 `kVersion` 的最小窗口，`#else` 保留原有控制台版本输出；验证 Qt 构建产物能弹出窗口、非 Qt 构建产物仍打印版本号

## 2. Preset 与脚本

- [x] 2.1 在 `CMakePresets.json` 新增 `qt-debug` / `qt-release` configure preset（Ninja、`binaryDir: ${sourceDir}/build/qt-<type>`、`CMAKE_CXX_COMPILER`/`CMAKE_C_COMPILER` 指向 `E:/qt/Tools/mingw1310_64/bin/g++.exe` / `gcc.exe`、`CMAKE_EXPORT_COMPILE_COMMANDS=ON`、`CMAKE_TOOLCHAIN_FILE=$env{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake`、`VCPKG_TARGET_TRIPLET=x64-mingw-dynamic`、`SPRITE_SHEET_GEN_WITH_QT=ON`）及同名 buildPreset；验证 `cmake --list-presets` 列出四个 configure preset
- [x] 2.2 在现有 `debug` / `release` preset 中补 `SPRITE_SHEET_GEN_WITH_QT: OFF`；验证 `scripts/build.bat` 与 `scripts/run.bat` 对 debug/release 的行为与改动前一致（仍打印版本号）
- [x] 2.3 用 `cmake --preset qt-debug` + `cmake --build --preset qt-debug` 实测；若 vcpkg toolchain 在 `x64-mingw-dynamic` 下报错，按 design D1 退路从 `qt-*` preset 移除 `CMAKE_TOOLCHAIN_FILE` 并把结果写进设计文档；验证最终 `build/qt-debug/sprite-sheet-gen.exe` 存在

## 3. 运行脚本与文档

- [x] 3.1 扩展 `scripts/build.bat` 与 `scripts/run.bat` 的 preset 白名单到 `debug | release | qt-debug | qt-release`；验证非法参数仍返回退出码 2
- [x] 3.2 让 `scripts/run.bat` 在 `qt-*` 场景把 `%QT_ROOT%\bin`（缺省 `E:\qt\6.10.2\mingw_64\bin`）与 MinGW `bin` 前插到 `PATH`；验证在未全局配置 Qt/MinGW PATH 的 shell 里 `scripts\run.bat qt-debug` 能正常启动而不报缺少 `Qt6Core.dll` 等 DLL
- [x] 3.3 更新 `README.md`：记录 Qt 6.10.2 依赖与路径、`QT_ROOT` 覆盖方式、新增的 `qt-debug`/`qt-release` preset、`SPRITE_SHEET_GEN_WITH_QT` 开关、运行时 DLL 说明；验证文档中的命令逐条可照抄执行

## 4. 集成验证

- [x] 4.1 清空 `build/` 后分别运行 `debug`（或 `release`）与 `qt-debug`，确认两套 preset 均能 configure+build 成功且产物行为分别符合 `specs/build-configuration/spec.md` 的场景
- [x] 4.2 用 `-DQT_ROOT=<无效路径>` 对 `qt-debug` 重新 configure，确认报错信息明确指出 Qt 6 定位失败与可选覆盖方式
