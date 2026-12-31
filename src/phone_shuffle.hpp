#pragma once
#include <atomic>
#include <cstdint>

namespace fm {
// One small snapshot and one single-slot request, shared by local and helper
// controllers. A tap asks for the opposite of *this* confirmed observation.
// It never toggles whatever player happens to be active at dispatch time.
struct PhoneShuffle {
    std::atomic<uint64_t> observed{0}, pending{0};
    static uint32_t key(uint32_t activation,bool youtube) {
        return (activation & 0x7fffffffu) | (youtube ? 0x80000000u : 0u);
    }
    static uint64_t make(uint32_t tag,uint32_t now,bool on) {
        return (uint64_t(tag)<<32) | (now & ~1u) | uint32_t(on);
    }
    static uint32_t tick(uint64_t mark) {return uint32_t(mark)&~1u;}
    static int value(uint64_t mark,uint32_t tag,uint32_t now) {
        if(!mark || (tag&3u)!=1u || uint32_t(mark>>32)!=tag || now-tick(mark)>1100u)return -1;
        return int(mark&1u);
    }
    bool request(uint32_t tag,uint32_t now,bool desired) {
        const auto mark=observed.load();
        if(value(mark,tag,now)!=int(!desired))return false;
        uint64_t empty=0;
        return pending.compare_exchange_strong(empty,mark);
    }
    static bool accepts(uint64_t mark,uint32_t tag,uint32_t now,uint32_t since,bool active) {
        // Unsigned subtraction also works across the 32-bit clock wrap.
        return value(mark,tag,now)==int(active) && now-tick(mark)<=now-since;
    }
    void clear(){observed=0;pending=0;}
};
} // namespace fm
