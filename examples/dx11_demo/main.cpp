#include <array>
#include <filesystem>
#include <string>
#include <string_view>

#include <d3d11.h>
#include <tchar.h>
#include <windows.h>
#include <windowsx.h>

#include <fluent_imgui/fluent_imgui.hpp>
#include <imgui.h>
#include <imgui_impl_dx11.h>
#include <imgui_impl_win32.h>

#ifndef FLUENT_IMGUI_FONT_AWESOME_PATH
#define FLUENT_IMGUI_FONT_AWESOME_PATH ""
#endif

namespace {

constexpr float TitleBarHeight = 34.0F;
constexpr float SidebarWidth = 240.0F;

HWND g_hwnd = nullptr;
ID3D11Device* g_device = nullptr;
ID3D11DeviceContext* g_device_context = nullptr;
IDXGISwapChain* g_swap_chain = nullptr;
ID3D11RenderTargetView* g_render_target_view = nullptr;

void LoadDemoFonts();
bool CreateDeviceD3D(HWND hwnd);
void CleanupDeviceD3D();
void CreateRenderTarget();
void CleanupRenderTarget();
LRESULT WINAPI WndProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);

struct DemoState {
    fluent_imgui::Context ui;
    fluent_imgui::SettingsStore settings;
    int page = 0;
    int combo_language = 0;
    int combo_theme = 0;
    int radio_size = 1;
    int tab = 0;
    bool notifications = true;
    bool autosave = false;
    bool dark_mode = true;
    bool dialog_open = false;
    int age = 25;
    int quality = 80;
    float volume = 0.7F;
    float brightness = 0.5F;
    std::string username = "user";
    std::string email = "user@example.com";
};

void LoadSettings(DemoState& state)
{
    state.settings.Load(fluent_imgui::DefaultDemoSettingsPath());
    state.dark_mode = state.settings.GetBool("dark_mode", true);
    state.autosave = state.settings.GetBool("autosave", false);
    state.notifications = state.settings.GetBool("notifications", true);
    state.combo_language = state.settings.GetInt("language", 0);
    state.ui.Themes().SetMode(state.dark_mode ? fluent_imgui::ThemeMode::Dark : fluent_imgui::ThemeMode::Light);
}

void SaveSettings(DemoState& state)
{
    state.settings.SetBool("dark_mode", state.dark_mode);
    state.settings.SetBool("autosave", state.autosave);
    state.settings.SetBool("notifications", state.notifications);
    state.settings.SetInt("language", state.combo_language);
    state.settings.Save(fluent_imgui::DefaultDemoSettingsPath());
}

void LoadDemoFonts()
{
    ImGuiIO& io = ImGui::GetIO();
    io.Fonts->Clear();

    ImFontConfig text_config;
    text_config.OversampleH = 2;
    text_config.OversampleV = 2;
    text_config.RasterizerMultiply = 1.08F;

    ImFont* text_font = nullptr;
    const std::array<const char*, 5> text_fonts = {
        "C:/Windows/Fonts/msyh.ttc",
        "C:/Windows/Fonts/msyh.ttf",
        "C:/Windows/Fonts/simhei.ttf",
        "C:/Windows/Fonts/simsun.ttc",
        "C:/Windows/Fonts/segoeui.ttf",
    };
    for (const char* path : text_fonts) {
        if (std::filesystem::exists(path)) {
            text_font = io.Fonts->AddFontFromFileTTF(path, 16.0F, &text_config, io.Fonts->GetGlyphRangesChineseFull());
            if (text_font != nullptr) {
                break;
            }
        }
    }
    if (text_font == nullptr) {
        text_font = io.Fonts->AddFontDefault();
    }

    if constexpr (std::string_view(FLUENT_IMGUI_FONT_AWESOME_PATH).size() > 0) {
        if (std::filesystem::exists(FLUENT_IMGUI_FONT_AWESOME_PATH)) {
            static constexpr ImWchar icon_ranges[] = {0xf000, 0xf8ff, 0};
            ImFontConfig icon_config;
            icon_config.MergeMode = true;
            icon_config.PixelSnapH = true;
            icon_config.GlyphMinAdvanceX = 16.0F;
            icon_config.GlyphOffset = ImVec2(0.0F, 1.0F);
            io.Fonts->AddFontFromFileTTF(FLUENT_IMGUI_FONT_AWESOME_PATH, 15.0F, &icon_config, icon_ranges);
        }
    }

    io.FontDefault = text_font;
    io.Fonts->Build();
}

