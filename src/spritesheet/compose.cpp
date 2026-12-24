#include "compose.hpp"

#include <QCollator>
#include <QPainter>
#include <QRect>
#include <QtGlobal>

#include <algorithm>
#include <cmath>

namespace sprite_sheet_gen {

QSize computeCellSize(const QVector<QImage>& images) {
    if (images.isEmpty()) {
        return {};
    }
    int min_width = images.first().width();
    int min_height = images.first().height();
    for (const QImage& image : images) {
        min_width = std::min(min_width, image.width());
        min_height = std::min(min_height, image.height());
    }
    return QSize(min_width, min_height);
}

QImage cropToCell(const QImage& image, const QSize& cellSize) {
    if (image.size() == cellSize) {
        return image;
    }
    const int x = (image.width() - cellSize.width()) / 2;
    const int y = (image.height() - cellSize.height()) / 2;
    return image.copy(QRect(x, y, cellSize.width(), cellSize.height()));
}

int defaultColumns(int count) {
    if (count <= 0) {
        return 1;
    }
    const int side = static_cast<int>(std::ceil(std::sqrt(static_cast<double>(count))));
    return std::max(1, side);
}

QImage composeSheet(const QVector<QImage>& cells, int columns) {
    if (cells.isEmpty()) {
        return {};
    }
    const QSize cell = cells.first().size();
    const int effective_columns = std::clamp(columns, 1, static_cast<int>(cells.size()));
    const int rows = (static_cast<int>(cells.size()) + effective_columns - 1) / effective_columns;

    QImage sheet(effective_columns * cell.width(), rows * cell.height(), QImage::Format_ARGB32_Premultiplied);
    sheet.fill(Qt::transparent);

    QPainter painter(&sheet);
    for (int i = 0; i < cells.size(); ++i) {
        const int col = i % effective_columns;
        const int row = i / effective_columns;
        painter.drawImage(QPoint(col * cell.width(), row * cell.height()), cells.at(i));
    }
    return sheet;
}

void reorder(QVector<QImage>& cells, int from, int to) {
    if (from < 0 || from >= cells.size() || to < 0 || to >= cells.size() || from == to) {
        return;
    }
    cells.move(from, to);
}

QStringList sortPngNamesNaturally(const QStringList& file_names) {
    QStringList sorted = file_names;
    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    std::sort(sorted.begin(), sorted.end(), [&collator](const QString& a, const QString& b) {
        const int result = collator.compare(a, b);
        if (result != 0) {
            return result < 0;
        }
        // 自然序判定相等时退回普通字符串序，保证结果确定。
        return a < b;
    });
    return sorted;
}

} // namespace sprite_sheet_gen
