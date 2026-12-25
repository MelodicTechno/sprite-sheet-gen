# Tasks

## 1. 选中高亮文件夹

- [x] 1.1 `native_folder_dialog.cpp` 抽出 `selectedItemPath()` / `currentFolderPath()`，`OnButtonClicked` 优先用高亮的文件夹、否则当前浏览目录；非目录选中项回退；验证：`cmake --build --preset qt-debug` 通过
- [x] 1.2 手动验证：在上一级单击选中 `assets`（不双击进入）→ 点「选择文件夹」→ 导入 `assets` 的 13 张；双击进入某目录不选任何项 → 点按钮仍导入当前目录；高亮一个无 PNG 的目录点按钮 → 弹提示、对话框不关
- [x] 1.3 `README.md` 使用说明补充「在上一级选中文件夹再点按钮也可以」
