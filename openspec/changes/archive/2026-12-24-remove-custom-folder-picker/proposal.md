# Proposal

## Why

自定义的文件夹选择器被撤掉（用户要的是「原生对话框 + 能看到 PNG + 能输入路径」）。Windows 原生
「选择文件夹」对话框用 `FOS_PICKFOLDERS`，会隐藏所有文件；但原生「打开文件」对话框能显示 PNG（大图标视图即缩略图）、
路径框可输入、带后退/前进。所以用打开文件的 API，把确定按钮文案改成「选择文件夹」，点文件夹或任意 PNG 都代表选该文件夹。

## What Changes

- 删除自定义 `src/folder_picker_dialog.{hpp,cpp}`。
- 新增 `src/native_folder_dialog.{hpp,cpp}`：`pickFolderShowingPngFiles()` 用 Win32 COM `IFileOpenDialog`
  - 不加 `FOS_PICKFOLDERS` → 文件可见；文件类型过滤 `*.png`
  - `SetOkButtonLabel("选择文件夹")`
  - `IFileDialogEvents::OnFileOk`：选中文件夹 → 返回该文件夹；选中任意 PNG → 返回其所在目录；取消返回空
- `MainWindow::openFolder()` 改用该函数（起始目录仍为上次导入目录），后续导入逻辑不变。
- `CMakeLists.txt` 登记新源文件并链接 `ole32 shell32 uuid`；`README.md` 同步说明。
- 撤掉 `folder-picker` 能力（归档时从主 specs 移除）。

**Breaking**：无。

## Capabilities

### Modified Capabilities

- `sprite-import`: 新增要求「Native folder chooser shows PNG files」（对话框显示 PNG、按钮为选择文件夹、选中文件夹或文件取所在目录）。

### Removed Capabilities

- `folder-picker`: 自定义带缩略图的文件夹选择器整体移除。

## Impact

- 受影响代码：删除 `src/folder_picker_dialog.{hpp,cpp}`；新增 `src/native_folder_dialog.{hpp,cpp}`；
  修改 `src/main_window.cpp`、`CMakeLists.txt`、`README.md`。
- 依赖：新增系统库链接 `ole32`、`shell32`、`uuid`（Windows 系统库，无第三方依赖）。
