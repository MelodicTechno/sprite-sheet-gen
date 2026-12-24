#pragma once

#include <QString>

namespace sprite_sheet_gen {

// 用 Windows 原生 IFileOpenDialog 让用户在能看到 PNG 文件的情况下选择文件夹：
// - 不设置 FOS_PICKFOLDERS（文件可见、可用大图标/缩略图视图），并过滤 *.png
// - OK 按钮文案改成「选择文件夹」
// - 在列表里选中一个文件夹，或选中任意一张 PNG，点「选择文件夹」都返回该文件夹（文件取其所在目录）
// 取消返回空字符串。
// owner_hwnd 可为 nullptr；否则传 QWidget::winId() 的 HWND。
QString pickFolderShowingPngFiles(const QString& title, const QString& start_dir, void* owner_hwnd);

} // namespace sprite_sheet_gen
