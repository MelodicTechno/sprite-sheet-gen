# Design

## Context

见 `proposal.md`。当前 `MainWindow::openFolder()` 用 `QFileDialog::getExistingDirectory`，随后
`QDir(dir).entryInfoList(QDir::Files)` 过滤 `.png` → `sortPngNamesNaturally` → `QImageReader` 读取。
导入/排序/裁切逻辑不变，只替换「选目录」这一步。

## Decisions

### D1：新增 `FolderPickerDialog : QDialog`（`src/folder_picker_dialog.{hpp,cpp}`）

- 构造参数：起始目录 `start_dir`（`MainWindow` 传 `savedDir("import_dir")`，为空则 `QDir::homePath()`）。
- 布局（从上到下）：
  1. 导航行：`QLineEdit`（只读显示当前路径）、「上一级」按钮。
  2. 主体 `QSplitter`：左侧 `QListWidget` 列子文件夹（双击进入）；右侧 `QListWidget`（IconMode、网格排列、
     不换序）显示 PNG 缩略图（96×96），item 文本为文件名。
  3. 底部：`QLabel` 显示「N 张 PNG」+ 弹簧 +「选择此文件夹」(默认按钮) /「取消」。
- 打开时调用 `setDirectory(start_dir)`：清空两个列表，`QDir::entryInfoList()` 读取：目录用
  `QDir::Dirs | QDir::NoDotAndDotDot` 并列（自然序），文件用后缀与 `png` 大小写不敏感比较筛选并按
  `sortPngNamesNaturally` 排序；缩略图用 `QImageReader` + `setScaledSize`（按宽高比缩到 ≤96px，避免整图解码）。
- 「上一级」：`QDir(current_).cdUp()` 并刷新；到根目录时按钮禁用。
- `selected_directory()` 返回确认时的当前目录；`exec() == QDialog::Accepted` 时使用，取消返回空。
- 备选：`QFileDialog` + `setProxyModel` 自定义缩略图（放弃：系统对话框的图标引擎不可控，自定义对话框更简单直接）。

### D2：接入 `MainWindow::openFolder()`

- 用 `FolderPickerDialog picker(savedDir(kImportDirKey), this);` 替换 `getExistingDirectory`；
  取消（返回空）直接 return；其余导入逻辑原样。
- `CMakeLists.txt` Qt 分支源列表追加 `src/folder_picker_dialog.hpp` / `.cpp`（`AUTOMOC` 已开）。

### D3：验证

- 纯逻辑（PNG 过滤 + 自然序）已在 `sortPngNamesNaturally` 覆盖；对话框交互由手动验证（样例目录 + 空目录 + 子目录）。

## Risks / Trade-offs

- [大目录缩略图解码慢] → `QImageReader::setScaledSize` 解码即缩放；几十张 2D 资产量级可接受，未做异步/缓存。
- [双击缩略图误触发导入] → 缩略图 item 不绑定双击行为，只有「选择此文件夹」确认。
- [对话框与 `savedDir` 逻辑重复] → `MainWindow` 在确认后仍走原保存逻辑（`saveDir(kImportDirKey, folder)`）。
