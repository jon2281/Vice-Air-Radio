#pragma once
#include <cstdint>
#include <optional>

namespace viceair {
// The script thread owns the latch. It never writes a user's pause flag.
// A short release delay prevents play/pause chatter across camera changes.
struct Cutscene {
    bool held=false;
    uint64_t due=0, lastSeen=0;
    template<class Query>
    bool sample(uint64_t now, Query query) {
        if(now<due)return held;
        due=now+40;
        const std::optional<bool> value=query();
        if(value.value_or(false)){
            lastSeen=now;
            held=true;
        }else if(held && now-lastSeen>=(value.has_value()?650ull:2500ull)){
            held=false;
        }
        return held;
    }
    bool allow(bool wanted) const { return wanted && !held; }
};
}
