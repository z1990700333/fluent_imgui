#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <variant>

namespace fluent_imgui {

using SettingsValue = std::variant<bool, int, double, std::string>;

class SettingsStore {
public:
    bool Load(const std::filesystem::path& path);
    bool Save(const std::filesystem::path& path) const;

    void Clear();
    [[nodiscard]] bool Has(std::string_view key) const;
    [[nodiscard]] std::optional<SettingsValue> Get(std::string_view key) const;

    [[nodiscard]] bool GetBool(std::string_view key, bool fallback) const;
    [[nodiscard]] int GetInt(std::string_view key, int fallback) const;
    [[nodiscard]] double GetDouble(std::string_view key, double fallback) const;
    [[nodiscard]] std::string GetString(std::string_view key, std::string fallback) const;

    void Set(std::string key, SettingsValue value);
    void SetBool(std::string key, bool value);
    void SetInt(std::string key, int value);
    void SetDouble(std::string key, double value);
    void SetString(std::string key, std::string value);

    [[nodiscard]] const std::string& LastError() const noexcept;
    [[nodiscard]] std::size_t Size() const noexcept;

private:
    std::unordered_map<std::string, SettingsValue> values_;
    std::string last_error_;
};

std::filesystem::path DefaultDemoSettingsPath();

} // namespace fluent_imgui
