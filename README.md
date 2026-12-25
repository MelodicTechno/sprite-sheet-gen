# sprite-sheet-gen

由 `cpp-new` 生成的 C++ 项目骨架。

## 配置

| 项目 | 选择 |
|---|---|
| 编译器 | Clang |
| 构建系统 | Ninja |
| C++ 标准 | C++20 |
| 脚本类型 | .bat |
| clang-tidy | 关闭 |
| GUI 依赖 | Qt 6.10.2（Core / Gui / Widgets，本地安装） |

## 环境要求

- CMake ≥ 3.25（`CMakeLists.txt` 中的 `cmake_minimum_required` 为其下限）
- Clang 与 Ninja 对应的工具链（`debug` / `release` preset）
- Qt 6.10.2 的 `mingw_64` 安装与配套 MinGW 工具链（`qt-debug` / `qt-release` preset）：
  - Qt 根目录默认 `E:/qt/6.10.2/mingw_64`
  - MinGW 工具链默认 `E:/qt/Tools/mingw1310_64`

## 依赖（vcpkg）

依赖以 manifest 方式声明在 `vcpkg.json` 中，构建时自动还原，无需手动 `vcpkg install`。

生成时的 toolchain 处理：如果当时 `VCPKG_ROOT` 已设置，`CMakePresets.json` 里已经挂上
`$env{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake`；如果当时未设置，则没有写入 toolchain，
添加依赖前请先导出 `VCPKG_ROOT`（例如 `set VCPKG_ROOT=E:\vcpkg` / `export VCPKG_ROOT=~/vcpkg`）
并在 preset 中补上 `CMAKE_TOOLCHAIN_FILE`。

本项目生成时：已挂载 toolchain（VCPKG_ROOT=E:\vcpkg）。

## Qt 6

Qt 通过本地安装接入（不走 vcpkg），默认使用 `E:/qt/6.10.2/mingw_64`，
由 `CMakeLists.txt` 中的 `find_package(Qt6 6.10 REQUIRED COMPONENTS Core Gui Widgets)` 链接。

| 项 | 说明 |
|---|---|
| Qt 根目录 | 缓存变量 `QT_ROOT`（`-DQT_ROOT=<path>`）> 环境变量 `QT_ROOT` > 默认 `E:/qt/6.10.2/mingw_64` |
| 开关 | `SPRITE_SHEET_GEN_WITH_QT`（默认 `ON`）；Clang 的 `debug` / `release` preset 显式设为 `OFF` |
| Qt preset | `qt-debug` / `qt-release`，编译器为 `E:/qt/Tools/mingw1310_64/bin/g++.exe`，vcpkg triplet 为 `x64-mingw-dynamic` |
| 产物形态 | `qt-*` preset 生成 Windows GUI 子系统程序，启动不弹控制台窗口 |

Qt 的 `mingw_64` 二进制与 Clang 默认的 MSVC ABI 不兼容，所以 Qt 只能用 MinGW 套件构建；
`debug` / `release` 仍是无 Qt 的控制台版本（打印版本号），仅用于对齐原有 Clang 工作流。

## 构建

```bash
scripts/build.bat            # 默认 debug（Clang，无 Qt）
scripts/build.bat release    # Clang release
scripts/build.bat qt-debug   # Qt 6 / MinGW debug
scripts/build.bat qt-release # Qt 6 / MinGW release
```

脚本接受 `debug | release | qt-debug | qt-release`，其余参数返回退出码 2。
脚本内部通过 `cmake --preset <preset>` 与 `cmake --build --preset <preset>` 驱动，
编译器、生成器与 C++ 标准都只在 `CMakePresets.json` 中定义一次。

直接调用 CMake 时记得导出 `VCPKG_ROOT`（preset 里的 toolchain 依赖它），
换 Qt 安装位置则额外传 `-DQT_ROOT=<path>` 或设置环境变量 `QT_ROOT`。

## 运行

```bash
scripts/run.bat              # 默认 debug
scripts/run.bat release
scripts/run.bat qt-debug     # Qt 6 / MinGW debug
scripts/run.bat qt-release   # Qt 6 / MinGW release
```

运行脚本不会自动构建：可执行文件不存在时会提示先执行构建。
`qt-*` preset 构建时会用 `windeployqt --compiler-runtime` 把 Qt 运行时（`Qt6Core.dll` 等 + `platforms\qwindows.dll`）
与 MinGW 运行时拷到 exe 旁，所以 `build\qt-debug\sprite-sheet-gen.exe` / `build\qt-release\sprite-sheet-gen.exe`
**可直接运行**（双击或在任意 cmd/ PowerShell 里跑），不要求 Qt 的 `bin` 在 `PATH` 里。
`run.bat` 仍可用（它也会把 `%QT_ROOT%\bin`（缺省 `E:\qt\6.10.2\mingw_64\bin`）和
`E:\qt\Tools\mingw1310_64\bin` 前插到当前进程的 `PATH`）。

## 使用

工具是一个傻瓜式的 spritesheet 拼图器（仅 Qt 构建，即 `qt-debug` / `qt-release` preset）：

