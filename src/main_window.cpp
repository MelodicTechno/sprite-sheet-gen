#include "main_window.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QImageReader>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStatusBar>
#include <QToolBar>

#include <algorithm>
#include <utility>

#include "sheet_preview_widget.hpp"
#include "sprite-sheet-gen/version.hpp"
#include "spritesheet/compose.hpp"

namespace sprite_sheet_gen {

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle(QStringLiteral("sprite-sheet-gen ") + QString::fromUtf8(kVersion));
    resize(900, 640);

    auto* toolbar = addToolBar(QStringLiteral("main"));
    toolbar->setMovable(false);

    open_button_ = new QPushButton(QStringLiteral("打开文件夹"), this);
    export_button_ = new QPushButton(QStringLiteral("导出"), this);
    export_button_->setEnabled(false);

    columns_box_ = new QSpinBox(this);
    columns_box_->setPrefix(QStringLiteral("列数 "));
    columns_box_->setRange(1, 1);
    columns_box_->setValue(1);

    toolbar->addWidget(open_button_);
    toolbar->addSeparator();
    toolbar->addWidget(columns_box_);
    toolbar->addSeparator();
    toolbar->addWidget(export_button_);

    preview_ = new SheetPreviewWidget(this);
    auto* scroll = new QScrollArea(this);
    scroll->setWidget(preview_);
    scroll->setWidgetResizable(false);
    scroll->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    setCentralWidget(scroll);

    connect(open_button_, &QPushButton::clicked, this, &MainWindow::openFolder);
    connect(export_button_, &QPushButton::clicked, this, &MainWindow::exportSheet);
    connect(columns_box_, &QSpinBox::valueChanged, this, &MainWindow::onColumnsChanged);
    connect(preview_, &SheetPreviewWidget::reorderRequested, this, &MainWindow::onReorderRequested);

    statusBar()->showMessage(QStringLiteral("打开一个装有 PNG 图片的文件夹开始"));
}

void MainWindow::openFolder() {
    const QString folder = QFileDialog::getExistingDirectory(
        this, QStringLiteral("选择包含 PNG 的文件夹"), last_dir_);
    if (folder.isEmpty()) {
        return;
    }
    last_dir_ = folder;

    // 非递归读取该层文件，按文件名升序。
    const QFileInfoList entries = QDir(folder).entryInfoList(QDir::Files, QDir::Name);
    QStringList png_files;
    for (const QFileInfo& info : entries) {
        if (info.suffix().compare(QStringLiteral("png"), Qt::CaseInsensitive) == 0) {
            png_files.append(info.absoluteFilePath());
        }
    }
    if (png_files.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("没有 PNG"),
                                 QStringLiteral("这个文件夹里没有 PNG 图片。"));
        return;
    }

    QVector<QImage> images;
    QStringList skipped;
    for (const QString& path : png_files) {
        QImageReader reader(path);
        reader.setAutoTransform(false);
        const QImage image = reader.read();
        if (image.isNull()) {
            skipped.append(QFileInfo(path).fileName());
            continue;
        }
        images.append(image);
    }
    if (!skipped.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("已跳过无法读取的文件"),
                             QStringLiteral("以下 PNG 无法读取，已跳过：\n") + skipped.join(QLatin1Char('\n')));
    }
    if (images.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("没有可用图片"),
                                 QStringLiteral("没有成功载入任何 PNG，当前内容保持不变。"));
        return;
    }

    const QSize cell = computeCellSize(images);
    QVector<QImage> cells;
    cells.reserve(images.size());
    for (const QImage& image : images) {
        cells.append(cropToCell(image, cell));
    }

    columns_ = defaultColumns(static_cast<int>(cells.size()));
    setCells(std::move(cells));
    statusBar()->showMessage(QStringLiteral("载入 %1 张图片，单元格 %2x%3")
                                 .arg(cells_.size())
                                 .arg(cell.width())
                                 .arg(cell.height()));
}

void MainWindow::setCells(QVector<QImage> cells) {
    cells_ = std::move(cells);
    columns_ = std::clamp(columns_, 1, static_cast<int>(cells_.size()));

    const QSignalBlocker blocker(columns_box_);
    columns_box_->setRange(1, static_cast<int>(cells_.size()));
    columns_box_->setValue(columns_);

    export_button_->setEnabled(!cells_.isEmpty());
    preview_->setSprites(cells_, columns_);
}

void MainWindow::onColumnsChanged(int columns) {
    if (cells_.isEmpty()) {
        return;
    }
    columns_ = std::clamp(columns, 1, static_cast<int>(cells_.size()));
    preview_->setSprites(cells_, columns_);
}

void MainWindow::onReorderRequested(int from, int to) {
    reorder(cells_, from, to);
    preview_->setSprites(cells_, columns_);
    statusBar()->showMessage(QStringLiteral("已调整顺序：%1 -> %2").arg(from + 1).arg(to + 1));
}

void MainWindow::exportSheet() {
    if (cells_.isEmpty()) {
        return;
    }
    const QString base_dir = last_dir_.isEmpty() ? QDir::currentPath() : last_dir_;
    QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出 spritesheet"),
        QDir(base_dir).filePath(QStringLiteral("spritesheet.png")),
        QStringLiteral("PNG Image (*.png)"));
    if (path.isEmpty()) {
        return;
    }
    if (!path.endsWith(QStringLiteral(".png"), Qt::CaseInsensitive)) {
        path += QStringLiteral(".png");
    }

    const QImage sheet = composeSheet(cells_, columns_);

    // 先写同目录下的临时文件，成功后再替换目标，避免留下半成品。
    const QFileInfo target_info(path);
    const QString tmp_path = target_info.dir().filePath(
        QStringLiteral(".%1.tmp-%2").arg(target_info.fileName()).arg(QCoreApplication::applicationPid()));

    if (!sheet.save(tmp_path, "PNG")) {
        QFile::remove(tmp_path);
        QMessageBox::critical(this, QStringLiteral("导出失败"),
                              QStringLiteral("无法写入文件：\n") + path);
        return;
    }
    if (QFile::exists(path) && !QFile::remove(path)) {
        QFile::remove(tmp_path);
        QMessageBox::critical(this, QStringLiteral("导出失败"),
                              QStringLiteral("无法覆盖已有文件：\n") + path);
        return;
    }
    if (!QFile::rename(tmp_path, path)) {
        QFile::remove(tmp_path);
        QMessageBox::critical(this, QStringLiteral("导出失败"),
                              QStringLiteral("无法写入文件：\n") + path);
        return;
    }

    last_dir_ = target_info.absolutePath();
    statusBar()->showMessage(QStringLiteral("已导出：%1").arg(path));
}

} // namespace sprite_sheet_gen