void RenderHome(DemoState& state)
{
    (void)state;
    if (fluent_imgui::BeginResponsiveColumns("home_stats", 4)) {
        if (fluent_imgui::BeginPanel("帧率")) {
            ImGui::Text(" %.0f FPS", ImGui::GetIO().Framerate);
        }
        fluent_imgui::EndPanel();
        fluent_imgui::NextColumn();
        if (fluent_imgui::BeginPanel("内存")) {
            ImGui::TextUnformatted(" 50.6 MB");
        }
        fluent_imgui::EndPanel();
        fluent_imgui::NextColumn();
        if (fluent_imgui::BeginPanel("主题")) {
            ImGui::TextUnformatted(" 深色 / 浅色");
        }
        fluent_imgui::EndPanel();
        fluent_imgui::NextColumn();
        if (fluent_imgui::BeginPanel("版本")) {
            ImGui::TextUnformatted(FLUENT_IMGUI_VERSION);
        }
        fluent_imgui::EndPanel();
        fluent_imgui::EndResponsiveColumns();
    }

    if (fluent_imgui::BeginPanel("Fluent UI for Dear ImGui")) {
        ImGui::TextWrapped("基于 Dear ImGui 的现代化 WinUI3 / Fluent Design 风格 UI 库。");
        ImGui::TextWrapped("提供常用桌面工具组件、主题切换、Toast、设置持久化和 DirectX 11 示例。");
    }
    fluent_imgui::EndPanel();

    fluent_imgui::BeginResponsiveColumns("home_features", 3);
    if (fluent_imgui::BeginPanel("窗口与导航")) {
        ImGui::TextUnformatted("自定义标题栏");
        ImGui::TextUnformatted("侧边导航菜单");
        ImGui::TextUnformatted("页面切换动画预留");
        ImGui::TextUnformatted("深浅色主题");
    }
    fluent_imgui::EndPanel();
    fluent_imgui::NextColumn();
    if (fluent_imgui::BeginPanel("表单控件")) {
        ImGui::TextUnformatted("Toggle / Input / Combo");
        ImGui::TextUnformatted("Slider / Stepper");
        ImGui::TextUnformatted("RadioGroup / Tabs");
    }
    fluent_imgui::EndPanel();
    fluent_imgui::NextColumn();
    if (fluent_imgui::BeginPanel("其他组件")) {
        ImGui::TextUnformatted("Progress / Loading");
        ImGui::TextUnformatted("InfoBar / Tooltip");
        ImGui::TextUnformatted("Toast / Dialog");
    }
    fluent_imgui::EndPanel();
    fluent_imgui::EndResponsiveColumns();
}

void RenderForms(DemoState& state)
{
    std::array<std::string_view, 3> languages = {"简体中文", "English", "繁体中文"};
    std::array<std::string_view, 3> themes = {"深色", "浅色", "跟随系统"};
    std::array<std::string_view, 3> sizes = {"小", "中", "大"};

    if (fluent_imgui::BeginPanel("开关控件 (Toggle)")) {
        fluent_imgui::Toggle("启用通知", &state.notifications);
        fluent_imgui::Toggle("自动保存", &state.autosave);
        if (fluent_imgui::Toggle("深色模式", &state.dark_mode)) {
            state.ui.Themes().SetMode(state.dark_mode ? fluent_imgui::ThemeMode::Dark : fluent_imgui::ThemeMode::Light);
        }
        ImGui::TextDisabled("Toggle 带有平滑切换反馈。");
    }
    fluent_imgui::EndPanel();

    if (fluent_imgui::BeginPanel("输入框与下拉框")) {
        fluent_imgui::InputText("用户名", &state.username);
        fluent_imgui::InputText("邮箱", &state.email);
        fluent_imgui::Combo("语言", &state.combo_language, languages);
        fluent_imgui::Combo("主题", &state.combo_theme, themes);
    }
    fluent_imgui::EndPanel();

    if (fluent_imgui::BeginPanel("滑块与数字输入")) {
        fluent_imgui::SliderFloat("音量", &state.volume, 0.0F, 1.0F, "%.2f", true, 0.05F);
        fluent_imgui::SliderInt("质量", &state.quality, 0, 100, "%d", true, 1);
        fluent_imgui::StepperInt("年龄", &state.age, 1, 0, 120);
        fluent_imgui::RadioGroup("尺寸", &state.radio_size, sizes);
    }
    fluent_imgui::EndPanel();
}

