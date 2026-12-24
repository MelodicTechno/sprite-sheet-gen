# Design

## Context

见 `proposal.md` 的 Why 与需求实现假设。当前代码状态：

- `src/main.cpp` 在 `SPRITE_SHEET_GEN_WITH_QT=1` 时只创建一个 `QApplication` + `QLabel`（显示版本号），
  非 Qt 分支保留控制台版本输出。
- `CMakeLists.txt` 在 Qt 分支用 `qt_add_executable` 建目标、`WIN32_EXECUTABLE TRUE`、链接
  `Qt6::Core Qt6::Gui Qt6::Widgets`；未开启 `AUTOMOC`。C++20，命名空间 `sprite_sheet_gen`，
  公开头文件在 `include/sprite-sheet-gen/`，实现源在 `src/`。
- 没有测试框架；验证依赖构建 + 手动运行。
- 构建走 `qt-debug` / `qt-release` preset（MinGW + Qt 6.10.2）。

## Goals / Non-Goals

**Goals:**
- 傻瓜式流程：打开文件夹 → 预览 → 拖动调整 → 导出 PNG，中间无需配置。
- 拼接规则与模型简单可测：纯函数的网格组合逻辑独立于界面。
- 导出像素级等于预览：预览与导出共用同一个合成函数。

**Non-Goals:**
- 不做像素级自由摆放/缩放/旋转，不编辑单个 sprite 像素。
- 不做帧矩形 JSON、不做非 PNG 格式、不做递归子目录导入。
- 不做拖出窗口的撤销/重做栈、不做多 sheet 打包算法（trim/atlas packing）。

## Decisions

### D1：分层——纯逻辑模型 + 预览控件 + 主窗口

新增源文件：

| 文件 | 职责 |
|---|---|
| `src/spritesheet/compose.hpp` / `compose.cpp` | 纯函数：单元格尺寸计算与居中裁切、`ceil(sqrt(n))` 列数计算、网格布局计算、`composeSheet(cells, columns)` 生成 QImage |
| `src/sheet_preview_widget.hpp` / `sheet_preview_widget.cpp` | `SheetPreviewWidget : QWidget`：`paintEvent` 绘制网格、鼠标拖动手势、目标格高亮、发出 `reorderRequested(int from, int to)` |
| `src/main_window.hpp` / `main_window.cpp` | `MainWindow : QMainWindow`：工具栏按钮「打开文件夹」「导出」、列数 `QSpinBox`、预览区、持有 `QVector<QImage> cells_` 与 `int columns_`、导入/导出流程 |
| `src/main.cpp` | Qt 分支只创建 `QApplication` + `MainWindow`；非 Qt 分支保持不变 |

- 备选：全部写进 `main.cpp`（放弃）—— 逻辑与界面耦合，无法单测纯拼接规则；备选：引入 MVP/QML（放弃）—— 过度设计。
- 需要 `AUTOMOC ON`（新类含 `Q_OBJECT`/信号），在 `CMakeLists.txt` 的 Qt 分支里对新源文件生效，
  非 Qt 分支不编译这些文件。

### D2：状态与数据流

- `MainWindow` 持有唯一状态：`cells_`（已裁切到单元格尺寸的 `QImage` 列表，导入顺序即排列顺序）与 `columns_`。
- 导入时：`cellSize = min(width) × min(height)` → 对每张图 `QImage::copy(centerRect)` 居中裁切 →
  `columns_ = ceil(sqrt(n))` → 更新 `QSpinBox` 范围 `[1, n]` 与值 → 通知预览重绘 → 「导出」按钮启用。
- 列数变更：只改 `columns_`，不重排顺序，预览立即重排。
- 重排：`cells_.move(from, to)`（Qt 的 `QList::move` 即「移除并插入到目标索引」语义，与规格的插入语义一致）→ 重绘。
  - 规格场景示例：0 拖到 2 时，`[A,B,C]` → `[B,C,A]`，与「原来 1、2 的 shift 到 0、1」一致。
- 备选：`std::swap` 交换（放弃）—— 与规格里「中间顺次移动」的描述不符。

### D3：导入实现

- 用 `QDir(folder).entryInfoList(QDir::Files, QDir::Name)` 取该层所有文件，再用
  `suffix().compare("png", Qt::CaseInsensitive) == 0` 过滤（比 `nameFilters` 更可控且不依赖平台大小写行为）。
