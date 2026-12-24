#include "sheet_preview_widget.hpp"

#include <QApplication>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>

#include <algorithm>

namespace sprite_sheet_gen {

SheetPreviewWidget::SheetPreviewWidget(QWidget* parent) : QWidget(parent) {
    setFocusPolicy(Qt::StrongFocus);
    setMinimumSize(1, 1);
}

void SheetPreviewWidget::setSprites(const QVector<QImage>& cells, int columns) {
    cells_ = cells;
    columns_ = std::clamp(columns, 1, std::max(1, static_cast<int>(cells_.size())));
    drag_from_ = -1;
    dragging_ = false;
    resize(sizeHint());
    updateGeometry();
    update();
}

void SheetPreviewWidget::setScale(double scale) {
    scale_ = std::clamp(scale, 0.05, 16.0);
    resize(sizeHint());
    updateGeometry();
    update();
}

QSize SheetPreviewWidget::sizeHint() const {
    const QSize sheet = sheetSize();
    if (sheet.isEmpty()) {
        return {};
    }
    return QSize(static_cast<int>(sheet.width() * scale_), static_cast<int>(sheet.height() * scale_));
}

QSize SheetPreviewWidget::cellSize() const {
    if (cells_.isEmpty()) {
        return {};
    }
    return cells_.first().size();
}

QSize SheetPreviewWidget::sheetSize() const {
    if (cells_.isEmpty()) {
        return {};
    }
    const QSize cell = cellSize();
    const int columns = std::clamp(columns_, 1, static_cast<int>(cells_.size()));
    const int rows = (static_cast<int>(cells_.size()) + columns - 1) / columns;
    return QSize(columns * cell.width(), rows * cell.height());
}

QRect SheetPreviewWidget::cellRect(int index) const {
    const QSize cell = cellSize();
    const int columns = std::clamp(columns_, 1, std::max(1, static_cast<int>(cells_.size())));
    const int column = index % columns;
    const int row = index / columns;
    return QRect(column * cell.width(), row * cell.height(), cell.width(), cell.height());
}

int SheetPreviewWidget::gridIndexAt(const QPoint& pos) const {
    if (cells_.isEmpty()) {
        return -1;
    }
    const QSize cell = cellSize();
    const QSize sheet = sheetSize();
    if (pos.x() < 0 || pos.y() < 0 || pos.x() >= sheet.width() || pos.y() >= sheet.height()) {
        return -1;
    }
    const int columns = std::clamp(columns_, 1, static_cast<int>(cells_.size()));
    return (pos.y() / cell.height()) * columns + (pos.x() / cell.width());
}

void SheetPreviewWidget::paintEvent(QPaintEvent* /*event*/) {
    if (cells_.isEmpty()) {
        return;
    }
    QPainter painter(this);
    painter.scale(scale_, scale_);

    const QSize sheet = sheetSize();
    painter.fillRect(QRect(QPoint(0, 0), sheet), QColor(60, 60, 60));

    for (int i = 0; i < cells_.size(); ++i) {
        if (dragging_ && i == drag_from_) {
            continue; // 被拖动的格位改为跟随光标绘制
        }
        painter.drawImage(cellRect(i).topLeft(), cells_.at(i));
    }

    if (dragging_) {
        const QPoint offset = drag_pos_ - press_pos_;
        painter.setOpacity(0.6);
        painter.drawImage(cellRect(drag_from_).topLeft() + offset, cells_.at(drag_from_));
        painter.setOpacity(1.0);

        const int target = gridIndexAt(drag_pos_);
        if (target >= 0) {
            const int clamped = std::min(target, static_cast<int>(cells_.size()) - 1);
            painter.setPen(QPen(QColor(255, 160, 0), 2));
            painter.setBrush(Qt::NoBrush);
            painter.drawRect(cellRect(clamped).adjusted(1, 1, -1, -1));
        }
    }
}

void SheetPreviewWidget::mousePressEvent(QMouseEvent* event) {
    if (event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }
    const QPoint pos = (event->position() / scale_).toPoint();
    const int index = gridIndexAt(pos);
    if (index < 0 || index >= cells_.size()) {
        QWidget::mousePressEvent(event);
        return;
    }
    drag_from_ = index;
    press_pos_ = pos;
    drag_pos_ = pos;
    dragging_ = false;
    setFocus(Qt::MouseFocusReason);
    event->accept();
}

void SheetPreviewWidget::mouseMoveEvent(QMouseEvent* event) {
    if (drag_from_ < 0 || !(event->buttons() & Qt::LeftButton)) {
        QWidget::mouseMoveEvent(event);
        return;
    }
    const QPoint pos = (event->position() / scale_).toPoint();
    if (!dragging_ && (pos - press_pos_).manhattanLength() >= QApplication::startDragDistance()) {
        dragging_ = true;
    }
    if (dragging_) {
        drag_pos_ = pos;
        update();
    }
    event->accept();
}

void SheetPreviewWidget::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() != Qt::LeftButton || drag_from_ < 0) {
        QWidget::mouseReleaseEvent(event);
        return;
    }
    if (dragging_) {
        const int target = gridIndexAt((event->position() / scale_).toPoint());
        if (target >= 0) {
            const int clamped = std::min(target, static_cast<int>(cells_.size()) - 1);
            if (clamped != drag_from_) {
                emit reorderRequested(drag_from_, clamped);
            }
        }
    }
    drag_from_ = -1;
    dragging_ = false;
    update();
    event->accept();
}

void SheetPreviewWidget::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_Escape && drag_from_ >= 0) {
        drag_from_ = -1;
        dragging_ = false;
        update();
        event->accept();
        return;
    }
    QWidget::keyPressEvent(event);
}

} // namespace sprite_sheet_gen