void RenderButtons(DemoState& state)
{
    if (fluent_imgui::BeginPanel("默认按钮")) {
        ImGui::TextDisabled("使用当前主题 accent 颜色。");
        if (fluent_imgui::Button("默认")) {
            state.ui.Toasts().Show(fluent_imgui::ToastType::Info, "默认按钮");
        }
        ImGui::SameLine();
        fluent_imgui::IconButton(fluent_imgui::icons::Save, "保存");
        ImGui::SameLine();
        fluent_imgui::IconButton(fluent_imgui::icons::Download, "下载");
    }
    fluent_imgui::EndPanel();

    if (fluent_imgui::BeginPanel("彩色按钮")) {
        ImGui::TextDisabled("传入 color 参数自定义颜色。");
        fluent_imgui::IconButton(fluent_imgui::icons::Check, "确认", fluent_imgui::ButtonVariant::Success);
        ImGui::SameLine();
        fluent_imgui::IconButton(fluent_imgui::icons::Warning, "警告", fluent_imgui::ButtonVariant::Warning);
        ImGui::SameLine();
        fluent_imgui::IconButton(fluent_imgui::icons::Trash, "删除", fluent_imgui::ButtonVariant::Danger);
    }
    fluent_imgui::EndPanel();

    if (fluent_imgui::BeginPanel("按钮布局")) {
        ImGui::TextDisabled("使用 get_col_width() 思路计算按钮宽度。");
        fluent_imgui::IconButton(fluent_imgui::icons::PaperPlane, "发送消息", fluent_imgui::ButtonVariant::Primary, ImVec2(-1.0F, 0.0F));
        fluent_imgui::IconButton(fluent_imgui::icons::Check, "确认", fluent_imgui::ButtonVariant::Success, ImVec2(ImGui::GetContentRegionAvail().x * 0.5F, 0.0F));
        ImGui::SameLine();
        fluent_imgui::IconButton(fluent_imgui::icons::Xmark, "取消", fluent_imgui::ButtonVariant::Danger, ImVec2(-1.0F, 0.0F));
    }
    fluent_imgui::EndPanel();
}

void RenderLayout()
{
    if (fluent_imgui::BeginPanel("单列布局 (1 Column)")) {
        ImGui::TextWrapped("这是一个占据整行宽度的面板。");
        ImGui::TextWrapped("使用 BeginPanel(title) 创建，默认根据内容自动高度。");
    }
    fluent_imgui::EndPanel();

    fluent_imgui::BeginResponsiveColumns("layout_two", 2);
    if (fluent_imgui::BeginPanel("两列布局 - 左")) {
        ImGui::TextUnformatted("左侧面板");
        ImGui::TextUnformatted("50% 宽度");
    }
    fluent_imgui::EndPanel();
    fluent_imgui::NextColumn();
    if (fluent_imgui::BeginPanel("两列布局 - 右")) {
        ImGui::TextUnformatted("右侧面板");
        ImGui::TextUnformatted("50% 宽度");
    }
    fluent_imgui::EndPanel();
    fluent_imgui::EndResponsiveColumns();

    fluent_imgui::BeginResponsiveColumns("layout_three", 3);
    if (fluent_imgui::BeginPanel("三列 - 1")) {
        ImGui::TextUnformatted("第一列");
    }
    fluent_imgui::EndPanel();
    fluent_imgui::NextColumn();
    if (fluent_imgui::BeginPanel("三列 - 2")) {
        ImGui::TextUnformatted("第二列");
    }
    fluent_imgui::EndPanel();
    fluent_imgui::NextColumn();
    if (fluent_imgui::BeginPanel("三列 - 3")) {
        ImGui::TextUnformatted("第三列");
    }
    fluent_imgui::EndPanel();
    fluent_imgui::EndResponsiveColumns();
}

