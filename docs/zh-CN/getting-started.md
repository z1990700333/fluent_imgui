# 快速开始

本文说明如何从一个空 CMake 项目接入 `fluent_imgui`。

## 环境要求

- CMake 3.25 或更高版本。
- C++20 编译器。
- Dear ImGui context 和至少一个平台/渲染 backend。
- Windows DX11 demo 需要 Visual Studio 2022、Windows SDK、DirectX 11。

## 方式一：FetchContent

这是推荐方式。库目标名固定为 `fluent_imgui::fluent_imgui`。

```cmake
include(FetchContent)
FetchContent_Declare(
    fluent_imgui
    GIT_REPOSITORY https://github.com/z1990700333/fluent_imgui.git
    GIT_TAG v0.1.0
)
FetchContent_MakeAvailable(fluent_imgui)

target_link_libraries(your_app PRIVATE fluent_imgui::fluent_imgui)
```

作为子项目引入时，demo 和 tests 默认不会构建。

## 使用已有 ImGui

如果你的工程已经创建了 `imgui::imgui` 或 `imgui` target，在拉取前设置：

```cmake
set(FLUENT_IMGUI_USE_SYSTEM_IMGUI ON CACHE BOOL "" FORCE)
```

如果没有现成 target，保持默认值即可，`fluent_imgui` 会拉取固定版本 Dear ImGui。

## 初始化顺序

`fluent_imgui` 不创建 ImGui context，也不初始化 backend。典型顺序：

```cpp
IMGUI_CHECKVERSION();
ImGui::CreateContext();

// 初始化平台和渲染 backend，例如 Win32 + DX11。
// ImGui_ImplWin32_Init(hwnd);
// ImGui_ImplDX11_Init(device, context);

fluent_imgui::Context ui;

while (running) {
    // ImGui_ImplDX11_NewFrame();
    // ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    ui.BeginFrame();
    fluent_imgui::Theme::Make(
        fluent_imgui::ThemeMode::Dark,
        fluent_imgui::AccentColor::Orange
    ).Apply();

    fluent_imgui::Button("保存");
    ui.EndFrame();

    ImGui::Render();
    // 渲染 ImGui draw data。
}
```

## 最小窗口内容

```cpp
bool enabled = true;
std::string name;

if (fluent_imgui::BeginPanel("账户")) {
    fluent_imgui::InputText("名称", &name);
    fluent_imgui::Toggle("启用通知", &enabled);
    if (fluent_imgui::Button("保存")) {
        ui.Toasts().Show(fluent_imgui::ToastType::Success, "已保存");
    }
}
fluent_imgui::EndPanel();

ui.Toasts().Render(ui.Themes().Current(), ImVec2(-24.0F, -24.0F));
```

## 常见问题

- 链接失败：确认目标链接了 `fluent_imgui::fluent_imgui`，并且你的应用仍然链接自己的平台/渲染 backend。
- 图标显示为方块：公共库只提供 Font Awesome codepoint 常量；你需要把图标字体合并进 ImGui 字体图集。DX11 demo 中有完整示例。
- 中文显示异常：为 ImGui 加载包含 CJK 字形的字体，例如 Microsoft YaHei、思源黑体或 Noto Sans CJK。
