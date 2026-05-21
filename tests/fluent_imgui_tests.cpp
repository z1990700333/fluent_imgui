#include <array>
#include <cassert>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <string_view>

#include <fluent_imgui/fluent_imgui.hpp>
#include <imgui.h>

namespace {

void Expect(bool condition, const char* message)
{
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::abort();
    }
}

void TestTheme()
{
    fluent_imgui::Theme theme = fluent_imgui::Theme::Make(
        fluent_imgui::ThemeMode::Dark,
        fluent_imgui::AccentColor::Orange,
        2.0F
    );
    Expect(theme.mode == fluent_imgui::ThemeMode::Dark, "theme mode");
    Expect(theme.accent == fluent_imgui::AccentColor::Orange, "theme accent");
    Expect(theme.dpi_scale == 2.0F, "theme dpi");
    Expect(fluent_imgui::ToString(theme.mode) == "dark", "theme mode string");
    Expect(fluent_imgui::ToString(theme.accent) == "orange", "accent string");
    Expect(fluent_imgui::AccentColors().size() == 7, "accent count");

    fluent_imgui::ThemeManager manager(theme);
    manager.SetMode(fluent_imgui::ThemeMode::Light);
    manager.SetAccent(fluent_imgui::AccentColor::Blue);
    manager.SetDpiScale(1.5F);
    Expect(manager.Mode() == fluent_imgui::ThemeMode::Light, "manager mode");
    Expect(manager.AccentColorValue() == fluent_imgui::AccentColor::Blue, "manager accent");
    Expect(manager.DpiScale() == 1.5F, "manager dpi");
}

void TestSettings()
{
    const auto path = std::filesystem::temp_directory_path() / "fluent_imgui_settings_test.json";

    fluent_imgui::SettingsStore store;
    store.SetBool("dark", true);
    store.SetInt("count", 42);
    store.SetDouble("scale", 1.25);
    store.SetString("name", "demo");
    Expect(store.Save(path), "settings save");

    fluent_imgui::SettingsStore loaded;
    Expect(loaded.Load(path), "settings load");
    Expect(loaded.GetBool("dark", false), "settings bool");
    Expect(loaded.GetInt("count", 0) == 42, "settings int");
    Expect(loaded.GetDouble("scale", 0.0) == 1.25, "settings double");
    Expect(loaded.GetString("name", "") == "demo", "settings string");

    {
        std::ofstream invalid(path, std::ios::trunc);
        invalid << "{ invalid json";
    }

    Expect(!loaded.Load(path), "invalid settings rejected");
    Expect(loaded.Size() == 0, "invalid settings clear values");
    std::filesystem::remove(path);
}

void TestAnimation()
{
    fluent_imgui::AnimationStore animations;
    animations.BeginFrame(1.0F / 60.0F);
    const float first = animations.Progress(100, 1.0F, 10.0F);
    Expect(first > 0.0F && first < 1.0F, "animation first step");

    animations.BeginFrame(1.0F / 60.0F);
    const float second = animations.Progress(100, 1.0F, 10.0F);
    Expect(second > first, "animation advances");
    const float other = animations.Progress(101, 0.5F, 10.0F);
    Expect(other > 0.0F && other < 0.5F, "animation second id");
    Expect(animations.Size() == 2, "animation state count");

    animations.BeginFrame(1.0F / 60.0F);
    const float reverse = animations.Progress(100, 0.0F, 10.0F);
    Expect(reverse < second, "animation reverses");

    animations.BeginFrame(4.0F);
    animations.Prune(0.1F);
    Expect(animations.Size() == 0, "animation prune");
}

void TestToast()
{
    fluent_imgui::ToastManager toasts;
    toasts.Show(fluent_imgui::ToastType::Success, "saved", "message", 0.5F);
    Expect(toasts.Count() == 1, "toast show count");
    toasts.Tick(0.2F);
    Expect(!toasts.Empty(), "toast remains during duration");
    toasts.Tick(0.4F);
    Expect(toasts.Empty(), "toast expires");
}

void TestWidgetsWithoutRenderer()
{
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2(1280.0F, 720.0F);
    io.DeltaTime = 1.0F / 60.0F;
    io.Fonts->AddFontDefault();
    io.Fonts->Build();

    fluent_imgui::Context context;
    context.BeginFrame();
    ImGui::NewFrame();

    ImGui::Begin("test");
    bool enabled = true;
    int combo = 0;
    int radio = 0;
    int tab = 0;
    int number = 4;
    float value = 0.5F;
    std::string text = "hello";
    std::array<std::string_view, 3> items = {"one", "two", "three"};

    fluent_imgui::Button("button");
    fluent_imgui::IconButton(fluent_imgui::icons::Gear, "settings");
    fluent_imgui::Toggle("toggle", &enabled);
    fluent_imgui::InputText("text", &text);
    fluent_imgui::Combo("combo", &combo, items);
    fluent_imgui::SliderFloat("float", &value, 0.0F, 1.0F, "%.2f", true, 0.1F);
    fluent_imgui::SliderInt("int", &number, 0, 10, "%d", true, 1);
    fluent_imgui::StepperInt("stepper int", &number, 1, 0, 10);
    fluent_imgui::StepperFloat("stepper float", &value, 0.1F, 0.0F, 1.0F);
    fluent_imgui::RadioGroup("radio", &radio, items);
    fluent_imgui::Tabs("tabs", &tab, items);
    fluent_imgui::ProgressBar(0.5F);
    fluent_imgui::IndeterminateProgressBar("loading");
    bool info_open = true;
    fluent_imgui::InfoBar("information", fluent_imgui::ToastType::Info, &info_open);

    if (fluent_imgui::BeginPanel("panel")) {
        ImGui::TextUnformatted("content");
    }
    fluent_imgui::EndPanel();

    fluent_imgui::BeginResponsiveColumns("columns", 2);
    ImGui::TextUnformatted("left");
    fluent_imgui::NextColumn();
    ImGui::TextUnformatted("right");
    fluent_imgui::EndResponsiveColumns();

    ImGui::End();
    ImGui::EndFrame();
    context.EndFrame();
    ImGui::DestroyContext();
}

} // namespace

int main()
{
    TestTheme();
    TestSettings();
    TestAnimation();
    TestToast();
    TestWidgetsWithoutRenderer();
    std::cout << "fluent_imgui tests passed\n";
    return 0;
}
