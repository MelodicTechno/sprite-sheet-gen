#pragma once

#include <QImage>
#include <QMainWindow>
#include <QString>
#include <QVector>

class QPushButton;
class QSpinBox;

namespace sprite_sheet_gen {

class SheetPreviewWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void openFolder();
    void exportSheet();
    void onColumnsChanged(int columns);
    void onReorderRequested(int from, int to);

private:
    void setCells(QVector<QImage> cells);

    QVector<QImage> cells_;
    int columns_ = 1;
    QString last_dir_;

    SheetPreviewWidget* preview_ = nullptr;
    QPushButton* open_button_ = nullptr;
    QPushButton* export_button_ = nullptr;
    QSpinBox* columns_box_ = nullptr;
};

} // namespace sprite_sheet_gen