void RenderCards(DemoState& state)
{
    if (fluent_imgui::BeginPanel("设置卡片 - Builder API")) {
        ImGui::TextWrapped("使用 Builder API 构建设置卡片，支持任意表单组件。");
        fluent_imgui::SettingRow(fluent_imgui::icons::Search, "Wi-Fi", "已连接到 MyNetwork", [&state]() {
            fluent_imgui::Toggle("##wifi", &state.notifications);
        });
        fluent_imgui::SettingRow(fluent_imgui::icons::Bell, "通知", "Toast 与 InfoBar 提醒", [&state]() {
            fluent_imgui::Toggle("##notifications", &state.notifications);
        });
        fluent_imgui::SettingRow(fluent_imgui::icons::Gear, "亮度", "调整屏幕亮度", [&state]() {
            fluent_imgui::SliderFloat("##brightness", &state.brightness, 0.0F, 1.0F, "%.2f");
        });
    }
    fluent_imgui::EndPanel();
}

void RenderTabs(DemoState& state)
{
    std::array<std::string_view, 3> tabs = {"首页", "消息", "设置"};
    std::array<std::string_view, 5> mail_tabs = {"全部", "未读", "已读", "草稿", "已发送"};

    if (fluent_imgui::BeginPanel("基础标签页 (fill_width = true)")) {
        fluent_imgui::Tabs("primary_tabs", &state.tab, tabs);
        ImGui::Text("当前选中：%s", std::string(tabs[static_cast<std::size_t>(state.tab)]).c_str());
    }
    fluent_imgui::EndPanel();

    if (fluent_imgui::BeginPanel("自适应宽度标签页")) {
        int mail = state.combo_theme;
        fluent_imgui::Tabs("mail_tabs", &mail, mail_tabs, false);
        state.combo_theme = mail;
    }
    fluent_imgui::EndPanel();
}

void RenderOther(DemoState& state)
{
    if (fluent_imgui::BeginPanel("进度条")) {
        ImGui::TextUnformatted("基本进度条");
        fluent_imgui::ProgressBar(state.volume, ImVec2(-1.0F, 0.0F));
        fluent_imgui::SliderFloat("进度值", &state.volume, 0.0F, 1.0F, "%.2f", true, 0.05F);
        ImGui::TextUnformatted("不确定进度（动画）");
        fluent_imgui::IndeterminateProgressBar("loading_a", ImVec2(-1.0F, 5.0F));
    }
    fluent_imgui::EndPanel();

    if (fluent_imgui::BeginPanel("信息栏与消息弹窗")) {
        fluent_imgui::InfoBar("这是一条信息提示。", fluent_imgui::ToastType::Info);
        fluent_imgui::InfoBar("操作成功完成！", fluent_imgui::ToastType::Success);
        fluent_imgui::InfoBar("请注意检查输入内容。", fluent_imgui::ToastType::Warning);
        fluent_imgui::InfoBar("操作失败，请重试。", fluent_imgui::ToastType::Error);
        if (fluent_imgui::Button("显示 Toast")) {
            state.ui.Toasts().Show(fluent_imgui::ToastType::Success, "已保存", "设置已写入磁盘。");
        }
        ImGui::SameLine();
        if (fluent_imgui::Button("打开对话框", fluent_imgui::ButtonVariant::Neutral)) {
            state.dialog_open = true;
        }
    }
    fluent_imgui::EndPanel();

    if (fluent_imgui::BeginDialog("demo_dialog", "对话框", &state.dialog_open)) {
        ImGui::TextWrapped("这个模态窗口基于 ImGui Popup 封装。");
        if (fluent_imgui::Button("关闭")) {
            state.dialog_open = false;
            ImGui::CloseCurrentPopup();
        }
        fluent_imgui::EndDialog();
    }
}

