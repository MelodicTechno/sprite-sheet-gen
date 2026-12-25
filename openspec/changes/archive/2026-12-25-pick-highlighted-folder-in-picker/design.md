# Design

## Context

`FolderPickEvents::OnButtonClicked` 之前只用 `IFileDialog::GetFolder()` 取当前浏览目录；列表里高亮的子文件夹被忽略。

## Decisions

- 从 `OnFileOk` 抽出 `selectedItemPath(IFileDialog*)`（`IFileOpenDialog::GetSelectedItems` 取第一项 → `SIGDN_FILESYSPATH`）
  与 `currentFolderPath(IFileDialog*)`（`GetFolder()`）。
- `OnButtonClicked` 逻辑：
  1. `candidate = selectedItemPath(dialog_)`；若它不是目录（例如选中的是 PNG 文件）则清空；
  2. `candidate` 为空时回退 `currentFolderPath(dialog_)`；
  3. `folderHasPng(candidate)` → `chosen = candidate; Close(S_OK)`；否则弹「这个文件夹里没有 PNG 图片。」并保持对话框打开。
- `OnFileOk` 用 `selectedItemPath` 复用；其余不变。

## Risks / Trade-offs

- [用户高亮的是上一级里的空文件夹 → 按规则会弹「没有 PNG」并留在对话框里] → 符合预期（确实没有可导入的图）。
