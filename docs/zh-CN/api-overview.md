# API 概览

公共头文件入口：

```cpp
#include <fluent_imgui/fluent_imgui.hpp>
```

命名空间固定为 `fluent_imgui`。

## Context

`Context` 管理主题、动画和 Toast。

```cpp
fluent_imgui::Context ui;

ui.BeginFrame();
// 绘制 fluent_imgui 控件
ui.Toasts().Render(ui.Themes().Current(), ImVec2(-24.0F, -24.0F));
ui.EndFrame();
```

`BeginFrame()` 会推进动画状态和 Toast 生命周期。`EndFrame()` 会清理失活动画状态。

## Theme

```cpp
auto theme = fluent_imgui::Theme::Make(
    fluent_imgui::ThemeMode::Dark,
    fluent_imgui::AccentColor::Orange,
    1.0F
);
theme.Apply();
```

支持：

- `ThemeMode::Dark`
- `ThemeMode::Light`
- 7 个 accent 预设
- `dpi_scale`

## Widgets

常用控件：

```cpp
bool clicked = fluent_imgui::Button("保存");
fluent_imgui::IconButton(fluent_imgui::icons::Gear, "设置");
fluent_imgui::Toggle("启用", &enabled);
fluent_imgui::InputText("名称", &text);
fluent_imgui::Combo("语言", &index, items);
fluent_imgui::SliderFloat("音量", &volume, 0.0F, 1.0F, "%.2f", true, 0.05F);
fluent_imgui::Tabs("tabs", &active, tabs);
fluent_imgui::ProgressBar(0.6F);
fluent_imgui::InfoBar("操作成功", fluent_imgui::ToastType::Success);
```

按钮变体：

```cpp
fluent_imgui::Button("删除", fluent_imgui::ButtonVariant::Danger);
fluent_imgui::Button("警告", fluent_imgui::ButtonVariant::Warning);
fluent_imgui::Button("成功", fluent_imgui::ButtonVariant::Success);
```

## Layout

```cpp
if (fluent_imgui::BeginPanel("面板")) {
    ImGui::TextUnformatted("内容");
}
fluent_imgui::EndPanel();

fluent_imgui::BeginResponsiveColumns("cols", 2);
ImGui::TextUnformatted("左侧");
fluent_imgui::NextColumn();
ImGui::TextUnformatted("右侧");
fluent_imgui::EndResponsiveColumns();
```

设置行：

```cpp
fluent_imgui::SettingRow(
    fluent_imgui::icons::Gear,
    "自动保存",
    "修改后自动写入配置",
    [&] { fluent_imgui::Toggle("##autosave", &autosave); }
);
```

## Toast

```cpp
ui.Toasts().Show(
    fluent_imgui::ToastType::Success,
    "已保存",
    "配置已写入本地文件",
    3.0F
);

ui.Toasts().Render(ui.Themes().Current(), ImVec2(-24.0F, -24.0F));
```

## SettingsStore

`SettingsStore` 使用显式路径保存 JSON，不会自动写入用户目录。

```cpp
fluent_imgui::SettingsStore settings;
settings.SetBool("dark", true);
settings.SetString("name", "demo");
settings.Save("settings.json");

fluent_imgui::SettingsStore loaded;
if (loaded.Load("settings.json")) {
    bool dark = loaded.GetBool("dark", true);
}
```

DX11 demo 默认路径可以通过：

```cpp
auto path = fluent_imgui::DefaultDemoSettingsPath();
```

## Icons

`icons.hpp` 提供 Font Awesome Solid 的 UTF-8 codepoint 常量，例如：

```cpp
fluent_imgui::IconButton(fluent_imgui::icons::Save, "保存");
```

图标字体需要由应用加载到 ImGui 字体图集。公共库不内置字体文件。
