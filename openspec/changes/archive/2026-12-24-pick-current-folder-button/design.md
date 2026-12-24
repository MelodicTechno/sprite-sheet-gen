# Design

## Context

`pickFolderShowingPngFiles()` 目前用 `IFileOpenDialog`（不加 `FOS_PICKFOLDERS`）并用 `OnFileOk` 拦截；
实测 Windows 在打开文件模式下单击文件夹 + 确定会造成「进入文件夹」而不触发结果返回，所以选文件夹失败。

## Decisions

- 用 `IFileDialogCustomize::AddPushButton(id=1001, L"选择文件夹")`（包在 `StartVisualGroup/EndVisualGroup` 里）加自定义按钮。
- 事件对象改为同时继承 `IFileDialogEvents` 和 `IFileDialogControlEvents`（`QueryInterface` 两个 IID 都要答），
  因为自定义按钮的点击回调在 `IFileDialogControlEvents::OnButtonClicked(IFileDialogCustomize*, DWORD dwIDCtl)`；
  在回调里用保存的 `IFileDialog*` 调 `GetFolder()` 取当前浏览目录 → 记入 `chosen` → `Close(S_OK)`。
- 取消 `SetOkButtonLabel("选择文件夹")`：系统「打开」按钮继续保持原生语义（打开选中的 PNG → 其所在目录），
  避免两个同名按钮。
- `OnFileOk` 逻辑保留（选中 PNG 时取所在目录；选中文件夹时若被调用则同样处理）。
- 空目录由 `MainWindow::openFolder()` 现有的「这个文件夹里没有 PNG 图片。」提示处理，不改列表。

## Risks / Trade-offs

- [自定义按钮位置/样式由系统决定（在对话框底部命令区）] → 可接受，系统原生风格。
- [`OnButtonClicked` 若系统未回调（控件 ID 未注册）] → 需实机验证；退路：把按钮换成 `AddCommandLinkButton` 或保留原生「打开」选 PNG 的方式。
