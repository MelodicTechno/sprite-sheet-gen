# Tasks

## 1. 拼接核心逻辑（纯函数）

- [x] 1.1 新增 `src/spritesheet/compose.hpp` / `compose.cpp`：实现 `computeCellSize(images)`（取最小宽高）与 `cropToCell(image, cellSize)`（居中裁切，尺寸相等时原样返回）；验证：用 64×64 与 128×128 两张图调用单元测试式临时程序（沙箱内）确认 cell=64×64 且 128 图裁切后尺寸为 64×64
- [x] 1.2 在同一模块实现 `defaultColumns(count) = ceil(sqrt(count))` 与 `composeSheet(cells, columns)`（按行主序零 padding 拼接、透明底色、尺寸 `columns*cellW × rows*cellH`）；验证：6 张 64×64、3 列时输出 192×128，相邻格像素紧贴无间隙
- [x] 1.3 封装 `reorder(cells, from, to)` 的插入语义（等价 `QList::move`）并验证 0→2 时 `[A,B,C]` 变为 `[B,C,A]`

## 2. 导入流程

- [x] 2.1 在 `src/main_window.cpp` 实现打开文件夹：`QDir::Files` + `QDir::Name` 排序、后缀与 `png` 大小写不敏感比较；验证：用沙箱样例目录（含 `.png`、`.PNG`、`.txt`、`.jpg`）导入后只载入 PNG 且顺序按文件名升序
- [x] 2.2 用 `QImageReader` 解码并在失败时跳过、收集文件名到提示对话框；没有 PNG 时仅提示且不改动当前列表；验证：目录内放一张损坏 PNG，导入后其余正常载入且提示列出该文件名；空目录导入后现有预览不变

## 3. 主窗口与预览重排

- [x] 3.1 把 `src/main.cpp` 的 Qt 分支改为创建 `MainWindow`（`src/main_window.hpp/.cpp`）：工具栏含「打开文件夹」「导出」按钮与列数 `QSpinBox`，中间为 `QScrollArea` 包裹的 `SheetPreviewWidget`；验证：启动后窗口显示这两个按钮与列数控件，且无图片时「导出」为禁用
- [x] 3.2 实现 `SheetPreviewWidget::paintEvent` 按 `columns*cellW × rows*cellH` 逐格 `drawImage` 绘制零 padding 网格；验证：导入 8 张 64×64 后默认 4 列、预览显示 4×2 且格间无空隙
- [x] 3.3 实现鼠标拖动重排：按下命中格 → 超过 `startDragDistance` 进入拖动并绘制半透明副本与目标格高亮 → 松手在有效格且非原格时发出 `reorderRequested(from,to)` 并由 `MainWindow` 重排；落在网格外或按 Esc 取消时顺序不变；验证：手动测试 0→2 的拖放与两种取消路径
- [x] 3.4 列数 `QSpinBox` 范围随导入更新为 `[1, n]` 并在改动时立即重排预览；验证：9 张图从 3 列改 5 列后预览变 5 列 2 行且顺序不变，输入 0 或大于 n 的值被夹紧

## 4. 导出

- [x] 4.1 实现导出对话框（`QFileDialog::getSaveFileName`，默认名 `spritesheet.png`，PNG 过滤器，自带覆盖确认）；用户填的名字缺少 `.png` 后缀时自动补齐；验证：输入 `heroes` 导出得到 `heroes.png`，已存在文件时弹覆盖确认、取消后文件不变
- [x] 4.2 用与预览同一 `composeSheet` 生成图像，先写同目录临时文件再 `remove` + `rename` 到目标；失败时删临时文件并报错；验证：导出文件像素与预览一致（尺寸与内容），故意指向只读/不可写目录时报错且无残留半成品
- [x] 4.3 检查导入前「导出」按钮禁用且无法触发导出对话框；验证：刚启动应用时点击导出按钮无反应

## 5. 构建配置与文档

- [x] 5.1 在 `CMakeLists.txt` 的 Qt 分支把新增源文件加入 `qt_add_executable` 并对该目标开启 `AUTOMOC`，非 Qt 分支仍只编译 `src/main.cpp`；验证：`cmake --build --preset qt-debug` 与 `cmake --build --preset debug`（先 configure）均通过
- [x] 5.2 更新 `README.md` 增加使用说明（构建/运行 preset、打开文件夹、拖动重排、列数、导出与默认文件名、最小单元格裁切与零 padding 说明）；验证：文档中的命令逐条可照抄执行

## 6. 集成验证

- [x] 6.1 在 `E:\agent-sandbox` 准备样例素材目录（多于 10 张统一尺寸 PNG，可含一张非 PNG 与一张损坏 PNG），走完整流程：打开文件夹 → 看默认自动列数 → 改列数 → 拖动重排 → 导出 PNG；验证：导出的 PNG 尺寸与像素和最终预览一致且零 padding
- [x] 6.2 回归构建与运行：`scripts/build.bat debug` 仍输出控制台版本号，`scripts/build.bat qt-debug` 后 `scripts/run.bat qt-debug` 启动工具窗口且无 DLL 缺失错误
