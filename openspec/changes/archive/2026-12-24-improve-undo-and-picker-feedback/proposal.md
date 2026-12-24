# Proposal

## Why

- 选了新文件夹导入后，之前的撤销历史被清空，想退回上一个文件夹/上一次排布做不到；用户期望导入后「撤销」是亮的。
- 在原生选择对话框里选了没有 PNG 的文件夹时，对话框直接关掉才弹提示，用户还得重新点「打开文件夹」再选一次。

## What Changes

- 导入新文件夹时把上一组 sprites + 列数压入撤销栈（首次导入无处可撤销，撤销仍为灰）；撤销/重做会恢复对应的
  帧列表、列数（SpinBox 范围/值同步）与导出按钮可用状态。
- 在原生选择对话框内校验所选文件夹是否含 PNG：没有则弹「这个文件夹里没有 PNG 图片。」并**保持对话框打开**，
  用户可继续浏览/选择；有 PNG 才关闭并返回目录。
- `README.md` 相应说明。

**Breaking**：无。

## Capabilities

### Modified Capabilities

- `spritesheet-layout`: 「Undo and redo for arrangement changes」更新为包含导入也可撤销（首次导入无历史）。
- `sprite-import`: 「Native folder chooser shows PNG files」补充——选中无 PNG 的文件夹时提示并保持对话框打开。

## Impact

- 受影响代码：`src/main_window.{hpp,cpp}`、`src/native_folder_dialog.cpp`、`README.md`。
- 依赖：无变化。
