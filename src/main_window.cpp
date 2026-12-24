#include "main_window.hpp"

#include <QAction>
#include <QComboBox>
#include <QCoreApplication>
#include <QDir>
#include <QEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QImageReader>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QSettings>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStatusBar>
#include <QToolBar>

#include <algorithm>
#include <utility>

#include "native_folder_dialog.hpp"
#include "sheet_preview_widget.hpp"
#include "sprite-sheet-gen/version.hpp"
#include "spritesheet/compose.hpp"

namespace sprite_sheet_gen {

namespace {

constexpr int kUndoLimit = 50;
const char* const kImportDirKey = "import_dir";
const char* const kExportDirKey = "export_dir";

QString savedDir(const char* key) {
    QSettings settings;
    return settings.value(QString::fromLatin1(key)).toString();
}

void saveDir(const char* key, const QString& dir) {
    QSettings settings;
    settings.setValue(QString::fromLatin1(key), dir);
}

} // namespace

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle(QStringLiteral("sprite-sheet-gen ") + QString::fromUtf8(kVersion));
    resize(900, 640);

    auto* toolbar = addToolBar(QStringLiteral("main"));
    toolbar->setMovable(false);

    open_button_ = new QPushButton(QStringLiteral("打开文件夹"), this);
    export_button_ = new QPushButton(QStringLiteral("导出"), this);
    export_button_->setEnabled(false);

    undo_action_ = toolbar->addAction(QStringLiteral("撤销"));
    undo_action_->setShortcut(QKeySequence::Undo);
    undo_action_->setEnabled(false);
    redo_action_ = toolbar->addAction(QStringLiteral("重做"));
    redo_action_->setShortcut(QKeySequence::Redo);
    redo_action_->setEnabled(false);

    columns_box_ = new QSpinBox(this);
    columns_box_->setPrefix(QStringLiteral("列数 "));
    columns_box_->setRange(1, 1);
    columns_box_->setValue(1);

    zoom_box_ = new QComboBox(this);
    zoom_box_->addItem(QStringLiteral("适应窗口"), -1.0);
    zoom_box_->addItem(QStringLiteral("50%"), 0.5);
    zoom_box_->addItem(QStringLiteral("100%"), 1.0);
    zoom_box_->addItem(QStringLiteral("200%"), 2.0);

    toolbar->addWidget(open_button_);
    toolbar->addSeparator();
    toolbar->addAction(undo_action_);
    toolbar->addAction(redo_action_);
    toolbar->addSeparator();
    toolbar->addWidget(columns_box_);
    toolbar->addSeparator();
    toolbar->addWidget(new QLabel(QStringLiteral("缩放 "), this));
    toolbar->addWidget(zoom_box_);
    toolbar->addSeparator();
    toolbar->addWidget(export_button_);

    preview_ = new SheetPreviewWidget(this);
    scroll_ = new QScrollArea(this);
    scroll_->setWidget(preview_);
    scroll_->setWidgetResizable(false);
    scroll_->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    scroll_->viewport()->installEventFilter(this);
    setCentralWidget(scroll_);

    info_label_ = new QLabel(this);
    statusBar()->addPermanentWidget(info_label_);
    statusBar()->showMessage(QStringLiteral("打开一个装有 PNG 图片的文件夹开始"));

    connect(open_button_, &QPushButton::clicked, this, &MainWindow::openFolder);
    connect(export_button_, &QPushButton::clicked, this, &MainWindow::exportSheet);
    connect(columns_box_, &QSpinBox::valueChanged, this, &MainWindow::onColumnsChanged);
    connect(preview_, &SheetPreviewWidget::reorderRequested, this, &MainWindow::onReorderRequested);
    connect(undo_action_, &QAction::triggered, this, &MainWindow::undo);
    connect(redo_action_, &QAction::triggered, this, &MainWindow::redo);
    connect(zoom_box_, &QComboBox::currentIndexChanged, this, &MainWindow::onZoomChanged);

    updateInfoLabel();
}