void RenderColors(DemoState& state)
{
    if (fluent_imgui::BeginPanel("颜色选择器")) {
        ImGui::TextUnformatted("主题色");
        for (const fluent_imgui::AccentColor accent : fluent_imgui::AccentColors()) {
            const bool selected = state.ui.Themes().AccentColorValue() == accent;
            if (selected) {
                ImGui::PushStyleColor(ImGuiCol_Button, state.ui.Themes().Current().palette.accent);
            }
            if (ImGui::Button(std::string(fluent_imgui::ToString(accent)).c_str(), ImVec2(120.0F, 0.0F))) {
                state.ui.Themes().SetAccent(accent);
            }
            if (selected) {
                ImGui::PopStyleColor();
            }
            ImGui::SameLine();
        }
        ImGui::NewLine();
    }
    fluent_imgui::EndPanel();

    if (fluent_imgui::BeginPanel("System Colors")) {
        fluent_imgui::InfoBar("info", fluent_imgui::ToastType::Info);
        fluent_imgui::InfoBar("success", fluent_imgui::ToastType::Success);
        fluent_imgui::InfoBar("warning", fluent_imgui::ToastType::Warning);
        fluent_imgui::InfoBar("error", fluent_imgui::ToastType::Error);
    }
    fluent_imgui::EndPanel();
}

void RenderSettings(DemoState& state)
{
    if (fluent_imgui::BeginPanel("设置")) {
        if (fluent_imgui::Button("保存设置")) {
            SaveSettings(state);
            state.ui.Toasts().Show(fluent_imgui::ToastType::Success, "设置已保存");
        }
        ImGui::SameLine();
        if (fluent_imgui::Button("重新加载", fluent_imgui::ButtonVariant::Neutral)) {
            LoadSettings(state);
            state.ui.Toasts().Show(fluent_imgui::ToastType::Info, "设置已重新加载");
        }
        ImGui::Text("路径：%s", fluent_imgui::DefaultDemoSettingsPath().string().c_str());
    }
    fluent_imgui::EndPanel();
}

void RenderTitleBar(DemoState& state)
{
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const float width = ImGui::GetContentRegionAvail().x;
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    draw_list->AddRectFilled(pos, ImVec2(pos.x + width, pos.y + TitleBarHeight), ImGui::GetColorU32(ImGuiCol_TitleBg));
    draw_list->AddText(ImVec2(pos.x + 12.0F, pos.y + 8.0F), state.ui.Themes().Current().Accent(), fluent_imgui::icons::Bolt);
    draw_list->AddText(ImVec2(pos.x + 40.0F, pos.y + 8.0F), ImGui::GetColorU32(ImGuiCol_Text), "FluentUI 组件演示");

    ImGui::SetCursorScreenPos(ImVec2(pos.x + width - 156.0F, pos.y + 5.0F));
    ImGui::TextColored(state.ui.Themes().Current().palette.accent, "●");
    ImGui::SameLine(0.0F, 20.0F);
    if (ImGui::SmallButton(state.dark_mode ? "月" : "日")) {
        state.dark_mode = !state.dark_mode;
        state.ui.Themes().SetMode(state.dark_mode ? fluent_imgui::ThemeMode::Dark : fluent_imgui::ThemeMode::Light);
    }
    ImGui::SameLine(0.0F, 12.0F);
    if (ImGui::SmallButton("-")) {
        ShowWindow(g_hwnd, SW_MINIMIZE);
    }
    ImGui::SameLine(0.0F, 8.0F);
    if (ImGui::SmallButton("x")) {
        PostMessage(g_hwnd, WM_CLOSE, 0, 0);
    }
    ImGui::SetCursorScreenPos(ImVec2(pos.x, pos.y + TitleBarHeight));
}

