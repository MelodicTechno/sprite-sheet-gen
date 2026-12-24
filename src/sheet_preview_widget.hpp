#pragma once

#include <QImage>
#include <QPoint>
#include <QSize>
#include <QVector>
#include <QWidget>

namespace sprite_sheet_gen {

// 显示零 padding 的 spritesheet 网格；支持用鼠标把某个 sprite 拖到另一格位重排。
// 拖动只在整格索引上生效，松手后画面自然回到网格（无残留偏移）。
class SheetPreviewWidget : public QWidget {
    Q_OBJECT

public:
    explicit SheetPreviewWidget(QWidget* parent = nullptr);

    void setSprites(const QVector<QImage>& cells, int columns);
    // 预览缩放系数（1.0 = 100%）；只影响显示，不影响重排的格位语义。
    void setScale(double scale);
    QSize sizeHint() const override;

signals:
    void reorderRequested(int from, int to);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    QSize cellSize() const;
    QSize sheetSize() const;
    QRect cellRect(int index) const;
    // 光标落在网格内时返回格位索引（可能超出 sprite 数量，即空格位），网格外返回 -1。
    int gridIndexAt(const QPoint& pos) const;

    QVector<QImage> cells_;
    int columns_ = 1;
    double scale_ = 1.0;

    int drag_from_ = -1;
    bool dragging_ = false;
    QPoint press_pos_;
    QPoint drag_pos_;
};

} // namespace sprite_sheet_gen