- 排序：`QDir::Name`（文件名升序）。
- 每张图用 `QImageReader` 读取，`canRead()` 失败或 `QImage::isNull()` 时记入 `skipped` 列表并继续；
  全部结束后若 `skipped` 非空，用 `QMessageBox::warning` 列出被跳过的文件名。
- 没有 `.png` 时：`QMessageBox::information` 提示「该文件夹没有 PNG 图片」，不改动现有 `cells_` 与预览。
- 限制：`QImageReader::setAutoTransform(false)`，避免 EXIF 旋转变换改变尺寸语义（PNG 一般无）。

### D4：预览与拖动交互（`SheetPreviewWidget`）

- 视口内容尺寸 = `columns * cellW` × `rows * cellH`，放在 `QScrollArea` 里，缩放用「原始像素 1:1 或等比缩小」：
  控件按 sheet 尺寸绘制，`QScrollArea` 处理溢出；`sizeHint()` 返回 sheet 尺寸。
- 绘制：`paintEvent` 逐格 `drawImage(cellRect, cells_[i])`；空格位不绘制。
- 鼠标：`mousePressEvent` 命中格子则记录 `from` 与按下点；移动超过 `QApplication::startDragDistance()`
  进入拖动状态，绘制被拖图像的半透明副本跟随光标，并给悬停目标格画高亮边框；
  `mouseReleaseEvent`：目标格索引有效且不同于 `from` → `emit reorderRequested(from, target)`；
  落在网格外 → 无操作；`keyPressEvent` 收到 Esc → 取消拖动（`setFocusPolicy(Qt::StrongFocus)` 以接收按键）。
- 自动吸附：模型层只接受整格索引，不存在连续偏移量，松手后重绘即为吸附状态。

### D5：导出实现

- 对话框用 `QFileDialog::getSaveFileName(this, ..., dir + "/spritesheet.png", "PNG Image (*.png"))`：
  一个对话框同时选文件夹与文件名，默认名 `spritesheet.png`；`QFileDialog` 默认自带同名覆盖确认
  （不设 `DontConfirmOverwrite`），用户取消确认则返回空路径 → 不写文件。
- 若用户填的名字没有 `.png` 后缀则自动补上。
- 写出：`composeSheet(cells_, columns_)`（与预览同一个纯函数）→ 先存到同目录临时文件
  `.<name>.tmp-<pid>` → 成功后 `QFile::remove(target)` + `QFile::rename(tmp, target)`；
  任一步失败则删除临时文件并 `QMessageBox::critical` 报错，保证目标路径不残留半成品。
- 「导出」按钮初始 `setEnabled(false)`，导入成功后启用。

### D6：CMake 改动

- Qt 分支的 `qt_add_executable` 源列表追加 D1 的文件，并 `set_target_properties(... AUTOMOC ON)`；
  非 Qt 分支保持只编 `src/main.cpp`。不新增依赖、不改 preset。

### D7：README

- 补「使用」小节：`scripts/build.bat qt-debug` → `scripts/run.bat qt-debug` → 打开文件夹 → 拖动 → 导出；
  说明单元格取最小尺寸、零 padding、文件名默认 `spritesheet.png`。

## Risks / Trade-offs

- [大 sheet（如几十张 512×512）预览内存/滚动性能] → 每格直接绘制 QImage，不做额外缩放缓存；量级本身是 2D 资产，可接受；必要时 `QScrollArea` widgetResizable=false。
- [QImage::copy 裁切大图时尺寸差很多会丢外围像素] → 这是用户确认的按最小单元格裁切语义，README 明确说明。
- [MinGW/Windows DPI 缩放下 `sizeHint` 与命中测试不一致] → 命中测试全部用逻辑坐标（`QPoint` 与单元格矩形计算在同一坐标系），不混用设备像素。
- [`AUTOMOC` 开启后非 Qt 分支忘记同步] → 只在 Qt 分支的源文件与目标属性里启用；任务包含非 Qt 分支构建验证。
- [无自动化测试] → `compose.cpp` 保持纯函数，后续可加 QtTest；本次以构建 + 手动流程验证，任务写清验证步骤与样例素材生成方式（沙箱目录 `E:\agent-sandbox`）。

## Migration Plan

纯新增界面功能，无数据迁移；回滚即还原 `src/main.cpp` 与 `CMakeLists.txt` 并删除新增源文件。
