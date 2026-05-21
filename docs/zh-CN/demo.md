# DX11 Demo 与验证

仓库附带一个 Windows + DirectX 11 demo，用于展示 ChapFluent 风格页面、常用控件、交互动效和中文字体加载。

## 构建

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DFLUENT_IMGUI_BUILD_DEMO=ON -DFLUENT_IMGUI_BUILD_TESTS=ON
cmake --build build --config Release --parallel
```

运行：

```powershell
.\build\Release\fluent_imgui_demo_dx11.exe
```

指定启动页：

```powershell
.\build\Release\fluent_imgui_demo_dx11.exe --page=2
```

## 页面

demo 固定 `1280x720` client size，包含：

- 主页
- 表单
- 按钮
- 布局
- 卡片
- 标签
- 窗口
- 其他
- 颜色
- 图标
- 设置

核心库不依赖 DX11；DX11 只用于示例程序。

## 字体

demo 会优先加载 Windows 系统字体中的 Microsoft YaHei，并通过 FetchContent 下载 Font Awesome Free `6.7.2`，把 `fa-solid-900.ttf` 合并进 ImGui 字体图集。

如果字体加载失败，图标或中文可能显示为缺字。外部项目需要自行加载字体。

## 截图

```powershell
powershell -ExecutionPolicy Bypass -File .\tools\capture_demo.ps1 -ExePath .\build\Release\fluent_imgui_demo_dx11.exe -OutDir .\visual_captures
```

脚本会依次启动 demo 并截图到 `visual_captures/01.png` 到 `08.png`。

## 视觉对比

本仓库不会提交第三方参考截图。如果你本地有参考图，可以放到 `visual_refs/01.png` 到 `visual_refs/08.png`，然后运行：

```powershell
powershell -ExecutionPolicy Bypass -File .\tools\compare_visuals.ps1 -ReferenceDir .\visual_refs -CaptureDir .\visual_captures -ReportDir .\visual_report
```

脚本会生成：

- `visual_report/summary.json`
- `visual_report/diff_01.png` 到 `diff_08.png`

## 交互 smoke

```powershell
powershell -ExecutionPolicy Bypass -File .\tools\interaction_smoke.ps1 -ExePath .\build\Release\fluent_imgui_demo_dx11.exe -OutDir .\visual_interactions
```

脚本会实际移动鼠标并点击部分控件，保存 hover、Toast、Toggle、Dialog 等关键帧截图。

## 不提交的目录

以下目录仅用于本地验证，已加入 `.gitignore`：

- `visual_refs/`
- `visual_captures/`
- `visual_report/`
- `visual_interactions/`
