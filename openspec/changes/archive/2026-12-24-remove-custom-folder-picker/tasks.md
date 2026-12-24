# Tasks

## 1. 撤回自定义选择器并换成原生「打开文件 API + 选文件夹」

- [x] 1.1 删除 `src/folder_picker_dialog.{hpp,cpp}` 与 CMake 登记；验证：`cmake --build --preset qt-debug` 通过
- [x] 1.2 新增 `src/native_folder_dialog.{hpp,cpp}`：`IFileOpenDialog`（不加 `FOS_PICKFOLDERS`、过滤 `*.png`、`SetOkButtonLabel("选择文件夹")`、`OnFileOk` 拦截选中文件夹/文件取目录）+ CMake 链接 `ole32 shell32 uuid`；验证：编译链接通过
- [x] 1.3 `MainWindow::openFolder()` 改调 `pickFolderShowingPngFiles(...)`；验证：`cmake --build --preset qt-debug` 通过
- [x] 1.4 `README.md` 使用说明更新为原生对话框（显示 PNG 文件、按钮为「选择文件夹」、选文件夹或 PNG 即导入该目录）
- [x] 1.5 手动验证：打开对话框能看到 `assets` 里的 PNG（切大图标视图有缩略图）、路径框可输入、按钮文字为「选择文件夹」；点选文件夹或某张 PNG 后确定 → 导入该目录全部 PNG（坏图跳过提示）；取消不改当前内容

## 2. 集成验证

- [x] 2.1 手动验证后退/前进与路径框输入在原生对话框里正常（系统自带），确认导入结果与之前一致
