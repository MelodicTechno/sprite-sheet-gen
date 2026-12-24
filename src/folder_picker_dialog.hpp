#pragma once

#include <QDialog>
#include <QString>

class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;

namespace sprite_sheet_gen {

// 带 PNG 缩略图预览的文件夹选择对话框：左侧子文件夹、右侧当前目录 PNG 缩略图网格。
// 确认后通过 selectedDirectory() 返回当前浏览的目录；取消则 exec() != Accepted。
class FolderPickerDialog : public QDialog {
    Q_OBJECT

public:
    explicit FolderPickerDialog(const QString& start_dir, QWidget* parent = nullptr);

    QString selectedDirectory() const;

private slots:
    void goUp();
    void onFolderActivated();

private:
    void setDirectory(const QString& dir);

    QString current_dir_;

    QLineEdit* path_edit_ = nullptr;
    QPushButton* up_button_ = nullptr;
    QListWidget* folder_list_ = nullptr;
    QListWidget* thumb_list_ = nullptr;
    QLabel* count_label_ = nullptr;
};

} // namespace sprite_sheet_gen
