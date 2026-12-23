#pragma once

// 项目的公开头文件：登记在 CMake 的 FILE_SET HEADERS 中，随目标一起安装，
// 安装后下游可直接 #include "sprite-sheet-gen/version.hpp"。

namespace sprite_sheet_gen {

// 项目版本字符串，由 src/main.cpp 打印。
inline constexpr const char* kVersion = "0.1.0";

} // namespace sprite_sheet_gen
