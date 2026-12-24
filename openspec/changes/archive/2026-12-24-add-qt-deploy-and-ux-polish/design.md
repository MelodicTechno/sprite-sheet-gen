# Design

## Context

见 `proposal.md`。现有实现：`compose.{hpp,cpp}` 纯函数、`SheetPreviewWidget`（1:1 像素绘制 + 拖动重排）、
`MainWindow`（导入/列数/导出/状态栏消息），Qt 分支 `qt_add_executable` + `AUTOMOC`，`qt-*` preset 用 Qt 自带 MinGW。

## Decisions

### D1：windeployqt 后置步骤（CMakeLists Qt 分支）

- `find_program(... windeployqt HINTS "${QT_ROOT}/bin" NO_DEFAULT_PATH)`；找到则加 `POST_BUILD` 自定义命令：
  `windeployqt --no-translations --compiler-runtime $<$<CONFIG:Debug>:--debug>$<$<CONFIG:Release>:--release> $<TARGET_FILE:...>`，
  未找到则 `message(WARNING ...)`（不阻断构建）。
- MinGW 运行时（`libstdc++-6.dll` 等）由 `--compiler-runtime` 拷贝；若该步失败，退路是构建命令不依赖 PATH 的方式：
  在自定义命令里用 `${CMAKE_COMMAND} -E env PATH=${QT_ROOT}/bin:<mingw bin>;...` 包装 windeployqt。
- 备选：继续只靠 `run.bat` 注入 PATH（放弃，用户明确要直接跑 exe）。

### D2：自然排序作为纯函数放进 `spritesheet/compose`

- 新增 `QStringList sortPngNamesNaturally(const QStringList& file_names)`：用 `QCollator`（`setNumericMode(true)`、
  `setCaseSensitivity(Qt::CaseInsensitive)`）比较；返回排序后的列表。放在纯函数模块便于沙箱单测。
- `MainWindow::openFolder` 先按后缀过滤出文件名，再调它排序（不再依赖 `QDir::Name` 顺序）。

### D3：撤销/重做用整状态快照

- `struct SheetState { QVector<QImage> cells; int columns; };`（QImage 隐式共享，拷贝成本低）。
- `MainWindow` 维护 `undo_stack_` / `redo_stack_`（`std::vector<SheetState>`，上限 50）。
- 在**修改前**把当前状态压入 undo（`pushUndoSnapshot()`），并清空 redo：应用于 `onReorderRequested`、
  `onColumnsChanged`（仅当列数真的变化且非程序化 setValue 引起）。
- 导入（`setCells` 来自 `openFolder`）清空两个栈；撤销/重做后恢复 `cells_`/`columns_` 并同步 SpinBox（`QSignalBlocker`）、
  预览与状态信息；更新两个 `QAction` 的 enabled。
- 工具栏用 `QAction`（文本「撤销」「重做」，`QKeySequence::Undo` / `QKeySequence::Redo`），快捷键天然生效。

### D4：状态栏信息标签

- 状态栏永久控件 `QLabel* info_label_`：文案 `"<n> 帧 · <w>×<h>"`；无图片时 `"未导入图片"`。
  在 `refreshView()`（统一刷新点：更新 preview、info、undo/redo enabled、缩放）里计算。

### D5：预览缩放

- `SheetPreviewWidget`: 新增 `setScale(double scale)`；绘制时 `painter.scale(scale_, scale_)`，
  命中测试把鼠标坐标除以 `scale_` 后再映射格位；`sizeHint()` 返回 `sheetSize() * scale_`；拖动中的半透明副本同样在缩放坐标系里绘制。
- `MainWindow`: 工具栏 `QComboBox`：`适应窗口` / `50%` / `100%` / `200%`（默认适应窗口）。
  `applyZoom()`：fit 模式 `scale = min(1.0, vp_w / sheet_w, vp_h / sheet_h)`（viewport 尺寸来自 `QScrollArea`），
  其余取百分比；对 `scroll->viewport()` 安装事件过滤器，窗口 resize 时重算 fit 缩放。
- 备选：缩放只做固定档位不做 fit（放弃：用户明确要适应窗口）。

### D6：记住上次文件夹

- `main.cpp` 设 `QCoreApplication::setOrganizationName/setApplicationName("sprite-sheet-gen")`；
  `MainWindow` 用 `QSettings` 读写键 `import_dir` / `export_dir`，在成功导入/导出后写入；
  对话框默认目录分别读这两个键（为空回落当前目录）。

## Risks / Trade-offs

- [windeployqt 不支持 MinGW 或拷贝不全] → 构建后实际直接运行 exe 验证；必要时在命令里显式设置 PATH 或改用手工拷贝 Qt DLL + `platforms/qplatformwindows.dll`。
- [每次构建都跑 windeployqt 略慢] → 只在 POST_BUILD 且 exe 重新链接时触发，可接受。
- [缩放后拖动坐标错位] → 全部命中测试在逻辑坐标里做（pos / scale_）；任务包含 200% 拖动验证。
- [撤销快照占用内存] → QImage 隐式共享，只有重排后引用计数变化；栈深上限 50。