bool MainWindow::eventFilter(QObject* watched, QEvent* event) {
    if (watched == scroll_->viewport() && event->type() == QEvent::Resize) {
        applyZoom();
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::openFolder() {
    const QString folder = pickFolderShowingPngFiles(
        QStringLiteral("选择包含 PNG 的文件夹"), savedDir(kImportDirKey),
        reinterpret_cast<void*>(winId()));
    if (folder.isEmpty()) {
        return;
    }

    // 非递归读取该层文件，筛出 .png（后缀大小写不敏感），再按自然序排序。
    const QFileInfoList entries = QDir(folder).entryInfoList(QDir::Files);
    QStringList png_names;
    for (const QFileInfo& info : entries) {
        if (info.suffix().compare(QStringLiteral("png"), Qt::CaseInsensitive) == 0) {
            png_names.append(info.fileName());
        }
    }
    if (png_names.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("没有 PNG"),
                                 QStringLiteral("这个文件夹里没有 PNG 图片。"));
        return;
    }
    png_names = sortPngNamesNaturally(png_names);

    QVector<QImage> images;
    QStringList skipped;
    for (const QString& name : png_names) {
        const QString path = QDir(folder).filePath(name);
        QImageReader reader(path);
        reader.setAutoTransform(false);
        const QImage image = reader.read();
        if (image.isNull()) {
            skipped.append(name);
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

    saveDir(kImportDirKey, folder);

    const QSize cell = computeCellSize(images);
    QVector<QImage> cells;
    cells.reserve(images.size());
    for (const QImage& image : images) {
        cells.append(cropToCell(image, cell));
    }

    const int new_columns = defaultColumns(static_cast<int>(cells.size()));
    setCells(std::move(cells), new_columns);
    statusBar()->showMessage(QStringLiteral("载入 %1 张图片，单元格 %2x%3")
                                 .arg(cells_.size())
                                 .arg(cell.width())
                                 .arg(cell.height()));
}

void MainWindow::setCells(QVector<QImage> cells, int columns) {
    if (!cells_.isEmpty()) {
        // 导入新文件夹也可撤销：记下上一组 sprites 与列数。
        pushUndoSnapshot();
    } else {
        undo_stack_.clear();
        redo_stack_.clear();
    }
    cells_ = std::move(cells);
    columns_ = std::clamp(columns, 1, static_cast<int>(cells_.size()));

    const QSignalBlocker blocker(columns_box_);
    columns_box_->setRange(1, static_cast<int>(cells_.size()));
    columns_box_->setValue(columns_);

    export_button_->setEnabled(!cells_.isEmpty());
    refreshView();
}

void MainWindow::pushUndoSnapshot() {
    undo_stack_.push_back(SheetState{cells_, columns_});
    if (static_cast<int>(undo_stack_.size()) > kUndoLimit) {
        undo_stack_.erase(undo_stack_.begin());
    }
    redo_stack_.clear();
}

void MainWindow::restoreState(const SheetState& state) {
    cells_ = state.cells;
    columns_ = std::clamp(state.columns, 1, std::max(1, static_cast<int>(cells_.size())));

    const QSignalBlocker blocker(columns_box_);
    columns_box_->setRange(1, std::max(1, static_cast<int>(cells_.size())));
    columns_box_->setValue(columns_);
    export_button_->setEnabled(!cells_.isEmpty());
    refreshView();
}

void MainWindow::undo() {
    if (undo_stack_.empty()) {
        return;
    }
    redo_stack_.push_back(SheetState{cells_, columns_});
    const SheetState state = undo_stack_.back();
    undo_stack_.pop_back();
    restoreState(state);
    statusBar()->showMessage(QStringLiteral("已撤销"));
}

void MainWindow::redo() {
    if (redo_stack_.empty()) {
        return;
    }
    undo_stack_.push_back(SheetState{cells_, columns_});
    const SheetState state = redo_stack_.back();
    redo_stack_.pop_back();
    restoreState(state);
    statusBar()->showMessage(QStringLiteral("已重做"));
}

void MainWindow::onColumnsChanged(int columns) {
    if (cells_.isEmpty()) {
        return;
    }
    const int clamped = std::clamp(columns, 1, static_cast<int>(cells_.size()));
    if (clamped == columns_) {
        return;
    }
    pushUndoSnapshot();
    columns_ = clamped;
    refreshView();
}

void MainWindow::onReorderRequested(int from, int to) {
    if (from == to || from < 0 || to < 0 || from >= cells_.size() || to >= cells_.size()) {
        return;
    }
    pushUndoSnapshot();
    reorder(cells_, from, to);
    refreshView();
    statusBar()->showMessage(QStringLiteral("已调整顺序：%1 -> %2").arg(from + 1).arg(to + 1));
}

void MainWindow::exportSheet() {
    if (cells_.isEmpty()) {
        return;
    }
    QString base_dir = savedDir(kExportDirKey);
    if (base_dir.isEmpty()) {
        base_dir = savedDir(kImportDirKey);
    }
    if (base_dir.isEmpty()) {
        base_dir = QDir::currentPath();
    }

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

    saveDir(kExportDirKey, target_info.absolutePath());
    statusBar()->showMessage(QStringLiteral("已导出：%1").arg(path));
}

QSize MainWindow::currentSheetSize() const {
    if (cells_.isEmpty()) {
        return {};
    }
    const QSize cell = cells_.first().size();
    const int columns = std::clamp(columns_, 1, static_cast<int>(cells_.size()));
    const int rows = (static_cast<int>(cells_.size()) + columns - 1) / columns;
    return QSize(columns * cell.width(), rows * cell.height());
}

void MainWindow::onZoomChanged() {
    applyZoom();
}

void MainWindow::applyZoom() {
    if (applying_zoom_) {
        return;
    }
    const QSize sheet = currentSheetSize();
    if (sheet.isEmpty()) {
        return;
    }
    applying_zoom_ = true;

    double factor = zoom_box_->currentData().toDouble();
    if (factor < 0.0) { // 适应窗口：等比缩小以完整显示，但不超过 100%
        const QSize viewport = scroll_->viewport()->size();
        const double fit_w = viewport.width() > 0 ? static_cast<double>(viewport.width() - 4) / sheet.width() : 1.0;
        const double fit_h = viewport.height() > 0 ? static_cast<double>(viewport.height() - 4) / sheet.height() : 1.0;
        factor = std::min({1.0, fit_w, fit_h});
        factor = std::max(factor, 0.05);
    }
    preview_->setScale(factor);

    applying_zoom_ = false;
}

void MainWindow::updateInfoLabel() {
    if (cells_.isEmpty()) {
        info_label_->setText(QStringLiteral("未导入图片"));
        return;
    }
    const QSize sheet = currentSheetSize();
    info_label_->setText(QStringLiteral("%1 帧 · %2×%3").arg(cells_.size()).arg(sheet.width()).arg(sheet.height()));
}

void MainWindow::refreshView() {
    preview_->setSprites(cells_, columns_);
    applyZoom();
    updateInfoLabel();
    undo_action_->setEnabled(!undo_stack_.empty());
    redo_action_->setEnabled(!redo_stack_.empty());
}

} // namespace sprite_sheet_gen
