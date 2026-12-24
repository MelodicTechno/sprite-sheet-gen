#include "folder_picker_dialog.hpp"

#include <QDir>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QIcon>
#include <QImage>
#include <QImageReader>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPixmap>
#include <QPushButton>
#include <QSize>
#include <QSplitter>
#include <QVBoxLayout>

#include "spritesheet/compose.hpp"

namespace sprite_sheet_gen {

namespace {

constexpr int kThumbnailSize = 96;

QPixmap loadThumbnail(const QString& path, const QSize& box) {
    QImageReader reader(path);
    reader.setAutoTransform(false);
    const QSize original = reader.size();
    if (original.isValid() && !original.isEmpty()) {
        QSize scaled = original.scaled(box, Qt::KeepAspectRatio);
        reader.setScaledSize(scaled);
    }
    const QImage image = reader.read();
    if (image.isNull()) {
        return {};
    }
    return QPixmap::fromImage(image);
}

} // namespace

FolderPickerDialog::FolderPickerDialog(const QString& start_dir, QWidget* parent) : QDialog(parent) {
    setWindowTitle(QStringLiteral("选择包含 PNG 的文件夹"));
    resize(820, 560);

    path_edit_ = new QLineEdit(this);
    path_edit_->setReadOnly(true);

    up_button_ = new QPushButton(QStringLiteral("上一级"), this);
    connect(up_button_, &QPushButton::clicked, this, &FolderPickerDialog::goUp);

    auto* nav_row = new QHBoxLayout();
    nav_row->addWidget(new QLabel(QStringLiteral("当前目录："), this));
    nav_row->addWidget(path_edit_, 1);
    nav_row->addWidget(up_button_);

    folder_list_ = new QListWidget(this);
    folder_list_->setMaximumWidth(220);
    connect(folder_list_, &QListWidget::itemActivated, this, &FolderPickerDialog::onFolderActivated);

    thumb_list_ = new QListWidget(this);
    thumb_list_->setViewMode(QListView::IconMode);
    thumb_list_->setIconSize(QSize(kThumbnailSize, kThumbnailSize));
    thumb_list_->setGridSize(QSize(kThumbnailSize + 24, kThumbnailSize + 36));
    thumb_list_->setResizeMode(QListView::Adjust);
    thumb_list_->setMovement(QListView::Static);
    thumb_list_->setUniformItemSizes(true);
    thumb_list_->setWordWrap(true);

    auto* splitter = new QSplitter(this);
    splitter->addWidget(folder_list_);
    splitter->addWidget(thumb_list_);
    splitter->setStretchFactor(1, 1);

    count_label_ = new QLabel(this);

    auto* accept_button = new QPushButton(QStringLiteral("选择此文件夹"), this);
    accept_button->setDefault(true);
    auto* cancel_button = new QPushButton(QStringLiteral("取消"), this);
    connect(accept_button, &QPushButton::clicked, this, &QDialog::accept);
    connect(cancel_button, &QPushButton::clicked, this, &QDialog::reject);

    auto* bottom_row = new QHBoxLayout();
    bottom_row->addWidget(count_label_);
    bottom_row->addStretch(1);
    bottom_row->addWidget(accept_button);
    bottom_row->addWidget(cancel_button);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(nav_row);
    layout->addWidget(splitter, 1);
    layout->addLayout(bottom_row);

    QString dir = start_dir;
    if (dir.isEmpty() || !QFileInfo(dir).isDir()) {
        dir = QDir::homePath();
    }
    setDirectory(dir);
}

QString FolderPickerDialog::selectedDirectory() const {
    return current_dir_;
}

void FolderPickerDialog::goUp() {
    QDir dir(current_dir_);
    if (dir.cdUp()) {
        setDirectory(dir.absolutePath());
    }
}

void FolderPickerDialog::onFolderActivated() {
    QListWidgetItem* item = folder_list_->currentItem();
    if (item == nullptr) {
        return;
    }
    const QString name = item->text();
    const QString next = QDir(current_dir_).filePath(name);
    if (QFileInfo(next).isDir()) {
        setDirectory(next);
    }
}

void FolderPickerDialog::setDirectory(const QString& dir) {
    current_dir_ = QDir(dir).absolutePath();
    path_edit_->setText(QDir::toNativeSeparators(current_dir_));

    QDir directory(current_dir_);
    up_button_->setEnabled(!directory.isRoot());

    folder_list_->clear();
    thumb_list_->clear();

    // 子文件夹
    const QFileInfoList dirs = directory.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
    for (const QFileInfo& info : dirs) {
        folder_list_->addItem(info.fileName());
    }

    // 当前目录的 PNG 缩略图（非递归、后缀大小写不敏感、自然序）
    QStringList png_names;
    const QFileInfoList files = directory.entryInfoList(QDir::Files);
    for (const QFileInfo& info : files) {
        if (info.suffix().compare(QStringLiteral("png"), Qt::CaseInsensitive) == 0) {
            png_names.append(info.fileName());
        }
    }
    png_names = sortPngNamesNaturally(png_names);

    int unreadable = 0;

    for (const QString& name : png_names) {
        const QPixmap thumb = loadThumbnail(directory.filePath(name), QSize(kThumbnailSize, kThumbnailSize));
        auto* item = new QListWidgetItem(QIcon(thumb), name);
        if (thumb.isNull()) {
            item->setToolTip(QStringLiteral("%1（无法读取）").arg(name));
            ++unreadable;
        } else {
            item->setToolTip(name);
        }
        thumb_list_->addItem(item);
    }

    const int readable = static_cast<int>(png_names.size()) - unreadable;
    if (unreadable > 0) {
        count_label_->setText(
            QStringLiteral("%1 张 PNG · %2 张无法读取").arg(readable).arg(unreadable));
    } else {
        count_label_->setText(QStringLiteral("%1 张 PNG").arg(readable));
    }
}

} // namespace sprite_sheet_gen
