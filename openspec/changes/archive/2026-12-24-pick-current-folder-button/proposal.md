# Proposal

## Why

当前原生的「打开文件」对话框里，单击文件夹再按确定只会**进入**该文件夹，不会把它当结果返回；
用户必须点中某个 PNG 才能导入，想选一个（尚未含 PNG 的）文件夹做不到。

## What Changes

- 在原生对话框里加一个自定义按钮「选择文件夹」：点它直接把**当前正在浏览的文件夹**作为结果返回。
- 保持：文件可见（过滤 `*.png`）、路径框可输入、后退/前进（系统原生）；选中 PNG 后按「打开」仍导入其所在目录。
- 空文件夹：确认后走现有「这个文件夹里没有 PNG 图片」提示，不改动当前列表。

**Breaking**：无。

## Capabilities

### Modified Capabilities

- `sprite-import`: 「Native folder chooser shows PNG files」更新——新增「选择文件夹」按钮返回当前浏览目录；说明空目录提示。

## Impact

- 受影响代码：`src/native_folder_dialog.{hpp,cpp}`（事件对象同时实现 `IFileDialogEvents` + `IFileDialogControlEvents`，`IFileDialogCustomize::AddPushButton`）、`README.md`。
- 依赖：无变化。
