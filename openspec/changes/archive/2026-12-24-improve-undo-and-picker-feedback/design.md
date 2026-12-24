# Design

## Context

`MainWindow::setCells` 在导入时清空 undo/redo 栈；`pickFolderShowingPngFiles` 的「选择文件夹」按钮
拿到目录就直接 `Close(S_OK)`，空目录由 `MainWindow::openFolder` 事后提示（对话框已关）。

## Decisions

### D1：导入也入撤销栈

- `setCells(QVector<QImage> cells, int columns)`：进入时若 `cells_` 非空 → `pushUndoSnapshot()`（记录旧的
  `cells_`/`columns_`，并清空 redo 栈）；若原先为空 → 清空两栈（首次导入无可撤销）。
- `openFolder()` 把 `defaultColumns(n)` 直接作为参数传给 `setCells`，避免先改成员 `columns_` 导致快照记录错列数。
- `restoreState()` 需要重设 SpinBox 范围（撤销后帧数可能变少/变多）：`setRange(1, max(1, n))` → `setValue(columns_)`，
  并同步 `export_button_->setEnabled(!cells_.isEmpty())`，然后 `refreshView()`。

### D2：空目录校验前移到对话框内

- `native_folder_dialog.cpp` 新增 `folderHasPng(dir)`（`QDir` 列该层文件、后缀大小写不敏感比较 `png`）。
- 在 `FolderPickEvents` 里记录 owner HWND（构造时传入），统一处理「候选目录」：
  - `OnButtonClicked`（选择文件夹按钮）：`GetFolder()` → 目录；若无 PNG → `MessageBoxW(owner, "这个文件夹里没有 PNG 图片。", "没有 PNG", MB_OK|MB_ICONINFORMATION)` 并 **不 Close**（对话框保持打开），返回 `S_OK`。
  - `OnFileOk`（打开按钮）：选中项是文件夹时同上去校验；是文件时取所在目录（必然有该 PNG），正常关闭。
  - 只有包含 PNG 的目录才写入 `chosen` 并 `Close(S_OK)`。
- `MainWindow` 里的「没有 PNG」提示保留为兜底（理论上不再触发）。

## Risks / Trade-offs

- [MessageBox 在 COM 事件回调里弹出，可能被对话框遮挡] → 用 owner HWND 作父窗口（`MessageBoxW` 的 hwnd 参数），系统会把它置于对话框之上。
- [撤销回旧文件夹后导出默名额/目录记忆不受影响] → `QSettings` 只在成功导入时写入，撤销不改它，可接受。
