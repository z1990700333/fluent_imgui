#include "fluent_imgui/animation.hpp"

#include <algorithm>
#include <cmath>

namespace fluent_imgui {

void AnimationStore::BeginFrame(float delta_time_seconds)
{
    delta_time_seconds_ = std::clamp(delta_time_seconds, 0.0F, 0.25F);
    elapsed_seconds_ += delta_time_seconds_;
    ++frame_;
}

void AnimationStore::EndFrame()
{
    Prune();
}

float AnimationStore::Value(ImGuiID id, bool target, float speed)
{
    return Progress(id, target ? 1.0F : 0.0F, speed);
}

float AnimationStore::Progress(ImGuiID id, float target, float speed)
{
    State& state = states_[id];
    state.value = Step(state.value, std::clamp(target, 0.0F, 1.0F), speed);
    state.last_seen_seconds = elapsed_seconds_;
    state.last_seen_frame = frame_;
    return state.value;
}

void AnimationStore::Prune(float max_idle_seconds)
{
    const float max_idle = std::max(0.0F, max_idle_seconds);
    for (auto it = states_.begin(); it != states_.end();) {
        const bool old_by_time = elapsed_seconds_ - it->second.last_seen_seconds > max_idle;
        const bool old_by_frame = frame_ > it->second.last_seen_frame + 240U;
        if (old_by_time || old_by_frame) {
            it = states_.erase(it);
        } else {
            ++it;
        }
    }
}

std::size_t AnimationStore::Size() const noexcept
{
    return states_.size();
}

void AnimationStore::Clear()
{
    states_.clear();
}

float AnimationStore::Step(float current, float target, float speed) const
{
    if (speed <= 0.0F || delta_time_seconds_ <= 0.0F) {
        return target;
    }
    const float t = 1.0F - std::exp(-speed * delta_time_seconds_);
    return current + (target - current) * std::clamp(t, 0.0F, 1.0F);
}

} // namespace fluent_imgui