void RenderDemo(DemoState& state)
{
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(viewport->WorkSize);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0F, 0.0F));
    ImGui::Begin(
        "fluent_imgui_demo_root",
        nullptr,
        ImGuiWindowFlags_NoDecoration |
            ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoSavedSettings |
            ImGuiWindowFlags_NoBringToFrontOnFocus
    );
    ImGui::PopStyleVar();

    RenderTitleBar(state);
    ImGui::BeginChild("body", ImVec2(0.0F, 0.0F), false, ImGuiWindowFlags_NoScrollbar);

    if (fluent_imgui::BeginSidebar("sidebar", SidebarWidth)) {
        ImGui::Dummy(ImVec2(1.0F, 18.0F));
        ImGui::SetCursorPosX(14.0F);
        ImGui::TextColored(state.ui.Themes().Current().palette.accent, "%s", fluent_imgui::icons::Bolt);
        ImGui::SameLine();
        ImGui::TextUnformatted("FLUENT IMGUI");
        ImGui::Dummy(ImVec2(1.0F, 18.0F));
        ImGui::Separator();
        std::array<std::string_view, 9> pages = {"主页", "表单", "按钮", "布局", "卡片", "标签", "窗口", "颜色", "设置"};
        std::array<const char*, 9> icons = {
            fluent_imgui::icons::Home,
            fluent_imgui::icons::ToggleOn,
            fluent_imgui::icons::Square,
            fluent_imgui::icons::Columns,
            fluent_imgui::icons::Sliders,
            fluent_imgui::icons::Folder,
            fluent_imgui::icons::Window,
            fluent_imgui::icons::Palette,
            fluent_imgui::icons::Gear,
        };
        for (std::size_t i = 0; i < pages.size(); ++i) {
            if (fluent_imgui::NavItem(std::string(pages[i]).c_str(), icons[i], state.page == static_cast<int>(i))) {
                state.page = static_cast<int>(i);
            }
        }
    }
    fluent_imgui::EndSidebar();

    ImGui::SameLine();
    ImGui::BeginChild("content", ImVec2(0.0F, 0.0F), false);
    ImGui::Dummy(ImVec2(1.0F, 12.0F));
    ImGui::Indent(12.0F);

    switch (state.page) {
    case 0:
        RenderHome(state);
        break;
    case 1:
        RenderForms(state);
        break;
    case 2:
        RenderButtons(state);
        break;
    case 3:
        RenderLayout();
        break;
    case 4:
        RenderCards(state);
        break;
    case 5:
        RenderTabs(state);
        break;
    case 6:
        RenderOther(state);
        break;
    case 7:
        RenderColors(state);
        break;
    case 8:
    default:
        RenderSettings(state);
        break;
    }

    state.ui.Toasts().Render(state.ui.Themes().Current());
    ImGui::Unindent(12.0F);
    ImGui::EndChild();
    ImGui::EndChild();
    ImGui::End();
}

} // namespace

