// Pause new host breaks for a beat after speech, a call, a focused UI or a scene.
// Observes the same inputs as the radio engine. Does not touch music gain or active news.
#pragma once
#include <cstdint>
namespace va_quiet {
struct Window {
    uint64_t last{};
    bool waiting=false;
    bool ready(uint64_t now, bool busy) noexcept {
        if(busy){last=now;waiting=true;return false;}
        if(waiting && now<last){last=now;return false;}
        if(waiting && now-last<1200)return false;
        waiting=false;
        return true;
    }
};
}
