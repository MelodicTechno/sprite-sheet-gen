# Tasks

## 1. 工作流

- [x] 1.1 新增 `.github/workflows/ci.yml`：`build-qt-release` 作业（install-qt-action 6.10.2 win64_mingw + tools_mingw1310 → `cmake --preset qt-release` 带编译器 `-D` 覆盖 → build → `--target package` → upload-artifact）；验证：YAML 可被解析（本机 `python -c "import yaml; yaml.safe_load(open('.github/workflows/ci.yml'))"`）
- [x] 1.2 同一工作流加 `build-clang-debug` 作业（`cmake --preset debug` + build + 运行 `build\debug\sprite-sheet-gen.exe`）与 tag 触发的 `release` 作业（下载 artifact 并挂到 GitHub Release）；验证：YAML 校验通过，`on` 触发条件为 push(main, v*) / pull_request / workflow_dispatch

## 2. 文档

- [x] 2.1 `README.md` 增加「CI」小节（两个作业、artifact 名 `sprite-sheet-gen-win64`、tag 发 Release 方式、本地构建不受影响）；验证：文档内容与工作流一致

## 3. 集成验证

- [x] 3.1 本地逻辑预检：按工作流里的 `-D` 覆盖方式在本机复跑 `cmake --preset qt-release -DCMAKE_CXX_COMPILER=...` / `--build` / `--target package` 一遍，确认方式正确、zip 正常产出
- [ ] 3.2 推送后在 GitHub Actions 页面确认首次运行结果（需用户网络操作）
