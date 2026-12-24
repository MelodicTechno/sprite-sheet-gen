# Tasks

## 1. 文件夹选择对话框

- [x] 1.1 新增 `src/folder_picker_dialog.{hpp,cpp}`：`setDirectory()` 列子文件夹 + 当前目录 PNG 缩略图网格（`QImageReader::setScaledSize` 缩到 ≤96px）与「N 张 PNG」计数；验证：对样例目录 `assets` 打开时显示 13 张缩略图、计数 13、不列 `notes.txt`/`photo.jpg`
- [x] 1.2 导航：双击子文件夹进入、`上一级`按钮回上级（根目录时禁用）、路径框同步；验证：从 `assets` 上一级到样例根目录，再双击 `assets` 进入，缩略图随之更新
- [x] 1.3 确认/取消：`selected_directory()` + 默认按钮「选择此文件夹」/「取消」；验证：取消后返回空、应用预览不变
- [x] 1.4 空目录也能打开并选择（显示 0 张 PNG，确认后走现有「该文件夹没有 PNG」提示）；验证：选一个无 PNG 目录确认，出现提示且当前列表不变

## 2. 接入主窗口

- [x] 2.1 `MainWindow::openFolder()` 改用 `FolderPickerDialog`（起始目录 `savedDir("import_dir")`，为空用 `QDir::homePath()`），取消直接返回；`CMakeLists.txt` Qt 分支登记新源文件；验证：`cmake --build --preset qt-debug` 通过，确认后导入流程与此前一致
- [x] 2.2 更新 `README.md` 使用说明：选文件夹时可在对话框里看到 PNG 缩略图与子文件夹；验证：文档描述与实际行为一致

## 3. 集成验证

- [x] 3.1 手动走一遍：打开选择器 → 看到 `assets_natural` 的缩略图 → 上一级 → 进入别的目录 → 取消 → 重新打开并确认导入 → 重启应用后对话框仍默认在上次导入目录
