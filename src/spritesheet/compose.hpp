#pragma once

#include <QImage>
#include <QSize>
#include <QStringList>
#include <QVector>

namespace sprite_sheet_gen {

// 所有图片里最小的宽/高，作为统一单元格尺寸；空列表返回无效 QSize。
QSize computeCellSize(const QVector<QImage>& images);

// 把图片居中裁切到 cellSize；尺寸已经等于 cellSize 时原样返回。
QImage cropToCell(const QImage& image, const QSize& cellSize);

// 网格尽量接近方形时使用的列数：ceil(sqrt(count))；count <= 0 时返回 1。
int defaultColumns(int count);

// 零 padding、按行主序把 cells 拼成一张 spritesheet。
// 尺寸为 columns * cellW x rows * cellH，底色透明；columns 会被夹紧到 [1, max(1, cells.size())]。
QImage composeSheet(const QVector<QImage>& cells, int columns);

// 插入语义的重排：把 from 处的元素取出并插到 to 处（等价 QList::move）。
void reorder(QVector<QImage>& cells, int from, int to);

// 把文件名按自然序排序（数字段按数值比较，大小写不敏感）：frame_2.png 在 frame_10.png 前。
QStringList sortPngNamesNaturally(const QStringList& file_names);

} // namespace sprite_sheet_gen