int APIENTRY WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int)
{
    WNDCLASSEX wc = {
        sizeof(WNDCLASSEX),
        CS_CLASSDC,
        WndProc,
        0L,
        0L,
        instance,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        _T("fluent_imgui_demo"),
        nullptr
    };
    RegisterClassEx(&wc);
    HWND hwnd = CreateWindow(
        wc.lpszClassName,
        _T("fluent_imgui DirectX 11 Demo"),
        WS_POPUP | WS_MINIMIZEBOX,
        100,
        100,
        1280,
        760,
        nullptr,
        nullptr,
        instance,
        nullptr
    );
    g_hwnd = hwnd;

    if (!CreateDeviceD3D(hwnd)) {
        CleanupDeviceD3D();
        UnregisterClass(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    ShowWindow(hwnd, SW_SHOWDEFAULT);
    UpdateWindow(hwnd);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    io.IniFilename = nullptr;
    LoadDemoFonts();

    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(g_device, g_device_context);

    DemoState state;
    LoadSettings(state);

    bool done = false;
    while (!done) {
        MSG msg;
        while (PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
            if (msg.message == WM_QUIT) {
                done = true;
            }
        }
        if (done) {
            break;
        }

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        state.ui.BeginFrame();
        ImGui::NewFrame();
        RenderDemo(state);
        state.ui.EndFrame();

        ImGui::Render();
        const float clear_color[4] = {0.10F, 0.10F, 0.10F, 1.00F};
        g_device_context->OMSetRenderTargets(1, &g_render_target_view, nullptr);
        g_device_context->ClearRenderTargetView(g_render_target_view, clear_color);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        g_swap_chain->Present(1, 0);
    }

    SaveSettings(state);
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();

    CleanupDeviceD3D();
    DestroyWindow(hwnd);
    UnregisterClass(wc.lpszClassName, wc.hInstance);
    return 0;
}

namespace {

bool CreateDeviceD3D(HWND hwnd)
{
    DXGI_SWAP_CHAIN_DESC sd = {};
    sd.BufferCount = 2;
    sd.BufferDesc.Width = 0;
    sd.BufferDesc.Height = 0;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hwnd;
    sd.SampleDesc.Count = 1;
    sd.SampleDesc.Quality = 0;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    UINT create_device_flags = 0;
    D3D_FEATURE_LEVEL feature_level;
    const D3D_FEATURE_LEVEL feature_level_array[2] = {D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0};
    HRESULT result = D3D11CreateDeviceAndSwapChain(
        nullptr,
        D3D_DRIVER_TYPE_HARDWARE,
        nullptr,
        create_device_flags,
        feature_level_array,
        2,
        D3D11_SDK_VERSION,
        &sd,
        &g_swap_chain,
        &g_device,
        &feature_level,
        &g_device_context
    );
    if (result == DXGI_ERROR_UNSUPPORTED) {
        result = D3D11CreateDeviceAndSwapChain(
            nullptr,
            D3D_DRIVER_TYPE_WARP,
            nullptr,
            create_device_flags,
            feature_level_array,
            2,
            D3D11_SDK_VERSION,
            &sd,
            &g_swap_chain,
            &g_device,
            &feature_level,
            &g_device_context
        );
    }
    if (result != S_OK) {
        return false;
    }

    CreateRenderTarget();
    return true;
}

void CleanupDeviceD3D()
{
    CleanupRenderTarget();
    if (g_swap_chain != nullptr) {
        g_swap_chain->Release();
        g_swap_chain = nullptr;
    }
    if (g_device_context != nullptr) {
        g_device_context->Release();
        g_device_context = nullptr;
    }
    if (g_device != nullptr) {
        g_device->Release();
        g_device = nullptr;
    }
}

void CreateRenderTarget()
{
    ID3D11Texture2D* back_buffer = nullptr;
    g_swap_chain->GetBuffer(0, IID_PPV_ARGS(&back_buffer));
    g_device->CreateRenderTargetView(back_buffer, nullptr, &g_render_target_view);
    back_buffer->Release();
}

void CleanupRenderTarget()
{
    if (g_render_target_view != nullptr) {
        g_render_target_view->Release();
        g_render_target_view = nullptr;
    }
}

} // namespace

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);

namespace {

LRESULT WINAPI WndProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    if (::ImGui_ImplWin32_WndProcHandler(hwnd, msg, wparam, lparam)) {
        return true;
    }

    switch (msg) {
    case WM_NCHITTEST: {
        POINT cursor = {GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam)};
        ScreenToClient(hwnd, &cursor);
        RECT rect = {};
        GetClientRect(hwnd, &rect);
        if (cursor.y >= 0 && cursor.y < static_cast<LONG>(TitleBarHeight) && cursor.x < rect.right - 160) {
            return HTCAPTION;
        }
        return HTCLIENT;
    }
    case WM_SIZE:
        if (g_device != nullptr && wparam != SIZE_MINIMIZED) {
            CleanupRenderTarget();
            g_swap_chain->ResizeBuffers(0, LOWORD(lparam), HIWORD(lparam), DXGI_FORMAT_UNKNOWN, 0);
            CreateRenderTarget();
        }
        return 0;
    case WM_SYSCOMMAND:
        if ((wparam & 0xfff0) == SC_KEYMENU) {
            return 0;
        }
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    default:
        break;
    }
    return DefWindowProc(hwnd, msg, wparam, lparam);
}

} // namespace
