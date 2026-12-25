# Proposal

## Why

目前构建、打包、发布包全靠本机手动（依赖本机 `E:\qt` 与 PATH），别人改代码或提 PR 没法自动验证，也没有可下载的
CI 构建产物。

## What Changes

- 新增 `.github/workflows/ci.yml`（Windows runner）：
  - **qt-release 作业**：`jurplel/install-qt-action` 安装 Qt 6.10.2 `win64_mingw` + `tools_mingw1310`；
    设置 `QT_ROOT` / `VCPKG_ROOT`；用 preset `qt-release`（编译器用安装的 MinGW 路径以 `-D` 覆盖）配置、构建、
    执行 `package` 目标；上传 zip 为 workflow artifact。
  - **clang-debug 作业**：用 `debug` preset（Clang、无 Qt）配置并构建，运行控制台版本确认输出。
  - **tag 发布**：推送 `v*` tag 时把 zip 挂到 GitHub Release。
- `README.md` 增加「CI」小节说明工作流与产物位置。

**Breaking**：无。

## Capabilities

### Modified Capabilities

- `build-configuration`: 新增「Continuous integration」要求——CI 在 Windows 上构建并通过 `package` 目标产出可运行的
  release zip；另外保留无 Qt 的 Clang 构建验证。

## Impact

- 新增文件：`.github/workflows/ci.yml`；修改 `README.md`。
- 依赖：CI 上使用公开 Action（`actions/checkout`、`jurplel/install-qt-action`、`actions/upload-artifact`、
  `actions/download-artifact`、`softprops/action-gh-release`）；项目本身无新增依赖。
