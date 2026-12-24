# Spec Delta

## REMOVED Requirements

### Requirement: Show folder contents while choosing a folder

**Reason**: 自定义文件夹选择器被撤掉，导入重新使用 Windows 原生「选择文件夹」对话框。

**Migration**: 无；用户改在原生对话框中通过路径框输入/粘贴路径选择目录。

### Requirement: Navigate folders inside the picker

**Reason**: 自定义文件夹选择器被撤掉。

**Migration**: 原生对话框自带目录导航。

### Requirement: Confirm or cancel the folder selection

**Reason**: 自定义文件夹选择器被撤掉。

**Migration**: 原生对话框自带「选择文件夹」与「取消」。

### Requirement: Picker starts at the last import folder

**Reason**: 自定义文件夹选择器被撤掉。

**Migration**: 原生对话框仍以最后一次成功导入的目录作为起始目录（`MainWindow` 的 `QSettings` 逻辑保留）。
