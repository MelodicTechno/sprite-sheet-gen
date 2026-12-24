#pragma once

#include <QString>

namespace sprite_sheet_gen {

// 用 Windows 原生 IFileOpenDialog 让用户在能看到 PNG 文件的情况下选择文件夹：
// - 不设置 FOS_PICKFOLDERS（文件可见、可用大图标/缩略图视图），并过滤 *.png
// - 对话框里多一个「选择文件夹」按钮：点它直接把当前正在浏览的文件夹作为结果返回
// - 选中任意一张 PNG 点「打开」则返回它所在目录；单点文件夹再确定 = 进入该文件夹（系统默认）
// 取消返回空字符串。
// owner_hwnd 可为 nullptr；否则传 QWidget::winId() 的 HWND。
QString pickFolderShowingPngFiles(const QString& title, const QString& start_dir, void* owner_hwnd);

} // namespace sprite_sheet_gen
