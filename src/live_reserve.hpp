#pragma once
#include <cstdint>
#include <cstddef>

namespace fm {
// Only live captures use this policy. The consumer and the Windows capture
// worker run on separate clocks. A low game ring still holds playable audio.
// Avoid turning a briefly low reserve into a forced quarter-second silence.
struct LiveRead {
    std::size_t frames;
    bool priming;
    bool depleted;
};
constexpr LiveRead live_read(bool starting, bool returning, bool parked, bool low,
                             std::int64_t ahead, std::int64_t in_game, std::size_t request) {
    constexpr std::int64_t ms=48; // stereo frames at the game's fixed rate
    if (parked) return {0,true,false};
    // On handback the output worker has already started the song. Read the
    // next sample straight away instead of waiting for a full cold start.
    if (starting && !returning && ahead + in_game < 420*ms)
        return {0,true,false};
    if (ahead<=0) {
        if (in_game<=0) return {0,true,!starting};
        return {0,false,false};
    }
    // Keep 180 ms when the decoder is comfortably full. When low, allow it
    // to borrow that reserve. Only both queues being dry forces a re-prime.
    const std::int64_t keep = low || in_game<80*ms ? 0 : 180*ms;
    const auto available = static_cast<std::size_t>(ahead > keep ? ahead-keep : 0);
    return {available<request ? available : request,false,false};
}
} // namespace fm
