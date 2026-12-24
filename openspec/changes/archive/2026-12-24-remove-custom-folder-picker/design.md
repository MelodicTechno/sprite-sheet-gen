# Design

## Context

见 `proposal.md`。之前 `add-folder-preview-picker` 引入了自定义 `FolderPickerDialog`（用户不满意，撤掉）。
Windows 原生「选择文件夹」对话框（`FOS_PICKFOLDERS`）只显示文件夹，看不到 PNG；改用原生「打开文件」API
+ 按钮改名 + 拦截确定事件来达到「能看到 PNG 的选文件夹」。

## Decisions

### D1：`pickFolderShowingPngFiles(title, start_dir, owner_hwnd)`（`src/native_folder_dialog.{hpp,cpp}`）

- `CoCreateInstance(CLSID_FileOpenDialog, IID_IFileOpenDialog)`；`GetOptions` 后
  `options = (options | FOS_FORCEFILESYSTEM) & ~FOS_PICKFOLDERS`、`SetOptions`。
- `SetTitle`、`SetOkButtonLabel(L"选择文件夹")`；`SetFileTypes({{L"PNG 图片", L"*.png"}})` + `SetFileTypeIndex(1)`。
- 起始目录：`SHCreateItemFromParsingName(start_dir, …)` + `SetFolder`。
- `IFileDialogEvents` 实现类 `FolderPickEvents`：`OnFileOk` 里用 `IFileOpenDialog::GetSelectedItems` 取第一个选中项，
  `SIGDN_FILESYSPATH` 转路径记到 `chosen`，然后 `pfd->Close(S_OK)` 并返回 `S_FALSE`，
  避免默认行为（打开文件对话框里对文件夹确定 = 进入该文件夹）。没有选中项时返回 `S_OK` 走默认流程。
- `Show(owner)` 之后：`chosen` 为空则退回 `GetResult()`；结果若是文件则取其 `absolutePath()`（所在目录）。
- 失败/取消返回空字符串；`MainWindow` 里空字符串即 return，不改当前内容。
- 备选：改回 `QFileDialog::getExistingDirectory`（放弃：看不到 PNG）；自定义 Qt 选择器（放弃：用户不要）。

### D2：CMake 与接入

- `CMakeLists.txt` Qt 分支加入 `src/native_folder_dialog.{hpp,cpp}`，并 `target_link_libraries(... ole32 shell32 uuid)`（WIN32）。
- `MainWindow::openFolder()` 调 `pickFolderShowingPngFiles("选择包含 PNG 的文件夹", savedDir("import_dir"), winId())`，
  后续过滤/自然序/QImageReader/最小单元格逻辑原样。
- 删除 `folder_picker_dialog.{hpp,cpp}` 与相关 CMake 登记。

## Risks / Trade-offs

- [COM 事件里 `Close()` + `S_FALSE` 的交互若与预期不符（比如点文件夹仍进入而不是返回）] → 需实机点一遍确认；
  若不生效的退路是只保留「选中 PNG → 导入其所在目录」（不依赖 OnFileOk）。
- [用户按路径框输入文件夹路径回车 → 打开对话框默认进入该文件夹而不是选中它] → 进入后点任意 PNG 再确定即可导入该目录；
  空目录需上一级选文件夹本身，可接受。
