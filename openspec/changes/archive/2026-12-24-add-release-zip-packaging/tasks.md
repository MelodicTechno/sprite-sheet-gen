# Tasks

## 1. 打包目标

- [x] 1.1 在 `CMakeLists.txt` 的 Qt + WIN32 分支定义 `package` 自定义目标（stage 目录、拷 exe、windeployqt、`cmake -E tar --format=zip`），windeployqt 缺失时 WARNING 且不建目标；验证：`cmake --build --preset qt-release --target package` 产出 `build/qt-release/dist/sprite-sheet-gen-0.1.0-win64.zip`
- [x] 1.2 验证 zip 内容：`sprite-sheet-gen/sprite-sheet-gen.exe`、`Qt6Core/Gui/Widgets.dll`、`platforms/qwindows.dll`、`libstdc++-6.dll` 等在包内

## 2. 脚本与文档

- [x] 2.1 新增 `scripts/package.bat`（默认 `qt-release`，非法参数返回 2）；验证：`scripts\package.bat` 一条命令完成 release 构建 + 打包
- [x] 2.2 `README.md` 增加「打包发布」小节（命令、zip 路径、解压即用）；验证：文档命令可照抄

## 3. 集成验证

- [x] 3.1 把 zip 解到沙箱目录（`E:\agent-sandbox\...`），在 PATH 不含 Qt/MinGW 的 cmd 里直接跑解压出的 `sprite-sheet-gen.exe`：窗口能起来、无缺 DLL / 平台插件报错
