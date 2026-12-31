#pragma once
#include "tenet_media.hpp"
#include <string>

namespace fm::tenet_media {
// A missing session is distinct from an ambiguous, invalid, or failed enumeration.
// One bounded observation window after an accepted RadioWeb seek. No extra seek.
enum class Lookup { unknown, absent, ambiguous, invalid, selected };
// A selected WinRT session may close immediately after enumeration.
// Retire it through the same cleanup path as a missing session.
template<class Session>
bool read_identity(const Session& s,std::wstring& id) noexcept {
    id.clear();
    if(!s)return false;
    try { id=std::wstring(s.SourceAppUserModelId()); }
    catch (...) { return false; }
    return !id.empty();
}
struct Gap {
    // A seek near a track boundary left the Windows session list briefly empty
    // even after our first check. Recheck absence only. Budget includes wall time.
    static constexpr unsigned delay(unsigned tries,Lookup last,uint64_t now,
                                    uint64_t started,uint64_t accepted,bool allowed) noexcept {
        if(!allowed || last!=Lookup::absent || !accepted || now<started ||
           started<accepted || tries>=3 || now-started>=145 || now-accepted>=440)return 0;
        const unsigned d=tries==0?20u:tries==1?32u:40u;
        return now-started+d<=145 && now-accepted+d<=440?d:0;
    }
    bool used = false;
    bool current(const Verification& receipt, uint64_t now, uint64_t generation,
                 uint32_t activation, unsigned song, bool stable) const noexcept {
        const auto& r = receipt.original;
        return receipt.sent && now >= receipt.sent && now - receipt.sent <= 450 &&
            r.web && r.serial && r.generation && generation == r.generation &&
            r.activation == activation && SpotifySelection::target(activation) == 1 &&
            r.song && r.song == song && stable;
    }
    bool begin(Lookup first, const Verification& receipt, uint64_t now, bool stable) noexcept {
        if (used || first != Lookup::absent || !stable || !receipt.sent ||
            now < receipt.sent || now - receipt.sent > 350) return false;
        used = true;
        return true;
    }
    bool same_track(const Verification& receipt, bool same_object, bool same_track_key,
                    bool playing, double duration) const noexcept {
        return used && same_object && same_track_key && playing && receipt.same_duration(duration);
    }
};
} // namespace fm::tenet_media
