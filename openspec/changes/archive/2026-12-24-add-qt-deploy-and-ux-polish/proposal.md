# Proposal

## Why

工具已经能用，但有三类摩擦：直接跑 `build\qt-debug\sprite-sheet-gen.exe` 会因为找不到 Qt 平台插件而失败（必须走
`scripts\run.bat`）；文件名排序是字典序（`frame_10` 排在 `frame_2` 前面）；缺撤销/重做、看不到 sheet 尺寸信息、
大 sheet 不能缩放查看、每次都要重新选上次的文件夹。

## What Changes

- **Qt 运行时部署**：`qt-*` preset 构建后调用 `windeployqt` 把 Qt DLL、`platforms/qwindows.dll` 与 MinGW
  运行时拷到 exe 旁，exe 可从构建输出目录直接启动（`scripts\run.bat` 仍可用）。
- **自然排序**：导入 PNG 时按文件名自然序（`frame_2` 在 `frame_10` 前），大小写不敏感、数字段按数值比较。
- **撤销/重做**：工具栏按钮 + `Ctrl+Z` / `Ctrl+Y`（`Ctrl+Shift+Z`），覆盖拖动重排与列数修改；新导入清空历史。
- **信息显示**：状态栏显示帧数与 sheet 尺寸（如 `13 帧 · 256×256`），随列数/重排/撤销更新。
- **预览缩放**：工具栏缩放选择（适应窗口 / 50% / 100% / 200%），默认适应窗口（不超过 100%），拖动与命中测试随之正确。
- **记住上次文件夹**：导入/导出对话框默认打开上次用过的目录（`QSettings` 持久化）。

**Breaking**：无。

## Capabilities

### New Capabilities

（无）

### Modified Capabilities

- `build-configuration`: 「Runnable from the build output」改为「qt-* 构建把 Qt 运行时部署到 exe 旁，exe 可直接运行」。
- `sprite-import`: 「Deterministic import order」改为按文件名自然序（数字段按数值）。
- `spritesheet-layout`: 新增撤销/重做、信息显示、预览缩放要求。

## Impact

- 受影响代码：`CMakeLists.txt`（windeployqt 后置步骤）、`src/main_window.{hpp,cpp}`（撤销/重做、自然排序调用、状态栏信息、缩放下拉、`QSettings`）、`src/sheet_preview_widget.{hpp,cpp}`（缩放与命中测试）、`src/spritesheet/compose.{hpp,cpp}`（可测的自然排序函数）、`src/main.cpp`（设置组织/应用名供 QSettings）、`README.md`。
- 依赖：无新增第三方依赖；使用时依赖本机 Qt 自带的 `windeployqt`。