1. `scripts\build.bat qt-debug` 然后 `scripts\run.bat qt-debug` 启动工具窗口。
2. 点「打开文件夹」弹出系统原生的文件浏览对话框（带路径框、后退/前进，能看到里面的 PNG；切大图标视图可看缩略图）：
   在上一级单击选中子文件夹后点「选择文件夹」也直接导入该文件夹；也可以进入目录后点「选择文件夹」导入当前目录；
   或者选中任意一张 PNG 后点「打开」（取它所在目录）。选了没有 PNG 的文件夹会提示「这个文件夹里没有 PNG 图片。」
   且选择窗口保持打开，可以继续选；取消不改变当前内容。
   导入只读取该层目录下全部 `.png`（非递归，扩展名不区分大小写），
   其他文件忽略；无法读取的 PNG 会被跳过并在弹窗里列出；按文件名自然序导入。
3. 统一单元格取所有图片里的**最小宽/高**，比单元格大的图**居中裁切**；尺寸一致的 2 的幂正方形不受影响。
4. 预览区显示拼好的 spritesheet：**零 padding**，相邻 sprite 紧贴；默认列数为 `ceil(sqrt(数量))`，
   工具栏的「列数」微调框可随时调整（范围 1 到图片数量），预览立即重排。
5. 鼠标左键按住某个 sprite 拖到另一格后松手即重排（插入语义：中间 sprite 顺次让位），
   松手自动吸附回网格；拖到网格外或按 `Esc` 取消本次拖动。
   工具栏「撤销」/「重做」（`Ctrl+Z` / `Ctrl+Y`）可回退或重放重排、列数修改以及导入新文件夹；
   首次导入没有可撤销的历史（按钮置灰）。
6. 状态栏右侧显示当前信息：`<帧数> 帧 · <宽>×<高>`；工具栏「缩放」支持 `适应窗口`（默认，不超过 100%）、
   `50%`、`100%`、`200%`，缩放只影响显示，拖动重排在任意缩放下都按同一格位生效。
7. 点「导出」→ 选文件夹并填写文件名（默认 `spritesheet.png`，未写后缀时自动补 `.png`）；
   同名文件已存在时会先确认覆盖。导出结果与当前预览的排列、列数完全一致。
   未导入任何图片时「导出」按钮禁用。
8. 导入与导出对话框会记住上次使用的目录（`QSettings`，存在用户配置中，重启后仍生效）。

导入时文件名按自然序排序（数字段按数值：`frame_2.png` 在 `frame_10.png` 前，大小写不敏感）。
当前不导出帧矩形 JSON 元数据，也不支持像素级自由摆放/非 PNG 格式。

## 打包发布

```bat
scripts\package.bat            :: 默认 qt-release：配置 + 构建 + 打包 zip
scripts\package.bat qt-debug   :: 用 qt-debug 产物打包（一般只需 qt-release）
```

等价手工命令：

```bat
cmake --preset qt-release
cmake --build --preset qt-release
cmake --build --preset qt-release --target package
```

产物：`build\qt-release\dist\sprite-sheet-gen-0.1.0-win64.zip`（版本号取 `project(... VERSION ...)`）。
zip 里是一个 `sprite-sheet-gen\` 文件夹，包含 `sprite-sheet-gen.exe`、Qt 运行时 DLL（`Qt6Core.dll` / `Qt6Gui.dll` /
`Qt6Widgets.dll` 等）、`platforms\qwindows.dll` 等插件目录，以及 MinGW 运行时 DLL（`libstdc++-6.dll` 等）。
解压后直接双击 `sprite-sheet-gen\sprite-sheet-gen.exe` 即可运行，不需要安装 Qt 或配置 `PATH`。

## CI（GitHub Actions）

`.github/workflows/ci.yml` 在 Windows runner 上跑三个作业：

| 作业 | 内容 |
|---|---|
| `build-qt-release` | 用 `install-qt-action` 装 Qt 6.10.2（`win64_mingw`）+ `tools_mingw1310`，用 `qt-release` preset（编译器路径用 `-D` 覆盖成 CI 上的 MinGW）构建并 `--target package`，上传 artifact `sprite-sheet-gen-win64` |
| `build-clang-debug` | 用 `debug` preset（Clang、无 Qt）构建并运行控制台版本 |
| `release` | 推送 `v*` tag 时把上面的 zip 挂到 GitHub Release |

触发：向 `main` 推送、开 PR、推送 `v*` tag、手动 `workflow_dispatch`。
发版流程：改 `CMakeLists.txt` 的 `project(... VERSION x.y.z)` → 提交 → `git tag vX.Y.Z` → `git push --tags`。

## 编辑器 / clangd

配置与构建后会在项目根目录生成 `compile_commands.json` 供 clangd 使用。
它是派生物（已在 `.gitignore` 中忽略），权威副本位于构建目录内：`build/<debug|release>/compile_commands.json`，根目录副本对应最近一次构建所用的配置。

## 代码风格

`.clang-format` 位于项目根目录，在任意子目录执行 `clang-format -i <file>` 都会命中它。

