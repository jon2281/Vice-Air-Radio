#pragma once
#include <cstdint>

namespace fm {
// Owned by the audio worker. Do not change the input signal, capture volume,
// ring cursor or the parked-car filter. The temporary speaker can fill its
// normal queue with silence while the engine starts.
class IgnitionLevel {
    enum class Phase { idle, waiting, fading };
    Phase phase_ = Phase::idle;
    std::uint64_t since_ = 0;
    static float smooth(std::uint64_t elapsed, unsigned duration) {
        if (elapsed >= duration) return 1.f;
        const float t = float(elapsed) / float(duration);
        return t * t * (3.f - 2.f * t);
    }
    std::uint64_t age(std::uint64_t now) const { return now >= since_ ? now - since_ : 0; }
public:
    static constexpr unsigned wait_ms = 5000, fallback_ms = 1000, fade_ms = 350;
    static constexpr float fallback_scale = .08f;
    void clear() { phase_ = Phase::idle; }
    bool waiting() const { return phase_ == Phase::waiting; }
    void begin(bool freshSeatedCar, std::uint64_t now) {
        phase_ = freshSeatedCar ? Phase::waiting : Phase::idle;
        since_ = now;
    }
    // Guard early decoder reads while the 360 ms cabin queue is filling.
    // A fast ignition can bypass the local speaker entirely. In that case
    // start the very same fade as soon as the native route takes ownership.
    bool advance(bool eligible, bool bridge, bool priming, bool local, std::uint64_t now) {
        if (!eligible || (bridge && phase_==Phase::fading)) clear();
        if (!eligible) return false;
        if (bridge && priming && !local && !waiting()) begin(true,now);
        if (bridge || local || !waiting()) return false;
        handoff(now);
        return true;
    }
    // Stay latched through the reader's >=90 ms readiness check even if
    // the game has already flipped its radio power flag.
    float speaker(float level, std::uint64_t now) const {
        if (!waiting()) return level;
        const auto elapsed = age(now);
        if (elapsed <= wait_ms) return 0.f;
        return level * fallback_scale * smooth(elapsed - wait_ms, fallback_ms);
    }
    void handoff(std::uint64_t now) {
        if (!waiting()) return;
        phase_ = Phase::fading;
        since_ = now;
    }
    // Multiply the current dialogue/volume envelope. Never restore an old
    // gain over a phone call, a cutscene, or a new user volume.
    float powered(float envelope, std::uint64_t now) {
        if (waiting()) return 0.f;
        if (phase_ != Phase::fading) return envelope;
        const auto elapsed = age(now);
        if (elapsed >= fade_ms) { clear(); return envelope; }
        return envelope * smooth(elapsed, fade_ms);
    }
};
}
