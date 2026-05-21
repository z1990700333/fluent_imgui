#include <array>
#include <string>
#include <string_view>

#include <d3d11.h>
#include <tchar.h>
#include <windows.h>

#include <fluent_imgui/fluent_imgui.hpp>
#include <imgui.h>
#include <imgui_impl_dx11.h>
#include <imgui_impl_win32.h>

namespace {

ID3D11Device* g_device = nullptr;
ID3D11DeviceContext* g_device_context = nullptr;
IDXGISwapChain* g_swap_chain = nullptr;
ID3D11RenderTargetView* g_render_target_view = nullptr;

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

void RenderHome(DemoState& state)
{
    (void)state;
    if (fluent_imgui::BeginResponsiveColumns("home_stats", 4)) {
        if (fluent_imgui::BeginPanel("Frame rate")) {
            ImGui::Text("FPS %.1f", ImGui::GetIO().Framerate);
        }
        fluent_imgui::EndPanel();
        fluent_imgui::NextColumn();
        if (fluent_imgui::BeginPanel("Memory")) {
            ImGui::TextUnformatted("Demo only");
        }
        fluent_imgui::EndPanel();
        fluent_imgui::NextColumn();
        if (fluent_imgui::BeginPanel("Theme")) {
            ImGui::TextUnformatted("Light / dark");
        }
        fluent_imgui::EndPanel();
        fluent_imgui::NextColumn();
        if (fluent_imgui::BeginPanel("Version")) {
            ImGui::TextUnformatted(FLUENT_IMGUI_VERSION);
        }
        fluent_imgui::EndPanel();
        fluent_imgui::EndResponsiveColumns();
    }

    if (fluent_imgui::BeginPanel("Fluent UI for Dear ImGui")) {
        ImGui::TextWrapped("A C++20, backend-independent widget layer for building modern Dear ImGui desktop tools.");
        ImGui::TextWrapped("This demo intentionally uses original labels and assets while matching the requested feature set.");
    }
    fluent_imgui::EndPanel();
}

void RenderForms(DemoState& state)
{
    std::array<std::string_view, 3> languages = {"English", "Simplified Chinese", "Japanese"};
    std::array<std::string_view, 3> themes = {"Dark", "Light", "System"};
    std::array<std::string_view, 3> sizes = {"Small", "Medium", "Large"};

    if (fluent_imgui::BeginPanel("Toggles")) {
        fluent_imgui::Toggle("Enable notifications", &state.notifications);
        fluent_imgui::Toggle("Autosave", &state.autosave);
        if (fluent_imgui::Toggle("Dark mode", &state.dark_mode)) {
            state.ui.Themes().SetMode(state.dark_mode ? fluent_imgui::ThemeMode::Dark : fluent_imgui::ThemeMode::Light);
        }
    }
    fluent_imgui::EndPanel();

    if (fluent_imgui::BeginPanel("Inputs")) {
        fluent_imgui::InputText("Username", &state.username);
        fluent_imgui::InputText("Email", &state.email);
        fluent_imgui::Combo("Language", &state.combo_language, languages);
        fluent_imgui::Combo("Theme", &state.combo_theme, themes);
    }
    fluent_imgui::EndPanel();

    if (fluent_imgui::BeginPanel("Sliders and steppers")) {
        fluent_imgui::SliderFloat("Volume", &state.volume, 0.0F, 1.0F, "%.2f", true, 0.05F);
        fluent_imgui::SliderInt("Quality", &state.quality, 0, 100, "%d", true, 1);
        fluent_imgui::StepperInt("Age", &state.age, 1, 0, 120);
        fluent_imgui::RadioGroup("Size", &state.radio_size, sizes);
    }
    fluent_imgui::EndPanel();
}

void RenderButtons(DemoState& state)
{
    if (fluent_imgui::BeginPanel("Default buttons")) {
        if (fluent_imgui::Button("Default")) {
            state.ui.Toasts().Show(fluent_imgui::ToastType::Info, "Default button");
        }
        ImGui::SameLine();
        fluent_imgui::IconButton(fluent_imgui::icons::Save, "Save");
        ImGui::SameLine();
        fluent_imgui::IconButton(fluent_imgui::icons::Download, "Download");
    }
    fluent_imgui::EndPanel();

    if (fluent_imgui::BeginPanel("Semantic buttons")) {
        fluent_imgui::IconButton(fluent_imgui::icons::Check, "Confirm", fluent_imgui::ButtonVariant::Success);
        ImGui::SameLine();
        fluent_imgui::IconButton(fluent_imgui::icons::Warning, "Warning", fluent_imgui::ButtonVariant::Warning);
        ImGui::SameLine();
        fluent_imgui::IconButton(fluent_imgui::icons::Trash, "Delete", fluent_imgui::ButtonVariant::Danger);
    }
    fluent_imgui::EndPanel();

    if (fluent_imgui::BeginPanel("Button layout")) {
        fluent_imgui::IconButton(fluent_imgui::icons::PaperPlane, "Send message", fluent_imgui::ButtonVariant::Primary, ImVec2(-1.0F, 0.0F));
        fluent_imgui::IconButton(fluent_imgui::icons::Check, "Confirm", fluent_imgui::ButtonVariant::Success, ImVec2(ImGui::GetContentRegionAvail().x * 0.5F, 0.0F));
        ImGui::SameLine();
        fluent_imgui::IconButton(fluent_imgui::icons::Xmark, "Cancel", fluent_imgui::ButtonVariant::Danger, ImVec2(-1.0F, 0.0F));
    }
    fluent_imgui::EndPanel();
}

void RenderLayout()
{
    if (fluent_imgui::BeginPanel("Single column")) {
        ImGui::TextWrapped("Panels are simple child regions with consistent padding, title, and separator treatment.");
    }
    fluent_imgui::EndPanel();

    fluent_imgui::BeginResponsiveColumns("layout_two", 2);
    if (fluent_imgui::BeginPanel("Left")) {
        ImGui::TextUnformatted("50 percent width");
    }
    fluent_imgui::EndPanel();
    fluent_imgui::NextColumn();
    if (fluent_imgui::BeginPanel("Right")) {
        ImGui::TextUnformatted("50 percent width");
    }
    fluent_imgui::EndPanel();
    fluent_imgui::EndResponsiveColumns();

    fluent_imgui::BeginResponsiveColumns("layout_three", 3);
    if (fluent_imgui::BeginPanel("Column 1")) {
        ImGui::TextUnformatted("First");
    }
    fluent_imgui::EndPanel();
    fluent_imgui::NextColumn();
    if (fluent_imgui::BeginPanel("Column 2")) {
        ImGui::TextUnformatted("Second");
    }
    fluent_imgui::EndPanel();
    fluent_imgui::NextColumn();
    if (fluent_imgui::BeginPanel("Column 3")) {
        ImGui::TextUnformatted("Third");
    }
    fluent_imgui::EndPanel();
    fluent_imgui::EndResponsiveColumns();
}

void RenderCards(DemoState& state)
{
    if (fluent_imgui::BeginPanel("Settings card builder")) {
        fluent_imgui::SettingRow(fluent_imgui::icons::Search, "Wi-Fi", "Connected to MyNetwork", [&state]() {
            fluent_imgui::Toggle("##wifi", &state.notifications);
        });
        fluent_imgui::SettingRow(fluent_imgui::icons::Bell, "Notifications", "Toast and infobar alerts", [&state]() {
            fluent_imgui::Toggle("##notifications", &state.notifications);
        });
        fluent_imgui::SettingRow(fluent_imgui::icons::Gear, "Brightness", "Display intensity", [&state]() {
            fluent_imgui::SliderFloat("##brightness", &state.brightness, 0.0F, 1.0F, "%.2f");
        });
    }
    fluent_imgui::EndPanel();
}

void RenderTabs(DemoState& state)
{
    std::array<std::string_view, 3> tabs = {"Home", "Messages", "Settings"};
    std::array<std::string_view, 5> mail_tabs = {"All", "Unread", "Read", "Drafts", "Sent"};

    if (fluent_imgui::BeginPanel("Full width tabs")) {
        fluent_imgui::Tabs("primary_tabs", &state.tab, tabs);
        ImGui::Text("Active tab: %s", std::string(tabs[static_cast<std::size_t>(state.tab)]).c_str());
    }
    fluent_imgui::EndPanel();

    if (fluent_imgui::BeginPanel("Content tabs")) {
        int mail = state.combo_theme;
        fluent_imgui::Tabs("mail_tabs", &mail, mail_tabs, false);
        state.combo_theme = mail;
    }
    fluent_imgui::EndPanel();
}

void RenderOther(DemoState& state)
{
    if (fluent_imgui::BeginPanel("Progress")) {
        fluent_imgui::ProgressBar(state.volume, ImVec2(-1.0F, 0.0F));
        fluent_imgui::SliderFloat("Value", &state.volume, 0.0F, 1.0F, "%.2f", true, 0.05F);
        fluent_imgui::IndeterminateProgressBar("loading_a", ImVec2(-1.0F, 5.0F));
    }
    fluent_imgui::EndPanel();

    if (fluent_imgui::BeginPanel("Info bars and toasts")) {
        fluent_imgui::InfoBar("This is an informational message.", fluent_imgui::ToastType::Info);
        fluent_imgui::InfoBar("Operation completed successfully.", fluent_imgui::ToastType::Success);
        fluent_imgui::InfoBar("Please review the input.", fluent_imgui::ToastType::Warning);
        fluent_imgui::InfoBar("Operation failed, try again.", fluent_imgui::ToastType::Error);
        if (fluent_imgui::Button("Show toast")) {
            state.ui.Toasts().Show(fluent_imgui::ToastType::Success, "Saved", "Settings were written to disk.");
        }
        ImGui::SameLine();
        if (fluent_imgui::Button("Open dialog", fluent_imgui::ButtonVariant::Neutral)) {
            state.dialog_open = true;
        }
    }
    fluent_imgui::EndPanel();

    if (fluent_imgui::BeginDialog("demo_dialog", "Dialog", &state.dialog_open)) {
        ImGui::TextWrapped("This modal uses ImGui popup primitives behind a small fluent_imgui wrapper.");
        if (fluent_imgui::Button("Close")) {
            state.dialog_open = false;
            ImGui::CloseCurrentPopup();
        }
        fluent_imgui::EndDialog();
    }
}

void RenderColors(DemoState& state)
{
    if (fluent_imgui::BeginPanel("Accent colors")) {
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

    if (fluent_imgui::BeginPanel("System colors")) {
        fluent_imgui::InfoBar("Info", fluent_imgui::ToastType::Info);
        fluent_imgui::InfoBar("Success", fluent_imgui::ToastType::Success);
        fluent_imgui::InfoBar("Warning", fluent_imgui::ToastType::Warning);
        fluent_imgui::InfoBar("Error", fluent_imgui::ToastType::Error);
    }
    fluent_imgui::EndPanel();
}

void RenderSettings(DemoState& state)
{
    if (fluent_imgui::BeginPanel("Settings")) {
        if (fluent_imgui::Button("Save settings")) {
            SaveSettings(state);
            state.ui.Toasts().Show(fluent_imgui::ToastType::Success, "Settings saved");
        }
        ImGui::SameLine();
        if (fluent_imgui::Button("Reload settings", fluent_imgui::ButtonVariant::Neutral)) {
            LoadSettings(state);
            state.ui.Toasts().Show(fluent_imgui::ToastType::Info, "Settings reloaded");
        }
        ImGui::Text("Path: %s", fluent_imgui::DefaultDemoSettingsPath().string().c_str());
    }
    fluent_imgui::EndPanel();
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

    if (fluent_imgui::BeginSidebar("sidebar", 240.0F)) {
        ImGui::Dummy(ImVec2(1.0F, 8.0F));
        ImGui::Text("  %s  fluent_imgui", fluent_imgui::icons::Bolt);
        ImGui::Separator();
        std::array<std::string_view, 9> pages = {"Home", "Forms", "Buttons", "Layout", "Cards", "Tabs", "Windows", "Colors", "Settings"};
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
    ImGui::Dummy(ImVec2(1.0F, 8.0F));
    if (state.dark_mode) {
        if (fluent_imgui::Button("Light mode", fluent_imgui::ButtonVariant::Neutral)) {
            state.dark_mode = false;
            state.ui.Themes().SetMode(fluent_imgui::ThemeMode::Light);
        }
    } else if (fluent_imgui::Button("Dark mode", fluent_imgui::ButtonVariant::Neutral)) {
        state.dark_mode = true;
        state.ui.Themes().SetMode(fluent_imgui::ThemeMode::Dark);
    }
    ImGui::Separator();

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
        WS_OVERLAPPEDWINDOW,
        100,
        100,
        1280,
        760,
        nullptr,
        nullptr,
        instance,
        nullptr
    );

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
