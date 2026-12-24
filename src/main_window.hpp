#pragma once

#include <QImage>
#include <QMainWindow>
#include <QSize>
#include <QString>
#include <QVector>

#include <vector>

class QAction;
class QComboBox;
class QLabel;
class QPushButton;
class QScrollArea;
class QSpinBox;

namespace sprite_sheet_gen {

class SheetPreviewWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private slots:
    void openFolder();
    void exportSheet();
    void onColumnsChanged(int columns);
    void onReorderRequested(int from, int to);
    void undo();
    void redo();
    void onZoomChanged();

private:
    struct SheetState {
        QVector<QImage> cells;
        int columns = 1;
    };

    void setCells(QVector<QImage> cells, int columns); // 导入新集合（可撤销）
    void refreshView();                   // 预览 + 信息标签 + 撤销/重做可用性 + 缩放
    void pushUndoSnapshot();
    void restoreState(const SheetState& state);
    void updateInfoLabel();
    void applyZoom();
    QSize currentSheetSize() const;

    QVector<QImage> cells_;
    int columns_ = 1;

    std::vector<SheetState> undo_stack_;
    std::vector<SheetState> redo_stack_;

    SheetPreviewWidget* preview_ = nullptr;
    QScrollArea* scroll_ = nullptr;
    QPushButton* open_button_ = nullptr;
    QPushButton* export_button_ = nullptr;
    QSpinBox* columns_box_ = nullptr;
    QComboBox* zoom_box_ = nullptr;
    QLabel* info_label_ = nullptr;
    QAction* undo_action_ = nullptr;
    QAction* redo_action_ = nullptr;
    bool applying_zoom_ = false;
};

} // namespace sprite_sheet_gen
