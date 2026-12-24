# Tasks

## 1. 当前文件夹按钮

- [x] 1.1 `FolderPickEvents` 同时实现 `IFileDialogEvents` 与 `IFileDialogControlEvents`（`QueryInterface`/`OnButtonClicked`），保存 `IFileDialog*` 并在按钮回调里 `GetFolder()` + `Close(S_OK)`；验证：`cmake --build --preset qt-debug` 通过
- [x] 1.2 对话框注册自定义按钮「选择文件夹」（`IFileDialogCustomize::AddPushButton`，ID 1001），去掉 `SetOkButtonLabel` 改名；验证：编译通过
- [x] 1.3 手动验证：打开对话框能看到 PNG 与底部「选择文件夹」按钮 → 进入 `assets` 点「选择文件夹」→ 直接导入 13 张（不点文件也行）
- [x] 1.4 手动验证：进入不含 PNG 的目录点「选择文件夹」→ 弹「这个文件夹里没有 PNG 图片。」且当前列表不变；选一张 PNG 点「打开」仍导入其所在目录；取消不改内容
- [x] 1.5 `README.md` 使用说明同步（「选择文件夹」按钮语义、空目录提示）
