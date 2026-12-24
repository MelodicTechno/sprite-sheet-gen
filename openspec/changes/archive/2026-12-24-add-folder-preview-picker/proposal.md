# Proposal

## Why

导入时用系统的「选择文件夹」对话框，里面看不到文件夹内有什么图片，只能凭目录名猜——对美术素材目录（一堆
`frame_XX.png`）很不友好，容易选错目录。

## What Changes

- 新增自带图片预览的文件夹选择对话框（`FolderPickerDialog`）替代导入时的 `QFileDialog::getExistingDirectory`：
  - 路径栏 + 「上一级」按钮 + 子文件夹列表（双击进入）。
  - 主体区域以网格缩略图显示当前文件夹内的全部 `.png`（大小写不敏感），并标注「N 张 PNG」。
  - 「选择此文件夹」确认 / 「取消」放弃；双击缩略图不改变选择（仅展示）。
- 对话框默认打开上次导入的文件夹（沿用现有 `QSettings` 的 `import_dir`）；选定后导入逻辑与之前完全一致。

**Breaking**：无。

## Capabilities

### New Capabilities

- `folder-picker`: 带 PNG 缩略图预览的文件夹选择对话框：浏览目录、预览当前文件夹内的图片、确认或取消选择。

### Modified Capabilities

（无：`sprite-import` 的导入行为、单元格规则、排序都不变，只是「选文件夹」这一步换成了带预览的对话框）

## Impact

- 受影响代码：新增 `src/folder_picker_dialog.{hpp,cpp}`；`src/main_window.cpp` 的 `openFolder()` 改用新对话框；
  `CMakeLists.txt` Qt 分支登记新源文件；`README.md` 使用说明补一句。
- 依赖：仅 Qt 6 Core / Gui / Widgets（缩略图用 `QImageReader` 按缩略图尺寸解码），无新增第三方依赖。
