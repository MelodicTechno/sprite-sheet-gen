# Tasks

## 1. 导入可撤销

- [x] 1.1 `MainWindow::setCells(cells, columns)`：旧内容非空时 `pushUndoSnapshot()` 再替换；首次导入清空两栈；`openFolder()` 传入 `defaultColumns(n)`；验证：`cmake --build --preset qt-debug` 通过
- [x] 1.2 `restoreState()` 同步 SpinBox 范围、列数值与导出按钮可用性；验证：导入 A(4 列) → 导入 B(2 列) → Ctrl+Z 回到 A 且列数框范围/值正确、导出可用
- [x] 1.3 手动验证：首次导入后撤销/重做仍为灰；导入第二个文件夹后撤销变亮，Ctrl+Z 回到上一个文件夹的 sprites，Ctrl+Y 回到新导入的

## 2. 空目录不关对话框

- [x] 2.1 `native_folder_dialog.cpp` 增加 `folderHasPng()` 与 owner HWND；`OnButtonClicked`/`OnFileOk` 中目录不含 PNG 时弹「这个文件夹里没有 PNG 图片。」且不关闭对话框；验证：编译通过
- [x] 2.2 手动验证：进入无 PNG 目录点「选择文件夹」→ 弹提示、对话框仍在，可直接再进别的目录并成功导入；选 PNG 点「打开」照常；取消不改当前内容
- [x] 2.3 `README.md` 同步（导入可撤销、空目录提示不关闭对话框）
