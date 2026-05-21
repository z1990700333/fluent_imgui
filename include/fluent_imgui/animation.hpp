#pragma once

#include <cstddef>
#include <unordered_map>

#include <imgui.h>

namespace fluent_imgui {

class AnimationStore {
public:
    void BeginFrame(float delta_time_seconds);
    void EndFrame();

    float Value(ImGuiID id, bool target, float speed = 12.0F);
    float Progress(ImGuiID id, float target, float speed = 10.0F);
    void Prune(float max_idle_seconds = 3.0F);

    [[nodiscard]] std::size_t Size() const noexcept;
    void Clear();

private:
    struct State {
        float value = 0.0F;
        float last_seen_seconds = 0.0F;
        unsigned int last_seen_frame = 0;
    };

    [[nodiscard]] float Step(float current, float target, float speed) const;

    std::unordered_map<ImGuiID, State> states_;
    float delta_time_seconds_ = 1.0F / 60.0F;
    float elapsed_seconds_ = 0.0F;
    unsigned int frame_ = 0;
};

} // namespace fluent_imgui
