# Tasks

## 1. Qt 运行时部署

- [x] 1.1 在 `CMakeLists.txt` 的 Qt 分支加 `windeployqt` 的 `POST_BUILD` 步骤（`--no-translations --compiler-runtime` + 按配置传 `--debug`/`--release`；找不到 windeployqt 时 WARNING）；验证：`cmake --build --preset qt-debug` 后 `build/qt-debug/` 出现 `Qt6Core.dll`、`Qt6Gui.dll`、`Qt6Widgets.dll`、`platforms/qwindows.dll` 与 MinGW 运行时 DLL
- [x] 1.2 验证直接启动：在不含 Qt/MinGW `bin` 的 PATH 下从 cmd 直接跑 `build\qt-debug\sprite-sheet-gen.exe`，窗口能起来且无平台插件报错
- [x] 1.3 更新 `README.md` 中运行说明：qt-debug/qt-release 产物可直接运行，`run.bat` 仍可用

## 2. 自然排序

- [x] 2.1 在 `src/spritesheet/compose.{hpp,cpp}` 新增 `sortPngNamesNaturally()`（QCollator 数字模式、大小写不敏感）；验证：沙箱测试对 `frame_10.png, frame_2.png, frame_1.png` 排序得 `frame_1, frame_2, frame_10`
- [x] 2.2 `MainWindow::openFolder` 改用该函数排序导出的 PNG 文件名；验证：样例目录导入后状态栏/预览顺序为 `extra_upper, frame_00, frame_01 ... frame_11`（数字段按值），且重复导入顺序一致

## 3. 撤销/重做

- [x] 3.1 `MainWindow` 引入 `SheetState` 快照 + `undo_stack_`/`redo_stack_`（上限 50）、工具栏 `QAction`「撤销」「重做」绑定 `QKeySequence::Undo`/`QKeySequence::Redo`；验证：初始状态两按钮禁用
- [x] 3.2 重排与列数变更前压栈并清空 redo；撤销/重做恢复顺序与列数并同步 SpinBox（信号阻塞）、预览；验证：拖动重排后 Ctrl+Z 恢复原顺序、Ctrl+Y 重做；列数 4→2 后 Ctrl+Z 回到 4
- [x] 3.3 新导入清空历史（undo/redo 置灰）；验证：导入后再导入另一个文件夹，撤销不可用

## 4. 信息显示与缩放

- [x] 4.1 状态栏永久 `QLabel` 显示 `"<n> 帧 · <w>×<h>"`（无图时「未导入图片」），在统一刷新点更新；验证：导入 13 张 64×64 后显示「13 帧 · 256×256」，列数改 5 后显示「13 帧 · 320×192」
- [x] 4.2 `SheetPreviewWidget` 支持 `setScale()`（绘制、sizeHint、命中测试都在逻辑坐标换算）；验证：100% 与 200% 下拖动同一格位产生相同的 `reorderRequested(from,to)`
- [x] 4.3 工具栏缩放 `QComboBox`（适应窗口 / 50% / 100% / 200%，默认适应窗口，fit 不超过 100%）+ 视口 resize 事件重算 fit；验证：大 sheet（多张 256×256）在适应窗口下整张可见不滚动，切 200% 出现滚动条且可拖动重排
- [x] 4.4 `main.cpp` 设置组织/应用名，`MainWindow` 用 `QSettings` 记住导入目录 `import_dir` 与导出目录 `export_dir`；验证：导入 A 目录→导出到 B 目录→重启应用，导入对话框默认在 A、导出对话框默认在 B

## 5. 集成验证

- [x] 5.1 冷构建验证：`cmake --build --preset qt-debug` 与 `cmake --build --preset debug` 均通过；`debug` 仍打印版本号
- [x] 5.2 手动走一遍：直接运行 exe → 导入样例 → 看信息标签 → 改列数 → 拖动重排 → Ctrl+Z/Ctrl+Y → 切缩放档位拖动 → 导出 → 重启看目录记忆
