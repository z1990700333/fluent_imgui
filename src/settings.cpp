#include "fluent_imgui/settings.hpp"

#include <cstdlib>
#include <fstream>
#include <optional>

#include <nlohmann/json.hpp>

namespace fluent_imgui {
namespace {

constexpr const char* SettingsFormatVersion = "1";

nlohmann::json ToJson(const SettingsValue& value)
{
    return std::visit(
        [](const auto& item) -> nlohmann::json {
            return item;
        },
        value
    );
}

std::optional<SettingsValue> FromJson(const nlohmann::json& json)
{
    if (json.is_boolean()) {
        return json.get<bool>();
    }
    if (json.is_number_integer()) {
        return json.get<int>();
    }
    if (json.is_number_float()) {
        return json.get<double>();
    }
    if (json.is_string()) {
        return json.get<std::string>();
    }
    return std::nullopt;
}

std::optional<std::string> GetEnvironmentVariableValue(const char* name)
{
#ifdef _WIN32
    char* value = nullptr;
    std::size_t size = 0;
    if (_dupenv_s(&value, &size, name) != 0 || value == nullptr) {
        return std::nullopt;
    }
    std::string result(value);
    std::free(value);
    return result;
#else
    if (const char* value = std::getenv(name)) {
        return std::string(value);
    }
    return std::nullopt;
#endif
}

} // namespace

bool SettingsStore::Load(const std::filesystem::path& path)
{
    last_error_.clear();

    std::ifstream stream(path);
    if (!stream) {
        last_error_ = "settings file does not exist";
        return false;
    }

    try {
        nlohmann::json root;
        stream >> root;
        if (!root.is_object() || !root.contains("values") || !root["values"].is_object()) {
            values_.clear();
            last_error_ = "invalid settings schema";
            return false;
        }

        std::unordered_map<std::string, SettingsValue> loaded;
        for (const auto& [key, value] : root["values"].items()) {
            if (auto parsed = FromJson(value)) {
                loaded.emplace(key, std::move(*parsed));
            }
        }
        values_ = std::move(loaded);
        return true;
    } catch (const std::exception& error) {
        values_.clear();
        last_error_ = error.what();
        return false;
    }
}

bool SettingsStore::Save(const std::filesystem::path& path) const
{
    try {
        if (path.has_parent_path()) {
            std::filesystem::create_directories(path.parent_path());
        }

        nlohmann::json root;
        root["format"] = SettingsFormatVersion;
        root["values"] = nlohmann::json::object();
        for (const auto& [key, value] : values_) {
            root["values"][key] = ToJson(value);
        }

        std::ofstream stream(path, std::ios::trunc);
        if (!stream) {
            return false;
        }
        stream << root.dump(2) << '\n';
        return true;
    } catch (...) {
        return false;
    }
}

void SettingsStore::Clear()
{
    values_.clear();
    last_error_.clear();
}

bool SettingsStore::Has(std::string_view key) const
{
    return values_.contains(std::string(key));
}

std::optional<SettingsValue> SettingsStore::Get(std::string_view key) const
{
    const auto it = values_.find(std::string(key));
    if (it == values_.end()) {
        return std::nullopt;
    }
    return it->second;
}

bool SettingsStore::GetBool(std::string_view key, bool fallback) const
{
    const auto value = Get(key);
    if (!value || !std::holds_alternative<bool>(*value)) {
        return fallback;
    }
    return std::get<bool>(*value);
}

int SettingsStore::GetInt(std::string_view key, int fallback) const
{
    const auto value = Get(key);
    if (!value) {
        return fallback;
    }
    if (std::holds_alternative<int>(*value)) {
        return std::get<int>(*value);
    }
    if (std::holds_alternative<double>(*value)) {
        return static_cast<int>(std::get<double>(*value));
    }
    return fallback;
}

double SettingsStore::GetDouble(std::string_view key, double fallback) const
{
    const auto value = Get(key);
    if (!value) {
        return fallback;
    }
    if (std::holds_alternative<double>(*value)) {
        return std::get<double>(*value);
    }
    if (std::holds_alternative<int>(*value)) {
        return static_cast<double>(std::get<int>(*value));
    }
    return fallback;
}

std::string SettingsStore::GetString(std::string_view key, std::string fallback) const
{
    const auto value = Get(key);
    if (!value || !std::holds_alternative<std::string>(*value)) {
        return fallback;
    }
    return std::get<std::string>(*value);
}

void SettingsStore::Set(std::string key, SettingsValue value)
{
    values_[std::move(key)] = std::move(value);
}

void SettingsStore::SetBool(std::string key, bool value)
{
    Set(std::move(key), value);
}

void SettingsStore::SetInt(std::string key, int value)
{
    Set(std::move(key), value);
}

void SettingsStore::SetDouble(std::string key, double value)
{
    Set(std::move(key), value);
}

void SettingsStore::SetString(std::string key, std::string value)
{
    Set(std::move(key), std::move(value));
}

const std::string& SettingsStore::LastError() const noexcept
{
    return last_error_;
}

std::size_t SettingsStore::Size() const noexcept
{
    return values_.size();
}

std::filesystem::path DefaultDemoSettingsPath()
{
#ifdef _WIN32
    if (auto local_app_data = GetEnvironmentVariableValue("LOCALAPPDATA")) {
        return std::filesystem::path(*local_app_data) / "fluent_imgui_demo" / "settings.json";
    }
#endif
    if (auto home = GetEnvironmentVariableValue("HOME")) {
        return std::filesystem::path(*home) / ".fluent_imgui_demo" / "settings.json";
    }
    return std::filesystem::current_path() / "fluent_imgui_demo_settings.json";
}

} // namespace fluent_imgui
