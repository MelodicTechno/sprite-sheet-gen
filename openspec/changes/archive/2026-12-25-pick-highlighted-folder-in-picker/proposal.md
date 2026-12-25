# Proposal

## Why

在文件夹上一级，单击选中一个子文件夹后点「选择文件夹」按钮，目前按钮只取「当前浏览目录」（也就是上一级），
不会选中你高亮的那个文件夹，必须双击进去再点。

## What Changes

- 「选择文件夹」按钮改为：列表里当前高亮选中的是文件夹 → 就用它；否则（没有选中项 / 选中项是文件）→ 用当前浏览目录。
- 其余逻辑不变：目录里没有 PNG 时弹提示并保持对话框打开；选中 PNG 点「打开」仍导入其所在目录。

**Breaking**：无。

## Capabilities

### Modified Capabilities

- `sprite-import`: 「Native folder chooser shows PNG files」补充——选中子文件夹时「选择文件夹」按钮返回该子文件夹。

## Impact

- 受影响代码：`src/native_folder_dialog.cpp`（抽出 `selectedItemPath()` / `currentFolderPath()`，`OnButtonClicked` 优先取高亮文件夹）、`README.md`。
- 依赖：无变化。
